; Native Windows Installer for yuukii (Inno Setup 6.7+)
; Styled strictly from docs/brand/BRAND.md and theme.blood OPTION_B ("yuukii"):
;   Ink    #101114  -> BGR $00141110
;   Panel  #181A1F  -> BGR $001F1A18
;   Snow   #E8E9ED  -> BGR $00EDE9E8
;   Frost  #9A9FAA  -> BGR $00AA9F9A
;   Flake  #7AA2F7  -> BGR $00F7A27A
; Build via: installer\windows\build_installer.ps1

#ifndef AppVersion
  #define AppVersion "0.1.6.1"
#endif

#define AppName "yuukii"
#define AppPublisher "yuukii"
#define AppURL "https://github.com/yuukiii1/YUUKII-TERM"
#define AppExeName "yuukii.exe"
#define DistDir "..\..\dist\yuukii"
#define BrandIcon "..\..\docs\brand\yuukii.ico"

[Setup]
AppId={{8D6E4A1C-9B2F-4E7A-A1C5-3F9D0B7E2A41}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion}
AppPublisher={#AppPublisher}
AppPublisherURL={#AppURL}
AppSupportURL={#AppURL}
AppUpdatesURL={#AppURL}
DefaultDirName={autopf}\{#AppName}
DefaultGroupName={#AppName}
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=..\..\dist
OutputBaseFilename=yuukii-{#AppVersion}-setup-win64
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern dark
WizardImageFile=wizard-sidebar.bmp
WizardSmallImageFile=wizard-small.bmp
WizardImageStretch=no
DisableProgramGroupPage=yes
UninstallDisplayIcon={app}\{#AppExeName}
#if FileExists(BrandIcon)
SetupIconFile={#BrandIcon}
#endif

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Messages]
SetupWindowTitle=%1 setup
WelcomeLabel1=yuukii {#AppVersion}
WelcomeLabel2=snow settles. the work stays.%n%na quiet terminal for busy agents.%n%ninstalls per-user with no admin prompt.%nsettings stay in %%APPDATA%%\yuukii.
ButtonNext=next >
ButtonBack=< back
ButtonInstall=install
ButtonCancel=cancel
ButtonFinish=finish
FinishedHeadingLabel=yuukii is ready
FinishedLabelNoIcons=yuukii {#AppVersion} is installed.%n%nsettings live in %%APPDATA%%\yuukii.
FinishedLabel=yuukii {#AppVersion} is installed.%n%nsettings live in %%APPDATA%%\yuukii.
ClickFinish=press finish to exit setup.

[Tasks]
Name: "desktopicon"; Description: "create a desktop shortcut"; GroupDescription: "shortcuts:"
Name: "addtopath"; Description: "add yuukii to PATH (run yuukii from any terminal)"; GroupDescription: "integration:"

[Files]
Source: "{#DistDir}\yuukii.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#DistDir}\vcruntime140.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#DistDir}\README.txt"; DestDir: "{app}"; Flags: ignoreversion isreadme

[Icons]
Name: "{group}\{#AppName}"; Filename: "{app}\{#AppExeName}"
Name: "{group}\uninstall {#AppName}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\{#AppName}"; Filename: "{app}\{#AppExeName}"; Tasks: desktopicon

[Registry]
; Per-user PATH addition (no admin rights required)
Root: HKCU; Subkey: "Environment"; ValueType: expandsz; ValueName: "Path"; ValueData: "{olddata};{app}"; Check: NeedsAddPath(ExpandConstant('{app}')); Tasks: addtopath

[Run]
Filename: "{app}\{#AppExeName}"; Description: "launch yuukii"; Flags: nowait postinstall skipifsilent

[Code]
const
  YK_INK   = $00141110;  // #101114
  YK_PANEL = $001F1A18;  // #181A1F
  YK_SNOW  = $00EDE9E8;  // #E8E9ED
  YK_FROST = $00AA9F9A;  // #9A9FAA
  YK_FLAKE = $00F7A27A;  // #7AA2F7

procedure InitializeWizard;
begin
  // Match Yuukii's exact Ink / Panel / Snow / Frost / Flake palette and Cascadia Mono type
  WizardForm.Color := YK_PANEL;
  WizardForm.Font.Name := 'Cascadia Mono';
  WizardForm.Font.Color := YK_SNOW;

  WizardForm.MainPanel.Color := YK_PANEL;
  WizardForm.WelcomePage.Color := YK_INK;
  WizardForm.FinishedPage.Color := YK_INK;
  WizardForm.InnerPage.Color := YK_INK;

  WizardForm.WelcomeLabel1.Font.Name := 'Cascadia Mono';
  WizardForm.WelcomeLabel1.Font.Color := YK_SNOW;
  WizardForm.WelcomeLabel1.Font.Style := [fsBold];
  WizardForm.WelcomeLabel2.Font.Name := 'Cascadia Mono';
  WizardForm.WelcomeLabel2.Font.Color := YK_FROST;

  WizardForm.FinishedHeadingLabel.Font.Name := 'Cascadia Mono';
  WizardForm.FinishedHeadingLabel.Font.Color := YK_FLAKE;
  WizardForm.FinishedHeadingLabel.Font.Style := [fsBold];
  WizardForm.FinishedLabel.Font.Name := 'Cascadia Mono';
  WizardForm.FinishedLabel.Font.Color := YK_FROST;

  WizardForm.PageNameLabel.Font.Name := 'Cascadia Mono';
  WizardForm.PageNameLabel.Font.Color := YK_SNOW;
  WizardForm.PageDescriptionLabel.Font.Name := 'Cascadia Mono';
  WizardForm.PageDescriptionLabel.Font.Color := YK_FROST;

  WizardForm.DirEdit.Color := YK_PANEL;
  WizardForm.DirEdit.Font.Name := 'Cascadia Mono';
  WizardForm.DirEdit.Font.Color := YK_SNOW;
  WizardForm.ReadyMemo.Color := YK_PANEL;
  WizardForm.ReadyMemo.Font.Name := 'Cascadia Mono';
  WizardForm.ReadyMemo.Font.Color := YK_SNOW;
end;

function NeedsAddPath(Param: string): boolean;
var
  OrigPath: string;
begin
  if not RegQueryStringValue(HKEY_CURRENT_USER, 'Environment', 'Path', OrigPath) then
  begin
    Result := True;
    exit;
  end;
  Result := Pos(';' + UpperCase(Param) + ';', ';' + UpperCase(OrigPath) + ';') = 0;
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
var
  OrigPath, Target, NewPath: string;
  P: Integer;
begin
  if CurUninstallStep = usPostUninstall then
  begin
    if RegQueryStringValue(HKEY_CURRENT_USER, 'Environment', 'Path', OrigPath) then
    begin
      Target := ExpandConstant('{app}');
      NewPath := OrigPath;
      P := Pos(';' + UpperCase(Target), UpperCase(NewPath));
      if P > 0 then
        Delete(NewPath, P, Length(Target) + 1)
      else if Pos(UpperCase(Target) + ';', UpperCase(NewPath)) = 1 then
        Delete(NewPath, 1, Length(Target) + 1);
      if NewPath <> OrigPath then
        RegWriteExpandStringValue(HKEY_CURRENT_USER, 'Environment', 'Path', NewPath);
    end;
  end;
end;
