; Lumen installer (NSIS 3). Builds on Windows (CI) or Linux (apt install nsis):
;   makensis -DVERSION=0.10.53 -DSRCDIR=path\to\Lumen -DOUTFILE=Lumen-setup.exe installer/lumen.nsi
; SRCDIR is the packaged folder (lumen.exe, DLLs, effects, examples, docs).
; Lumen's automatic update runs it as "setup.exe /S /UPDATE": silent, waiting
; for Lumen to close, keeping the shortcut and file choices of the first
; install, and opening Lumen again at the end.

Unicode true
!include "MUI2.nsh"
!include "x64.nsh"
!include "LogicLib.nsh"
!include "FileFunc.nsh"

!ifndef VERSION
  !define VERSION "0.0.0"
!endif
!ifndef SRCDIR
  !define SRCDIR "..\dist\Lumen"
!endif
!ifndef OUTFILE
  !define OUTFILE "Lumen-${VERSION}-setup.exe"
!endif

!define APP "Lumen"
Var UpdateMode ; 1 when started by Lumen's automatic update
!define UNINST_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\Lumen"

Name "${APP} ${VERSION}"
OutFile "${OUTFILE}"
InstallDir "$PROGRAMFILES64\${APP}"
; The folder of a previous install is read in .onInit, in the 64-bit registry
; view it was written to (InstallDirRegKey reads the 32-bit one, so a custom
; folder was forgotten and a second copy went to Program Files).
RequestExecutionLevel admin
SetCompressor /SOLID lzma
BrandingText "Lumen ${VERSION}"

!define MUI_ICON "..\assets\lumen.ico"
!define MUI_UNICON "..\assets\lumen.ico"
!define MUI_ABORTWARNING
; Started through Explorer: not as administrator (an elevated Lumen cannot take
; files dragged from Explorer).
!define MUI_FINISHPAGE_RUN
!define MUI_FINISHPAGE_RUN_FUNCTION LaunchLumen

!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "PortugueseBR"
!insertmacro MUI_LANGUAGE "English"

LangString SecDesktop ${LANG_PORTUGUESEBR} "Atalho na área de trabalho"
LangString SecDesktop ${LANG_ENGLISH} "Desktop shortcut"
LangString SecAssoc ${LANG_PORTUGUESEBR} "Abrir arquivos .lumen com o Lumen"
LangString SecAssoc ${LANG_ENGLISH} "Open .lumen files with Lumen"
LangString Need64 ${LANG_PORTUGUESEBR} "O Lumen precisa do Windows 64 bits."
LangString Need64 ${LANG_ENGLISH} "Lumen requires 64-bit Windows."
LangString ProjectType ${LANG_PORTUGUESEBR} "Projeto Lumen"
LangString ProjectType ${LANG_ENGLISH} "Lumen project"
LangString StillRunning ${LANG_PORTUGUESEBR} "O Lumen está aberto, e o Windows não deixa trocar os arquivos de um programa em uso.$\r$\n$\r$\nSalve o projeto, feche o Lumen (e o console de diagnóstico, se estiver aberto) e clique em Repetir."
LangString StillRunning ${LANG_ENGLISH} "Lumen is open, and Windows does not let the files of a running program be replaced.$\r$\n$\r$\nSave your project, close Lumen (and the diagnostic console, if open) and click Retry."

