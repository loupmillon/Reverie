; Installateur Windows (Inno Setup 6). Compilé par GitHub Actions :
;   iscc /DAppVersion=1.2.0 /DBundle=chemin\Reverie.vst3 installer\Reverie.iss
#ifndef AppVersion
  #error AppVersion manquant
#endif
#ifndef Bundle
  #error Bundle manquant
#endif

[Setup]
; Ne jamais changer AppId : c'est ce qui permet à une version d'en remplacer une autre.
AppId={{6B0E2C5A-3F0B-4B57-9B1D-52C7A1E0D9F4}
AppName=Reverie
AppVersion={#AppVersion}
AppPublisher=lumaa
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
DisableProgramGroupPage=yes
DisableReadyPage=yes
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
UninstallFilesDir={commonpf64}\lumaa\Reverie
UninstallDisplayName=Reverie (VST3)
CloseApplications=yes
SolidCompression=yes
OutputDir=..\dist
OutputBaseFilename=Reverie-{#AppVersion}-Setup

[Languages]
Name: "fr"; MessagesFile: "compiler:Languages\French.isl"

[InstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\Reverie.vst3"

[Files]
Source: "{#Bundle}\*"; DestDir: "{commoncf64}\VST3\Reverie.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs

[UninstallDelete]
Type: dirifempty; Name: "{commoncf64}\VST3\Reverie.vst3"
