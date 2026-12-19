; Skelly Console v1.0.0 — Windows 10/11 64-bit Production Installer (Inno Setup 6)
; Compiles into SkellyConsole_Setup_x64.exe, registers SkellyASIO64.dll,
; associates .skellyconsole session files, and cleanly handles upgrades/uninstalls.

[Setup]
AppId={{7D2E5B10-9F44-4A1E-B8C3-534B454C4C59}
AppName=Skelly Console
AppVersion=1.0.0
AppVerName=Skelly Console 1.0.0
AppPublisher=Skelly Audio
AppPublisherURL=https://skellr.uno
DefaultDirName={autopf}\Skelly Audio\Skelly Console
DefaultGroupName=Skelly Console
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
CloseApplications=yes
RestartApplications=no
ChangesAssociations=yes
SetupIconFile=..\assets\icon\skelly_console.ico
UninstallDisplayIcon={app}\Skelly Console.exe
OutputDir=..\dist
OutputBaseFilename=SkellyConsole_Setup_x64_v1.0.0
Compression=lzma2/ultra64
SolidCompression=yes
WizardStyle=modern

[Tasks]
Name: "desktopicon"; Description: "Create a &desktop shortcut"; GroupDescription: "Additional shortcuts:"
Name: "autostart"; Description: "Launch Skelly Console automatically when Windows starts"; GroupDescription: "Studio workflow:"; Flags: unchecked

[Files]
Source: "..\build\SkellyConsole_artefacts\Release\Skelly Console.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\build\Release\SkellyASIO64.dll"; DestDir: "{app}"; Flags: ignoreversion regserver 64bit
Source: "..\assets\hardware\*"; DestDir: "{app}\assets\hardware"; Flags: ignoreversion recursesubdirs createallsubdirs skipifsourcedoesntexist
Source: "..\LICENSE"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\README.md"; DestDir: "{app}"; Flags: ignoreversion

[Registry]
; Associate .skellyconsole session files with Skelly Console
Root: HKCR; Subkey: ".skellyconsole"; ValueType: string; ValueName: ""; ValueData: "SkellyConsoleSession"; Flags: uninsdeletevalue
Root: HKCR; Subkey: "SkellyConsoleSession"; ValueType: string; ValueName: ""; ValueData: "Skelly Console Session"; Flags: uninsdeletekey
Root: HKCR; Subkey: "SkellyConsoleSession\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: "{app}\Skelly Console.exe,0"
Root: HKCR; Subkey: "SkellyConsoleSession\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\Skelly Console.exe"" ""%1"""
; Optional launch with Windows
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Run"; ValueType: string; ValueName: "Skelly Console"; ValueData: """{app}\Skelly Console.exe"""; Tasks: autostart; Flags: uninsdeletevalue

[Icons]
Name: "{group}\Skelly Console"; Filename: "{app}\Skelly Console.exe"
Name: "{group}\Uninstall Skelly Console"; Filename: "{uninstallexe}"
Name: "{autodesktop}\Skelly Console"; Filename: "{app}\Skelly Console.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\Skelly Console.exe"; Description: "Launch Skelly Console"; Flags: nowait postinstall skipifsilent
