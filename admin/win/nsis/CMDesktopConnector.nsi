; CM Desktop Connector (CMEDUCATIVA): instalador NSIS. Plantilla propia a partir de la de KDE Craft
; (craft/bin/Packager/Nsis/NullsoftInstaller.nsi, licencia BSD de abajo); la receta de Craft la usa con self.scriptname.
; Cambios (UI-66 1.2–1.5): en español y con la versión; pie «CMEDUCATIVA»; página «ya está instalado» (Actualizar,
; Reparar, Desinstalar; aviso si la instalada es más nueva); cierre del programa en español; acceso del menú Inicio sin
; carpeta; «Ejecutar CM Desktop Connector» al terminar (sin elevación, por el Explorador); desinstalación en español que
; quita siempre el arranque con Windows y, con la casilla «Borrar también mi cuenta…», la configuración y las credenciales.
; Los archivos sincronizados nunca se borran.
; Actualización automática (NSISUpdater del programa): se ejecuta con /S /launch; en silencio espera a que el programa
; se cierre, aparta las DLL que el Explorador tiene cargadas y, con /launch, vuelve a abrir el programa al terminar.
;
; Copyright 2010 Patrick Spendrin <ps_ml@gmx.de>
; Copyright 2016 Kevin Funk <kfunk@kde.org>
; Copyright Hannah von Reth <vonreth@kde.org>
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
; THIS SOFTWARE IS PROVIDED BY THE REGENTS AND CONTRIBUTORS ``AS IS'' AND
; ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
; IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
; ARE DISCLAIMED.  IN NO EVENT SHALL THE REGENTS OR CONTRIBUTORS BE LIABLE
; FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
; DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
; OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
; HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
; LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
; OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
; SUCH DAMAGE.

Unicode true

!define regkey "Software\@{company}\@{productname}"
!define uninstkey "Software\Microsoft\Windows\CurrentVersion\Uninstall\@{productname}"
!define runkey "Software\Microsoft\Windows\CurrentVersion\Run"
!define exe "bin\cmdesktopconnector.exe"
!define version "@{version}"

BrandingText "CMEDUCATIVA"
XPStyle on
ManifestDPIAware true

Name "@{productname}"
Caption "Instalación de @{productname} @{version}"
UninstallCaption "Desinstalación de @{productname}"

OutFile "@{setupname}"

!define MULTIUSER_EXECUTIONLEVEL Highest
!define MULTIUSER_MUI
!define MULTIUSER_INSTALLMODE_COMMANDLINE
!define MULTIUSER_INSTALLMODE_DEFAULT_REGISTRY_KEY "${regkey}"
!define MULTIUSER_INSTALLMODE_DEFAULT_REGISTRY_VALUENAME "Install_Mode"
!define MULTIUSER_INSTALLMODE_INSTDIR "@{productname}"
!define MULTIUSER_INSTALLMODE_INSTDIR_REGISTRY_KEY "${regkey}"
!define MULTIUSER_INSTALLMODE_INSTDIR_REGISTRY_VALUENAME "Install_Dir"

@{multiuser_use_programfiles64}

@{nsis_include_internal}
@{nsis_include}

!include "MultiUser.nsh"
!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "x64.nsh"
!include "nsDialogs.nsh"
!include "WordFunc.nsh"
!include "FileFunc.nsh"
!include "cmdc_proceso.nsh"

Var Anterior        ; versión instalada (vacío si no hay)
Var Accion          ; act | rep | des
Var BorrarCuenta    ; 1 si se marca «Borrar también mi cuenta…»
Var Dialogo
Var RadioAct
Var RadioRep
Var RadioDes
Var CasillaBorrar
Var CasillaCarpetas
Var BorrarCarpetas
Var Lanzar          ; 1 con /launch: abrir el programa al terminar una instalación en silencio

@{installerIcon}

; Imágenes de la marca (admin/win/nsis): el lateral de bienvenida y final (164×314) y la cabecera (150×57).
!define MUI_WELCOMEFINISHPAGE_BITMAP "@{cmdc_nsis_dir}\cmdc_lateral.bmp"
!define MUI_UNWELCOMEFINISHPAGE_BITMAP "@{cmdc_nsis_dir}\cmdc_lateral.bmp"
!define MUI_HEADERIMAGE
!define MUI_HEADERIMAGE_RIGHT
!define MUI_HEADERIMAGE_BITMAP "@{cmdc_nsis_dir}\cmdc_cabecera.bmp"
!define MUI_HEADERIMAGE_UNBITMAP "@{cmdc_nsis_dir}\cmdc_cabecera.bmp"

