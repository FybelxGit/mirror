; Mirror installer for Windows (64-bit), built with NSIS (also on Linux).
;   makensis -DVERSION=0.1.0 -DDIST=<folder with VST3\> -DOUTFILE=<file> mirror.nsi
Unicode true
ManifestDPIAware true
!include "MUI2.nsh"
!include "x64.nsh"
!include "LogicLib.nsh"
!define COMPANY "Fybel Audio"
!define KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\Mirror"
Name "Mirror ${VERSION}"
OutFile "${OUTFILE}"
InstallDir "$PROGRAMFILES64\${COMPANY}\Mirror"
RequestExecutionLevel admin
SetCompressor /SOLID lzma
BrandingText "Mirror ${VERSION}"
VIProductVersion "${VERSION}.0"
VIAddVersionKey /LANG=1033 "ProductName" "Mirror"
VIAddVersionKey /LANG=1033 "CompanyName" "${COMPANY}"
VIAddVersionKey /LANG=1033 "FileDescription" "Mirror Installer"
VIAddVersionKey /LANG=1033 "FileVersion" "${VERSION}"
VIAddVersionKey /LANG=1033 "LegalCopyright" "AGPL-3.0"
!define MUI_ICON "mirror.ico"
!define MUI_UNICON "mirror.ico"
!define MUI_WELCOMEFINISHPAGE_BITMAP "welcome.bmp"
!define MUI_UNWELCOMEFINISHPAGE_BITMAP "welcome.bmp"
!define MUI_HEADERIMAGE
!define MUI_HEADERIMAGE_RIGHT
!define MUI_HEADERIMAGE_BITMAP "header.bmp"
!define MUI_ABORTWARNING
!define MUI_WELCOMEPAGE_TITLE "$(WTitle)"
!define MUI_WELCOMEPAGE_TEXT "$(WText)"
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_TITLE "$(FTitle)"
!define MUI_FINISHPAGE_TEXT "$(FText)"
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "German"
!insertmacro MUI_LANGUAGE "English"
LangString WTitle ${LANG_GERMAN} "Mirror ${VERSION} installieren"
LangString WTitle ${LANG_ENGLISH} "Install Mirror ${VERSION}"
LangString WText ${LANG_GERMAN} "Dieser Assistent installiert das Effekt-Plug-in Mirror als VST3 in den Standardordner, den jede DAW automatisch durchsucht.$\r$\n$\r$\nSchließe deine DAW vor der Installation."
LangString WText ${LANG_ENGLISH} "This wizard installs the effect Mirror as a VST3 into the standard folder that every DAW scans.$\r$\n$\r$\nPlease close your DAW first."
LangString FTitle ${LANG_GERMAN} "Mirror ist installiert"
LangString FTitle ${LANG_ENGLISH} "Mirror is installed"
LangString FText ${LANG_GERMAN} "Das Plug-in liegt in$\r$\nC:\Program Files\Common Files\VST3$\r$\n$\r$\nFL Studio: Options > Manage plugins > Find installed plugins. Mirror steht dann bei den Effekten. Lege es auf den Master, zieh einen Referenzsong hinein und starte deinen Song."
LangString FText ${LANG_ENGLISH} "The plug-in is in$\r$\nC:\Program Files\Common Files\VST3$\r$\n$\r$\nFL Studio: Options > Manage plugins > Find installed plugins. Mirror is then listed with the effects. Put it on the master, drop in a reference and start your song."
LangString SVst ${LANG_GERMAN} "VST3-Plug-in"
LangString SVst ${LANG_ENGLISH} "VST3 plug-in"
LangString Need64 ${LANG_GERMAN} "Mirror benötigt ein 64-Bit-Windows."
LangString Need64 ${LANG_ENGLISH} "Mirror needs 64-bit Windows."
Function .onInit
  ${IfNot} ${RunningX64}
    MessageBox MB_ICONSTOP "$(Need64)"
    Abort
  ${EndIf}
  SetRegView 64
  ${If} $LANGUAGE != ${LANG_GERMAN}
    StrCpy $LANGUAGE ${LANG_ENGLISH}
  ${EndIf}
FunctionEnd
Function un.onInit
  SetRegView 64
FunctionEnd
Section "!$(SVst)" S1
  SectionIn RO
  RMDir /r "$COMMONFILES64\VST3\Mirror.vst3"
  SetOutPath "$COMMONFILES64\VST3"
  File /r "${DIST}\VST3\Mirror.vst3"
  SetFileAttributes "$COMMONFILES64\VST3\Mirror.vst3\desktop.ini" SYSTEM
  SetFileAttributes "$COMMONFILES64\VST3\Mirror.vst3" SYSTEM
  SetOutPath "$INSTDIR"
  File "mirror.ico"
  WriteUninstaller "$INSTDIR\Uninstall Mirror.exe"
  WriteRegStr HKLM "${KEY}" "DisplayName" "Mirror ${VERSION}"
  WriteRegStr HKLM "${KEY}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKLM "${KEY}" "Publisher" "${COMPANY}"
  WriteRegStr HKLM "${KEY}" "DisplayIcon" "$INSTDIR\mirror.ico"
  WriteRegStr HKLM "${KEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKLM "${KEY}" "UninstallString" '"$INSTDIR\Uninstall Mirror.exe"'
  WriteRegDWORD HKLM "${KEY}" "NoModify" 1
  WriteRegDWORD HKLM "${KEY}" "NoRepair" 1
SectionEnd
Section "Uninstall"
  RMDir /r "$COMMONFILES64\VST3\Mirror.vst3"
  Delete "$INSTDIR\mirror.ico"
  Delete "$INSTDIR\Uninstall Mirror.exe"
  RMDir "$INSTDIR"
  RMDir "$PROGRAMFILES64\${COMPANY}"
  DeleteRegKey HKLM "${KEY}"
  ; references in Documents\Mirror stay on purpose
SectionEnd
