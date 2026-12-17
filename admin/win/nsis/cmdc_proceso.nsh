; CM Desktop Connector: cerrar el programa antes de instalar o desinstalar, con el aviso en español. A partir de
; craft/bin/Packager/Nsis/process.nsh de KDE Craft (licencia BSD de abajo).
;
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

!define PowerShell "$WINDIR\sysnative\WindowsPowerShell\v1.0\powershell.exe -NoProfile -ExecutionPolicy ByPass -Command"

Var ProcessList
Var EsperaCierre

; Solo el programa (cmdesktopconnector*.exe y su QtWebEngineProcess), nunca el desinstalador ni el instalador: la plantilla
; de Craft listaba todo lo de la carpeta y el desinstalador se encontraba a sí mismo («You have … uninstall.exe running»).
!macro StopProcess root
    nsExec::ExecToLog '${PowerShell} "&{ Get-Process cmdesktopconnector*,QtWebEngineProcess -ErrorAction SilentlyContinue | Where-Object { $$_.Path -Like (Join-Path \"${root}\" *) } |  %{ Stop-Process $$_ -Force } }"'
!macroend

!macro ListProcess root
    nsExec::ExecToStack '${PowerShell} "&{ Get-Process cmdesktopconnector*,QtWebEngineProcess -ErrorAction SilentlyContinue | Where-Object { $$_.Path -Like (Join-Path \"${root}\" *) } |  %{ Write-Host $$_.Path } }"'
    Pop $0
    Pop $1
    StrCpy $ProcessList $1
!macroend

; Si el programa está abierto: «CM Desktop Connector está abierto. Se cerrará para continuar.» [Aceptar] [Cancelar].
; En silencio (/S, la actualización automática) primero espera hasta 30 s a que el programa se cierre solo (lo cierra
; el actualizador al lanzar el instalador): cerrarlo a la fuerza en plena escritura puede dañar su diario de
; sincronización. Pasado ese tiempo lo cierra sin preguntar.
!macro EndProcessWithDialog
StrCpy $EsperaCierre 0
IfFileExists $INSTDIR retry_kill
Goto end_kill
retry_kill:
    !insertmacro ListProcess "$INSTDIR"
    ${If} $ProcessList != ""
    ${AndIf} ${Silent}
    ${AndIf} $EsperaCierre < 30
        IntOp $EsperaCierre $EsperaCierre + 1
        Sleep 1000
        Goto retry_kill
    ${EndIf}
    ${If} $ProcessList != ""
        MessageBox MB_OKCANCEL|MB_ICONINFORMATION "CM Desktop Connector está abierto.$\nSe cerrará para continuar." /SD IDOK IDCANCEL abort_kill
        !insertmacro StopProcess "$INSTDIR"
        Sleep 1000
        Goto retry_kill
        abort_kill:
            Quit
    ${EndIf}
end_kill:
!macroend
