#include <QPainter>
#include <QRandomGenerator>
#include <QtTest>

#include "core/Accelerator.h"
#include "core/Annotation.h"
#include "core/FileNames.h"
#include "core/InstallKind.h"
#include "core/Render.h"
#include "core/Selection.h"
#include "core/Stitcher.h"
#include "core/ToolbarLayout.h"

using namespace fp;

class TstCore : public QObject
{
    Q_OBJECT

private slots:
    void freeFormSelectionIsNormalised()
    {
        const Selection s = Selection::fromPoints(SelShape::Lasso, {{10, 10}, {110, 10}, {60, 60}});
        QVERIFY(s.isValid());
        QCOMPARE(s.rect, QRectF(10, 10, 100, 50));
        QCOMPARE(s.norm.at(2), QPointF(0.5, 1.0));
    }

    void resizingScalesFreeFormShapes()
    {
        const Selection s = Selection::fromPoints(SelShape::Polygon, {{0, 0}, {100, 0}, {50, 100}});
        const Selection r = Selection::resized(s, 4, QPointF(200, 50)); // bottom-right handle
        QCOMPARE(r.rect, QRectF(0, 0, 200, 50));
        QCOMPARE(r.pointsIn(r.rect).at(2), QPointF(100, 50));
    }

    void resizingPastTheEdgeFlips()
    {
        const Selection s = Selection::fromRect(SelShape::Rect, QRectF(100, 100, 50, 50));
        const Selection r = Selection::resized(s, 0, QPointF(200, 200)); // drag top-left beyond bottom-right
        QCOMPARE(r.rect, QRectF(150, 150, 50, 50));
    }

    void rectRenderUsesNativeResolution()
    {
        QImage screen(400, 200, QImage::Format_RGB32);
        screen.fill(Qt::red);
        const Selection s = Selection::fromRect(SelShape::Rect, QRectF(10, 10, 50, 40));
        const QImage out = renderSelection(screen, 2.0, s, {}); // HiDPI: 2 physical px per logical px
        QCOMPARE(out.size(), QSize(100, 80));
        QCOMPARE(out.pixelColor(50, 40), QColor(Qt::red));
    }

    void ellipseRenderIsTransparentOutside()
    {
        QImage screen(200, 200, QImage::Format_RGB32);
        screen.fill(Qt::blue);
        const Selection s = Selection::fromRect(SelShape::Ellipse, QRectF(0, 0, 100, 100));
        const QImage out = renderSelection(screen, 1.0, s, {});
        QCOMPARE(out.pixelColor(1, 1).alpha(), 0);
        QCOMPARE(out.pixelColor(50, 50).alpha(), 255);
    }

    void annotationsAreDrawnIntoTheResult()
    {
        QImage screen(200, 200, QImage::Format_RGB32);
        screen.fill(Qt::white);
        Annotation box;
        box.type = Tool::Rect;
        box.color = QColor(0, 200, 0);
        box.width = 6;
        box.p1 = {20, 20};
        box.p2 = {180, 180};
        const QImage out = renderSelection(screen, 1.0, Selection::fromRect(SelShape::Rect, QRectF(0, 0, 200, 200)), {box});
        QCOMPARE(out.pixelColor(100, 20), QColor(0, 200, 0));
        QCOMPARE(out.pixelColor(100, 100), QColor(Qt::white));
    }

    void hitTesting()
    {
        Annotation arrow;
        arrow.type = Tool::Arrow;
        arrow.p1 = {0, 0};
        arrow.p2 = {100, 0};
        QVERIFY(arrow.hitTest({50, 2}, 4));
        QVERIFY(!arrow.hitTest({50, 30}, 4));

        Annotation rect;
        rect.type = Tool::Rect;
        rect.p1 = {0, 0};
        rect.p2 = {100, 100};
        QVERIFY(rect.hitTest({0, 50}, 4));
        QVERIFY(!rect.hitTest({50, 50}, 4)); // interior is free for drawing
    }

    void textBoxGrowsWithText()
    {
        Annotation t;
        t.type = Tool::Text;
        t.text = QStringLiteral("Hi");
        const QRectF small = textBox(t);
        t.text = QStringLiteral("Hello there\nsecond line");
        const QRectF big = textBox(t);
        QVERIFY(big.width() > small.width());
        QVERIFY(big.height() > small.height());
    }

    void contrastPicksReadableOutline()
    {
        QCOMPARE(contrastColor(QColor(255, 59, 48)), QColor(255, 255, 255));
        QCOMPARE(contrastColor(QColor(255, 214, 10)), QColor(20, 22, 28));
    }

