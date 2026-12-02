#define MyAppName "Master Automation"
#define MyAppVersion "1.0.0"
#define MyAppPublisher "MasterAutomation"
#define MyAppExeName "Master Automation.exe"

[Setup]
AppId={{8E4A9D3C-4B2F-4F7A-9C1E-7A82D5F3019A}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
DisableWelcomePage=no
DefaultGroupName={#MyAppName}
DisableProgramGroupPage=yes
OutputDir=..\dist_installer
OutputBaseFilename=MasterAutomation_Setup_v{#MyAppVersion}
Compression=lzma2/ultra64
SolidCompression=yes
WizardStyle=modern
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
UninstallDisplayName={#MyAppName} VST3
SetupLogging=yes

[Languages]
Name: "spanish"; MessagesFile: "compiler:Languages\Spanish.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[Types]
Name: "full"; Description: "Instalación completa (VST3 + Standalone)"
Name: "vst3only"; Description: "Solo Plugin VST3 (FL Studio / DAWs)"
Name: "custom"; Description: "Instalación personalizada"; Flags: iscustom

[Components]
Name: "vst3"; Description: "Plugin VST3 (64-bit -> Common Files\VST3)"; Types: full vst3only custom; Flags: fixed
Name: "standalone"; Description: "Aplicación Standalone (.exe)"; Types: full

[Files]
; VST3 bundle (obligatorio para FL Studio)
Source: "..\build\MasterAutomation_artefacts\Release\VST3\Master Automation.vst3\*"; DestDir: "{commoncf64}\VST3\Master Automation.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs

; Standalone (opcional)
Source: "..\build\MasterAutomation_artefacts\Release\Standalone\Master Automation.exe"; DestDir: "{autopf}\Master Automation"; Components: standalone; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\{#MyAppName}"; Filename: "{autopf}\Master Automation\{#MyAppExeName}"; Components: standalone

[Code]
function IsWebView2Installed(): Boolean;
var
  Version: String;
begin
  Result := RegQueryStringValue(HKLM, 'SOFTWARE\WOW6432Node\Microsoft\EdgeUpdate\Clients\{F3017226-FE2A-4295-8BDF-00C3A9A7E4C5}', 'pv', Version)
         or RegQueryStringValue(HKCU, 'Software\Microsoft\EdgeUpdate\Clients\{F3017226-FE2A-4295-8BDF-00C3A9A7E4C5}', 'pv', Version);
end;

procedure CurStepChanged(CurStep: TSetupStep);
var
  ResultCode: Integer;
  PsCmd: String;
begin
  if (CurStep = ssPostInstall) and (not IsWebView2Installed()) then
  begin
    PsCmd := '-NoProfile -ExecutionPolicy Bypass -Command "Invoke-WebRequest -Uri ''https://go.microsoft.com/fwlink/p/?LinkId=2124703'' -OutFile ''$env:TEMP\MicrosoftEdgeWebview2Setup.exe''; Start-Process -FilePath ''$env:TEMP\MicrosoftEdgeWebview2Setup.exe'' -ArgumentList ''/silent /install'' -Wait"';
    Exec('powershell.exe', PsCmd, '', SW_HIDE, ewWaitUntilTerminated, ResultCode);
  end;
end;
