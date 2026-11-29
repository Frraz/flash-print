#pragma once

#include <QSet>
#include <QStringList>

// Which buttons the capture toolbar shows, and in what order. Stored as an
// ordered list of item ids; the user can rearrange them in Settings.
namespace fp {

// Every item, in the default order, grouped (region shapes · tools · history · capture · actions).
inline const QStringList &allToolbarItems()
{
    static const QStringList items = {
        QStringLiteral("regionRect"), QStringLiteral("regionEllipse"), QStringLiteral("regionLasso"),
        QStringLiteral("regionPolygon"),
        QStringLiteral("move"), QStringLiteral("arrow"), QStringLiteral("line"), QStringLiteral("pen"),
        QStringLiteral("text"), QStringLiteral("rect"), QStringLiteral("ellipse"), QStringLiteral("highlighter"),
        QStringLiteral("pixelate"), QStringLiteral("counter"),
        QStringLiteral("undo"), QStringLiteral("redo"),
        QStringLiteral("scroll"),
        QStringLiteral("settings"), QStringLiteral("cancel"), QStringLiteral("save"), QStringLiteral("copy"),
    };
    return items;
}

// A deliberately small default: the essentials, everything else opt-in.
inline const QStringList &defaultToolbarItems()
{
    static const QStringList items = {
        QStringLiteral("move"), QStringLiteral("arrow"), QStringLiteral("line"), QStringLiteral("pen"),
        QStringLiteral("text"), QStringLiteral("undo"), QStringLiteral("redo"), QStringLiteral("scroll"),
        QStringLiteral("settings"), QStringLiteral("cancel"), QStringLiteral("save"), QStringLiteral("copy"),
    };
    return items;
}

// Group of an item: 0 region shapes, 1 tools, 2 history, 3 capture, 4 actions; -1 if unknown.
inline int toolbarItemGroup(const QString &id)
{
    const int i = int(allToolbarItems().indexOf(id));
    if (i < 0)
        return -1;
    if (i < 4)
        return 0;
    if (i < 14)
        return 1;
    if (i < 16)
        return 2;
    if (i < 17)
        return 3;
    return 4;
}

// Keeps the user's order but drops unknown ids and duplicates, and keeps at
// least one way to get the image out (Copy or Save).
inline QStringList normalizeToolbarItems(const QStringList &items)
{
    QStringList out;
    QSet<QString> seen;
    for (const QString &id : items) {
        if (toolbarItemGroup(id) >= 0 && !seen.contains(id)) {
            seen.insert(id);
            out << id;
        }
    }
    if (!out.contains(QStringLiteral("copy")) && !out.contains(QStringLiteral("save")))
        out << QStringLiteral("copy");
    return out;
}

// Adds `id` after the last shown item of its own group; if none is shown,
// after the last item of an earlier group (or first).
inline QStringList withToolbarItem(QStringList items, const QString &id)
{
    if (items.contains(id) || toolbarItemGroup(id) < 0)
        return items;
    const int group = toolbarItemGroup(id);
    int pos = -1;
    for (int i = 0; i < items.size(); ++i) {
        if (toolbarItemGroup(items[i]) == group)
            pos = i + 1;
    }
    if (pos < 0) {
        pos = 0;
        for (int i = 0; i < items.size(); ++i) {
            if (toolbarItemGroup(items[i]) < group)
                pos = i + 1;
        }
    }
    items.insert(pos, id);
    return items;
}

// Selection shape (fp::SelShape order) → toolbar id.
inline QString regionItemId(int shape)
{
    static const QStringList ids = {QStringLiteral("regionRect"), QStringLiteral("regionEllipse"),
                                    QStringLiteral("regionLasso"), QStringLiteral("regionPolygon")};
    return ids.value(shape);
}

} // namespace fp
