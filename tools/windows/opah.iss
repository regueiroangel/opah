; Windows installer for Opah. It needs no administrator rights.
; Build with: iscc /DMyAppVersion=0.1.0 tools\windows\opah.iss

#ifndef MyAppVersion
  #define MyAppVersion "0.1.0"
#endif

#define MyAppName "Opah"
#define MyAppURL "https://github.com/regueiroangel/opah"

[Setup]
AppId={{5821fbb4-56da-4653-96fa-5c02622c2246}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppVerName={#MyAppName} {#MyAppVersion}
AppPublisher=regueiroangel
AppPublisherURL={#MyAppURL}
AppSupportURL={#MyAppURL}/issues
AppUpdatesURL={#MyAppURL}/releases
DefaultDirName={localappdata}\Programs\{#MyAppName}
DefaultGroupName={#MyAppName}
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=..\..\dist
OutputBaseFilename=opah-windows-x86_64-setup
SetupIconFile=..\..\assets\opah.ico
UninstallDisplayIcon={app}\opah.ico
UninstallDisplayName={#MyAppName}
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
ChangesEnvironment=yes
LicenseFile=..\..\LICENSE

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "spanish"; MessagesFile: "compiler:Languages\Spanish.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; Flags: unchecked

[Files]
Source: "..\..\program\opah\*"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\..\assets\opah.ico"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{group}\Opah"; Filename: "{app}\opah.exe"; IconFilename: "{app}\opah.ico"
Name: "{userdesktop}\Opah"; Filename: "{app}\opah.exe"; IconFilename: "{app}\opah.ico"; Tasks: desktopicon

[Run]
Filename: "{app}\opah.exe"; Description: "Open Opah"; Flags: nowait postinstall skipifsilent

[Registry]
Root: HKCU; Subkey: "Environment"; ValueType: expandsz; ValueName: "Path"; ValueData: "{olddata};{app}"; Check: NeedsAddPath(ExpandConstant('{app}'))

[Code]
function NeedsAddPath(Dir: string): Boolean;
var
  Current: string;
begin
  if not RegQueryStringValue(HKCU, 'Environment', 'Path', Current) then
  begin
    Result := True;
    exit;
  end;
  Result := Pos(';' + Uppercase(Dir) + ';', ';' + Uppercase(Current) + ';') = 0;
end;

procedure RemoveFromPath(Dir: string);
var
  Current, Rest, Item, Updated: string;
  Found: Boolean;
begin
  if not RegQueryStringValue(HKCU, 'Environment', 'Path', Current) then
    exit;
  Updated := '';
  Found := False;
  Rest := Current;
  while Rest <> '' do
  begin
    if Pos(';', Rest) > 0 then
    begin
      Item := Copy(Rest, 1, Pos(';', Rest) - 1);
      Delete(Rest, 1, Pos(';', Rest));
    end
    else
    begin
      Item := Rest;
      Rest := '';
    end;
    if (Item <> '') and (Uppercase(Item) = Uppercase(Dir)) then
      Found := True
    else if Item <> '' then
    begin
      if Updated <> '' then
        Updated := Updated + ';';
      Updated := Updated + Item;
    end;
  end;
  if Found then
  begin
    if Updated = '' then
      RegDeleteValue(HKCU, 'Environment', 'Path')
    else
      RegWriteExpandStringValue(HKCU, 'Environment', 'Path', Updated);
  end;
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
begin
  if CurUninstallStep = usPostUninstall then
    RemoveFromPath(ExpandConstant('{app}'));
end;
