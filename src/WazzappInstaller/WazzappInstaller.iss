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
; Keys used by 1.0.x. Folder\shell also matched virtual folders (Libraries, This PC), which have no path.
Root: HKCU; Subkey: "Software\Classes\Folder\shell\OpenWithWazzapp"; ValueType: none; Flags: deletekey uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\Directory\Background\shell\OpenWithWazzapp"; ValueType: none; Flags: deletekey uninsdeletekey

; One "Wazzapp" submenu each for: right-click ON a folder, ON a drive, INSIDE a folder or drive (background).
; SubCommands="" turns the entry into a submenu of its shell\ subkeys, shown in name order.
; deletekey on the first line rewrites the key from scratch, so subcommands removed later don't linger.

; Right-click ON a folder
Root: HKCU; Subkey: "Software\Classes\Directory\shell\Wazzapp"; ValueType: string; ValueName: "MUIVerb"; ValueData: "Wazzapp"; Flags: deletekey uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\Directory\shell\Wazzapp"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\Wazzapp.exe"""
Root: HKCU; Subkey: "Software\Classes\Directory\shell\Wazzapp"; ValueType: string; ValueName: "SubCommands"; ValueData: ""
Root: HKCU; Subkey: "Software\Classes\Directory\shell\Wazzapp\shell\1_ThisFolder"; ValueType: string; ValueName: "MUIVerb"; ValueData: "Fix images in this folder only"
Root: HKCU; Subkey: "Software\Classes\Directory\shell\Wazzapp\shell\1_ThisFolder\command"; ValueType: string; ValueName: ""; ValueData: """{app}\Wazzapp.exe"" --depth 0 -- ""%1"""
Root: HKCU; Subkey: "Software\Classes\Directory\shell\Wazzapp\shell\2_Subfolders"; ValueType: string; ValueName: "MUIVerb"; ValueData: "Fix images including subfolders"
Root: HKCU; Subkey: "Software\Classes\Directory\shell\Wazzapp\shell\2_Subfolders\command"; ValueType: string; ValueName: ""; ValueData: """{app}\Wazzapp.exe"" -- ""%1"""

; Right-click ON a drive
Root: HKCU; Subkey: "Software\Classes\Drive\shell\Wazzapp"; ValueType: string; ValueName: "MUIVerb"; ValueData: "Wazzapp"; Flags: deletekey uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\Drive\shell\Wazzapp"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\Wazzapp.exe"""
Root: HKCU; Subkey: "Software\Classes\Drive\shell\Wazzapp"; ValueType: string; ValueName: "SubCommands"; ValueData: ""
Root: HKCU; Subkey: "Software\Classes\Drive\shell\Wazzapp\shell\1_ThisFolder"; ValueType: string; ValueName: "MUIVerb"; ValueData: "Fix images in this folder only"
Root: HKCU; Subkey: "Software\Classes\Drive\shell\Wazzapp\shell\1_ThisFolder\command"; ValueType: string; ValueName: ""; ValueData: """{app}\Wazzapp.exe"" --depth 0 -- ""%1"""
Root: HKCU; Subkey: "Software\Classes\Drive\shell\Wazzapp\shell\2_Subfolders"; ValueType: string; ValueName: "MUIVerb"; ValueData: "Fix images including subfolders"
Root: HKCU; Subkey: "Software\Classes\Drive\shell\Wazzapp\shell\2_Subfolders\command"; ValueType: string; ValueName: ""; ValueData: """{app}\Wazzapp.exe"" -- ""%1"""

; Right-click INSIDE a folder or drive
Root: HKCU; Subkey: "Software\Classes\Directory\Background\shell\Wazzapp"; ValueType: string; ValueName: "MUIVerb"; ValueData: "Wazzapp"; Flags: deletekey uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\Directory\Background\shell\Wazzapp"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\Wazzapp.exe"""
Root: HKCU; Subkey: "Software\Classes\Directory\Background\shell\Wazzapp"; ValueType: string; ValueName: "SubCommands"; ValueData: ""
Root: HKCU; Subkey: "Software\Classes\Directory\Background\shell\Wazzapp\shell\1_ThisFolder"; ValueType: string; ValueName: "MUIVerb"; ValueData: "Fix images in this folder only"
Root: HKCU; Subkey: "Software\Classes\Directory\Background\shell\Wazzapp\shell\1_ThisFolder\command"; ValueType: string; ValueName: ""; ValueData: """{app}\Wazzapp.exe"" --depth 0 -- ""%V"""
Root: HKCU; Subkey: "Software\Classes\Directory\Background\shell\Wazzapp\shell\2_Subfolders"; ValueType: string; ValueName: "MUIVerb"; ValueData: "Fix images including subfolders"
Root: HKCU; Subkey: "Software\Classes\Directory\Background\shell\Wazzapp\shell\2_Subfolders\command"; ValueType: string; ValueName: ""; ValueData: """{app}\Wazzapp.exe"" -- ""%V"""

[InstallDelete]
; Send To shortcut name used by 1.0.x
Type: files; Name: "{usersendto}\Wazzapp (fix WhatsApp jpeg images for Photoshop).lnk"

[Icons]
Name: "{usersendto}\Wazzapp"; Filename: "{app}\Wazzapp.exe"; IconFilename: "{app}\Wazzapp.exe"; Comment: "Fix WhatsApp JPEG images for Photoshop"

[Code]
// 1.0.x installed for all users (Program Files, HKLM). This per-user setup doesn't see that
// install as a previous version, so it would stay next to the new one unless removed here.
const
  OldUninstallKey = 'Software\Microsoft\Windows\CurrentVersion\Uninstall\{5C6C9609-4F6D-467C-8B0B-02A4748007BA}_is1';

function FindOldUninstaller(var UninstallString: String): Boolean;
begin
  Result := RegQueryStringValue(HKLM64, OldUninstallKey, 'UninstallString', UninstallString) or
            RegQueryStringValue(HKLM32, OldUninstallKey, 'UninstallString', UninstallString);
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
var
  UninstallString: String;
  ErrorCode, Waited: Integer;
begin
  Result := '';
  if not FindOldUninstaller(UninstallString) then
    Exit;

  if not WizardSilent then
    MsgBox('An older version of Wazzapp, installed for all users, was found. It will be removed first.' + #13#10#13#10 +
           'Windows will ask for permission to do this.', mbInformation, MB_OK);

  // ShellExec, not Exec: the old uninstaller needs admin rights, and only ShellExec can show the UAC prompt.
  if ShellExec('', RemoveQuotes(UninstallString), '/VERYSILENT /SUPPRESSMSGBOXES /NORESTART', '',
               SW_SHOWNORMAL, ewWaitUntilTerminated, ErrorCode) then
  begin
    // The uninstaller may hand off to a copy of itself and return early.
    Waited := 0;
    while FindOldUninstaller(UninstallString) and (Waited < 30000) do
    begin
      Sleep(500);
      Waited := Waited + 500;
    end;
  end;

  if FindOldUninstaller(UninstallString) then
    Result := 'The older version of Wazzapp could not be removed.' + #13#10#13#10 +
              'Uninstall Wazzapp from Settings > Apps, then run this setup again.';
end;
