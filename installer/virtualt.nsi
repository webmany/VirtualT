; Copyright 2026 Mike Hyde
;
; Redistribution and use in source and binary forms, with or without
; modification, are permitted provided that the following conditions
; are met:
; 1. Redistributions of source code must retain the above copyright
;    notice, this list of conditions and the following disclaimer.
; 2. Redistributions in binary form must reproduce the above copyright
;    notice, this list of conditions and the following disclaimer in the
;    documentation and/or other materials provided with the distribution.
;
; THIS SOFTWARE IS PROVIDED BY THE AUTHOR AND CONTRIBUTORS ``AS IS'' AND
; ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
; IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
; ARE DISCLAIMED.  IN NO EVENT SHALL THE AUTHOR OR CONTRIBUTORS BE LIABLE
; FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
; DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
; OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
; HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
; LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
; OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
; SUCH DAMAGE.

; VirtualT Windows installer (NSIS 3).  Built by "make WIN=64 installer" or
; "make WIN=32 installer", which pass VERSION (1.8.5), ARCH (x64 or x86),
; BINDIR (win64 or win32, relative to the top folder) and OUTFILE.
;
; On Windows VirtualT uses the folder it starts in as its emulation folder:
; it makes the model folders (M100, T200, ...) there and copies each ROM
; from ROMs\ on first run.  So this installs for the current user, without
; administrator rights, into a folder the user can write to
; (%LOCALAPPDATA%\Programs\VirtualT), and the shortcuts start there: the
; same layout as the .zip, plus doc\ for Help.

Unicode true
SetCompressor /SOLID lzma

!ifndef VERSION | ARCH | BINDIR | OUTFILE
  !error "Build with make WIN=64 installer (or WIN=32)"
!endif

!define TOP ".."
!define UNINSTKEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\VirtualT"

!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "x64.nsh"

Name "VirtualT ${VERSION}"
OutFile "${TOP}\${OUTFILE}"
RequestExecutionLevel user
InstallDir "$LOCALAPPDATA\Programs\VirtualT"
InstallDirRegKey HKCU "${UNINSTKEY}" "InstallLocation"

VIProductVersion "${VERSION}.0"
VIAddVersionKey "ProductName" "VirtualT"
VIAddVersionKey "ProductVersion" "${VERSION}"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "FileDescription" "VirtualT ${VERSION} (${ARCH}) Setup"
VIAddVersionKey "LegalCopyright" "BSD license: see doc\license.html"

!define MUI_ICON "${TOP}\icons\virtualt.ico"
!define MUI_UNICON "${TOP}\icons\virtualt.ico"
!define MUI_ABORTWARNING
!define MUI_COMPONENTSPAGE_NODESC

!define MUI_WELCOMEPAGE_TEXT "This installs VirtualT ${VERSION} (${ARCH}), the emulator for the Tandy Model 100, 102 and 200, NEC PC-8201A and PC-8300, Olivetti M10 and Kyotronic KC-85.$\r$\n$\r$\nIt installs for you only and needs no administrator rights. VirtualT keeps its emulation files (RAM, ROM copies and settings for each model) in the folder it is installed in.$\r$\n$\r$\n$_CLICK"
!define MUI_FINISHPAGE_RUN
!define MUI_FINISHPAGE_RUN_TEXT "Start VirtualT"
!define MUI_FINISHPAGE_RUN_FUNCTION StartVirtualT

!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "English"

Function .onInit
!if ${ARCH} == "x64"
  ${IfNot} ${RunningX64}
    MessageBox MB_ICONSTOP "This is the 64-bit VirtualT installer. Use the x86 installer on 32-bit Windows." /SD IDOK
    Abort
  ${EndIf}
!endif
FunctionEnd

Function StartVirtualT
  ; VirtualT's emulation folder is its working folder
  SetOutPath "$INSTDIR"
  Exec '"$INSTDIR\virtualt.exe"'
FunctionEnd

