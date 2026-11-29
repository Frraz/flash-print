#include "app/GnomeShortcut.h"

#include <QCoreApplication>
#include <QProcess>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>
#include <QStringList>

#include "core/Accelerator.h"

namespace GnomeShortcut {

namespace {

const QString kMediaKeys = QStringLiteral("org.gnome.settings-daemon.plugins.media-keys");
const QString kBase = QStringLiteral("/org/gnome/settings-daemon/plugins/media-keys/custom-keybindings/");
const QString kPrefix = kBase + QStringLiteral("flashprint");
const QString kShellKeys = QStringLiteral("org.gnome.shell.keybindings");
// GNOME's own screenshot bindings that may clash with ours.
const QStringList kShellScreenshotKeys = {QStringLiteral("show-screenshot-ui"), QStringLiteral("screenshot"),
                                          QStringLiteral("screenshot-window")};

QString pathFor(const QString &id)
{
    return kPrefix + QLatin1Char('-') + id + QLatin1Char('/');
}

QString customSchema(const QString &path)
{
    return QStringLiteral("org.gnome.settings-daemon.plugins.media-keys.custom-keybinding:") + path;
}

bool gsettings(const QStringList &args, QString *out = nullptr, QString *error = nullptr)
{
    const QString exe = QStandardPaths::findExecutable(QStringLiteral("gsettings"));
    if (exe.isEmpty()) {
        if (error)
            *error = QCoreApplication::translate("GnomeShortcut", "gsettings was not found.");
        return false;
    }
    QProcess p;
    p.start(exe, args);
    if (!p.waitForFinished(4000) || p.exitStatus() != QProcess::NormalExit || p.exitCode() != 0) {
        if (error)
            *error = QString::fromUtf8(p.readAllStandardError()).trimmed();
        return false;
    }
    if (out)
        *out = QString::fromUtf8(p.readAllStandardOutput()).trimmed();
    return true;
}

QStringList parseStrv(const QString &value)
{
    QStringList list;
    static const QRegularExpression re(QStringLiteral("'((?:[^'\\\\]|\\\\.)*)'"));
    auto it = re.globalMatch(value);
    while (it.hasNext())
        list << it.next().captured(1);
    return list;
}

QString quoted(QString s)
{
    s.replace(QLatin1String("\\"), QLatin1String("\\\\"));
    s.replace(QLatin1String("'"), QLatin1String("\\'"));
    return QLatin1Char('\'') + s + QLatin1Char('\'');
}

QString toStrv(const QStringList &list)
{
    if (list.isEmpty())
        return QStringLiteral("@as []");
    QStringList parts;
    for (const QString &s : list)
        parts << quoted(s);
    return QLatin1Char('[') + parts.join(QStringLiteral(", ")) + QLatin1Char(']');
}

bool isOurs(const QString &path)
{
    return path.startsWith(kPrefix);
}

QString settingsKeyFor(const QString &shellKey)
{
    return QStringLiteral("gnome/previous/") + shellKey;
}

// Remove our accelerators from GNOME's built-in screenshot bindings,
// remembering the original value the first time we touch each key.
void freeConflicts(const QStringList &accels)
{
    QSettings settings;
    for (const QString &key : kShellScreenshotKeys) {
        QString current;
        if (!gsettings({QStringLiteral("get"), kShellKeys, key}, &current))
            continue;
        const QString remembered = settings.value(settingsKeyFor(key)).toString();
        // Start from the original value so changing shortcuts gives keys back.
        const QStringList original = parseStrv(remembered.isEmpty() ? current : remembered);
        QStringList keep;
        for (const QString &a : original) {
            if (!accels.contains(a))
                keep << a;
        }
        if (keep == original && remembered.isEmpty())
            continue;
        if (remembered.isEmpty())
            settings.setValue(settingsKeyFor(key), current);
        gsettings({QStringLiteral("set"), kShellKeys, key, toStrv(keep)});
    }
}

void restoreConflicts()
{
    QSettings settings;
    for (const QString &key : kShellScreenshotKeys) {
        const QString previous = settings.value(settingsKeyFor(key)).toString();
        if (previous.isEmpty())
            continue;
        gsettings({QStringLiteral("set"), kShellKeys, key, previous});
        settings.remove(settingsKeyFor(key));
    }
    // v0.1 stored a single value under another key.
    const QString legacy = settings.value(QStringLiteral("gnome/previousScreenshotUi")).toString();
    if (!legacy.isEmpty()) {
        gsettings({QStringLiteral("set"), kShellKeys, QStringLiteral("show-screenshot-ui"), legacy});
        settings.remove(QStringLiteral("gnome/previousScreenshotUi"));
    }
}

} // namespace

bool isGnome()
{
    return qEnvironmentVariable("XDG_CURRENT_DESKTOP").contains(QLatin1String("GNOME"), Qt::CaseInsensitive);
}

bool isInstalled()
{
    QString list;
    if (!gsettings({QStringLiteral("get"), kMediaKeys, QStringLiteral("custom-keybindings")}, &list))
        return false;
    for (const QString &p : parseStrv(list)) {
        if (isOurs(p))
            return true;
    }
    return false;
}

bool apply(const QVector<Binding> &bindings, QString *error)
{
    QString current;
    if (!gsettings({QStringLiteral("get"), kMediaKeys, QStringLiteral("custom-keybindings")}, &current, error))
        return false;

    QStringList paths;
    for (const QString &p : parseStrv(current)) {
        if (!isOurs(p))
            paths << p;
        else
            gsettings({QStringLiteral("reset-recursively"), customSchema(p)});
    }

    QStringList accels;
    for (const Binding &b : bindings) {
        const QString accel = fp::toGnomeAccelerator(b.accelerator);
        if (accel.isEmpty())
            continue;
        const QString path = pathFor(b.id);
        const QString schema = customSchema(path);
        if (!gsettings({QStringLiteral("set"), schema, QStringLiteral("name"), quoted(b.name)}, nullptr, error)
            || !gsettings({QStringLiteral("set"), schema, QStringLiteral("command"), quoted(b.command)}, nullptr, error)
            || !gsettings({QStringLiteral("set"), schema, QStringLiteral("binding"), quoted(accel)}, nullptr, error))
            return false;
        paths << path;
        accels << accel;
    }
    if (!gsettings({QStringLiteral("set"), kMediaKeys, QStringLiteral("custom-keybindings"), toStrv(paths)}, nullptr,
                   error))
        return false;
    freeConflicts(accels);
    return true;
}

bool removeAll(QString *error)
{
    QString current;
    if (!gsettings({QStringLiteral("get"), kMediaKeys, QStringLiteral("custom-keybindings")}, &current, error))
        return false;
    QStringList paths;
    for (const QString &p : parseStrv(current)) {
        if (isOurs(p))
            gsettings({QStringLiteral("reset-recursively"), customSchema(p)});
        else
            paths << p;
    }
    if (!gsettings({QStringLiteral("set"), kMediaKeys, QStringLiteral("custom-keybindings"), toStrv(paths)}, nullptr,
                   error))
        return false;
    restoreConflicts();
    return true;
}

} // namespace GnomeShortcut
