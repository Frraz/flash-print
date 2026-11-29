; Inno Setup script for Flash Print (per-user install, no admin rights needed).
; Built by .github/workflows/release.yml:  iscc /DAppVersion=0.4.0 /DSourceDir=deploy flashprint.iss

#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif
#ifndef SourceDir
  #define SourceDir "..\..\deploy"
#endif

[Setup]
AppId={{6B1E3C2A-9F7D-4C8B-A1E5-3D2F0B7C9A41}
AppName=Flash Print
AppVersion={#AppVersion}
AppVerName=Flash Print {#AppVersion}
AppPublisher=Flash Print contributors
AppPublisherURL=https://github.com/Frraz/flash-print
AppSupportURL=https://github.com/Frraz/flash-print/issues
DefaultDirName={autopf}\Flash Print
DefaultGroupName=Flash Print
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
OutputBaseFilename=FlashPrint-Windows-x64-Setup
SetupIconFile=..\..\resources\icons\flashprint.ico
UninstallDisplayIcon={app}\flashprint.exe
UninstallDisplayName=Flash Print
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
CloseApplications=force
LicenseFile=..\..\LICENSE

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "brazilianportuguese"; MessagesFile: "compiler:Languages\BrazilianPortuguese.isl"
Name: "spanish"; MessagesFile: "compiler:Languages\Spanish.isl"
Name: "french"; MessagesFile: "compiler:Languages\French.isl"
Name: "german"; MessagesFile: "compiler:Languages\German.isl"
Name: "italian"; MessagesFile: "compiler:Languages\Italian.isl"
Name: "russian"; MessagesFile: "compiler:Languages\Russian.isl"
Name: "japanese"; MessagesFile: "compiler:Languages\Japanese.isl"

[Tasks]
Name: "autostart"; Description: "Start Flash Print when I sign in"; Flags: checkedonce
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; Flags: unchecked

[Files]
Source: "{#SourceDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{autoprograms}\Flash Print"; Filename: "{app}\flashprint.exe"
Name: "{autodesktop}\Flash Print"; Filename: "{app}\flashprint.exe"; Tasks: desktopicon

[Registry]
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Run"; ValueType: string; ValueName: "FlashPrint"; ValueData: """{app}\flashprint.exe"""; Flags: uninsdeletevalue; Tasks: autostart

[Run]
Filename: "{app}\flashprint.exe"; Description: "{cm:LaunchProgram,Flash Print}"; Flags: nowait postinstall skipifsilent

[UninstallRun]
Filename: "{app}\flashprint.exe"; Parameters: "--quit"; Flags: runhidden skipifdoesntexist; RunOnceId: "QuitFlashPrint"

[UninstallDelete]
Type: filesandordirs; Name: "{app}"
