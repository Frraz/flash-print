#pragma once

#include <QImage>
#include <QList>
#include <QVector>

#include <memory>

namespace fp {

namespace detail {
struct GrayImage;
}

// Builds one tall image from successive captures of the same screen region
// while its content scrolls (a "scrolling screenshot").
//
// Each frame is compared with the previous accepted one to find how far the
// content moved vertically. Rows that don't move between frames at the top or
// bottom (sticky headers, footers, toolbars) are detected once and kept out of
// the matching; they appear a single time in the result.
class Stitcher
{
public:
    enum class Result {
        First,      // first frame, stored as the start of the image
        Unchanged,  // nothing moved
        Appended,   // content scrolled and new rows were added
        Moved,      // content scrolled within what is already captured (e.g. back up)
        NoMatch,    // couldn't tell how the content moved (scrolled too fast, animation…)
        Full,       // maximum height reached; further frames are ignored
    };

    // maxPixels caps the memory used by the result (width × height).
    explicit Stitcher(int previewWidth = 160, qint64 maxPixels = 160'000'000, int maxHeight = 60'000);

    Result add(const QImage &frame);
    void reset();

    bool isEmpty() const { return m_frameSize.isEmpty(); }
    int width() const { return m_frameSize.width(); }
    int height() const;                // height of result()
    int lastShift() const { return m_lastShift; }
    int headerHeight() const { return m_header; }
    int footerHeight() const { return m_footer; }
    bool isFull() const { return m_full; }

    QImage result() const;
    // Small version of result(), cheap to rebuild after every frame.
    QImage preview() const;

    // Exposed for tests: vertical shift of `cur` relative to `prev` within rows
    // [top, bottom) (positive = content moved up, i.e. the page scrolled down),
    // or INT_MIN when there's no reliable match.
    static int findShift(const QImage &prev, const QImage &cur, int top, int bottom, int hint = 0);

private:
    struct Strip {
        QImage image;
        QImage preview;
    };
    void addStrip(const QImage &rows, bool atTop);
    void detectStaticBands(const detail::GrayImage &prev, const detail::GrayImage &cur);
    static int shiftBetween(const detail::GrayImage &prev, const detail::GrayImage &cur, int top, int bottom,
                            int hint);

    int m_previewWidth;
    qint64 m_maxPixels;
    int m_maxHeight;

    QSize m_frameSize;
    QImage m_prev;          // last accepted frame (RGB32)
    std::shared_ptr<const detail::GrayImage> m_prevGray; // its gray version, computed once
    QImage m_first;         // first frame
    QImage m_headerFrame;   // frame whose top band starts the result
    QImage m_footerFrame;   // frame whose bottom band ends the result
    int m_header = 0;
    int m_footer = 0;
    bool m_bandsKnown = false;

    QList<Strip> m_strips;  // body content, top to bottom
    int m_bodyHeight = 0;   // total rows in m_strips
    int m_pos = 0;          // y of the previous frame's body top inside the body
    int m_lastShift = 0;
    bool m_full = false;
};

} // namespace fp