Section "VirtualT (required)" SecMain
  SectionIn RO
  SetOutPath "$INSTDIR"
  File "${TOP}\${BINDIR}\virtualt.exe"
  File "${TOP}\${BINDIR}\vt_client.exe"
  SetOutPath "$INSTDIR\ROMs"
  File "${TOP}\ROMs\*.*"
  SetOutPath "$INSTDIR\tdock"
  File "${TOP}\tdock\*.*"
  SetOutPath "$INSTDIR\doc"
  File /r "${TOP}\doc\*.*"

  SetOutPath "$INSTDIR"
  WriteUninstaller "$INSTDIR\uninstall.exe"

  ; Start menu shortcut, starting in the install (emulation) folder
  CreateShortcut "$SMPROGRAMS\VirtualT.lnk" "$INSTDIR\virtualt.exe" "" "$INSTDIR\virtualt.exe" 0

  ; Apps & features entry (this user)
  WriteRegStr HKCU "${UNINSTKEY}" "DisplayName" "VirtualT ${VERSION} (${ARCH})"
  WriteRegStr HKCU "${UNINSTKEY}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKCU "${UNINSTKEY}" "Publisher" "VirtualT project"
  WriteRegStr HKCU "${UNINSTKEY}" "URLInfoAbout" "https://github.com/webmany/VirtualT"
  WriteRegStr HKCU "${UNINSTKEY}" "DisplayIcon" "$INSTDIR\virtualt.exe"
  WriteRegStr HKCU "${UNINSTKEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKCU "${UNINSTKEY}" "UninstallString" '"$INSTDIR\uninstall.exe"'
  WriteRegStr HKCU "${UNINSTKEY}" "QuietUninstallString" '"$INSTDIR\uninstall.exe" /S'
  WriteRegDWORD HKCU "${UNINSTKEY}" "NoModify" 1
  WriteRegDWORD HKCU "${UNINSTKEY}" "NoRepair" 1
  SectionGetSize ${SecMain} $0
  WriteRegDWORD HKCU "${UNINSTKEY}" "EstimatedSize" $0
SectionEnd

Section "Desktop shortcut" SecDesktop
  SetOutPath "$INSTDIR"
  CreateShortcut "$DESKTOP\VirtualT.lnk" "$INSTDIR\virtualt.exe" "" "$INSTDIR\virtualt.exe" 0
SectionEnd

Section "Uninstall"
  Delete "$SMPROGRAMS\VirtualT.lnk"
  Delete "$DESKTOP\VirtualT.lnk"

  Delete "$INSTDIR\virtualt.exe"
  Delete "$INSTDIR\vt_client.exe"
  RMDir /r "$INSTDIR\ROMs"
  RMDir /r "$INSTDIR\tdock"
  RMDir /r "$INSTDIR\doc"
  Delete "$INSTDIR\uninstall.exe"

  ; The model folders hold the user's emulation data (RAM files, ROM copies,
  ; option ROMs, settings): ask first, and keep them in a silent uninstall
  MessageBox MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2 \
    "Also delete your VirtualT emulation data (the RAM, ROM copies and settings in the M100, M102, T200, M10, PC8201, PC8300 and KC85 folders, and in the instance folders of extra copies)?$\r$\n$\r$\nAny other files you saved in $INSTDIR are kept." \
    /SD IDNO IDNO keepdata
    RMDir /r "$INSTDIR\M100"
    RMDir /r "$INSTDIR\M102"
    RMDir /r "$INSTDIR\T200"
    RMDir /r "$INSTDIR\M10"
    RMDir /r "$INSTDIR\PC8201"
    RMDir /r "$INSTDIR\PC8300"
    RMDir /r "$INSTDIR\KC85"
    ; the folders of second and later copies (src/instance.cpp)
    StrCpy $0 2
    ${While} $0 <= 99
      RMDir /r "$INSTDIR\instance$0"
      IntOp $0 $0 + 1
    ${EndWhile}
  keepdata:
  ; removed only if nothing is left in it
  RMDir "$INSTDIR"

  DeleteRegKey HKCU "${UNINSTKEY}"
SectionEnd
