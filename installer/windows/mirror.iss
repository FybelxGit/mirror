; Inno Setup script for Mirror (Windows, 64-bit).  iscc /DAppVersion=0.1.0 /DDist=<abs path to dist> installer\windows\mirror.iss
[Setup]
AppId={{3F7A92C4-51E8-4D06-B9A3-8C14D6E07B25}
AppName=Mirror
AppVersion={#AppVersion}
AppPublisher=Fybel Audio
DefaultDirName={commonpf64}\Fybel Audio\Mirror
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputBaseFilename=Mirror-{#AppVersion}-Windows-Setup
OutputDir={#Dist}\..\installer-out
Compression=lzma2/ultra64
SolidCompression=yes
WizardStyle=modern
SetupIconFile=mirror.ico
WizardImageFile=welcome.bmp
WizardSmallImageFile=header.bmp
CloseApplications=yes
[Languages]
Name: "en"; MessagesFile: "compiler:Default.isl"
Name: "de"; MessagesFile: "compiler:Languages\German.isl"
[Types]
Name: "full"; Description: "Full installation"
Name: "custom"; Description: "Custom installation"; Flags: iscustom
[Components]
Name: "vst3"; Description: "VST3 (FL Studio, Ableton Live, Cubase ...)"; Types: full custom
Name: "clap"; Description: "CLAP (Bitwig, Reaper, FL Studio 2024+ ...)"; Types: full
[Files]
Source: "{#Dist}\VST3\Mirror.vst3\*"; DestDir: "{commoncf64}\VST3\Mirror.vst3"; Components: vst3; Flags: recursesubdirs createallsubdirs ignoreversion
Source: "{#Dist}\CLAP\Mirror.clap"; DestDir: "{commoncf64}\CLAP"; Components: clap; Flags: ignoreversion
