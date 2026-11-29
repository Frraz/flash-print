#include <QtTest>

#include "core/Accelerator.h"
#include "core/Annotation.h"
#include "core/FileNames.h"
#include "core/InstallKind.h"
#include "core/Render.h"
#include "core/Selection.h"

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

    void optionsRoundTrip()
    {
        Annotation a;
        for (Tool t : {Tool::Arrow, Tool::Text, Tool::Rect, Tool::Ellipse, Tool::Pen, Tool::Highlighter, Tool::Blur, Tool::Counter}) {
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
