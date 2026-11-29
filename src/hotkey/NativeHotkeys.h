#pragma once

#include <QAbstractNativeEventFilter>
#include <QObject>
#include <QString>
#include <QVector>

// System-wide hotkeys on platforms that allow apps to register them:
// Windows (RegisterHotKey) and macOS (Carbon RegisterEventHotKey).
// On Linux, GNOME shortcuts are used instead (see GnomeShortcut).
class NativeHotkeys : public QObject, public QAbstractNativeEventFilter
{
    Q_OBJECT
public:
    struct Entry
    {
        int id;
        QString portable; // Qt portable key text, e.g. "Shift+Print"
    };

    explicit NativeHotkeys(QObject *parent = nullptr);
    ~NativeHotkeys() override;

    static bool supported();
    // Registers all entries, replacing previous ones. Returns the entries that
    // could not be registered (usually taken by another app).
    QStringList setHotkeys(const QVector<Entry> &entries);
    void clear();

    bool nativeEventFilter(const QByteArray &eventType, void *message, qintptr *result) override;

    // Called from the platform callback.
    void trigger(int id) { emit activated(id); }

signals:
    void activated(int id);

private:
    QVector<int> m_registered;
    QVector<void *> m_refs; // macOS EventHotKeyRef
    bool m_filterInstalled = false;
};
