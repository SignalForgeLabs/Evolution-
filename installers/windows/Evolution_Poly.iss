#define MyAppName      "Evolution Poly"
#define MyAppVersion   "1.0.0"
#define MyAppPublisher "Signal Forge Audio Labs"
#define MyAppURL       "https://sfalabs.digital"
#define MyAppExeName   "Evolution Poly.exe"
#define BuildDir       "..\..\build\EvolutionPoly_artefacts\Release"

[Setup]
AppId={{8E4C7A21-5F3B-4B9E-9A1D-2C6F8E7B4A01}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
DefaultDirName={autopf}\Signal Forge Audio Labs\Evolution Poly
DefaultGroupName=Signal Forge Audio Labs
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=..\..\dist\windows
OutputBaseFilename=Evolution_Poly_v{#MyAppVersion}_Win64_Setup
SetupIconFile=..\..\assets\icons\evolution_poly.ico
UninstallDisplayIcon={app}\{#MyAppExeName}
Compression=lzma2/ultra64
SolidCompression=yes
WizardStyle=modern
PrivilegesRequired=admin

[Types]
Name: "full";    Description: "Full installation (VST3 + Standalone)"
Name: "custom";  Description: "Custom installation"; Flags: iscustom

[Components]
Name: "vst3";       Description: "VST3 Plugin (64-bit)";  Types: full custom
Name: "standalone"; Description: "Standalone Application"; Types: full custom

[Tasks]
Name: "desktopicon"; Description: "Create a &Desktop shortcut"; GroupDescription: "Additional icons:"; Components: standalone

[Files]
Source: "{#BuildDir}\VST3\Evolution Poly.vst3\*"; DestDir: "{commoncf64}\VST3\Evolution Poly.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: vst3
Source: "{#BuildDir}\Standalone\{#MyAppExeName}"; DestDir: "{app}"; Flags: ignoreversion; Components: standalone
Source: "..\..\assets\icons\evolution_poly.ico"; DestDir: "{app}"; Flags: ignoreversion; Components: standalone

[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; IconFilename: "{app}\evolution_poly.ico"; Components: standalone
Name: "{group}\Uninstall {#MyAppName}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; IconFilename: "{app}\evolution_poly.ico"; Tasks: desktopicon

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\Evolution Poly.vst3"
Type: dirifempty;     Name: "{app}"
Type: dirifempty;     Name: "{autopf}\Signal Forge Audio Labs"
