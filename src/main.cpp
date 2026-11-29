#include <QApplication>
#include <QQuickWindow>
#include <QSettings>
#include <QTimer>
#include <cstdio>

#include "app/AppIcon.h"
#include "app/AppScope.h"
#include "app/Application.h"
#include "app/DemoRender.h"
#include "app/GnomeShortcut.h"
#include "app/Uninstaller.h"
#include "app/SingleInstance.h"

namespace {

void printHelp()
{
    std::puts("Flash Print " FP_VERSION " — fast, beautiful screenshots\n\n"
              "Usage: flashprint [option]\n\n"
              "  (no option)      start Flash Print in the tray (or capture, if already running)\n"
              "  --capture [mode] take a screenshot now; mode: area (default), full, window\n"
              "  --settings       open the settings window\n"
              "  --quit           quit the running instance\n"
              "  --remove-shortcuts  give the screenshot keys back to the desktop\n"
              "  --uninstall [--keep-settings]  remove Flash Print from this computer\n"
              "  --version        print the version\n"
              "  --help           show this help");
}

} // namespace

int main(int argc, char *argv[])
{
    QStringList args;
    for (int i = 0; i < argc; ++i)
        args << QString::fromLocal8Bit(argv[i]);

    if (args.contains(QStringLiteral("--help")) || args.contains(QStringLiteral("-h"))) {
        printHelp();
        return 0;
    }
    if (args.contains(QStringLiteral("--version"))) {
        std::puts("flashprint " FP_VERSION);
        return 0;
    }

    if (args.contains(QStringLiteral("--remove-shortcuts"))) {
        QCoreApplication core(argc, argv);
        QCoreApplication::setOrganizationName(QStringLiteral("FlashPrint"));
        QCoreApplication::setApplicationName(QStringLiteral("flashprint"));
        QSettings().setValue(QStringLiteral("shortcuts/enabled"), false);
        QString error;
        if (GnomeShortcut::isGnome() && !GnomeShortcut::removeAll(&error)) {
            std::fprintf(stderr, "%s\n", qPrintable(error));
            return 1;
        }
        return 0;
    }

    if (args.contains(QStringLiteral("--uninstall"))) {
        {
            QCoreApplication probe(argc, argv);
            SingleInstance::sendToRunning("quit");
        }
        QCoreApplication core(argc, argv);
        QCoreApplication::setOrganizationName(QStringLiteral("FlashPrint"));
        QCoreApplication::setApplicationName(QStringLiteral("flashprint"));
        QString error;
        const bool ok = Uninstaller::uninstall(!args.contains(QStringLiteral("--keep-settings")), &error);
        std::puts(ok ? "Flash Print was removed." : qPrintable(error));
        return ok ? 0 : 1;
    }

    const bool demo = args.contains(QStringLiteral("--demo-render"));
    const bool tool = demo || args.contains(QStringLiteral("--export-icons"));
    const bool quit = args.contains(QStringLiteral("--quit"));
    const int captureIdx = args.indexOf(QStringLiteral("--capture"));
    const bool startCapture = captureIdx >= 0;
    const bool openSettings = args.contains(QStringLiteral("--settings"));
    QString modeArg = args.value(captureIdx + 1);
    if (!startCapture || modeArg.startsWith(QLatin1Char('-')))
        modeArg.clear();
    const QString token = qEnvironmentVariable("XDG_ACTIVATION_TOKEN");

    if (!tool) {
        // Fast path: hand the request to the resident instance and exit.
        QCoreApplication probe(argc, argv);
        QByteArray message;
        if (quit)
            message = "quit";
        else if (openSettings)
            message = "settings";
        else
            message = "capture\t" + captureModeToString(captureModeFromString(modeArg)).toUtf8() + '\t' + token.toUtf8();
        if (SingleInstance::sendToRunning(message))
            return 0;
        if (quit)
            return 0;
        // About to become the resident instance: make the desktop portal see
        // Flash Print (not the terminal or IDE that started it), so screenshot
        // permissions apply to the right app.
        fp::ensureOwnAppScope();
    }

#ifdef Q_OS_LINUX
    // Native GNOME/KDE file chooser through the XDG portal.
    if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORMTHEME"))
        qputenv("QT_QPA_PLATFORMTHEME", "xdgdesktopportal");
#endif

    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("FlashPrint"));
    QApplication::setApplicationName(QStringLiteral("flashprint"));
    QApplication::setApplicationDisplayName(QStringLiteral("Flash Print"));
    QApplication::setApplicationVersion(QStringLiteral(FP_VERSION));
    QApplication::setDesktopFileName(QStringLiteral("io.github.flashprint.FlashPrint"));
    QApplication::setWindowIcon(fp::appIcon());
    QApplication::setQuitOnLastWindowClosed(false);

    // Light rendering (Settings → General): the processor draws instead of the
    // graphics card, for old computers and broken GPU drivers.
    if (qEnvironmentVariableIsEmpty("QT_QUICK_BACKEND") && qEnvironmentVariableIsEmpty("QSG_RHI_BACKEND")
        && QSettings().value(QStringLiteral("general/softwareRendering"), false).toBool())
        QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);

    if (demo)
        return runDemoRender(args);
    if (const int i = args.indexOf(QStringLiteral("--export-icons")); i >= 0)
        return fp::exportIcons(args.value(i + 1, QStringLiteral("icons"))) ? 0 : 1;

    Application flash;
    if (!flash.init())
        return 1;

    if (startCapture)
        QTimer::singleShot(0, &flash, [&flash, token, modeArg] { flash.capture(captureModeFromString(modeArg), token); });
    else if (openSettings)
        QTimer::singleShot(0, &flash, [&flash] { flash.openSettings(); });
    else
        QTimer::singleShot(400, &flash, [&flash] { flash.welcome(); });

    return app.exec();
}
