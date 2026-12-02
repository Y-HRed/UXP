; Installer for the Windows 9x build of New Moon.
; ANSI NSIS (Unicode installers don't run on Windows 9x).
;   makensis -DSRCDIR=<packaged newmoon dir> -DVERSION=<x.y.z> -DOUTFILE=<exe> newmoon-w9x.nsi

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
  !define OUTFILE "newmoon-w9x-setup.exe"
!endif

!define APPNAME "New Moon"
!define REGKEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\NewMoonW9x"

!include "MUI2.nsh"

Name "${APPNAME}"
OutFile "${OUTFILE}"
InstallDir "$PROGRAMFILES\${APPNAME}"
InstallDirRegKey HKLM "${REGKEY}" "InstallLocation"
BrandingText "${APPNAME} ${VERSION} for Windows 98/Me"

VIProductVersion "1.0.0.0"
VIAddVersionKey "ProductName" "${APPNAME}"
VIAddVersionKey "FileDescription" "${APPNAME} for Windows 98/Me Setup"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "LegalCopyright" "Mozilla Public License 2.0"

!define MUI_ICON "${SRCDIR}\setup.ico"
!define MUI_UNICON "${SRCDIR}\setup.ico"
!define MUI_ABORTWARNING
!define MUI_WELCOMEPAGE_TEXT "This will install ${APPNAME} ${VERSION}, a build of New Moon that runs on Windows 98 and Windows Me without KernelEx.$\r$\n$\r$\nClose ${APPNAME} before continuing."
!define MUI_FINISHPAGE_RUN "$INSTDIR\palemoon.exe"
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

Section "Install"
  SetOutPath "$INSTDIR"
  ; replace an earlier install cleanly; keep profiles (they live elsewhere)
  RMDir /r "$INSTDIR\browser"
  RMDir /r "$INSTDIR\defaults"
  File /r "${SRCDIR}\*.*"
  Delete "$INSTDIR\setup.ico"

  WriteUninstaller "$INSTDIR\uninstall.exe"

  CreateDirectory "$SMPROGRAMS\${APPNAME}"
  CreateShortCut "$SMPROGRAMS\${APPNAME}\${APPNAME}.lnk" "$INSTDIR\palemoon.exe"
  CreateShortCut "$SMPROGRAMS\${APPNAME}\${APPNAME} (Safe Mode).lnk" "$INSTDIR\palemoon.exe" "-safe-mode"
  CreateShortCut "$SMPROGRAMS\${APPNAME}\Uninstall ${APPNAME}.lnk" "$INSTDIR\uninstall.exe"
  CreateShortCut "$DESKTOP\${APPNAME}.lnk" "$INSTDIR\palemoon.exe"

  WriteRegStr HKLM "${REGKEY}" "DisplayName" "${APPNAME} ${VERSION} (Windows 9x)"
  WriteRegStr HKLM "${REGKEY}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKLM "${REGKEY}" "DisplayIcon" "$INSTDIR\palemoon.exe,0"
  WriteRegStr HKLM "${REGKEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKLM "${REGKEY}" "UninstallString" '"$INSTDIR\uninstall.exe"'
  WriteRegStr HKLM "${REGKEY}" "Publisher" "Y-HRed (unofficial build)"
  WriteRegStr HKLM "${REGKEY}" "URLInfoAbout" "https://github.com/Y-HRed/UXP/tree/w9x-mingw"
  WriteRegDWORD HKLM "${REGKEY}" "NoModify" 1
  WriteRegDWORD HKLM "${REGKEY}" "NoRepair" 1
SectionEnd

Section "Uninstall"
  ; only remove the folder if it really holds New Moon
  IfFileExists "$INSTDIR\palemoon.exe" 0 +2
    RMDir /r "$INSTDIR"
  Delete "$DESKTOP\${APPNAME}.lnk"
  RMDir /r "$SMPROGRAMS\${APPNAME}"
  DeleteRegKey HKLM "${REGKEY}"
SectionEnd
