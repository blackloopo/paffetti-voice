; Paffetti Voice - Windows installer (Inno Setup 6)

#define AppVersion "0.6.0"

[Setup]
AppId={{6C1E9E4B-3F5A-4E0B-9A77-5F01CE000001}
AppName=Paffetti Voice
AppVersion={#AppVersion}
AppPublisher=Black Loops
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
DisableProgramGroupPage=yes
DisableReadyPage=no
OutputDir=Output
OutputBaseFilename=PaffettiVoice-{#AppVersion}-Windows-Setup
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
UninstallFilesDir={commonappdata}\Black Loops\Paffetti Voice
UninstallDisplayName=Paffetti Voice (VST3)
WizardStyle=modern
Compression=lzma2
SolidCompression=yes
InfoBeforeFile=LEGGIMI-Windows.txt

[Languages]
Name: "it"; MessagesFile: "compiler:Languages\Italian.isl"
Name: "en"; MessagesFile: "compiler:Default.isl"

[Files]
Source: "..\build\PaffettiVoice_artefacts\Release\VST3\Paffetti Voice.vst3\*"; DestDir: "{commoncf64}\VST3\Paffetti Voice.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\Paffetti Voice.vst3"
