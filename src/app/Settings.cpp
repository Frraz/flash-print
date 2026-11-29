#include "app/Settings.h"

#include <QClipboard>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJSEngine>
#include <QKeySequence>
#include <QLocale>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QUrl>

#include "app/GnomeShortcut.h"
#include "app/Uninstaller.h"
#include "core/FileNames.h"
#include "core/ToolbarLayout.h"
#include "hotkey/NativeHotkeys.h"

#include <QTimer>

namespace {
const QString kDesktopId = QStringLiteral("io.github.flashprint.FlashPrint");

[[maybe_unused]] QString autostartFile()
{
    return QStandardPaths::writableLocation(QStandardPaths::ConfigLocation) + QStringLiteral("/autostart/")
           + kDesktopId + QStringLiteral(".desktop");
}

struct Language { const char *code; const char *name; };
// Native names, so people can always find their own language.
constexpr Language kLanguages[] = {
    {"en", "English"},           {"pt_BR", "Português (Brasil)"}, {"es", "Español"},
    {"fr", "Français"},          {"de", "Deutsch"},               {"it", "Italiano"},
    {"ru", "Русский"},           {"zh_CN", "简体中文"},            {"ja", "日本語"},
    {"ko", "한국어"},
};
} // namespace

Settings::Settings(QObject *parent)
    : QObject(parent)
{
}

Settings *Settings::instance()
{
    static Settings *s = new Settings(qApp);
    return s;
}

Settings *Settings::create(QQmlEngine *, QJSEngine *)
{
    Settings *s = instance();
    QJSEngine::setObjectOwnership(s, QJSEngine::CppOwnership);
    return s;
}

QVariant Settings::value(const char *key, const QVariant &fallback) const
{
    return m_settings.value(QLatin1String(key), fallback);
}

void Settings::setValue(const char *key, const QVariant &v)
{
    m_settings.setValue(QLatin1String(key), v);
}

// --- General ---------------------------------------------------------------

QString Settings::language() const
{
    return value("general/language", QStringLiteral("system")).toString();
}

void Settings::setLanguage(const QString &code)
{
    if (code == language())
        return;
    setValue("general/language", code);
    emit languageChanged();
}

QString Settings::effectiveLanguage() const
{
    const QString lang = language();
    if (lang != QLatin1String("system"))
        return lang;
    const QString sys = QLocale::system().name(); // e.g. pt_BR
    for (const Language &l : kLanguages) {
        if (sys == QLatin1String(l.code))
            return sys;
    }
    const QString prefix = sys.section(QLatin1Char('_'), 0, 0);
    for (const Language &l : kLanguages) {
        if (QString::fromLatin1(l.code).startsWith(prefix))
            return QString::fromLatin1(l.code);
    }
    return QStringLiteral("en");
}

QVariantList Settings::languages() const
{
    QVariantList list;
    list << QVariantMap{{QStringLiteral("code"), QStringLiteral("system")}, {QStringLiteral("name"), QString()}};
    for (const Language &l : kLanguages)
        list << QVariantMap{{QStringLiteral("code"), QString::fromLatin1(l.code)},
                            {QStringLiteral("name"), QString::fromUtf8(l.name)}};
    return list;
}

// Start at login: XDG autostart file (Linux), Run registry key (Windows),
// LaunchAgent (macOS).
namespace {
#if defined(Q_OS_MACOS)
QString launchAgentFile()
{
    return QDir::homePath() + QStringLiteral("/Library/LaunchAgents/") + kDesktopId + QStringLiteral(".plist");
}
#endif
} // namespace

bool Settings::startAtLogin() const
{
#if defined(Q_OS_WIN)
    QSettings run(QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run"),
                  QSettings::NativeFormat);
    return run.contains(QStringLiteral("FlashPrint"));
#elif defined(Q_OS_MACOS)
    return QFile::exists(launchAgentFile());
#else
    return QFile::exists(autostartFile());
#endif
}

void Settings::setStartAtLogin(bool enabled)
{
    if (enabled == startAtLogin())
        return;
    const QString exe = QCoreApplication::applicationFilePath();
#if defined(Q_OS_WIN)
    QSettings run(QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run"),
                  QSettings::NativeFormat);
    if (enabled)
        run.setValue(QStringLiteral("FlashPrint"), QLatin1Char('"') + QDir::toNativeSeparators(exe) + QLatin1Char('"'));
    else
        run.remove(QStringLiteral("FlashPrint"));
#elif defined(Q_OS_MACOS)
    const QString path = launchAgentFile();
    if (enabled) {
        QDir().mkpath(QFileInfo(path).absolutePath());
        QFile f(path);
        if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            f.write(QStringLiteral("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
                                   "<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" \"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n"
                                   "<plist version=\"1.0\"><dict>\n"
                                   "<key>Label</key><string>%1</string>\n"
                                   "<key>ProgramArguments</key><array><string>%2</string></array>\n"
                                   "<key>RunAtLoad</key><true/>\n"
                                   "</dict></plist>\n")
                        .arg(kDesktopId, exe.toHtmlEscaped())
                        .toUtf8());
        }
    } else {
        QFile::remove(path);
    }