    void defaultFileName()
    {
        const QDateTime t(QDate(2026, 11, 28), QTime(19, 8, 33));
        QCOMPARE(fp::defaultFileName(t), QStringLiteral("FlashPrint 2026-11-28 19-08-33.png"));
        QCOMPARE(fp::fileNameFromPattern(QStringLiteral("shot {n} {date}"), t, 7), QStringLiteral("shot 7 2026-11-28"));
        QCOMPARE(fp::fileNameFromPattern(QStringLiteral("a/b:c"), t), QStringLiteral("a-b-c"));
        QCOMPARE(fp::fileNameFromPattern(QString(), t), QStringLiteral("FlashPrint 2026-11-28 19-08-33"));
    }

    void gnomeAccelerators()
    {
        QCOMPARE(fp::toGnomeAccelerator(QStringLiteral("Print")), QStringLiteral("Print"));
        QCOMPARE(fp::toGnomeAccelerator(QStringLiteral("Shift+Print")), QStringLiteral("<Shift>Print"));
        QCOMPARE(fp::toGnomeAccelerator(QStringLiteral("Ctrl+Alt+S")), QStringLiteral("<Control><Alt>s"));
        QCOMPARE(fp::toGnomeAccelerator(QStringLiteral("Meta+Shift+3")), QStringLiteral("<Super><Shift>3"));
        QCOMPARE(fp::toGnomeAccelerator(QStringLiteral("Ctrl+PgUp")), QStringLiteral("<Control>Page_Up"));
        QCOMPARE(fp::toGnomeAccelerator(QString()), QString());
        QCOMPARE(fp::toGnomeAccelerator(QStringLiteral("Hyper+X")), QString());
    }

    void keyCombos()
    {
        const KeyCombo print = parseKeyCombo(QStringLiteral("Shift+Print"));
        QVERIFY(print.isValid());
        QCOMPARE(print.key, Qt::Key_Print);
        QCOMPARE(print.modifiers, Qt::KeyboardModifiers(Qt::ShiftModifier));
        const KeyCombo mac = parseKeyCombo(QStringLiteral("Ctrl+Shift+4"));
        QCOMPARE(mac.key, Qt::Key_4);
        QCOMPARE(mac.modifiers, Qt::ControlModifier | Qt::ShiftModifier);
        QVERIFY(!parseKeyCombo(QString()).isValid());
    }

    void installKinds()
    {
        const QString home = QStringLiteral("/home/ana");
        QCOMPARE(detectInstallKind(QStringLiteral("/home/ana/.local/bin/flashprint"), {}, home), InstallKind::UserLocal);
        QCOMPARE(detectInstallKind(QStringLiteral("/usr/bin/flashprint"), {}, home), InstallKind::SystemPackage);
        QCOMPARE(detectInstallKind(QStringLiteral("/tmp/.mount_x/usr/bin/flashprint"), QStringLiteral("/home/ana/FlashPrint.AppImage"), home),
                 InstallKind::AppImage);
        QCOMPARE(detectInstallKind(QStringLiteral("/Applications/Flash Print.app/Contents/MacOS/flashprint"), {}, home),
                 InstallKind::MacBundle);
        QCOMPARE(detectInstallKind(QStringLiteral("C:\\Users\\ana\\AppData\\Local\\Programs\\Flash Print\\flashprint.exe"), {},
                                   QStringLiteral("C:/Users/ana"), true),
                 InstallKind::WindowsInstaller);
        QCOMPARE(detectInstallKind(QStringLiteral("/home/ana/code/flash-print/build/flashprint"), {}, home), InstallKind::Development);
    }

    void arrowHeadOptions()
    {
        const QPainterPath end = fp::arrowPath({0, 0}, {200, 0}, 6, ArrowHeads::End);
        const QPainterPath both = fp::arrowPath({0, 0}, {200, 0}, 6, ArrowHeads::Both);
        const QPainterPath none = fp::arrowPath({0, 0}, {200, 0}, 6, ArrowHeads::None);
        // Near the start, only the double-headed arrow is wide.
        QVERIFY(both.contains(QPointF(20, 8)));
        QVERIFY(!end.contains(QPointF(20, 8)));
        QVERIFY(!none.contains(QPointF(194, 8)));
        QVERIFY(end.contains(QPointF(194, 3)));
    }

