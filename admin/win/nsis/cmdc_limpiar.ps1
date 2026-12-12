# Al desinstalar CM Desktop Connector: quita del Explorador lo que crea el programa (no el instalador) y que sin él queda
# roto, y, si se pide, las carpetas sincronizadas. Lo ejecuta el desinstalador (PowerShell de 64 bits), con el programa
# ya cerrado y antes de borrar su configuración (de ella lee las carpetas).
#   1. la «nube» de Windows de cada carpeta con archivos virtuales (SyncRootManager), con la API oficial;
#   2. el acceso del panel izquierdo del Explorador (NameSpace con ApplicationName = la aplicación);
#   3. las extensiones del Explorador (miniaturas e iconos de estado: CfApiShellExtensions.dll);
#   4. con -BorrarCarpetas, las carpetas sincronizadas. Solo las que son del programa: registradas como su «nube» o con
#      su base de datos (.sync_*.db); nunca una unidad entera ni la carpeta del usuario.
param([switch]$BorrarCarpetas)
$ErrorActionPreference = 'SilentlyContinue'
$app = 'CM Desktop Connector'
$sid = [Security.Principal.WindowsIdentity]::GetCurrent().User.Value
$carpetas = New-Object System.Collections.Generic.List[string]
$deLaNube = New-Object System.Collections.Generic.List[string]

function Normalizar([string]$ruta) {
    try { return [IO.Path]::GetFullPath($ruta.Trim().Replace('/', '\')).TrimEnd('\') } catch { return $null }
}

# Las carpetas de la configuración (también las de sincronización clásica, que no son «nube» de Windows).
$cfg = Join-Path $env:APPDATA "$app\cmdesktopconnector.cfg"
if (Test-Path -LiteralPath $cfg) {
    Get-Content -LiteralPath $cfg | ForEach-Object { if ($_ -match '\\localPath=(.+)$') { $carpetas.Add($matches[1]) } }
}

# 1. La «nube» de Windows.
$raiz = 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Explorer\SyncRootManager'
$null = [Windows.Storage.Provider.StorageProviderSyncRootManager, Windows.Storage.Provider, ContentType = WindowsRuntime]
Get-ChildItem $raiz | Where-Object { $_.PSChildName -like "$app!$sid!*" } | ForEach-Object {
    $ruta = (Get-ItemProperty -LiteralPath (Join-Path $_.PSPath 'UserSyncRoots')).$sid
    if ($ruta) { $carpetas.Add($ruta); $deLaNube.Add((Normalizar $ruta)) }
    try { [Windows.Storage.Provider.StorageProviderSyncRootManager]::Unregister($_.PSChildName) } catch {}
    if (Test-Path -LiteralPath $_.PSPath) { Remove-Item -LiteralPath $_.PSPath -Recurse -Force }
    "nube quitada: $($_.PSChildName)"
}

# 2. El acceso del panel izquierdo.
$ns = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Explorer\Desktop\NameSpace'
Get-ChildItem $ns | Where-Object { (Get-ItemProperty -LiteralPath $_.PSPath).ApplicationName -eq $app } | ForEach-Object {
    $c = $_.PSChildName
    foreach ($k in "HKCU:\Software\Classes\CLSID\$c", "HKCU:\Software\Classes\Wow6432Node\CLSID\$c", $_.PSPath) {
        if (Test-Path -LiteralPath $k) { Remove-Item -LiteralPath $k -Recurse -Force }
    }
    Remove-ItemProperty -LiteralPath 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Explorer\HideDesktopIcons\NewStartPanel' -Name $c -Force
    "panel quitado: $c"
}

# 3. Las extensiones del Explorador (solo las que apuntan a este programa: otro cliente, como Nextcloud, no se toca).
Get-ChildItem 'HKCU:\Software\Classes\CLSID' | Where-Object {
    (Get-ItemProperty -LiteralPath (Join-Path $_.PSPath 'InprocServer32')).'(default)' -like "*\$app\bin\CfApiShellExtensions.dll"
} | ForEach-Object { Remove-Item -LiteralPath $_.PSPath -Recurse -Force; "extensión quitada: $($_.PSChildName)" }
Get-ChildItem 'HKCU:\Software\Classes\AppID' | Where-Object { (Get-ItemProperty -LiteralPath $_.PSPath).'(default)' -like "$app *" } |
    ForEach-Object { Remove-Item -LiteralPath $_.PSPath -Recurse -Force; "AppID quitado: $($_.PSChildName)" }

# 4. Las carpetas.
if ($BorrarCarpetas) {
    $perfil = Normalizar $env:USERPROFILE
    foreach ($c in ($carpetas | ForEach-Object { Normalizar $_ } | Where-Object { $_ } | Select-Object -Unique)) {
        if ($c.Length -le 3 -or $c -eq $perfil -or -not (Test-Path -LiteralPath $c)) { continue }
        $esDelPrograma = $deLaNube.Contains($c) -or (Get-ChildItem -LiteralPath $c -Force -File -Filter '.sync_*.db')
        if (-not $esDelPrograma) { "carpeta conservada (no es del programa): $c"; continue }
        cmd /c "attrib -s -r -h `"$c`"" | Out-Null
        Remove-Item -LiteralPath $c -Recurse -Force
        if (Test-Path -LiteralPath $c) { cmd /c "rd /s /q `"$c`"" | Out-Null }
        if (Test-Path -LiteralPath $c) { "carpeta NO borrada: $c" } else { "carpeta borrada: $c" }
    }
}