#else
    const QString path = autostartFile();
    if (enabled) {
        QDir().mkpath(QFileInfo(path).absolutePath());
        QFile f(path);
        if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            f.write(QStringLiteral("[Desktop Entry]\nType=Application\nName=Flash Print\nExec=\"%1\"\nIcon=%2\n"
                                   "X-GNOME-Autostart-enabled=true\nNoDisplay=true\n")
                        .arg(exe, kDesktopId)
                        .toUtf8());
        }
    } else {
        QFile::remove(path);
    }
#endif
    emit changed();
}

int Settings::toolbarTheme() const
{
    return value("general/toolbarTheme", AutoTheme).toInt();
}

void Settings::setToolbarTheme(int theme)
{
    setValue("general/toolbarTheme", qBound(0, theme, 2));
    emit changed();
}

// --- Shortcuts ---------------------------------------------------------------

bool Settings::shortcutsEnabled() const
{
    return value("shortcuts/enabled", false).toBool();
}

void Settings::setShortcutsEnabled(bool enabled)
{
    if (enabled == shortcutsEnabled())
        return;
    setValue("shortcuts/enabled", enabled);
    emit shortcutsChanged();
}

QString Settings::shortcutArea() const
{
    return value("shortcuts/area", QStringLiteral("Print")).toString();
}

void Settings::setShortcutArea(const QString &s)
{
    setValue("shortcuts/area", s);
    emit shortcutsChanged();
}

QString Settings::shortcutFull() const
{
    return value("shortcuts/full", QStringLiteral("Shift+Print")).toString();
}

void Settings::setShortcutFull(const QString &s)
{
    setValue("shortcuts/full", s);
    emit shortcutsChanged();
}

QString Settings::shortcutWindow() const
{
    return value("shortcuts/window", QStringLiteral("Alt+Print")).toString();
}

void Settings::setShortcutWindow(const QString &s)
{
    setValue("shortcuts/window", s);
    emit shortcutsChanged();
}

// --- Capture -----------------------------------------------------------------

int Settings::instantAction() const
{
    return value("capture/instantAction", CopyAction).toInt();
}

void Settings::setInstantAction(int action)
{
    setValue("capture/instantAction", qBound(0, action, 2));
    emit changed();
}

QString Settings::saveFolder() const
{
    QString folder = value("capture/saveFolder", QString()).toString();
    if (folder.isEmpty() || !QDir(folder).exists())
        folder = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    return folder;
}

void Settings::setSaveFolder(const QString &folder)
{
    setValue("capture/saveFolder", folder);
    emit changed();
}

QString Settings::fileNamePattern() const
{
    return value("capture/fileNamePattern", QString::fromLatin1(fp::kDefaultFileNamePattern)).toString();
}

void Settings::setFileNamePattern(const QString &pattern)
{
    setValue("capture/fileNamePattern", pattern);
    emit changed();
}

QString Settings::imageFormat() const
{
    const QString f = value("capture/format", QStringLiteral("png")).toString();
    return f == QLatin1String("jpg") ? f : QStringLiteral("png");
}

void Settings::setImageFormat(const QString &format)
{
    setValue("capture/format", format == QLatin1String("jpg") ? format : QStringLiteral("png"));
    emit changed();
}

QString Settings::fileExtension() const
{
    return imageFormat();
}

int Settings::jpgQuality() const
{
    return value("capture/jpgQuality", 92).toInt();
}

void Settings::setJpgQuality(int quality)
{
    setValue("capture/jpgQuality", qBound(30, quality, 100));
    emit changed();
}

bool Settings::showMagnifier() const
{
    return value("capture/magnifier", true).toBool();
}

void Settings::setShowMagnifier(bool show)
{
    setValue("capture/magnifier", show);
    emit changed();
}

bool Settings::rememberLastTool() const
{
    return value("capture/rememberLastTool", false).toBool();
}

void Settings::setRememberLastTool(bool remember)
{
    setValue("capture/rememberLastTool", remember);
    emit changed();
}

// --- Rendering -----------------------------------------------------------------

bool Settings::softwareRendering() const
{
    return value("general/softwareRendering", false).toBool();
}

void Settings::setSoftwareRendering(bool enabled)
{
    if (enabled == softwareRendering())
        return;
    setValue("general/softwareRendering", enabled);
    emit changed();
}

