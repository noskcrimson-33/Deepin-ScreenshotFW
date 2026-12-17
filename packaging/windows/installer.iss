#define AppName "Deepin Screenshot"
#define AppVersion "4.0.0"
#define AppExeName "deepin-screenshot.exe"
#ifndef StageDir
  #define StageDir "..\..\dist\windows"
#endif

[Setup]
AppId={{4E6C9932-D3AE-46AB-B5C7-5E58010F5679}}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher=Deepin
DefaultDirName={localappdata}\Programs\Deepin Screenshot
DefaultGroupName={#AppName}
PrivilegesRequired=lowest
OutputBaseFilename=DeepinScreenshot-Setup-{#AppVersion}
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
SetupIconFile={#StageDir}\deepin-screenshot.ico
UninstallDisplayIcon={app}\{#AppExeName}
LicenseFile=..\..\LICENSE

[Tasks]
Name: "startup"; Description: "Iniciar con Windows y activar accesos rápidos"; GroupDescription: "Accesos rápidos:"; Flags: checkedonce

[Files]
Source: "{#StageDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\Deepin Screenshot"; Filename: "{app}\{#AppExeName}"
Name: "{userstartup}\Deepin Screenshot"; Filename: "{app}\{#AppExeName}"; Parameters: "--listen-hotkey"; Tasks: startup

[Run]
Filename: "{app}\{#AppExeName}"; Parameters: "--listen-hotkey"; Description: "Iniciar los accesos rápidos ahora"; Flags: postinstall nowait skipifsilent

[UninstallRun]
Filename: "{sys}\taskkill.exe"; Parameters: "/IM {#AppExeName} /F"; Flags: runhidden; RunOnceId: "StopDeepinScreenshotHotkey"
