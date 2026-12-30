; Multi Audio Broadcast Installer Script
!include "MUI2.nsh"

Name "Multi Audio Broadcast"
OutFile "MultiAudioBroadcast_Installer.exe"
InstallDir "$PROGRAMFILES\MultiAudioBroadcast"
RequestExecutionLevel admin

!define MUI_ICON "installer_icon.ico"

!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH

Section "MainSection" SEC01
    SetOutPath "$INSTDIR"
    File "build\multi_audio_broadcast.exe"
    
    ; Create Start Menu shortcut
    CreateDirectory "$SMPROGRAMS\Multi Audio Broadcast"
    CreateShortCut "$SMPROGRAMS\Multi Audio Broadcast\Multi Audio Broadcast.lnk" "$INSTDIR\multi_audio_broadcast.exe"
    
    ; Create Desktop shortcut
    CreateShortCut "$DESKTOP\Multi Audio Broadcast.lnk" "$INSTDIR\multi_audio_broadcast.exe"
    
    ; Add to PATH (optional)
    WriteRegExpandStr HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "Path" "$INSTDIR;$%PATH%"
SectionEnd

Section "Uninstall"
    Delete "$INSTDIR\multi_audio_broadcast.exe"
    Delete "$SMPROGRAMS\Multi Audio Broadcast\Multi Audio Broadcast.lnk"
    Delete "$DESKTOP\Multi Audio Broadcast.lnk"
    RMDir "$SMPROGRAMS\Multi Audio Broadcast"
    RMDir "$INSTDIR"
SectionEnd