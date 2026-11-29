#pragma once

namespace fp {

// Linux: moves the process into its own systemd scope
// ("app-io.github.flashprint.FlashPrint-<pid>.scope"), as GNOME does when it
// launches an app.
//
// The XDG desktop portal identifies non-sandboxed apps by their scope. When
// Flash Print is started from a terminal or an IDE it inherits that program's
// scope, so screenshot permissions would be asked for (and stored under) the
// terminal instead of Flash Print. Asks systemd over D-Bus; does nothing if
// that isn't possible. Needs a QCoreApplication; call before the first portal
// request (i.e. before QApplication and the platform theme start).
void ensureOwnAppScope();

} // namespace fp
