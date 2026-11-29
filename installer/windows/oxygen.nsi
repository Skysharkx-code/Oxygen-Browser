; Oxygen Browser 1.0.0 Windows NSIS Installer Script
Unicode True
!include "MUI2.nsh"

!define PRODUCT_NAME "Oxygen Browser"
!define PRODUCT_VERSION "1.0.0"
!define PRODUCT_PUBLISHER "Oxygen Browser Project"
!define PRODUCT_UNINST_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\${PRODUCT_NAME}"

Name "${PRODUCT_NAME} ${PRODUCT_VERSION}"
OutFile "OxygenBrowser-${PRODUCT_VERSION}-win64-installer.exe"
InstallDir "$PROGRAMFILES64\Oxygen Browser"
RequestExecutionLevel admin
SetCompressor /solid lzma

!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "..\..\THIRD_PARTY_LICENSES.md"
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_RUN "$INSTDIR\oxygen.exe"
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "Russian"

Section "Oxygen Browser Core" SEC01
  SetOutPath "$INSTDIR"
  File /r "..\..\gecko-src\obj-oxygen-release\dist\oxygen\*.*"
  CreateDirectory "$SMPROGRAMS\Oxygen Browser"
  CreateShortCut "$SMPROGRAMS\Oxygen Browser\Oxygen Browser.lnk" "$INSTDIR\oxygen.exe"
  CreateShortCut "$DESKTOP\Oxygen Browser.lnk" "$INSTDIR\oxygen.exe"
  WriteUninstaller "$INSTDIR\uninstall.exe"
  WriteRegStr HKLM "${PRODUCT_UNINST_KEY}" "DisplayName" "${PRODUCT_NAME}"
  WriteRegStr HKLM "${PRODUCT_UNINST_KEY}" "DisplayVersion" "${PRODUCT_VERSION}"
  WriteRegStr HKLM "${PRODUCT_UNINST_KEY}" "Publisher" "${PRODUCT_PUBLISHER}"
  WriteRegStr HKLM "${PRODUCT_UNINST_KEY}" "UninstallString" '"$INSTDIR\uninstall.exe"'
SectionEnd

Section "Uninstall"
  Delete "$DESKTOP\Oxygen Browser.lnk"
  RMDir /r "$SMPROGRAMS\Oxygen Browser"
  RMDir /r "$INSTDIR"
  DeleteRegKey HKLM "${PRODUCT_UNINST_KEY}"
SectionEnd
