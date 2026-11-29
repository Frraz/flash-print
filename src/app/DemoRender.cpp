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

#include "editor/EditorItem.h"

namespace {

// A fake desktop, so the demo doesn't need a real screenshot.
QImage fakeDesktop(const QSize &size, bool light)
{
    QImage img(size, QImage::Format_RGB32);
    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing);
    QLinearGradient bg(0, 0, size.width(), size.height());
    if (light) {
        bg.setColorAt(0, QColor(0xE9, 0xEC, 0xF2));
        bg.setColorAt(1, QColor(0xD8, 0xDE, 0xE8));
    } else {
        bg.setColorAt(0, QColor(0x10, 0x12, 0x18));
        bg.setColorAt(1, QColor(0x1A, 0x16, 0x22));
    }
    p.fillRect(img.rect(), bg);

    const qreal w = size.width(), h = size.height();
    auto window = [&](QRectF r, QColor body, QColor lines) {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 0, 0, 70));
        p.drawRoundedRect(r.translated(0, h * 0.01), 14, 14);
        p.setBrush(body);
        p.drawRoundedRect(r, 14, 14);
        p.setBrush(lines);
        for (int i = 0; i < 6; ++i)
            p.drawRoundedRect(QRectF(r.left() + r.width() * 0.06, r.top() + h * (0.09 + i * 0.05),
                                     r.width() * (i % 2 ? 0.55 : 0.8), h * 0.022),
                              6, 6);
    };
    if (light) {
        window(QRectF(w * 0.1, h * 0.1, w * 0.5, h * 0.62), QColor(0xFF, 0xFF, 0xFF), QColor(0, 0, 0, 22));
        window(QRectF(w * 0.42, h * 0.3, w * 0.48, h * 0.58), QColor(0xF7, 0xF8, 0xFA), QColor(0, 0, 0, 30));
    } else {
        window(QRectF(w * 0.1, h * 0.1, w * 0.5, h * 0.62), QColor(0x1E, 0x20, 0x26), QColor(255, 255, 255, 22));
        window(QRectF(w * 0.42, h * 0.3, w * 0.48, h * 0.58), QColor(0x24, 0x26, 0x2D), QColor(255, 255, 255, 28));
    }
    return img;
}

void saveAfter(QQuickWindow *window, const QString &out, int delay)
{
    QTimer::singleShot(delay, window, [window, out] {
        const QImage shot = window->grabWindow();
        const bool ok = shot.save(out);
        qInfo("demo render %s: %s", ok ? "saved" : "FAILED", qPrintable(out));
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
        if (!prompt)
            window->setProperty("page", args.value(args.indexOf(QStringLiteral("--settings")) + 1).toInt());
        window->show();
        saveAfter(window, out, 1000);
        return QGuiApplication::exec();
    }

    auto *view = new QQuickView;
    view->setResizeMode(QQuickView::SizeRootObjectToView);
    view->loadFromModule(QStringLiteral("FlashPrint"), QStringLiteral("Overlay"));
    if (!view->rootObject())
        return 1;
    view->resize(1600, 900);
    view->show();

    auto *editor = view->rootObject()->findChild<EditorItem *>(QStringLiteral("editor"));
    if (!editor)
        return 1;
    const QSize physical = (QSizeF(view->size()) * view->devicePixelRatio()).toSize();
    QImage bg = in.isEmpty() ? fakeDesktop(physical, light)
                             : QImage(in).scaled(physical, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    editor->setSize(QSizeF(view->size()));
    editor->setScreenImage(bg);
    editor->loadDemo();
    if (args.contains(QStringLiteral("--options"))) {
        QTimer::singleShot(300, view, [view] {
            if (QObject *bar = view->rootObject()->findChild<QObject *>(QStringLiteral("toolbar")))
                QMetaObject::invokeMethod(bar, "openOptionsForDemo");
        });
    }
    saveAfter(view, out, 1200);
    return QGuiApplication::exec();
}