    void fillOptionChangesRendering()
    {
        QImage screen(100, 100, QImage::Format_RGB32);
        screen.fill(Qt::white);
        Annotation box;
        box.type = Tool::Rect;
        box.color = QColor(0, 0, 255);
        box.p1 = {10, 10};
        box.p2 = {90, 90};
        box.shadow = false;
        const Selection sel = Selection::fromRect(SelShape::Rect, QRectF(0, 0, 100, 100));
        QCOMPARE(renderSelection(screen, 1.0, sel, {box}).pixelColor(50, 50), QColor(Qt::white));
        QVERIFY(box.setOption(QStringLiteral("fill"), 2));
        QCOMPARE(renderSelection(screen, 1.0, sel, {box}).pixelColor(50, 50), QColor(0, 0, 255));
    }

    void blurModesDiffer()
    {
        QImage screen(100, 100, QImage::Format_RGB32);
        for (int y = 0; y < 100; ++y)
            for (int x = 0; x < 100; ++x)
                screen.setPixelColor(x, y, ((x / 5 + y / 5) % 2) ? Qt::black : Qt::white);
        Annotation blur;
        blur.type = Tool::Blur;
        blur.p1 = {0, 0};
        blur.p2 = {100, 100};
        const Selection sel = Selection::fromRect(SelShape::Rect, QRectF(0, 0, 100, 100));
        const QImage pixelated = renderSelection(screen, 1.0, sel, {blur});
        blur.blurMode = BlurMode::Gaussian;
        const QImage smooth = renderSelection(screen, 1.0, sel, {blur});
        QVERIFY(pixelated != smooth);
        QVERIFY(smooth != screen.convertToFormat(smooth.format()));
    }

    // A long "web page" with varied, non-repeating content.
    static QImage fakePage(int w, int h, quint32 seed)
    {
        QImage page(w, h, QImage::Format_RGB32);
        page.fill(QColor(250, 250, 252));
        QRandomGenerator rng(seed);
        QPainter p(&page);
        for (int y = 10; y < h; y += 14 + int(rng.bounded(30))) {
            const int x = 10 + int(rng.bounded(w / 4));
            const int len = 40 + int(rng.bounded(w - x - 40));
            p.fillRect(x, y, len, 6 + int(rng.bounded(10)),
                       QColor::fromHsv(int(rng.bounded(360)), 40 + int(rng.bounded(200)), 60 + int(rng.bounded(180))));
        }
        return page;
    }

    static QImage viewport(const QImage &page, int offset, int viewH, int header = 0, int footer = 0)
    {
        QImage f = page.copy(0, offset, page.width(), viewH);
        QPainter p(&f);
        if (header) {
            p.fillRect(0, 0, f.width(), header, QColor(30, 60, 120));
            p.fillRect(12, header / 3, 80, header / 3, Qt::white);
        }
        if (footer) {
            p.fillRect(0, viewH - footer, f.width(), footer, QColor(40, 40, 40));
            p.fillRect(f.width() - 90, viewH - footer + 8, 70, footer - 16, QColor(255, 200, 0));
        }
        return f;
    }

    void stitchPlainScroll()
    {
        const QImage page = fakePage(320, 3000, 7);
        const int viewH = 400;
        Stitcher s;
        QCOMPARE(s.add(viewport(page, 0, viewH)), Stitcher::Result::First);
        QCOMPARE(s.add(viewport(page, 0, viewH)), Stitcher::Result::Unchanged);
        int last = 0;
        for (int off : {3, 40, 41, 120, 260, 300, 520, 700, 960, 1250, 1500}) {
            const auto r = s.add(viewport(page, off, viewH));
            QVERIFY2(r == Stitcher::Result::Appended, qPrintable(QString::number(off)));
            QCOMPARE(s.lastShift(), off - last);
            last = off;
        }
        QCOMPARE(s.result(), page.copy(0, 0, page.width(), last + viewH));
        QVERIFY(s.preview().width() == 160 && s.preview().height() > 160);
    }