bool Settings::softwareRenderingActive() const
{
    return QQuickWindow::graphicsApi() == QSGRendererInterface::Software;
}

void Settings::restartApp()
{
    emit restartRequested();
}

// --- Toolbar -----------------------------------------------------------------

QStringList Settings::toolbarItems() const
{
    if (!m_settings.contains(QStringLiteral("toolbar/items")))
        return fp::defaultToolbarItems();
    return fp::normalizeToolbarItems(m_settings.value(QStringLiteral("toolbar/items")).toStringList());
}

void Settings::setToolbarItems(const QStringList &items)
{
    const QStringList normalized = fp::normalizeToolbarItems(items);
    if (normalized == toolbarItems() && m_settings.contains(QStringLiteral("toolbar/items")))
        return;
    setValue("toolbar/items", normalized);
    emit toolbarChanged();
}

QStringList Settings::defaultToolbarItems() const
{
    return fp::defaultToolbarItems();
}

bool Settings::isToolbarItemShown(const QString &id) const
{
    return toolbarItems().contains(id);
}

void Settings::setToolbarItemShown(const QString &id, bool shown)
{
    QStringList items = toolbarItems();
    if (shown == items.contains(id))
        return;
    if (shown)
        items = fp::withToolbarItem(items, id);
    else
        items.removeAll(id);
    setToolbarItems(items);
}

void Settings::resetToolbar()
{
    m_settings.remove(QStringLiteral("toolbar/items"));
    emit toolbarChanged();
}

void Settings::showAllToolbarItems()
{
    QStringList items = toolbarItems();
    for (const QString &id : fp::allToolbarItems())
        items = fp::withToolbarItem(items, id);
    setToolbarItems(items);
}

// --- Environment & helpers ---------------------------------------------------

bool Settings::isGnome() const
{
    return qEnvironmentVariable("XDG_CURRENT_DESKTOP").contains(QLatin1String("GNOME"), Qt::CaseInsensitive);
}

bool Settings::isWayland() const
{
    return QGuiApplication::platformName().startsWith(QLatin1String("wayland"));
}

bool Settings::globalShortcutsSupported() const
{
    return isGnome() || NativeHotkeys::supported();
}

QString Settings::installDescription() const
{
    return Uninstaller::describe(Uninstaller::currentInstallKind());
}

QString Settings::platform() const
{
#if defined(Q_OS_WIN)
    return QStringLiteral("windows");
#elif defined(Q_OS_MACOS)
    return QStringLiteral("macos");
#else
    return QStringLiteral("linux");
#endif
}

QString Settings::uninstall(bool removeData)
{
    QString error;
    Uninstaller::uninstall(removeData, &error);
    return error;
}

void Settings::resetSettings()
{
    // Give the keys back first: restoring them needs values stored in settings.
    Uninstaller::releaseSystemIntegration();
    m_settings.clear();
    setValue("firstRun/done", true);
    m_settings.sync();
    emit changed();
    emit languageChanged();
    emit shortcutsChanged();
    emit toolbarChanged();
}

void Settings::quitApp() const
{
    QTimer::singleShot(0, qApp, &QCoreApplication::quit);
}

QString Settings::version() const
{
    return QStringLiteral(FP_VERSION);
}

QString Settings::keySequenceText(int key, int modifiers) const
{
    // Ignore lone modifier presses.
    switch (key) {
    case Qt::Key_Control: case Qt::Key_Shift: case Qt::Key_Alt: case Qt::Key_Meta:
    case Qt::Key_Super_L: case Qt::Key_Super_R: case Qt::Key_AltGr:
        return {};
    default: break;
    }
    const auto mods = Qt::KeyboardModifiers(modifiers) & (Qt::ControlModifier | Qt::ShiftModifier | Qt::AltModifier | Qt::MetaModifier);
    return QKeySequence(QKeyCombination(mods, Qt::Key(key))).toString(QKeySequence::PortableText);
}

QString Settings::nativeShortcutText(const QString &portable) const
{
    return QKeySequence::fromString(portable, QKeySequence::PortableText).toString(QKeySequence::NativeText);
}

QString Settings::previewFileName(const QString &pattern) const
{
    return fp::fileNameFromPattern(pattern) + QLatin1Char('.') + fileExtension();
}

QString Settings::captureCommand(const QString &mode) const
{
    return QStringLiteral("\"%1\" --capture %2").arg(QCoreApplication::applicationFilePath(), mode);
}

void Settings::copyText(const QString &text) const
{
    QGuiApplication::clipboard()->setText(text);
}

QString Settings::urlToLocalFile(const QUrl &url) const
{
    return url.toLocalFile();
}

void Settings::openUrl(const QString &url) const
{
    QDesktopServices::openUrl(QUrl(url));
}
