#pragma once

#include <QStringList>

// Developer helper: renders the overlay with sample annotations to a PNG,
// used for README screenshots and visual checks.
//   flashprint --demo-render out.png [background.png]
int runDemoRender(const QStringList &args);
