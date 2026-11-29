#pragma once

#include <QString>

#include "core/InstallKind.h"

// Removes Flash Print from this computer: global shortcuts, start-at-login,
// optionally all settings/data, and the program itself (however it was installed).
namespace Uninstaller {

fp::InstallKind currentInstallKind();
QString describe(fp::InstallKind kind);

// Gives shortcuts back and deletes settings + cached data.
void removeUserData();
void releaseSystemIntegration(); // shortcuts + autostart

// Full uninstall. Returns false and fills `error` if the program files could
// not be removed (data and shortcuts are still cleaned up). The caller quits.
bool uninstall(bool removeData, QString *error = nullptr);

} // namespace Uninstaller
