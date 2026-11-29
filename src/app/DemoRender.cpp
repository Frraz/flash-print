#include "app/DemoRender.h"

#include <QGuiApplication>
#include <QLinearGradient>
#include <QPainter>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickView>
#include <QQuickWindow>
#include <QTimer>
#include <QTranslator>

#include <functional>

#include "app/CaptureImages.h"
#include "app/ScrollCapture.h"
#include "app/Showcase.h"
#include "editor/EditorItem.h"

namespace {

struct Output
{
    QString path;
    bool frame = false;   // product-shot framing (gradient, rounded corners, shadow)
    bool light = false;
    int width = 0;        // final width in pixels (0: as rendered)
    std::function<QImage()> background; // drawn under a translucent window
};

void saveAfter(QQuickWindow *window, const Output &out, int delay)
{
    QTimer::singleShot(delay, window, [window, out] {
        QImage shot = window->grabWindow();
        if (out.background) {
            QImage composed = out.background().convertToFormat(QImage::Format_ARGB32_Premultiplied);
            QPainter p(&composed);
            p.drawImage(composed.rect(), shot);
            p.end();
            shot = composed;
        }
        if (out.frame)
            shot = showcase::frame(shot, out.light, out.width > 0 ? out.width : shot.width());
        else if (out.width > 0 && out.width != shot.width())
            shot = shot.scaledToWidth(out.width, Qt::SmoothTransformation);
        const bool ok = shot.convertToFormat(QImage::Format_RGB32).save(out.path);
        qInfo("demo render %s: %s (%dx%d)", ok ? "saved" : "FAILED", qPrintable(out.path), shot.width(), shot.height());
        QGuiApplication::exit(ok ? 0 : 1);
    });
}

} // namespace

int runDemoRender(const QStringList &args)
{
    const int idx = args.indexOf(QStringLiteral("--demo-render"));
    const QString out = args.value(idx + 1, QStringLiteral("flashprint-demo.png"));
    QString in = args.value(idx + 2);
    if (in.startsWith(QLatin1String("--")))
        in.clear();
    const bool light = args.contains(QStringLiteral("--light"));
    Output output;
    output.path = out;
    output.light = light;
    output.frame = args.contains(QStringLiteral("--frame"));
    if (const int wi = args.indexOf(QStringLiteral("--width")); wi >= 0)
        output.width = args.value(wi + 1).toInt();
    const QString lang = args.contains(QStringLiteral("--lang")) ? args.value(args.indexOf(QStringLiteral("--lang")) + 1)
                                                                  : QStringLiteral("en");
    if (const int li = args.indexOf(QStringLiteral("--lang")); li >= 0) {
        auto *translator = new QTranslator(qApp);
        if (translator->load(QStringLiteral(":/i18n/flashprint_%1.qm").arg(args.value(li + 1))))
            QCoreApplication::installTranslator(translator);
    }

    if (args.contains(QStringLiteral("--settings")) || args.contains(QStringLiteral("--prompt"))) {
        auto *engine = new QQmlEngine;
        const bool prompt = args.contains(QStringLiteral("--prompt"));
        QQmlComponent component(engine, QStringLiteral("FlashPrint"),
                                prompt ? QStringLiteral("PermissionPrompt") : QStringLiteral("SettingsWindow"));
        auto *window = qobject_cast<QQuickWindow *>(component.create());
        if (!window) {
            qWarning("%s", qPrintable(component.errorString()));
            return 1;
        }
        if (!prompt) {
            // A page index or key ("toolbar")
            const QString page = args.value(args.indexOf(QStringLiteral("--settings")) + 1);
            bool numeric = false;
            const int index = page.toInt(&numeric);
            QMetaObject::invokeMethod(window, "showPage", Q_ARG(QVariant, numeric ? QVariant(index) : QVariant(page)));
        }
        window->show();
        saveAfter(window, output, 1000);
        return QGuiApplication::exec();
    }

    auto *view = new QQuickView;
    view->engine()->addImageProvider(QStringLiteral("capture"), new ToastImageProvider);
    QSurfaceFormat format = view->format();
    format.setAlphaBufferSize(8);
    view->setFormat(format);
    view->setResizeMode(QQuickView::SizeRootObjectToView);
    view->loadFromModule(QStringLiteral("FlashPrint"), QStringLiteral("Overlay"));
    if (!view->rootObject())
        return 1;
    view->resize(1600, 900);
    view->show();

    auto *editor = view->rootObject()->findChild<EditorItem *>(QStringLiteral("editor"));
    if (!editor)
        return 1;
    const qreal dpr = view->devicePixelRatio();
    const QSize physical = (QSizeF(view->size()) * dpr).toSize();
    editor->setSize(QSizeF(view->size()));

    if (const int si = args.indexOf(QStringLiteral("--scroll")); si >= 0) {
        // Scrolling capture over a long article: "capture" (live panel) or "result".
        const bool showResult = args.value(si + 1) == QLatin1String("result");
        QRectF content;
        const QImage probe = showcase::browserDesktop(view->size(), dpr, light, QImage(), 0, &content);
        Q_UNUSED(probe)
        const QRect phys = QRectF(content.topLeft() * dpr, content.size() * dpr).toRect();
        const QImage page = showcase::article(phys.width(), dpr, light);
        const int last = qMin(page.height() - phys.height(), qRound(phys.height() * 1.7));
        ScrollCapture *scroll = ScrollCapture::instance();
        view->setColor(Qt::transparent);
        view->rootObject()->setProperty("scrollRegion", content);
        scroll->begin();
        // The page as it is on screen when the picture is taken.
        output.background = [view, dpr, light, page, last] {
            return showcase::browserDesktop(view->size(), dpr, light, page, last, nullptr);
        };
        // Feed frames through the event loop, as a real source would.
        auto *timer = new QTimer(view);
        auto *offset = new int(0);
        QObject::connect(timer, &QTimer::timeout, view, [=] {
            if (*offset > last) {
                timer->stop();
                if (showResult)
                    QTimer::singleShot(250, view, [scroll] { scroll->finish(); });
                return;
            }
            scroll->addFrame(page.copy(0, *offset, phys.width(), phys.height()));
            *offset = *offset == last ? last + 1 : qMin(last, *offset + qRound(110 * dpr));
        });
        timer->start(70);
        saveAfter(view, output, 2600);
        return QGuiApplication::exec();
    }

    if (in.isEmpty()) {
        const showcase::Scene scene = showcase::dashboard(view->size(), dpr, light, lang);
        editor->setScreenImage(scene.image);
        editor->setDemoContent(scene.selection, scene.annotations, EditorItem::ArrowTool, scene.selected);
    } else {
        editor->setScreenImage(QImage(in).scaled(physical, Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
        editor->loadDemo();
    }
    if (args.contains(QStringLiteral("--options"))) {
        QTimer::singleShot(300, view, [view] {
            if (QObject *bar = view->rootObject()->findChild<QObject *>(QStringLiteral("toolbar")))
                QMetaObject::invokeMethod(bar, "openOptionsForDemo");
        });
    }
    saveAfter(view, output, 1200);
    return QGuiApplication::exec();
}