; A running Lumen locks its DLLs ("Erro ao abrir o arquivo pra gravação:
; avcodec-62.dll"), so installing or uninstalling waits until it is closed.
!macro WAIT_LUMEN_CLOSED un
; Windows refuses write access to the image of a running program, which needs
; no process list (tasklist output is localized). FileOpen "a" would create a
; missing file, hence IfFileExists.
Function ${un}WaitLumenClosed
  check:
  StrCpy $1 "$INSTDIR\lumen.exe"
  Call ${un}LumenFileBusy
  StrCmp $0 1 busy
  StrCpy $1 "$INSTDIR\lumen-console.exe"
  Call ${un}LumenFileBusy
  StrCmp $0 1 busy
  Return
  busy:
  ; An update: Lumen is closing by itself; give it up to a minute.
  ${If} $UpdateMode == 1
    IntOp $3 $3 + 1
    ${If} $3 < 120
      Sleep 500
      Goto check
    ${EndIf}
  ${EndIf}
  MessageBox MB_RETRYCANCEL|MB_ICONEXCLAMATION $(StillRunning) IDRETRY check
  Abort
FunctionEnd

; $0 = 1 when the file $1 exists and cannot be opened for writing.
Function ${un}LumenFileBusy
  StrCpy $0 0
  IfFileExists $1 0 free
  ClearErrors
  FileOpen $2 $1 a
  IfErrors 0 +3
    StrCpy $0 1
    Return
  FileClose $2
  free:
FunctionEnd
!macroend
!insertmacro WAIT_LUMEN_CLOSED ""
!insertmacro WAIT_LUMEN_CLOSED "un."

Function .onInit
  ${IfNot} ${RunningX64}
    MessageBox MB_ICONSTOP $(Need64)
    Abort
  ${EndIf}
  SetRegView 64
  SetShellVarContext all ; shortcuts for every user of the machine
  ReadRegStr $0 HKLM "Software\${APP}" "InstallDir"
  StrCmp $0 "" +2
    StrCpy $INSTDIR $0
  StrCpy $UpdateMode 0
  StrCpy $3 0
  ${GetParameters} $R0
  ClearErrors
  ${GetOptions} $R0 "/UPDATE" $R1
  ${IfNot} ${Errors}
    StrCpy $UpdateMode 1
  ${EndIf}
  !insertmacro MUI_LANGDLL_DISPLAY
FunctionEnd

; After an automatic update: Lumen again, as the user (not as administrator),
; and it reopens the project it had (see App::run).
Function .onInstSuccess
  ${If} $UpdateMode == 1
    Exec '"$WINDIR\explorer.exe" "$INSTDIR\lumen.exe"'
  ${EndIf}
FunctionEnd

Function un.onInit
  SetRegView 64
  SetShellVarContext all
FunctionEnd

Function LaunchLumen
  Exec '"$WINDIR\explorer.exe" "$INSTDIR\lumen.exe"'
FunctionEnd

Section "Lumen" SecMain
  SectionIn RO
  Call WaitLumenClosed
  SetOutPath "$INSTDIR"
  ; An update overwrites the shipped effects and keeps the user's own .fs files
  ; (EFEITOS.md tells users to put downloaded effects in this folder).
  File /r "${SRCDIR}\*.*"
  File "..\assets\lumen.ico"
  WriteUninstaller "$INSTDIR\uninstall.exe"

  CreateDirectory "$SMPROGRAMS\${APP}"
  CreateShortcut "$SMPROGRAMS\${APP}\Lumen.lnk" "$INSTDIR\lumen.exe" "" "$INSTDIR\lumen.ico"
  CreateShortcut "$SMPROGRAMS\${APP}\Lumen (console de diagnóstico).lnk" "$INSTDIR\lumen-console.exe" "--diagnose" "$INSTDIR\lumen.ico"
  CreateShortcut "$SMPROGRAMS\${APP}\Documentação.lnk" "$INSTDIR\docs"
  CreateShortcut "$SMPROGRAMS\${APP}\Desinstalar.lnk" "$INSTDIR\uninstall.exe"

  WriteRegStr HKLM "Software\${APP}" "InstallDir" "$INSTDIR"
  WriteRegStr HKLM "${UNINST_KEY}" "DisplayName" "Lumen"
  WriteRegStr HKLM "${UNINST_KEY}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKLM "${UNINST_KEY}" "Publisher" "Lumen"
  WriteRegStr HKLM "${UNINST_KEY}" "DisplayIcon" "$INSTDIR\lumen.ico"
  WriteRegStr HKLM "${UNINST_KEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKLM "${UNINST_KEY}" "UninstallString" '"$INSTDIR\uninstall.exe"'
  WriteRegDWORD HKLM "${UNINST_KEY}" "NoModify" 1
  WriteRegDWORD HKLM "${UNINST_KEY}" "NoRepair" 1
SectionEnd

Section "$(SecDesktop)" SecDesk
  ; An update keeps the first install's choice: the shortcut only if it is there.
  ${If} $UpdateMode == 1
  ${AndIfNot} ${FileExists} "$DESKTOP\Lumen.lnk"
    Return
  ${EndIf}
  CreateShortcut "$DESKTOP\Lumen.lnk" "$INSTDIR\lumen.exe" "" "$INSTDIR\lumen.ico"
SectionEnd

Section "$(SecAssoc)" SecAssocFiles
  ${If} $UpdateMode == 1 ; only if .lumen files were already Lumen's
    ReadRegStr $0 HKLM "Software\Classes\.lumen" ""
    StrCmp $0 "Lumen.Project" +2
      Return
  ${EndIf}
  WriteRegStr HKLM "Software\Classes\.lumen" "" "Lumen.Project"
  WriteRegStr HKLM "Software\Classes\Lumen.Project" "" "$(ProjectType)"
  WriteRegStr HKLM "Software\Classes\Lumen.Project\DefaultIcon" "" "$INSTDIR\lumen.ico"
  WriteRegStr HKLM "Software\Classes\Lumen.Project\shell\open\command" "" '"$INSTDIR\lumen.exe" "%1"'
  System::Call 'shell32::SHChangeNotify(i 0x08000000, i 0, p 0, p 0)'
SectionEnd

Section "Uninstall"
  Call un.WaitLumenClosed
  Delete "$DESKTOP\Lumen.lnk"
  RMDir /r "$SMPROGRAMS\${APP}"
  ; Only what the installer put there: projects and media saved elsewhere stay,
  ; and so do the user's effects (the folder goes only when it is empty).
  ; Shipped effects (the unit tests check this list against effects/):
  Delete "$INSTDIR\effects\Aneis.fs"
  Delete "$INSTDIR\effects\Bordas.fs"
  Delete "$INSTDIR\effects\Brilho.fs"
  Delete "$INSTDIR\effects\Caleidoscopio.fs"
  Delete "$INSTDIR\effects\ChromaKey.fs"
  Delete "$INSTDIR\effects\Degrade.fs"
  Delete "$INSTDIR\effects\Desfoque.fs"
  Delete "$INSTDIR\effects\DeslocarRGB.fs"
  Delete "$INSTDIR\effects\Duotone.fs"
  Delete "$INSTDIR\effects\Espelho.fs"
  Delete "$INSTDIR\effects\Limiar.fs"
  Delete "$INSTDIR\effects\Niveis.fs"
  Delete "$INSTDIR\effects\Onda.fs"
  Delete "$INSTDIR\effects\Pixelizar.fs"
  Delete "$INSTDIR\effects\Posterizar.fs"
  Delete "$INSTDIR\effects\Rastro.fs"
  Delete "$INSTDIR\effects\RecorteSuave.fs"
  Delete "$INSTDIR\effects\Ruido.fs"
  Delete "$INSTDIR\effects\T_Circulo.fs"
  Delete "$INSTDIR\effects\T_Cortina.fs"
  Delete "$INSTDIR\effects\T_Dissolver.fs"
  Delete "$INSTDIR\effects\T_Glitch.fs"
  Delete "$INSTDIR\effects\T_Pixels.fs"
  Delete "$INSTDIR\effects\T_Zoom.fs"
  Delete "$INSTDIR\effects\Varredura.fs"
  Delete "$INSTDIR\effects\Vinheta.fs"
  RMDir "$INSTDIR\effects"
  RMDir /r "$INSTDIR\examples"
  RMDir /r "$INSTDIR\docs"
  Delete "$INSTDIR\*.exe"
  Delete "$INSTDIR\*.dll"
  Delete "$INSTDIR\lumen.ico"
  Delete "$INSTDIR\README.md"
  RMDir "$INSTDIR"
  ReadRegStr $0 HKLM "Software\Classes\.lumen" ""
  StrCmp $0 "Lumen.Project" 0 +3
    DeleteRegKey HKLM "Software\Classes\.lumen"
    DeleteRegKey HKLM "Software\Classes\Lumen.Project"
  DeleteRegKey HKLM "${UNINST_KEY}"
  DeleteRegKey HKLM "Software\${APP}"
SectionEnd
