#define AppVersion "0.6.0-alpha"
#define AppNumericVersion "0.6.0.609"
#ifndef Stage
  #define Stage "..\build\installer-stage"
#endif

[Setup]
AppId={{7BBDD913-F06B-47DC-9F60-C167E33D348C}
AppName=Pluto
AppVersion={#AppVersion}
AppVerName=Pluto Alpha 0.6.0 · 609
AppPublisher=Karsei
VersionInfoCompany=Karsei
VersionInfoVersion={#AppNumericVersion}
VersionInfoDescription=Pluto Alpha Installer
DefaultDirName={localappdata}\Programs\Pluto
DefaultGroupName=Pluto
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible and not arm64
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.22000
OutputDir=..\dist
OutputBaseFilename=Pluto-0.6.0-alpha-win64-Setup
SetupIconFile=..\assets\pluto-realistic.ico
UninstallDisplayIcon={app}\Pluto.exe
UninstallDisplayName=Pluto Alpha
WizardStyle=modern dark
WizardSizePercent=110
WizardImageStretch=yes
WizardImageBackColor=$14100E
LicenseFile=..\LICENSE.txt
InfoBeforeFile=README-PLUTO.txt
Compression=lzma2/normal
SolidCompression=yes
AppMutex=Local\Pluto.Alpha.Installed
CloseApplications=no
RestartApplications=no
ChangesAssociations=yes
DisableWelcomePage=no
DisableDirPage=no
SetupLogging=yes

[Languages]
Name: "russian"; MessagesFile: "compiler:Languages\Russian.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[CustomMessages]
russian.DesktopShortcut=Создать ярлык на рабочем столе
english.DesktopShortcut=Create a desktop shortcut
russian.ProjectAssociation=Добавить Pluto в «Открыть с помощью» для проектов .pluto
english.ProjectAssociation=Add Pluto to Open with for .pluto projects
russian.ReadmeShortcut=Инструкция для альфа-тестера
english.ReadmeShortcut=Alpha tester guide
russian.SourceShortcut=Исходники и лицензии
english.SourceShortcut=Sources and licenses
russian.UninstallShortcut=Удалить Pluto
english.UninstallShortcut=Uninstall Pluto
russian.DataPreserved=Твои проекты и настройки сохраняются при удалении программы.
english.DataPreserved=Uninstalling preserves your projects and settings.
russian.OlderInstaller=Установлена более новая версия Pluto. Используйте установщик этой версии или более новой.
english.OlderInstaller=A newer version of Pluto is installed. Use that version's installer or a newer one.
russian.FullInstall=Pluto + локальный движок Nova Stems
english.FullInstall=Pluto + local Stem Engine
russian.CustomInstall=Выборочная установка
english.CustomInstall=Custom installation
russian.StemEngine=Nova Stems / CPU-движок и модели на 4 и 6 стемов
english.StemEngine=Nova Stems / local CPU engine + 4 and 6 stem models

[Tasks]
Name: "desktopicon"; Description: "{cm:DesktopShortcut}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked
Name: "fileassoc"; Description: "{cm:ProjectAssociation}"; Flags: checkedonce

[Types]
Name: "full"; Description: "{cm:FullInstall}"
Name: "custom"; Description: "{cm:CustomInstall}"; Flags: iscustom

[Components]
Name: "core"; Description: "Pluto"; Types: full custom; Flags: fixed
Name: "stems"; Description: "{cm:StemEngine}"; Types: full

[Files]
Source: "{#Stage}\Pluto.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#Stage}\Pluto.installed"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#Stage}\README-PLUTO.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#Stage}\Collect-DefenderReport.ps1"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#Stage}\LICENSE.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#Stage}\THIRD_PARTY_NOTICES.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#Stage}\manifest.json"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#Stage}\tools\ffmpeg\*"; DestDir: "{app}\tools\ffmpeg"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#Stage}\tools\stems\python\*"; DestDir: "{app}\tools\stems\python"; Excludes: "Lib\site-packages,Lib\site-packages\*"; Components: core; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#Stage}\tools\stems\python\Lib\site-packages\*"; DestDir: "{app}\tools\stems\python\Lib\site-packages"; Components: stems; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#Stage}\tools\stems\*"; DestDir: "{app}\tools\stems"; Excludes: "python,python\*"; Components: stems; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#Stage}\tools\project-import\*"; DestDir: "{app}\tools\project-import"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#Stage}\licenses\*"; DestDir: "{app}\licenses"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#Stage}\docs\*"; DestDir: "{app}\docs"; Flags: ignoreversion
Source: "{#Stage}\Sources\*"; DestDir: "{app}\Sources"; Flags: ignoreversion

[Icons]
Name: "{group}\Pluto"; Filename: "{app}\Pluto.exe"; WorkingDir: "{app}"
Name: "{group}\{cm:ReadmeShortcut}"; Filename: "{app}\README-PLUTO.txt"
Name: "{group}\{cm:SourceShortcut}"; Filename: "{app}\Sources"
Name: "{group}\{cm:UninstallShortcut}"; Filename: "{uninstallexe}"
Name: "{userdesktop}\Pluto"; Filename: "{app}\Pluto.exe"; WorkingDir: "{app}"; Tasks: desktopicon

[Registry]
Root: HKCU; Subkey: "Software\Classes\Pluto.Project"; ValueType: string; ValueData: "Pluto Project"; Flags: uninsdeletekey; Tasks: fileassoc
Root: HKCU; Subkey: "Software\Classes\Pluto.Project\DefaultIcon"; ValueType: string; ValueData: """{app}\Pluto.exe"",0"; Tasks: fileassoc
Root: HKCU; Subkey: "Software\Classes\Pluto.Project\shell\open\command"; ValueType: string; ValueData: """{app}\Pluto.exe"" ""%1"""; Tasks: fileassoc
Root: HKCU; Subkey: "Software\Classes\.pluto\OpenWithProgids"; ValueType: string; ValueName: "Pluto.Project"; ValueData: ""; Flags: uninsdeletevalue uninsdeletekeyifempty; Tasks: fileassoc

[Run]
Filename: "{app}\Pluto.exe"; Description: "{cm:LaunchProgram,Pluto}"; Flags: nowait postinstall skipifsilent

[Code]
function PrepareToInstall(var NeedsRestart: Boolean): String;
var MS, LS: Cardinal;
begin
  Result := '';
  if FileExists(ExpandConstant('{app}\build.ps1')) or DirExists(ExpandConstant('{app}\src')) then begin
    Result := 'Choose a separate installation folder, outside the development project.';
    exit;
  end;
  if GetVersionNumbers(ExpandConstant('{app}\Pluto.exe'), MS, LS) then
    if (MS > 6) or ((MS = 6) and (LS > 609)) then
      Result := ExpandConstant('{cm:OlderInstaller}');
end;

procedure InitializeUninstallProgressForm();
begin
  UninstallProgressForm.StatusLabel.Caption := ExpandConstant('{cm:DataPreserved}');
end;
