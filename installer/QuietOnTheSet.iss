; Inno Setup script, built by the CI workflow (see .github/workflows/build.yml)
[Setup]
AppId={{DF9F6109-932D-45B5-804F-FF79C3C7BBFD}
AppName=Quiet On The Set
AppVersion=0.1.0
AppPublisher=uFx
DefaultDirName={autopf}\Quiet On The Set
DisableProgramGroupPage=yes
SourceDir=..
OutputDir=installer\Output
OutputBaseFilename=QuietOnTheSet-Setup
Compression=lzma2
SolidCompression=yes
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
PrivilegesRequired=admin

[Types]
Name: "full"; Description: "Full installation"
Name: "custom"; Description: "Custom installation"; Flags: iscustom

[Components]
Name: "vst3"; Description: "VST3 plugin"; Types: full custom; Flags: fixed
Name: "standalone"; Description: "Standalone application"; Types: full

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut for the standalone app"; Components: standalone

[Files]
Source: "dist\VST3\Quiet On The Set.vst3\*"; DestDir: "{commoncf64}\VST3\Quiet On The Set.vst3"; Flags: recursesubdirs createallsubdirs ignoreversion; Components: vst3
Source: "dist\Standalone\Quiet On The Set.exe"; DestDir: "{app}"; Flags: ignoreversion skipifsourcedoesntexist; Components: standalone

[Icons]
Name: "{autoprograms}\Quiet On The Set"; Filename: "{app}\Quiet On The Set.exe"; Components: standalone
Name: "{autodesktop}\Quiet On The Set"; Filename: "{app}\Quiet On The Set.exe"; Components: standalone; Tasks: desktopicon
