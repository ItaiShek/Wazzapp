; Build the Release exe first; the version is read from it.

#define AppDir AddBackslash(SourcePath) + "..\Wazzapp"
#define AppExe AppDir + "\build\Release\Wazzapp.exe"
#if !FileExists(AppExe)
  #error Wazzapp.exe not found. Build Release first: cmake --build src/Wazzapp/build --config Release
#endif
#define AppVersion GetFileProductVersionString(AppExe)
#define AppVersionNumbers GetVersionNumbersString(AppExe)

[Setup]
; Never change AppId: upgrades and uninstall find the existing install by it.
AppId={{5C6C9609-4F6D-467C-8B0B-02A4748007BA}
AppName=Wazzapp
AppVersion={#AppVersion}
AppPublisher=Itai Shek
AppPublisherURL=https://github.com/ItaiShek/Wazzapp
AppSupportURL=https://github.com/ItaiShek/Wazzapp
AppUpdatesURL=https://github.com/ItaiShek/Wazzapp
VersionInfoVersion={#AppVersionNumbers}
UninstallDisplayName=Wazzapp
UninstallDisplayIcon={app}\Wazzapp.exe
; Per-user: no UAC prompt, {autopf} is %LOCALAPPDATA%\Programs, menu entries and Send To are per-user anyway.
PrivilegesRequired=lowest
DefaultDirName={autopf}\Wazzapp
DisableProgramGroupPage=yes
SetupArchitecture=x64
; Written out although they are the x64 defaults: the exe is x64-only.
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
SetupIconFile={#AppDir}\icon.ico
OutputBaseFilename=WazzappInstaller
SolidCompression=yes
WizardStyle=modern

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Messages]
; Both, because which one Setup shows depends on whether it created any shortcuts.
FinishedLabelNoIcons=Setup has finished installing [name] on your computer.%n%nTo use it, right-click a folder and choose Wazzapp, or select images and choose Send To > Wazzapp.
FinishedLabel=Setup has finished installing [name] on your computer.%n%nTo use it, right-click a folder and choose Wazzapp, or select images and choose Send To > Wazzapp.

[Files]
Source: "{#AppExe}"; DestDir: "{app}"; Flags: ignoreversion

[Registry]
; Right-click ON a folder
Root: HKCU; Subkey: "Software\Classes\Folder\shell\OpenWithWazzapp"; ValueType: string; ValueName: ""; ValueData: "Fix all jpeg images in the directory with Wazzapp"; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\Folder\shell\OpenWithWazzapp"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\Wazzapp.exe"""
Root: HKCU; Subkey: "Software\Classes\Folder\shell\OpenWithWazzapp\command"; ValueType: string; ValueName: ""; ValueData: """{app}\Wazzapp.exe"" ""%1"""

; Right-click INSIDE a folder (background)
Root: HKCU; Subkey: "Software\Classes\Directory\Background\shell\OpenWithWazzapp"; ValueType: string; ValueName: ""; ValueData: "Fix all jpeg images in the directory with Wazzapp"; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\Directory\Background\shell\OpenWithWazzapp"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\Wazzapp.exe"""
Root: HKCU; Subkey: "Software\Classes\Directory\Background\shell\OpenWithWazzapp\command"; ValueType: string; ValueName: ""; ValueData: """{app}\Wazzapp.exe"" ""%V"""

[Icons]
Name: "{usersendto}\Wazzapp (fix WhatsApp jpeg images for Photoshop)"; Filename: "{app}\Wazzapp.exe"; IconFilename: "{app}\Wazzapp.exe"
