#pragma once

#include <QString>

namespace fp {

// How Flash Print was installed, deduced from where the executable lives.
// Decides what "Uninstall" has to remove.
enum class InstallKind {
    Development,     // running from a build folder: only settings/shortcuts are removed
    UserLocal,       // ~/.local, installed by scripts/install.sh
    SystemPackage,   // /usr, installed from the .deb
    AppImage,        // a single .AppImage file
    WindowsInstaller,// installed by the Windows setup (has unins000.exe)
    MacBundle,       // Flash Print.app
};

inline InstallKind detectInstallKind(QString exePath, const QString &appImage, const QString &homeDir,
                                     bool hasWindowsUninstaller = false)
{
    exePath.replace(QLatin1Char('\\'), QLatin1Char('/'));
    if (!appImage.isEmpty())
        return InstallKind::AppImage;
    if (hasWindowsUninstaller)
        return InstallKind::WindowsInstaller;
    if (exePath.contains(QLatin1String(".app/Contents/MacOS/")))
        return InstallKind::MacBundle;
    if (!homeDir.isEmpty() && exePath.startsWith(homeDir + QLatin1String("/.local/bin/")))
        return InstallKind::UserLocal;
    if (exePath.startsWith(QLatin1String("/usr/")) || exePath.startsWith(QLatin1String("/opt/")))
        return InstallKind::SystemPackage;
    return InstallKind::Development;
}

} // namespace fp
