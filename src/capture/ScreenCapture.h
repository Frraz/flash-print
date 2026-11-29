#pragma once

#include <QImage>
#include <QObject>
#include <QVariantMap>

// Grabs the whole desktop. On Wayland this goes through the
// org.freedesktop.portal.Screenshot portal (the only sanctioned way);
// elsewhere QScreen::grabWindow is used.
class ScreenCapture : public QObject
{
    Q_OBJECT
public:
    explicit ScreenCapture(QObject *parent = nullptr);

    // interactive: let the system show its own picker (window/area/screen).
    void grab(bool interactive = false);
    bool inProgress() const { return m_inProgress; }
    // True on Wayland, where the XDG portal (and its window picker) is used.
    static bool usePortal();
    // Whether the desktop's permission store already allows our screenshots.
    // Returns true when it can't be determined (non-portal platforms).
    static bool hasPermission();
    // Removes a stored "no" for Flash Print, so the desktop asks again instead
    // of refusing silently. Returns true if one was removed.
    static bool resetPermission();

signals:
    void captured(const QImage &image);
    void failed(const QString &reason, bool cancelled);
    // The portal refused, usually because it couldn't ask the user (GNOME only
    // shows its permission dialog to the focused app).
    void permissionDenied();

private slots:
    void onPortalResponse(uint response, const QVariantMap &results);

private:
    static QImage grabWithQt();
    void grabWithPortal(bool interactive);
    void connectRequest(const QString &path);
    void disconnectRequest();
    void finish(const QImage &image, const QString &error, bool cancelled = false);

    bool m_inProgress = false;
    int m_tokenCounter = 0;
    QString m_requestPath;
};