    void stitchStickyHeaderAndFooter()
    {
        const QImage page = fakePage(360, 2600, 11);
        const int viewH = 420, header = 48, footer = 36;
        Stitcher s;
        s.add(viewport(page, 0, viewH, header, footer));
        int last = 0;
        for (int off : {60, 130, 210, 400, 520, 700}) {
            QCOMPARE(s.add(viewport(page, off, viewH, header, footer)), Stitcher::Result::Appended);
            last = off;
        }
        QVERIFY(s.headerHeight() >= header);
        QVERIFY(s.footerHeight() >= footer);
        const QImage out = s.result();
        QCOMPARE(out.height(), last + viewH);
        // Header once at the top, footer once at the bottom, page content in between.
        const QImage first = viewport(page, 0, viewH, header, footer);
        QCOMPARE(out.copy(0, 0, out.width(), header), first.copy(0, 0, first.width(), header));
        QCOMPARE(out.copy(0, out.height() - footer, out.width(), footer),
                 first.copy(0, viewH - footer, first.width(), footer));
        QCOMPARE(out.copy(0, header, out.width(), out.height() - header - footer),
                 page.copy(0, header, page.width(), out.height() - header - footer));
    }

    void stitchTooFastThenRecover()
    {
        const QImage page = fakePage(300, 3000, 3);
        const int viewH = 300;
        Stitcher s;
        s.add(viewport(page, 0, viewH));
        QCOMPARE(s.add(viewport(page, 100, viewH)), Stitcher::Result::Appended);
        const int before = s.height();
        // Jumped further than a screen: no overlap, nothing may be added.
        QCOMPARE(s.add(viewport(page, 900, viewH)), Stitcher::Result::NoMatch);
        QCOMPARE(s.height(), before);
        // Back within reach of the last good frame: continues correctly.
        QCOMPARE(s.add(viewport(page, 250, viewH)), Stitcher::Result::Appended);
        QCOMPARE(s.result(), page.copy(0, 0, page.width(), 250 + viewH));
    }

    void stitchRepetitiveContentRejectsAliasing()
    {
        // A list with similar rows every 60 px (like real lists, they differ a
        // little): a jump beyond one screen must not be "matched" onto another row.
        QImage page(300, 4000, QImage::Format_RGB32);
        page.fill(Qt::white);
        {
            QPainter p(&page);
            QRandomGenerator rng(21);
            for (int y = 0; y < page.height(); y += 60) {
                p.fillRect(10, y + 10, 200, 14, QColor(60, 60, 70));
                p.fillRect(10, y + 32, 60 + int(rng.bounded(180)), 8, QColor(160, 160, 170));
            }
        }
        const int viewH = 300;
        Stitcher s;
        s.add(viewport(page, 0, viewH));
        QCOMPARE(s.add(viewport(page, 20, viewH)), Stitcher::Result::Appended);
        QCOMPARE(s.add(viewport(page, 40, viewH)), Stitcher::Result::Appended);
        const int before = s.height();
        QCOMPARE(s.add(viewport(page, 40 + 330, viewH)), Stitcher::Result::NoMatch);
        QCOMPARE(s.height(), before);
    }

    void stitchScrollBackUp()
    {
        const QImage page = fakePage(300, 3000, 5);
        const int viewH = 300;
        Stitcher s;
        s.add(viewport(page, 400, viewH));
        QCOMPARE(s.add(viewport(page, 600, viewH)), Stitcher::Result::Appended);
        QCOMPARE(s.add(viewport(page, 500, viewH)), Stitcher::Result::Moved);
        QCOMPARE(s.height(), 200 + viewH);
        // Above where we started: content is added at the top.
        QCOMPARE(s.add(viewport(page, 300, viewH)), Stitcher::Result::Appended);
        QCOMPARE(s.result(), page.copy(0, 300, page.width(), 300 + viewH));
    }

    void stitchBlankAndLimits()
    {
        QImage blank(200, 200, QImage::Format_RGB32);
        blank.fill(Qt::white);
        QImage shifted = blank;
        shifted.setPixel(5, 5, qRgb(0, 0, 0)); // changed, but nothing to match on
        Stitcher s;
        s.add(blank);
        QVERIFY(s.add(shifted) != Stitcher::Result::Appended);

        const QImage page = fakePage(200, 3000, 9);
        Stitcher capped(160, 200 * 650); // at most 650 rows
        capped.add(viewport(page, 0, 300));
        capped.add(viewport(page, 200, 300));
        QCOMPARE(capped.add(viewport(page, 400, 300)), Stitcher::Result::Full);
        QVERIFY(capped.isFull());
        QCOMPARE(capped.height(), 650);
        QCOMPARE(capped.result(), page.copy(0, 0, page.width(), 650));
        QCOMPARE(capped.add(viewport(page, 500, 300)), Stitcher::Result::Full);
    }

