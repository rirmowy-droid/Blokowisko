; Blokowisko - instalator Windows (Inno Setup 6)
#define AppName "Blokowisko"
#define AppVer GetEnv("APPVER")
#if AppVer == ""
  #define AppVer "0.1.0"
#endif
#define Art "..\build\Blokowisko_artefacts\Release"

[Setup]
AppId={{4E2B8D61-3C7A-4F19-9B0E-6A5D2C8F1B47}
AppName={#AppName}
AppVersion={#AppVer}
AppPublisher=rirmowy-droid
DefaultDirName={autopf}\Blokowisko
DisableDirPage=yes
UsePreviousAppDir=no
DisableProgramGroupPage=yes
UninstallDisplayName={#AppName}
UninstallDisplayIcon={app}\Blokowisko.exe
OutputDir=..\dist
OutputBaseFilename=Blokowisko-Setup
Compression=lzma2
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
UsedUserAreasWarning=no
WizardStyle=modern

[Languages]
Name: "polish"; MessagesFile: "compiler:Languages\Polish.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "Skrót na pulpicie do Blokowisko (bez DAW)"; Flags: unchecked

[Files]
Source: "{#Art}\VST3\Blokowisko.vst3\*"; DestDir: "{commoncf64}\VST3\Blokowisko.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#Art}\Standalone\Blokowisko.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\Resources\MIDI\*.mid"; DestDir: "{userdocs}\Blokowisko MIDI"; Flags: ignoreversion
Source: "..\THIRD_PARTY_NOTICES.txt"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\Blokowisko (bez DAW)"; Filename: "{app}\Blokowisko.exe"
Name: "{autodesktop}\Blokowisko"; Filename: "{app}\Blokowisko.exe"; Tasks: desktopicon

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\Blokowisko.vst3"

[Messages]
polish.FinishedLabel=Zainstalowano Blokowisko (VST3), aplikację Blokowisko (bez DAW) w menu Start i rytmy MIDI w Dokumenty\Blokowisko MIDI. W programie muzycznym uruchom ponowne skanowanie wtyczek.
