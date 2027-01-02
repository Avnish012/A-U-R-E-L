#define AppVersion GetEnv("AUREL_VERSION")

[Setup]
AppId={{A6D8B72A-11A4-4D8E-9E11-8A0E1A0E0A14}}
AppName=AUREL Media
AppVersion={#AppVersion}
AppPublisher=AUREL
DefaultDirName={localappdata}\Programs\AUREL Media
DefaultGroupName=AUREL Media
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
OutputDir=Output
OutputBaseFilename=AUREL-Media-Setup-{#AppVersion}
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
UninstallDisplayName=AUREL Media
Uninstallable=yes
CloseApplications=yes
RestartApplications=yes
ArchitecturesInstallIn64BitMode=x64
ArchitecturesAllowed=x64

[Languages]
Name: "french"; MessagesFile: "compiler:Languages\French.isl"

[Tasks]
Name: "desktopicon"; Description: "Créer un raccourci sur le Bureau"; GroupDescription: "Raccourcis :"; Flags: unchecked

[Files]
Source: "staging\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Dirs]
Name: "{localappdata}\AUREL Media\data"
Name: "{userdocs}\AUREL Media Backups"

[Icons]
Name: "{group}\AUREL Control"; Filename: "{app}\AUREL Control.exe"; WorkingDir: "{app}"
Name: "{autodesktop}\AUREL Control"; Filename: "{app}\AUREL Control.exe"; WorkingDir: "{app}"; Tasks: desktopicon

[Run]
Filename: "{app}\AUREL Control.exe"; Description: "Lancer AUREL Control"; Flags: nowait