    void toolbarLayout()
    {
        // Unknown ids dropped, duplicates removed, the user's order kept.
        const QStringList n = normalizeToolbarItems({QStringLiteral("copy"), QStringLiteral("bogus"), QStringLiteral("arrow"),
                                                     QStringLiteral("arrow"), QStringLiteral("regionRect")});
        QCOMPARE(n, (QStringList{QStringLiteral("copy"), QStringLiteral("arrow"), QStringLiteral("regionRect")}));
        // There is always a way to get the image out.
        QCOMPARE(normalizeToolbarItems({}), QStringList{QStringLiteral("copy")});
        QCOMPARE(normalizeToolbarItems({QStringLiteral("save")}), QStringList{QStringLiteral("save")});
        // The default is valid, small and contains the essentials.
        QCOMPARE(normalizeToolbarItems(defaultToolbarItems()), defaultToolbarItems());
        for (const char *id : {"move", "line", "pen", "text", "copy", "save"})
            QVERIFY(defaultToolbarItems().contains(QLatin1String(id)));
        QVERIFY(defaultToolbarItems().size() < allToolbarItems().size());
        // Groups cover every item.
        for (const QString &id : allToolbarItems())
            QVERIFY2(toolbarItemGroup(id) >= 0, qPrintable(id));
        QCOMPARE(toolbarItemGroup(QStringLiteral("rect")), 1);
        QCOMPARE(toolbarItemGroup(QStringLiteral("scroll")), 3);
        QCOMPARE(toolbarItemGroup(QStringLiteral("copy")), 4);
        // A newly shown item joins its group, wherever the user moved it.
        const QStringList custom{QStringLiteral("copy"), QStringLiteral("text"), QStringLiteral("arrow"), QStringLiteral("undo")};
        QCOMPARE(withToolbarItem(custom, QStringLiteral("rect")),
                 (QStringList{QStringLiteral("copy"), QStringLiteral("text"), QStringLiteral("arrow"), QStringLiteral("rect"),
                              QStringLiteral("undo")}));
        // No item of its group: after the last item of an earlier group.
        QCOMPARE(withToolbarItem(custom, QStringLiteral("regionLasso")).first(), QStringLiteral("regionLasso"));
        QCOMPARE(withToolbarItem(custom, QStringLiteral("scroll")),
                 (QStringList{QStringLiteral("copy"), QStringLiteral("text"), QStringLiteral("arrow"), QStringLiteral("undo"),
                              QStringLiteral("scroll")}));
        QCOMPARE(withToolbarItem(custom, QStringLiteral("text")), custom);
        QCOMPARE(regionItemId(0), QStringLiteral("regionRect"));
        QCOMPARE(regionItemId(3), QStringLiteral("regionPolygon"));
    }

    void lineTool()
    {
        Annotation line;
        line.type = Tool::Line;
        line.width = 4;
        line.p1 = QPointF(10, 10);
        line.p2 = QPointF(110, 10);
        QVERIFY(isLineLike(line.type));
        QVERIFY(line.hitTest(QPointF(60, 11), 2));
        QVERIFY(!line.hitTest(QPointF(60, 30), 2));
        QVERIFY(line.bounds().contains(QPointF(110, 10)));
        QCOMPARE(Annotation::optionKeys(Tool::Line), (QStringList{QStringLiteral("dashed"), QStringLiteral("shadow")}));

        QImage screen(128, 32, QImage::Format_ARGB32_Premultiplied);
        screen.fill(Qt::white);
        line.color = Qt::black;
        const QImage out = renderSelection(screen, 1.0, Selection::fromRect(SelShape::Rect, QRectF(0, 0, 128, 32)), {line});
        QVERIFY(qGray(out.pixel(60, 10)) < 80);
        QVERIFY(qGray(out.pixel(60, 28)) > 200);
    }

    void optionsRoundTrip()
    {
        Annotation a;
        for (Tool t : {Tool::Arrow, Tool::Text, Tool::Rect, Tool::Ellipse, Tool::Pen, Tool::Highlighter, Tool::Blur, Tool::Counter, Tool::Line}) {
            for (const QString &key : Annotation::optionKeys(t)) {
                QVERIFY2(a.option(key).isValid(), qPrintable(key));
                QVERIFY2(a.setOption(key, a.option(key)), qPrintable(key));
            }
        }
        Annotation b;
        b.setOption(QStringLiteral("dashed"), true);
        b.setOption(QStringLiteral("arrowHeads"), 1);
        a.copyOptionsFrom(b);
        QVERIFY(a.dashed);
        QCOMPARE(a.arrowHeads, ArrowHeads::Both);
    }
};

QTEST_MAIN(TstCore)
#include "tst_core.moc"
