#pragma once

#include <QIcon>

namespace fp {
// The Flash Print logo, painted in code so it needs no image plugins.
QIcon appIcon();
QImage appIconImage(int size);
// Writes PNGs (16–1024, macOS iconset names) and flashprint.ico into `dir`.
bool exportIcons(const QString &dir);
} // namespace fp
