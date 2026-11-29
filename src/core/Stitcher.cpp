#include "core/Stitcher.h"

#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdlib>
#include <cstring>

#include <QSet>

namespace fp {

namespace {

constexpr int kBands = 16;          // column bands per row signature (one SIMD-friendly block)
constexpr int kSigScale = 8;        // signatures are mean gray × 8, as integers
constexpr double kRowEqual = 1.5;   // mean |Δgray| below which two rows count as identical
constexpr double kMatchMad = 7.0;   // mean |Δgray| allowed over the overlap of a match
constexpr double kBadRow = 6.0;     // a row this different doesn't match

inline int gray(QRgb c)
{
    return (qRed(c) * 77 + qGreen(c) * 150 + qBlue(c) * 29) >> 8;
}

} // namespace

// Gray copy of an RGB32 image, one byte per pixel. Wide frames keep every
// other column: plenty for vertical matching, half the work.
struct detail::GrayImage
{
    int w = 0, h = 0;
    QVector<quint8> px;
    explicit GrayImage(const QImage &img)
    {
        const int step = img.width() > 1200 ? 2 : 1;
        w = img.width() / step;
        h = img.height();
        px.resize(qsizetype(w) * h);
        for (int y = 0; y < h; ++y) {
            const QRgb *line = reinterpret_cast<const QRgb *>(img.constScanLine(y));
            quint8 *out = px.data() + qsizetype(y) * w;
            for (int x = 0; x < w; ++x)
                out[x] = quint8(gray(line[x * step]));
        }
    }
    const quint8 *row(int y) const { return px.constData() + qsizetype(y) * w; }
};

namespace {

using Gray = detail::GrayImage;

// Mean |Δ| between row a of A and row b of B over columns [x0, x1), every `step` columns.
double rowDiff(const Gray &A, int a, const Gray &B, int b, int x0, int x1, int step = 2)
{
    const quint8 *ra = A.row(a), *rb = B.row(b);
    int sum = 0, n = 0;
    for (int x = x0; x < x1; x += step, ++n)
        sum += std::abs(int(ra[x]) - int(rb[x]));
    return n ? double(sum) / n : 0.0;
}

// Per-row signature: mean gray (× kSigScale) of kBands column bands within [x0, x1).
QVector<qint16> signatures(const Gray &g, int top, int bottom, int x0, int x1)
{
    const int n = bottom - top, w = x1 - x0;
    QVector<qint16> f(qsizetype(n) * kBands, 0);
    if (w <= 0)
        return f;
    int edge[kBands + 1];
    for (int k = 0; k <= kBands; ++k)
        edge[k] = k * w / kBands;
    for (int r = 0; r < n; ++r) {
        const quint8 *line = g.row(top + r) + x0;
        qint16 *out = f.data() + qsizetype(r) * kBands;
        for (int k = 0; k < kBands; ++k) {
            unsigned sum = 0;
            for (int x = edge[k]; x < edge[k + 1]; ++x) // contiguous: vectorised
                sum += line[x];
            const int count = edge[k + 1] - edge[k];
            out[k] = qint16(count ? int(sum) * kSigScale / count : 0);
        }
    }
    return f;
}

// Columns at the left/right edge that are identical in both frames (sidebars,
// scroll bars that didn't move…); they would only blur the vertical match.
void staticColumns(const Gray &A, const Gray &B, int top, int bottom, int *left, int *right)
{
    auto colEqual = [&](int x) {
        int sum = 0, n = 0;
        for (int y = top; y < bottom; y += 2, ++n)
            sum += std::abs(int(A.row(y)[x]) - int(B.row(y)[x]));
        return n == 0 || double(sum) / n < kRowEqual;
    };
    int l = 0, r = 0;
    while (l < A.w && colEqual(l))
        ++l;
    while (r < A.w - l && colEqual(A.w - 1 - r))
        ++r;
    // Keep a useful width to match on.
    if (A.w - l - r < A.w / 5) {
        l = 0;
        r = 0;
    }
    *left = l;
    *right = r;
}

} // namespace

Stitcher::Stitcher(int previewWidth, qint64 maxPixels, int maxHeight)
    : m_previewWidth(previewWidth)
    , m_maxPixels(maxPixels)
    , m_maxHeight(maxHeight)
{
}

void Stitcher::reset()
{
    *this = Stitcher(m_previewWidth, m_maxPixels, m_maxHeight);
}

int Stitcher::height() const
{
    if (isEmpty())
        return 0;
    if (!m_bandsKnown)
        return m_frameSize.height();
    return m_header + m_bodyHeight + m_footer;
}

int Stitcher::findShift(const QImage &prevImg, const QImage &curImg, int top, int bottom, int hint)
{
    if (prevImg.size() != curImg.size())
        return INT_MIN;
    const Gray P(prevImg.convertToFormat(QImage::Format_RGB32));
    const Gray C(curImg.convertToFormat(QImage::Format_RGB32));
    return shiftBetween(P, C, top, bottom, hint);
}

int Stitcher::shiftBetween(const Gray &P, const Gray &C, int top, int bottom, int hint)
{
    if (P.w != C.w || P.h != C.h || top < 0 || bottom > P.h || bottom - top < 8)
        return INT_MIN;
    int left = 0, right = 0;
    staticColumns(P, C, top, bottom, &left, &right);
    const int x0 = left, x1 = P.w - right;

    const int n = bottom - top;
    const QVector<qint16> fp = signatures(P, top, bottom, x0, x1);
    const QVector<qint16> fc = signatures(C, top, bottom, x0, x1);
    const int minOverlap = qMax(12, n / 6);
    const int maxShift = n - minOverlap;

    auto cost = [&](int dy, int rowStep) {
        // cur row r shows what prev showed at row r + dy
        const int r0 = qMax(0, -dy), r1 = qMin(n, n - dy);
        qint64 sum = 0;
        int count = 0;
        for (int r = r0; r < r1; r += rowStep, ++count) {
            const qint16 *a = fc.constData() + qsizetype(r) * kBands;
            const qint16 *b = fp.constData() + qsizetype(r + dy) * kBands;
            int s = 0;
            for (int k = 0; k < kBands; ++k) // vectorised by the compiler
                s += std::abs(int(a[k]) - int(b[k]));
            sum += s;
        }
        return count ? double(sum) / count / kBands / kSigScale : 1e9;
    };

    // Two passes: a coarse one over every shift (sampling rows: at the right
    // shift rows match exactly, so it still scores near zero), then an exact
    // one over the most promising shifts only.
    const int coarseStep = n > 480 ? 8 : 2;
    const int fineStep = n > 900 ? 2 : 1;
    QVector<QPair<double, int>> coarse;
    coarse.reserve(2 * maxShift + 1);
    for (int dy = -maxShift; dy <= maxShift; ++dy)
        coarse.append({cost(dy, coarseStep), dy});
    constexpr int kCandidates = 48;
    const int keep = int(qMin<qsizetype>(kCandidates, coarse.size()));
    std::partial_sort(coarse.begin(), coarse.begin() + keep, coarse.end());
    QVector<QPair<int, double>> costs; // (dy, exact cost)
    QSet<int> evaluated;
    auto evaluate = [&](int dy) {
        if (dy < -maxShift || dy > maxShift || evaluated.contains(dy))
            return;
        evaluated.insert(dy);
        costs.append({dy, cost(dy, fineStep)});
    };
    for (int i = 0; i < keep; ++i)
        evaluate(coarse[i].second);
    evaluate(hint); // the previous step is always a contender
    double best = 1e18;
    for (const auto &c : costs)
        best = qMin(best, c.second);
    // Among near-equal candidates (repetitive content), prefer the one closest
    // to the previous scroll step: scrolling speed changes smoothly.
    const double tolerance = 0.15 + best * 0.1;
    int chosen = INT_MIN;
    for (const auto &c : costs) {
        if (c.second <= best + tolerance && (chosen == INT_MIN || std::abs(c.first - hint) < std::abs(chosen - hint)))
            chosen = c.first;
    }
    if (chosen == INT_MIN)
        return INT_MIN;
    // Repetitive content (lists, tables) matches at several shifts. Trust the
    // pick only if it agrees with how fast the page was moving; a big jump is
    // more likely a skipped frame aliasing onto another repetition.
    bool ambiguous = false;
    for (const auto &c : costs)
        ambiguous = ambiguous || (std::abs(c.first - chosen) > 8 && c.second <= best + tolerance);
    if (ambiguous && std::abs(chosen - hint) > qMax(48, std::abs(hint)))
        return INT_MIN;

    // The overlap must carry some detail: on blank content any shift "matches".
    const int r0 = qMax(0, -chosen), r1 = qMin(n, n - chosen);
    double texture = 0;
    for (int r = r0 + 1; r < r1; ++r) {
        const qint16 *a = fc.constData() + qsizetype(r) * kBands;
        const qint16 *b = fc.constData() + qsizetype(r - 1) * kBands;
        for (int k = 0; k < kBands; ++k)
            texture += std::abs(int(a[k]) - int(b[k]));
    }
    if (texture / kBands / kSigScale < 40.0)
        return INT_MIN;

    // Confirm on real pixels: overall, and row by row, so a few mismatching
    // rows (a different list item) can't hide in an average.
    double mad = 0;
    int rows = 0, badRows = 0;
    for (int r = r0; r < r1; ++r, ++rows) {
        const double d = rowDiff(C, top + r, P, top + r + chosen, x0, x1, 2);
        mad += d;
        if (d > kBadRow)
            ++badRows;
    }
    if (rows == 0 || mad / rows > kMatchMad || badRows > qMax(3, rows / 40))
        return INT_MIN;
    return chosen;
}

void Stitcher::detectStaticBands(const Gray &P, const Gray &C)
{
    const int n = P.h;
    int h = 0, f = 0;
    while (h < n && rowDiff(P, h, C, h, 0, P.w) < kRowEqual)
        ++h;
    while (f < n - h && rowDiff(P, n - 1 - f, C, n - 1 - f, 0, P.w) < kRowEqual)
        ++f;
    // Leave enough rows to match on; very tall "static" bands are just blank content.
    const int maxBands = n * 2 / 3;
    if (h + f > maxBands) {
        const double k = double(maxBands) / (h + f);
        h = int(h * k);
        f = int(f * k);
    }
    m_header = h;
    m_footer = f;
}

Stitcher::Result Stitcher::add(const QImage &frameIn)
{
    if (frameIn.isNull())
        return Result::NoMatch;
    if (m_full)
        return Result::Full;
    const QImage frame = frameIn.convertToFormat(QImage::Format_RGB32);

    if (isEmpty()) {
        m_frameSize = frame.size();
        m_first = frame;
        m_prev = frame;
        m_prevGray = std::make_shared<const Gray>(frame);
        return Result::First;
    }
    if (frame.size() != m_frameSize)
        return Result::NoMatch;
    if (frame == m_prev)
        return Result::Unchanged;
    // Each frame is converted to gray exactly once; the previous one is kept.
    auto curGray = std::make_shared<const Gray>(frame);
    const Gray &P = *m_prevGray, &C = *curGray;

    const int n = m_frameSize.height();

    if (!m_bandsKnown) {
        detectStaticBands(P, C);
        if (m_header + m_footer >= n - 8)
            return Result::Unchanged;
        const int dy = shiftBetween(P, C, m_header, n - m_footer, 0);
        if (dy == INT_MIN || dy == 0) {
            m_header = m_footer = 0;
            return dy == 0 ? Result::Unchanged : Result::NoMatch;
        }
        m_bandsKnown = true;
        addStrip(m_first.copy(0, m_header, m_first.width(), n - m_header - m_footer), false);
        m_pos = 0;
        m_headerFrame = m_first;
        m_footerFrame = m_first;
        // Fall through with the bands known to place this frame.
    }

    const int top = m_header, bottom = n - m_footer, bodyN = bottom - top;
    {
        bool same = true;
        for (int r = top; r < bottom && same; r += 3)
            same = rowDiff(P, r, C, r, 0, P.w, 4) < kRowEqual;
        if (same)
            return Result::Unchanged;
    }

    const int dy = shiftBetween(P, C, top, bottom, m_lastShift);
    if (dy == INT_MIN)
        return Result::NoMatch;
    if (dy == 0) {
        m_prev = frame; // changed in place (animation): compare with the new state from now on
        m_prevGray = curGray;
        return Result::Unchanged;
    }

    const int w = m_frameSize.width();
    const int maxBody = int(qMin<qint64>(m_maxHeight, m_maxPixels / qMax(1, w))) - m_header - m_footer;
    int newPos = m_pos + dy;
    bool added = false;

    if (newPos + bodyN > m_bodyHeight) {
        int need = newPos + bodyN - m_bodyHeight;
        if (m_bodyHeight + need > maxBody) {
            need = qMax(0, maxBody - m_bodyHeight);
            m_full = true;
        }
        if (need > 0) {
            addStrip(frame.copy(0, top + bodyN - (newPos + bodyN - m_bodyHeight), w, need), false);
            m_footerFrame = frame;
            added = true;
        }
    }
    if (newPos < 0) {
        int need = -newPos;
        if (m_bodyHeight + need > maxBody) {
            need = qMax(0, maxBody - m_bodyHeight);
            m_full = true;
        }
        if (need > 0) {
            // Content above what we had: the rows of this frame right under the header.
            addStrip(frame.copy(0, top + (-newPos - need), w, need), true);
            m_headerFrame = frame;
            added = true;
        }
        newPos = 0;
    }
    m_pos = qBound(0, newPos, qMax(0, m_bodyHeight - bodyN));
    m_prev = frame;
    m_prevGray = curGray;
    m_lastShift = dy;
    if (m_full)
        return Result::Full;
    return added ? Result::Appended : Result::Moved;
}

void Stitcher::addStrip(const QImage &rows, bool atTop)
{
    Strip s;
    s.image = rows;
    const double k = double(m_previewWidth) / qMax(1, rows.width());
    s.preview = rows.scaled(m_previewWidth, qMax(1, qRound(rows.height() * k)), Qt::IgnoreAspectRatio,
                            Qt::SmoothTransformation);
    if (atTop)
        m_strips.prepend(s);
    else
        m_strips.append(s);
    m_bodyHeight += rows.height();
}

QImage Stitcher::result() const
{
    if (isEmpty())
        return {};
    if (!m_bandsKnown)
        return m_first;
    const int w = m_frameSize.width(), n = m_frameSize.height();
    QImage out(w, height(), QImage::Format_RGB32);
    auto blit = [&out, w](const QImage &src, int srcY, int rows, int dstY) {
        for (int r = 0; r < rows; ++r)
            memcpy(out.scanLine(dstY + r), src.constScanLine(srcY + r), size_t(w) * 4);
    };
    int y = 0;
    blit(m_headerFrame, 0, m_header, y);
    y += m_header;
    for (const Strip &s : m_strips) {
        blit(s.image, 0, s.image.height(), y);
        y += s.image.height();
    }
    blit(m_footerFrame, n - m_footer, m_footer, y);
    return out;
}

QImage Stitcher::preview() const
{
    if (isEmpty())
        return {};
    const double k = double(m_previewWidth) / qMax(1, m_frameSize.width());
    if (!m_bandsKnown)
        return m_first.scaled(m_previewWidth, qMax(1, qRound(m_first.height() * k)), Qt::IgnoreAspectRatio,
                              Qt::SmoothTransformation);
    const int n = m_frameSize.height();
    const QImage header = m_header > 0 ? m_headerFrame.copy(0, 0, m_frameSize.width(), m_header)
                                             .scaled(m_previewWidth, qMax(1, qRound(m_header * k)))
                                       : QImage();
    const QImage footer = m_footer > 0 ? m_footerFrame.copy(0, n - m_footer, m_frameSize.width(), m_footer)
                                             .scaled(m_previewWidth, qMax(1, qRound(m_footer * k)))
                                       : QImage();
    int h = header.height() + footer.height();
    for (const Strip &s : m_strips)
        h += s.preview.height();
    QImage out(m_previewWidth, qMax(1, h), QImage::Format_RGB32);
    out.fill(Qt::black);
    int y = 0;
    auto put = [&](const QImage &img) {
        if (img.isNull())
            return;
        const QImage c = img.convertToFormat(QImage::Format_RGB32);
        for (int r = 0; r < c.height() && y < out.height(); ++r, ++y)
            memcpy(out.scanLine(y), c.constScanLine(r), size_t(m_previewWidth) * 4);
    };
    put(header);
    for (const Strip &s : m_strips)
        put(s.preview);
    put(footer);
    return out;
}

} // namespace fp