; Títulos cortos (los de NSIS en español no caben en el espacio del título).
!define MUI_WELCOMEPAGE_TITLE "Instalación de @{productname}"
!define MUI_WELCOMEPAGE_TITLE_3LINES
!define MUI_WELCOMEPAGE_TEXT "Se instalará @{productname} @{version}.$\r$\n$\r$\nPresiona Siguiente para continuar."
!define MUI_FINISHPAGE_TITLE "@{productname} está instalado"
!define MUI_FINISHPAGE_TITLE_3LINES
!define MUI_FINISHPAGE_TEXT "Al abrirlo, conéctate a tu CDE."

; ---------- páginas del instalador
!insertmacro MUI_PAGE_WELCOME
Page custom PaginaYaInstalado PaginaYaInstaladoSalir
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_RUN
!define MUI_FINISHPAGE_RUN_TEXT "Ejecutar @{productname}"
!define MUI_FINISHPAGE_RUN_FUNCTION EjecutarSinElevar
!define MUI_FINISHPAGE_LINK "Guía de instalación"
!define MUI_FINISHPAGE_LINK_LOCATION "@{website}"
!insertmacro MUI_PAGE_FINISH

; ---------- páginas del desinstalador
!insertmacro MUI_UNPAGE_CONFIRM
UninstPage custom un.PaginaBorrar un.PaginaBorrarSalir
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "Spanish"

SetDateSave on
SetDatablockOptimize on
CRCCheck on
SilentInstall normal

Function .onInit
    !insertmacro MULTIUSER_INIT
    !if "@{architecture}" == "x86_64"
        ${IfNot} ${RunningX64}
            MessageBox MB_OK|MB_ICONEXCLAMATION "Este instalador solo funciona en Windows de 64 bits."
            Abort
        ${EndIf}
    !endif
    ReadRegStr $Anterior SHCTX "${uninstkey}" "DisplayVersion"
    ; Solo cuenta como instalado si, además del registro, el programa está en su carpeta: un registro que quedó de una
    ; desinstalación a medias no debe ofrecer «Actualizar», sino instalar.
    ${If} $Anterior != ""
        ReadRegStr $R0 SHCTX "${regkey}" "Install_Dir"
        ${If} $R0 == ""
            StrCpy $R0 $INSTDIR
        ${EndIf}
        ${IfNot} ${FileExists} "$R0\${exe}"
            StrCpy $Anterior ""
        ${EndIf}
    ${EndIf}
    StrCpy $Accion "act"
    ${GetParameters} $R0
    ClearErrors
    ${GetOptions} $R0 "/launch" $R1
    ${If} ${Errors}
        StrCpy $Lanzar 0
    ${Else}
        StrCpy $Lanzar 1
    ${EndIf}
FunctionEnd

Function un.onInit
    !insertmacro MULTIUSER_UNINIT
    StrCpy $BorrarCuenta 0
    StrCpy $BorrarCarpetas 0
FunctionEnd

; Compara dos versiones «35.0.50-cm.2»: 0 iguales, 1 la primera es mayor, 2 la segunda es mayor. Una versión que no es
; numérica (p. ej. «main», las primeras compilaciones) cuenta como más antigua.
!macro CompararVersiones a b resultado
    ${WordReplace} "${a}" "-cm." "." "+" $R8
    ${WordReplace} "${b}" "-cm." "." "+" $R9
    StrCpy $R7 $R8 1
    IntOp $R6 $R7 + 0
    StrCmp "$R6" "$R7" +2 0
        StrCpy $R8 "0"
    ${VersionCompare} $R8 $R9 ${resultado}
!macroend

Function PaginaYaInstalado
    ${If} $Anterior == ""
        Abort ; no hay ninguno instalado: se salta la página
    ${EndIf}
    !insertmacro MUI_HEADER_TEXT "@{productname} ya está instalado" "Instalada: $Anterior · nueva: ${version}"
    nsDialogs::Create 1018
    Pop $Dialogo
    !insertmacro CompararVersiones $Anterior "${version}" $R0
    StrCpy $2 0
    ${If} $R0 == 1
        ${NSD_CreateLabel} 0 0 100% 12u "Ya tienes una versión más nueva."
        Pop $0
        StrCpy $2 18
        StrCpy $1 "Instalar esta versión (anterior)"
    ${ElseIf} $R0 == 0
        StrCpy $1 "Reparar (recomendado)"
    ${Else}
        StrCpy $1 "Actualizar (recomendado)"
    ${EndIf}
    ${NSD_CreateRadioButton} 0 $2u 100% 12u "$1"
    Pop $RadioAct
    ${NSD_Check} $RadioAct
    IntOp $2 $2 + 16
    ${If} $R0 != 0
        ${NSD_CreateRadioButton} 0 $2u 100% 12u "Reparar"
        Pop $RadioRep
        IntOp $2 $2 + 16
    ${EndIf}
    ${NSD_CreateRadioButton} 0 $2u 100% 12u "Desinstalar"
    Pop $RadioDes
    nsDialogs::Show
