#pragma once

#include <QRect>
#include <QVector>

// Geometry of the visible top-level windows, top-most first, in logical
// (device-independent) desktop coordinates. Used to snap the selection to a
// window under the cursor. Empty where the platform doesn't allow it
// (e.g. Wayland, where window capture goes through the system picker).
namespace WindowList {

bool supported();
QVector<QRect> visibleWindows();
// False on X11 when no compositing manager runs: transparent windows then
// show black instead of what's behind them. True everywhere else.
bool transparencySupported();

} // namespace WindowList
