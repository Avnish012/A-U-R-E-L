#define MyAppName "AUREL Media"
#define MyAppVersion "1.0.0"
#define MyAppPublisher "AUREL"

[Setup]
AppId={{8A75D1B2-1C6F-4C78-9C9D-4C2F80F65A31}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
DefaultDirName={autopf}\AUREL Media
DefaultGroupName=AUREL Media
DisableProgramGroupPage=yes
OutputDir=..\dist
OutputBaseFilename=AUREL-Media-Setup-Windows-x64
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
ArchitecturesInstallIn64BitMode=x64
UninstallDisplayName=AUREL Media
PrivilegesRequired=admin

[Languages]
Name: "french"; MessagesFile: "compiler:Languages\French.isl"

[Tasks]
Name: "desktopicon"; Description: "Créer un raccourci sur le Bureau"; GroupDescription: "Raccourcis :"; Flags: unchecked

[Files]
Source: "..\build\package\server\*"; DestDir: "{app}\server"; Flags: recursesubdirs createallsubdirs ignoreversion
Source: "..\build\package\web\*"; DestDir: "{app}\web"; Flags: recursesubdirs createallsubdirs ignoreversion
Source: "..\build\package\runtime\node.exe"; DestDir: "{app}\runtime"; Flags: ignoreversion
Source: "..\build\package\Start-AUREL-Media.cmd"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{group}\AUREL Media"; Filename: "{app}\Start-AUREL-Media.cmd"; WorkingDir: "{app}"
Name: "{autodesktop}\AUREL Media"; Filename: "{app}\Start-AUREL-Media.cmd"; WorkingDir: "{app}"; Tasks: desktopicon

[Run]
Filename: "{app}\Start-AUREL-Media.cmd"; Description: "Lancer AUREL Media maintenant"; Flags: postinstall skipifsilent
