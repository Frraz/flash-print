#pragma once

#include <QObject>
#include <QSettings>
#include <QUrl>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

// App-wide preferences, persisted with QSettings and exposed to QML as the
// `AppSettings` singleton.
class Settings : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(AppSettings)
    QML_SINGLETON

    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY languageChanged)
    Q_PROPERTY(bool startAtLogin READ startAtLogin WRITE setStartAtLogin NOTIFY changed)
    Q_PROPERTY(int toolbarTheme READ toolbarTheme WRITE setToolbarTheme NOTIFY changed)
    Q_PROPERTY(bool softwareRendering READ softwareRendering WRITE setSoftwareRendering NOTIFY changed)
    Q_PROPERTY(bool softwareRenderingActive READ softwareRenderingActive CONSTANT)

    Q_PROPERTY(bool shortcutsEnabled READ shortcutsEnabled WRITE setShortcutsEnabled NOTIFY shortcutsChanged)
    Q_PROPERTY(QString shortcutArea READ shortcutArea WRITE setShortcutArea NOTIFY shortcutsChanged)
    Q_PROPERTY(QString shortcutFull READ shortcutFull WRITE setShortcutFull NOTIFY shortcutsChanged)
    Q_PROPERTY(QString shortcutWindow READ shortcutWindow WRITE setShortcutWindow NOTIFY shortcutsChanged)

    Q_PROPERTY(int instantAction READ instantAction WRITE setInstantAction NOTIFY changed)
    Q_PROPERTY(QString saveFolder READ saveFolder WRITE setSaveFolder NOTIFY changed)
    Q_PROPERTY(QString fileNamePattern READ fileNamePattern WRITE setFileNamePattern NOTIFY changed)
    Q_PROPERTY(QString imageFormat READ imageFormat WRITE setImageFormat NOTIFY changed)
    Q_PROPERTY(int jpgQuality READ jpgQuality WRITE setJpgQuality NOTIFY changed)
    Q_PROPERTY(bool showMagnifier READ showMagnifier WRITE setShowMagnifier NOTIFY changed)
    Q_PROPERTY(bool rememberLastTool READ rememberLastTool WRITE setRememberLastTool NOTIFY changed)
    Q_PROPERTY(QStringList toolbarItems READ toolbarItems WRITE setToolbarItems NOTIFY toolbarChanged)
    Q_PROPERTY(QStringList defaultToolbarItems READ defaultToolbarItems CONSTANT)

    Q_PROPERTY(bool isGnome READ isGnome CONSTANT)
    Q_PROPERTY(bool isWayland READ isWayland CONSTANT)
    Q_PROPERTY(bool globalShortcutsSupported READ globalShortcutsSupported CONSTANT)
    Q_PROPERTY(QString installDescription READ installDescription CONSTANT)
    Q_PROPERTY(QString platform READ platform CONSTANT)
    Q_PROPERTY(QString version READ version CONSTANT)
    Q_PROPERTY(QVariantList languages READ languages CONSTANT)

public:
    enum ToolbarTheme { AutoTheme = 0, LightTheme, DarkTheme };
    Q_ENUM(ToolbarTheme)
    enum InstantAction { CopyAction = 0, SaveAction, CopyAndSaveAction };
    Q_ENUM(InstantAction)

    static Settings *instance();
    static Settings *create(QQmlEngine *, QJSEngine *);

    QString language() const;
    void setLanguage(const QString &code);
    bool startAtLogin() const;
    void setStartAtLogin(bool enabled);
    int toolbarTheme() const;
    void setToolbarTheme(int theme);
    bool softwareRendering() const;
    void setSoftwareRendering(bool enabled);
    bool softwareRenderingActive() const;

    bool shortcutsEnabled() const;
    void setShortcutsEnabled(bool enabled);
    QString shortcutArea() const;
    void setShortcutArea(const QString &s);
    QString shortcutFull() const;
    void setShortcutFull(const QString &s);
    QString shortcutWindow() const;
    void setShortcutWindow(const QString &s);

    int instantAction() const;
    void setInstantAction(int action);
    QString saveFolder() const;
    void setSaveFolder(const QString &folder);
    QString fileNamePattern() const;
    void setFileNamePattern(const QString &pattern);
    QString imageFormat() const;
    void setImageFormat(const QString &format);
    int jpgQuality() const;
    void setJpgQuality(int quality);
    bool showMagnifier() const;
    void setShowMagnifier(bool show);
    bool rememberLastTool() const;
    void setRememberLastTool(bool remember);

    // Buttons shown on the capture toolbar (see core/ToolbarLayout.h).
    QStringList toolbarItems() const;
    void setToolbarItems(const QStringList &items);
    QStringList defaultToolbarItems() const;
    bool isToolbarItemShown(const QString &id) const;
    Q_INVOKABLE void setToolbarItemShown(const QString &id, bool shown);
    // Back to the default buttons in the default order.
    Q_INVOKABLE void resetToolbar();
    Q_INVOKABLE void showAllToolbarItems();

    bool isGnome() const;
    bool isWayland() const;
    bool globalShortcutsSupported() const;
    QString installDescription() const;
    QString platform() const;
    QString version() const;
    QVariantList languages() const;

    Q_INVOKABLE QString keySequenceText(int key, int modifiers) const;
    Q_INVOKABLE QString nativeShortcutText(const QString &portable) const;
    Q_INVOKABLE QString previewFileName(const QString &pattern) const;
    Q_INVOKABLE QString captureCommand(const QString &mode) const;
    Q_INVOKABLE void copyText(const QString &text) const;
    Q_INVOKABLE QString urlToLocalFile(const QUrl &url) const;
    Q_INVOKABLE void openUrl(const QString &url) const;
    // Removes Flash Print (see Uninstaller). Returns an error message, or "" on success.
    Q_INVOKABLE QString uninstall(bool removeData);
    Q_INVOKABLE void resetSettings();
    Q_INVOKABLE void quitApp() const;
    // Starts a fresh instance (e.g. to switch rendering) and quits this one.
    Q_INVOKABLE void restartApp();

    // Resolved language code (system language when set to "system").
    QString effectiveLanguage() const;
    QString fileExtension() const;

signals:
    void changed();
    void languageChanged();
    void shortcutsChanged();
    void toolbarChanged();
    void settingsWindowRequested();
    void restartRequested();

private:
    explicit Settings(QObject *parent = nullptr);
    QVariant value(const char *key, const QVariant &fallback) const;
    void setValue(const char *key, const QVariant &value);

    mutable QSettings m_settings;
};
