; Installer for Darkside, the Windows 9x internet suite.
; ANSI NSIS (Unicode installers don't run on Windows 9x).
;   makensis -DSRCDIR=<packaged darkside dir> -DVERSION=<x.y.z> -DOUTFILE=<exe> darkside-w9x.nsi

Unicode false
SetCompressor /SOLID lzma
SetCompressorDictSize 8
RequestExecutionLevel admin

!ifndef SRCDIR
  !error "define SRCDIR"
!endif
!ifndef VERSION
  !define VERSION "0"
!endif
!ifndef OUTFILE
  !define OUTFILE "darkside-setup.exe"
!endif

!define APPNAME "Darkside"
!define EXE "darkside.exe"
!define REGKEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\Darkside"

!include "MUI2.nsh"

Name "${APPNAME}"
OutFile "${OUTFILE}"
InstallDir "$PROGRAMFILES\${APPNAME}"
InstallDirRegKey HKLM "${REGKEY}" "InstallLocation"
BrandingText "${APPNAME} ${VERSION}"

VIProductVersion "1.0.0.0"
VIAddVersionKey "ProductName" "${APPNAME}"
VIAddVersionKey "FileDescription" "${APPNAME} Setup"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "LegalCopyright" "Mozilla Public License 2.0"

!define MUI_ICON "${SRCDIR}\setup.ico"
!define MUI_UNICON "${SRCDIR}\setup.ico"
!define MUI_WELCOMEFINISHPAGE_BITMAP "${SRCDIR}\setup-side.bmp"
!define MUI_UNWELCOMEFINISHPAGE_BITMAP "${SRCDIR}\setup-side.bmp"
!define MUI_HEADERIMAGE
!define MUI_HEADERIMAGE_RIGHT
!define MUI_HEADERIMAGE_BITMAP "${SRCDIR}\setup-header.bmp"
!define MUI_ABORTWARNING
!define MUI_WELCOMEPAGE_TEXT "This will install ${APPNAME} ${VERSION}, an internet suite for Windows 98 and Windows Me.$\r$\n$\r$\nClose ${APPNAME} before continuing."
!define MUI_FINISHPAGE_RUN "$INSTDIR\${EXE}"
!define MUI_FINISHPAGE_RUN_TEXT "Start ${APPNAME}"
!define MUI_FINISHPAGE_SHOWREADME "$INSTDIR\README-W9X.TXT"
!define MUI_FINISHPAGE_SHOWREADME_NOTCHECKED

!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "${SRCDIR}\LICENSE.TXT"
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"

; Windows 9x has no private fonts, so Darkside registers its bundled fonts
; system-wide (AddFontResource), which keeps the files open until they are
; removed. Drop every registration of a font file before replacing or
; deleting it.
!macro UnloadFontFn PREFIX
Function ${PREFIX}UnloadFonts
  StrCpy $R1 0
  loop:
    System::Call 'gdi32::RemoveFontResourceA(t "$INSTDIR\fonts\TwemojiMozilla.ttf") i .R0'
    IntCmp $R0 0 done
    IntOp $R1 $R1 + 1
    IntCmp $R1 64 done loop done
  done:
FunctionEnd
!macroend
!insertmacro UnloadFontFn ""
!insertmacro UnloadFontFn "un."

Section "Install"
  SetOutPath "$INSTDIR"
  ; replace an earlier install cleanly; keep profiles (they live elsewhere)
  RMDir /r "$INSTDIR\browser"
  RMDir /r "$INSTDIR\defaults"
  Call UnloadFonts
  File /r "${SRCDIR}\*.*"
  Delete "$INSTDIR\setup.ico"
  Delete "$INSTDIR\setup-side.bmp"
  Delete "$INSTDIR\setup-header.bmp"

  WriteUninstaller "$INSTDIR\uninstall.exe"

  CreateDirectory "$SMPROGRAMS\${APPNAME}"
  CreateShortCut "$SMPROGRAMS\${APPNAME}\${APPNAME}.lnk" "$INSTDIR\${EXE}"
  CreateShortCut "$SMPROGRAMS\${APPNAME}\${APPNAME} Mail & Newsgroups.lnk" "$INSTDIR\${EXE}" "-mail"
  CreateShortCut "$SMPROGRAMS\${APPNAME}\${APPNAME} Composer.lnk" "$INSTDIR\${EXE}" "-edit"
  CreateShortCut "$SMPROGRAMS\${APPNAME}\${APPNAME} (Safe Mode).lnk" "$INSTDIR\${EXE}" "-safe-mode"
  CreateShortCut "$SMPROGRAMS\${APPNAME}\Uninstall ${APPNAME}.lnk" "$INSTDIR\uninstall.exe"
  CreateShortCut "$DESKTOP\${APPNAME}.lnk" "$INSTDIR\${EXE}"

  WriteRegStr HKLM "${REGKEY}" "DisplayName" "${APPNAME} ${VERSION}"
  WriteRegStr HKLM "${REGKEY}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKLM "${REGKEY}" "DisplayIcon" "$INSTDIR\${EXE},0"
  WriteRegStr HKLM "${REGKEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKLM "${REGKEY}" "UninstallString" '"$INSTDIR\uninstall.exe"'
  WriteRegStr HKLM "${REGKEY}" "Publisher" "The Darkside project"
  WriteRegStr HKLM "${REGKEY}" "URLInfoAbout" "https://github.com/Y-HRed/UXP/tree/darkside"
  WriteRegDWORD HKLM "${REGKEY}" "NoModify" 1
  WriteRegDWORD HKLM "${REGKEY}" "NoRepair" 1
SectionEnd

Section "Uninstall"
  ; only remove the folder if it really holds Darkside
  Call un.UnloadFonts
  IfFileExists "$INSTDIR\${EXE}" 0 +2
    RMDir /r "$INSTDIR"
  Delete "$DESKTOP\${APPNAME}.lnk"
  RMDir /r "$SMPROGRAMS\${APPNAME}"
  DeleteRegKey HKLM "${REGKEY}"
SectionEnd
