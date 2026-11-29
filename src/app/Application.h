#pragma once

#include <QImage>
#include <QObject>
#include <QPointer>
#include <QVector>

class QAction;
class QMenu;
class QQmlEngine;
class QQuickView;
class QQuickWindow;
class QSystemTrayIcon;
class QTimer;
class EditorItem;
class ScreenCapture;
class SingleInstance;
class Translator;
class NativeHotkeys;
class ToastImageProvider;

enum class CaptureMode { Area, FullScreen, Window };

CaptureMode captureModeFromString(const QString &mode);
QString captureModeToString(CaptureMode mode);

// The resident Flash Print process: tray icon, IPC, capture → overlay → output.
class Application : public QObject
{
    Q_OBJECT
public:
    explicit Application(QObject *parent = nullptr);
    ~Application() override;

    bool init();
    void capture(CaptureMode mode = CaptureMode::Area, const QString &activationToken = {});
    void welcome();
    void openSettings(const QString &page = {});
    // Shows the one-time screen capture permission window (GNOME/Wayland).
    void requestPermission(bool resumeCapture);

private slots:
    void onPermissionAllowRequested();
    void onPermissionDismissed();

private:
    void handleMessage(const QString &message);
    void buildTray();
    void retranslateTray();
    void ensureOverlays();
    void destroyOverlays();
    void onCaptured(const QImage &image);
    void onCaptureFailed(const QString &reason, bool cancelled);
    void showOverlays(const QImage &image);
    void instantOutput(const QImage &image);
    void copyResult(EditorItem *editor);
    void saveResult(EditorItem *editor, QQuickView *view);
    bool saveImageAs(const QImage &img, QQuickView *view);
    // Scrolling capture
    void startScroll(QQuickView *view, const QRectF &rect);
    void applyScrollLayout(const QRectF &capture, const QRectF &panel);
    void leaveScrollMode(bool backToEditor);
    void hideOverlays();
    void showToast(const QImage &image, const QString &message, const QString &detail, bool copyOnActivate);
    bool saveToFolder(const QImage &image, QString *savedPath);
    bool writeImage(const QImage &image, const QString &path) const;
    void applyShortcuts();
    void notify(const QString &message);
    void releaseMemory();
    void restart();
    void watchGraphics(QQuickWindow *window);
    void onPermissionDenied();
    void closePermissionPrompt();

    QQmlEngine *m_engine = nullptr;
    QVector<QQuickView *> m_views;
    QVector<EditorItem *> m_editors;
    QPointer<QQuickView> m_scrollView;
    bool m_scrollSourceRequested = false;
    bool m_restarting = false;
    bool m_overlaysDirty = false;

    QQuickView *m_toast = nullptr;
    ToastImageProvider *m_toastImages = nullptr;
    QTimer *m_toastTimer = nullptr;
    QImage m_pendingClipboard;
    QPointer<QQuickWindow> m_settingsWindow;
    QPointer<QQuickWindow> m_permissionWindow;
    bool m_permissionTest = false;   // the current grab only checks the permission
    bool m_resumeAfterPermission = false;

    ScreenCapture *m_capture = nullptr;
    SingleInstance *m_instance = nullptr;
    Translator *m_translator = nullptr;
    NativeHotkeys *m_hotkeys = nullptr;
    QTimer *m_shortcutTimer = nullptr;

    QSystemTrayIcon *m_tray = nullptr;
    QMenu *m_menu = nullptr;
    QAction *m_actArea = nullptr;
    QAction *m_actFull = nullptr;
    QAction *m_actWindow = nullptr;
    QAction *m_actSettings = nullptr;
    QAction *m_actAbout = nullptr;
    QAction *m_actQuit = nullptr;

    bool m_active = false;
    CaptureMode m_mode = CaptureMode::Area;
    QString m_activationToken;
};