FunctionEnd

Function PaginaYaInstaladoSalir
    ${NSD_GetState} $RadioDes $0
    ${If} $0 == ${BST_CHECKED}
        StrCpy $Accion "des"
        ; El desinstalador de ESTA versión (va dentro del instalador), no el que haya en el equipo: el de una versión
        ; anterior puede tener fallos ya corregidos (el de la cm.3 se detectaba a sí mismo como programa abierto y se cerraba).
        InitPluginsDir
        WriteUninstaller "$PLUGINSDIR\desinstalar.exe"
        ExecWait '"$PLUGINSDIR\desinstalar.exe" _?=$INSTDIR'
        Quit
    ${EndIf}
FunctionEnd

; «Ejecutar» al terminar: por el Explorador, para que el programa no herede la elevación del instalador.
Function EjecutarSinElevar
    Exec '"$WINDIR\explorer.exe" "$INSTDIR\${exe}"'
FunctionEnd

; Las DLL que el Explorador tiene cargadas (extensión de la «nube» de Windows, csync) no se pueden sobrescribir, pero sí
; renombrar: se apartan como *.viejo y se borran al reiniciar. Sin esto, 7za deja la versión anterior y el programa nuevo
; no arranca con ella.
Function ApartarDllBloqueadas
    Delete "$INSTDIR\bin\*.viejo"
    FindFirst $0 $1 "$INSTDIR\bin\*.dll"
    ${DoWhile} $1 != ""
        ClearErrors
        Delete "$INSTDIR\bin\$1"
        ${If} ${Errors}
            Rename "$INSTDIR\bin\$1" "$INSTDIR\bin\$1.viejo"
            Delete /REBOOTOK "$INSTDIR\bin\$1.viejo"
        ${EndIf}
        FindNext $0 $1
    ${Loop}
    FindClose $0
FunctionEnd

Function un.PaginaBorrar
    !insertmacro MUI_HEADER_TEXT "Desinstalar @{productname}" "Tus archivos sincronizados no se borran."
    nsDialogs::Create 1018
    Pop $Dialogo
    ${NSD_CreateCheckbox} 0 0 100% 12u "Borrar también mi cuenta y la configuración"
    Pop $CasillaBorrar
    ${NSD_Check} $CasillaBorrar
    ${NSD_CreateCheckbox} 0 16u 100% 12u "Borrar también la carpeta sincronizada (copia del CDE)"
    Pop $CasillaCarpetas
    ${NSD_Check} $CasillaCarpetas
    nsDialogs::Show
FunctionEnd

Function un.PaginaBorrarSalir
    ${NSD_GetState} $CasillaBorrar $BorrarCuenta
    ${NSD_GetState} $CasillaCarpetas $BorrarCarpetas
FunctionEnd

;--------------------------------

AutoCloseWindow false

