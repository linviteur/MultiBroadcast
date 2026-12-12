; MultiBroadcast Windows installer (Inno Setup 6)
; Built by GitHub Actions: iscc /DAppVersion=1.2.3 /DSourceDir=..\dist installer\MultiBroadcast.iss

#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif
#ifndef SourceDir
  #define SourceDir "..\dist"
#endif
#ifndef OutputDir
  #define OutputDir "..\output"
#endif

#define AppName "MultiBroadcast"
#define AppExe "bin\64bit\MultiBroadcast.exe"

[Setup]
AppId={{6F3B8E2A-4C1D-4E9B-9A57-2D8C1F0B7E31}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion}
AppPublisher=MultiBroadcast
AppPublisherURL=https://github.com/linviteur/MultiBroadcast
AppSupportURL=https://github.com/linviteur/MultiBroadcast/issues
AppUpdatesURL=https://github.com/linviteur/MultiBroadcast/releases
DefaultDirName={autopf}\{#AppName}
DefaultGroupName={#AppName}
DisableProgramGroupPage=yes
LicenseFile=..\LICENSE
OutputDir={#OutputDir}
OutputBaseFilename=MultiBroadcast-Setup-{#AppVersion}
SetupIconFile=..\app\resources\MultiBroadcast.ico
UninstallDisplayIcon={app}\{#AppExe}
UninstallDisplayName={#AppName}
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.17763
PrivilegesRequired=admin
CloseApplications=yes

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "french"; MessagesFile: "compiler:Languages\French.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"

[Files]
Source: "{#SourceDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\{#AppName}"; Filename: "{app}\{#AppExe}"; WorkingDir: "{app}\bin\64bit"
Name: "{group}\{cm:UninstallProgram,{#AppName}}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\{#AppName}"; Filename: "{app}\{#AppExe}"; WorkingDir: "{app}\bin\64bit"; Tasks: desktopicon

[Run]
; Lets the tablet remote work on the home Wi-Fi (private networks only) without a Windows Firewall prompt.
Filename: "{sys}\netsh.exe"; Parameters: "advfirewall firewall delete rule name=""MultiBroadcast tablet remote"""; Flags: runhidden waituntilterminated
Filename: "{sys}\netsh.exe"; Parameters: "advfirewall firewall add rule name=""MultiBroadcast tablet remote"" dir=in action=allow protocol=TCP localport=4466 program=""{app}\{#AppExe}"" profile=private enable=yes"; Flags: runhidden waituntilterminated
Filename: "{app}\{#AppExe}"; Description: "{cm:LaunchProgram,{#AppName}}"; WorkingDir: "{app}\bin\64bit"; Flags: nowait postinstall skipifsilent

[UninstallRun]
Filename: "{sys}\netsh.exe"; Parameters: "advfirewall firewall delete rule name=""MultiBroadcast tablet remote"""; Flags: runhidden waituntilterminated; RunOnceId: "DelFirewallRule"

[UninstallDelete]
Type: filesandordirs; Name: "{app}"
