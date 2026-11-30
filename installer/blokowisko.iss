; Blokowisko - instalator Windows (Inno Setup 6)
#define AppName "Blokowisko"
#define AppVer GetEnv("APPVER")
#if AppVer == ""
  #define AppVer "0.1.0"
#endif
#define Art "..\build\Blokowisko_artefacts\Release"
#define ArtFx "..\build\BlokowiskoFX_artefacts\Release"
#define ArtSy "..\build\BlokowiskoSynth_artefacts\Release"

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
Source: "{#ArtFx}\VST3\Blokowisko FX.vst3\*"; DestDir: "{commoncf64}\VST3\Blokowisko FX.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#ArtFx}\Standalone\Blokowisko FX.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#ArtSy}\VST3\Blokowisko Synth.vst3\*"; DestDir: "{commoncf64}\VST3\Blokowisko Synth.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#ArtSy}\Standalone\Blokowisko Synth.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\Resources\MIDI_Akordy\*.mid"; DestDir: "{userdocs}\Blokowisko MIDI\Akordy (a-moll)"; Flags: ignoreversion
Source: "..\Resources\MIDI\*.mid"; DestDir: "{userdocs}\Blokowisko MIDI"; Flags: ignoreversion
Source: "..\THIRD_PARTY_NOTICES.txt"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\Blokowisko (bez DAW)"; Filename: "{app}\Blokowisko.exe"
Name: "{autoprograms}\Blokowisko FX (gitara bez DAW)"; Filename: "{app}\Blokowisko FX.exe"
Name: "{autoprograms}\Blokowisko Synth (bez DAW)"; Filename: "{app}\Blokowisko Synth.exe"
Name: "{autodesktop}\Blokowisko"; Filename: "{app}\Blokowisko.exe"; Tasks: desktopicon

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\Blokowisko.vst3"
Type: filesandordirs; Name: "{commoncf64}\VST3\Blokowisko FX.vst3"
Type: filesandordirs; Name: "{commoncf64}\VST3\Blokowisko Synth.vst3"

[Messages]
polish.FinishedLabel=Zainstalowano Blokowisko, Blokowisko FX i Blokowisko Synth (VST3), aplikacje bez DAW w menu Start i biblioteki MIDI w Dokumenty\Blokowisko MIDI. W programie muzycznym uruchom ponowne skanowanie wtyczek.