Section
  !insertmacro EndProcessWithDialog
  ; Actualizar no ejecuta el desinstalador de la versión anterior (el de la cm.3 fallaba y podía dejar su fichero
  ; bloqueado, y entonces no se escribía el nuevo): los ficheros del programa se sobrescriben y la cuenta sigue.
  Delete "$INSTDIR\uninstall.exe"
  @{preInstallHook}
  WriteRegStr SHCTX "${regkey}" "Install_Dir" "$INSTDIR"
  WriteRegStr SHCTX "${MULTIUSER_INSTALLMODE_INSTDIR_REGISTRY_KEY}" "${MULTIUSER_INSTALLMODE_DEFAULT_REGISTRY_VALUENAME}" "$MultiUser.InstallMode"
  WriteRegStr SHCTX "${uninstkey}" "DisplayName" "@{productname}"
  WriteRegStr SHCTX "${uninstkey}" "UninstallString" '"$INSTDIR\uninstall.exe"'
  WriteRegStr SHCTX "${uninstkey}" "DisplayIcon" "$INSTDIR\@{iconname}"
  WriteRegStr SHCTX "${uninstkey}" "URLInfoAbout" "@{website}"
  WriteRegStr SHCTX "${uninstkey}" "Publisher" "@{company}"
  WriteRegStr SHCTX "${uninstkey}" "DisplayVersion" "@{version}"
  WriteRegDWORD SHCTX "${uninstkey}" "EstimatedSize" "@{estimated_size}"

  @{registry_hook}

  SetOutPath $INSTDIR
  Call ApartarDllBloqueadas

  File /a "@{dataPath}"
  File /a "@{7za}"
  File /a "@{icon}"
  nsExec::ExecToLog '"$INSTDIR\7za.exe" x -r -y "$INSTDIR\@{dataName}" -o"$INSTDIR"'
  Delete "$INSTDIR\7za.exe"
  Delete "$INSTDIR\@{dataName}"

  AddSize @{installSize}

  ClearErrors
  WriteUninstaller "$INSTDIR\uninstall.exe"
  ${If} ${Errors}
    MessageBox MB_OK|MB_ICONEXCLAMATION "No se pudo escribir el desinstalador.$\nCierra otras instalaciones y vuelve a intentarlo." /SD IDOK
  ${EndIf}

  ; Menú Inicio: el acceso directamente en la lista, sin carpeta (y fuera la carpeta de las versiones anteriores).
  SetOutPath "$PROFILE"
  RMDir /r "$SMPROGRAMS\@{productname}"
  CreateShortCut "$SMPROGRAMS\@{productname}.lnk" "$INSTDIR\${exe}" "" "$INSTDIR\${exe}" 0 SW_SHOWNORMAL "" "@{productname}"
  CreateShortCut "$DESKTOP\@{productname}.lnk" "$INSTDIR\${exe}" "" "$INSTDIR\${exe}" 0 SW_SHOWNORMAL "" "@{productname}"

  ; Actualización automática: la página final no se ve en silencio, así que el programa se abre aquí.
  ${If} ${Silent}
  ${AndIf} $Lanzar == 1
    Call EjecutarSinElevar
  ${EndIf}
SectionEnd

@{sections}

; ---------- desinstalación

Section "Uninstall"
  !insertmacro EndProcessWithDialog

  ; Lo que el programa crea en el Explorador (la «nube» de Windows, el acceso del panel izquierdo y sus extensiones), que
  ; sin él queda roto, y con la casilla las carpetas sincronizadas: cmdc_limpiar.ps1. Antes de borrar la configuración,
  ; de la que lee las carpetas. PowerShell de 64 bits (Sysnative): el de 32 no ve las claves de la «nube».
  InitPluginsDir
  SetOutPath "$PLUGINSDIR"
  File "@{cmdc_nsis_dir}\cmdc_limpiar.ps1"
  StrCpy $1 "$SYSDIR\WindowsPowerShell\v1.0\powershell.exe"
  ${If} ${FileExists} "$WINDIR\Sysnative\WindowsPowerShell\v1.0\powershell.exe"
    StrCpy $1 "$WINDIR\Sysnative\WindowsPowerShell\v1.0\powershell.exe"
  ${EndIf}
  StrCpy $2 ""
  ${If} $BorrarCarpetas == ${BST_CHECKED}
    StrCpy $2 "-BorrarCarpetas"
  ${EndIf}
  nsExec::ExecToLog '"$1" -NoProfile -ExecutionPolicy Bypass -File "$PLUGINSDIR\cmdc_limpiar.ps1" $2'
  SetOutPath "$TEMP"

  DeleteRegKey SHCTX "${uninstkey}"
  DeleteRegKey SHCTX "${regkey}"

  Delete "$SMPROGRAMS\@{productname}.lnk"
  Delete "$DESKTOP\@{productname}.lnk"
  RMDir /r "$SMPROGRAMS\@{productname}"

  @{uninstallFiles}
  @{uninstallDirs}

  ; El arranque con Windows lo escribe el programa: si no se quita, Windows intenta abrir un .exe que ya no existe.
  SetShellVarContext current
  DeleteRegValue HKCU "${runkey}" "CMDesktopConnector"

  ${If} $BorrarCuenta == ${BST_CHECKED}
    RMDir /r "$APPDATA\@{productname}"
    RMDir /r "$LOCALAPPDATA\@{productname}"
    ; Las credenciales del CDE en el Administrador de credenciales de Windows («CM Desktop Connector_<usuario>…»).
    InitPluginsDir
    FileOpen $0 "$PLUGINSDIR\borrar_credenciales.ps1" w
    FileWrite $0 "cmdkey /list | ForEach-Object { if ($$_ -match 'target=(@{productname}_.*)$$') { $$t = $$matches[1].Trim(); cmd /c ('cmdkey /delete:' + [char]34 + $$t + [char]34) } }"
    FileClose $0
    nsExec::ExecToLog '"$SYSDIR\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -File "$PLUGINSDIR\borrar_credenciales.ps1"'
  ${EndIf}
SectionEnd

@{un_sections}
