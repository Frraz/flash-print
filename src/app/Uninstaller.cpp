#include "app/Uninstaller.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QSettings>
#include <QStandardPaths>

#include "app/GnomeShortcut.h"
#include "app/Settings.h"

namespace Uninstaller {

namespace {
const QString kDesktopId = QStringLiteral("io.github.flashprint.FlashPrint");

QString exePath()
{
    return QCoreApplication::applicationFilePath();
}

bool removeIfExists(const QString &path)
{
    return !QFile::exists(path) || QFile::remove(path);
}
} // namespace

fp::InstallKind currentInstallKind()
{
    const QString dir = QFileInfo(exePath()).absolutePath();
    return fp::detectInstallKind(exePath(), qEnvironmentVariable("APPIMAGE"), QDir::homePath(),
                                 QFile::exists(dir + QStringLiteral("/unins000.exe")));
}

QString describe(fp::InstallKind kind)
{
    switch (kind) {
    case fp::InstallKind::Development:
        return QCoreApplication::translate("Uninstaller", "Running from a build folder: your settings and shortcuts will be removed, the folder itself is left alone.");
    case fp::InstallKind::UserLocal:
        return QCoreApplication::translate("Uninstaller", "Installed for your user in %1.").arg(QDir::homePath() + QStringLiteral("/.local"));
    case fp::InstallKind::SystemPackage:
        return QCoreApplication::translate("Uninstaller", "Installed as a system package. Your password will be asked to remove it.");
    case fp::InstallKind::AppImage:
        return QCoreApplication::translate("Uninstaller", "Running as an AppImage: the file will be deleted.");
    case fp::InstallKind::WindowsInstaller:
        return QCoreApplication::translate("Uninstaller", "Installed with the Windows setup: its uninstaller will run.");
    case fp::InstallKind::MacBundle:
        return QCoreApplication::translate("Uninstaller", "The app will be moved to the Trash.");
    }
    return {};
}

void releaseSystemIntegration()
{
    if (GnomeShortcut::isGnome() && GnomeShortcut::isInstalled())
        GnomeShortcut::removeAll();
    Settings::instance()->setStartAtLogin(false);
}

void removeUserData()
{
    QSettings settings;
    const QString file = settings.fileName();
    settings.clear();
    settings.sync();
    if (QFileInfo(file).isFile()) {
        QFile::remove(file);
        QDir().rmdir(QFileInfo(file).absolutePath()); // only if now empty
    }
    for (auto location : {QStandardPaths::AppDataLocation, QStandardPaths::AppLocalDataLocation,
                          QStandardPaths::CacheLocation}) {
        const QString path = QStandardPaths::writableLocation(location);
        // Guard against ever touching a generic folder.
        if (path.contains(QLatin1String("flashprint"), Qt::CaseInsensitive))
            QDir(path).removeRecursively();
    }
}

bool uninstall(bool removeData, QString *error)
{
    releaseSystemIntegration();
    if (removeData)
        removeUserData();

    const fp::InstallKind kind = currentInstallKind();
    const QString exe = exePath();
    bool ok = true;

    switch (kind) {
    case fp::InstallKind::Development:
        break;
    case fp::InstallKind::UserLocal: {
        const QString share = QDir::homePath() + QStringLiteral("/.local/share");
        ok = removeIfExists(exe);
        removeIfExists(share + QStringLiteral("/applications/") + kDesktopId + QStringLiteral(".desktop"));
        removeIfExists(share + QStringLiteral("/icons/hicolor/scalable/apps/") + kDesktopId + QStringLiteral(".svg"));
        removeIfExists(share + QStringLiteral("/metainfo/") + kDesktopId + QStringLiteral(".metainfo.xml"));
        break;
    }
    case fp::InstallKind::SystemPackage: {
        const QString pkexec = QStandardPaths::findExecutable(QStringLiteral("pkexec"));
        const QString apt = QStandardPaths::findExecutable(QStringLiteral("apt-get"));
        if (pkexec.isEmpty() || apt.isEmpty()) {
            ok = false;
            if (error)
                *error = QCoreApplication::translate("Uninstaller", "Remove the \"flashprint\" package with your package manager.");
        } else {
            ok = QProcess::startDetached(pkexec, {apt, QStringLiteral("remove"), QStringLiteral("-y"), QStringLiteral("flashprint")});
        }
        break;
    }
    case fp::InstallKind::AppImage:
        ok = removeIfExists(qEnvironmentVariable("APPIMAGE"));
        break;
    case fp::InstallKind::WindowsInstaller: {
        const QString uninstaller = QFileInfo(exe).absolutePath() + QStringLiteral("/unins000.exe");
        // The uninstaller waits for us to exit before deleting files.
        ok = QProcess::startDetached(uninstaller, {QStringLiteral("/SILENT"), QStringLiteral("/SUPPRESSMSGBOXES")});
        break;
    }
    case fp::InstallKind::MacBundle: {
        QString bundle = exe.left(exe.indexOf(QLatin1String(".app/")) + 4);
        ok = QFile::moveToTrash(bundle);
        break;
    }
    }

    if (!ok && error && error->isEmpty())
        *error = QCoreApplication::translate("Uninstaller", "The program files could not be removed. Delete them manually: %1").arg(exe);
    return ok;
}

} // namespace Uninstaller
