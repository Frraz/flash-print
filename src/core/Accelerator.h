#pragma once

#include <QHash>
#include <QKeySequence>
#include <QString>
#include <QStringList>

namespace fp {

// Converts a Qt portable key sequence ("Ctrl+Shift+Print") into a GNOME /
// GTK accelerator ("<Control><Shift>Print"). Returns an empty string for an
// empty or invalid sequence.
inline QString toGnomeAccelerator(const QString &portable)
{
    static const QHash<QString, QString> keyNames = {
        {QStringLiteral("PgUp"), QStringLiteral("Page_Up")},
        {QStringLiteral("PgDown"), QStringLiteral("Page_Down")},
        {QStringLiteral("Esc"), QStringLiteral("Escape")},
        {QStringLiteral("Ins"), QStringLiteral("Insert")},
        {QStringLiteral("Del"), QStringLiteral("Delete")},
        {QStringLiteral("Space"), QStringLiteral("space")},
        {QStringLiteral("Backspace"), QStringLiteral("BackSpace")},
        {QStringLiteral("SysReq"), QStringLiteral("Sys_Req")},
        {QStringLiteral("ScrollLock"), QStringLiteral("Scroll_Lock")},
        {QStringLiteral("Pause"), QStringLiteral("Pause")},
    };
    static const QHash<QString, QString> modifiers = {
        {QStringLiteral("Ctrl"), QStringLiteral("<Control>")},
        {QStringLiteral("Shift"), QStringLiteral("<Shift>")},
        {QStringLiteral("Alt"), QStringLiteral("<Alt>")},
        {QStringLiteral("Meta"), QStringLiteral("<Super>")},
    };

    const QString trimmed = portable.trimmed();
    if (trimmed.isEmpty())
        return {};
    QStringList parts = trimmed.split(QLatin1Char('+'));
    // A literal "+" key shows up as an empty trailing part.
    if (trimmed.endsWith(QLatin1String("++")) || trimmed == QLatin1String("+")) {
        while (!parts.isEmpty() && parts.last().isEmpty())
            parts.removeLast();
        parts << QStringLiteral("plus");
    }
    QString key = parts.takeLast();
    if (key.isEmpty())
        return {};

    QString out;
    for (const QString &m : std::as_const(parts)) {
        if (!modifiers.contains(m))
            return {};
        out += modifiers.value(m);
    }
    if (keyNames.contains(key))
        key = keyNames.value(key);
    else if (key.size() == 1)
        key = key.toLower();
    return out + key;
}

// A single key + modifiers parsed from Qt portable text, used by the native
// hotkey backends (Windows RegisterHotKey, macOS Carbon).
struct KeyCombo
{
    Qt::KeyboardModifiers modifiers;
    Qt::Key key = Qt::Key_unknown;
    bool isValid() const { return key != Qt::Key_unknown && key != 0; }
};

inline KeyCombo parseKeyCombo(const QString &portable)
{
    const QKeySequence seq = QKeySequence::fromString(portable, QKeySequence::PortableText);
    if (seq.isEmpty())
        return {};
    const QKeyCombination combo = seq[0];
    return {combo.keyboardModifiers(), combo.key()};
}

} // namespace fp
