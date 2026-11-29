#pragma once

#include <QString>
#include <QVector>

// GNOME on Wayland doesn't let apps grab global keys, so we register GNOME
// custom keyboard shortcuts that run `flashprint --capture <mode>`.
// Conflicting built-in screenshot bindings are saved and restored later.
namespace GnomeShortcut {

struct Binding
{
    QString id;          // "area", "full", "window"
    QString name;        // shown in GNOME Settings
    QString command;     // command line to run
    QString accelerator; // Qt portable text, e.g. "Shift+Print"
};

bool isGnome();
bool isInstalled();
bool apply(const QVector<Binding> &bindings, QString *error = nullptr);
bool removeAll(QString *error = nullptr);

} // namespace GnomeShortcut
