---
version: "0004"
---

# Recordatorio: instalar correctamente Cmcoordinator (y SaraIA) en Revit

Versión del documento: 0004

**Léelo siempre** antes de instalar o probar algo en Revit, y antes de dar por fallida una lógica que vive en el complemento. Cada regla de aquí salió de un error real.

## Errores que ya cometimos (2026-10-30)

| Error | Consecuencia | Regla |
|---|---|---|
| Se probaron las lógicas 8 y 9 con un Cmcoordinator del 27/10 | Parecían fallar y era la instalación | Comprobar **qué versión carga Revit** antes de probar |
| Se instaló en `C:\ProgramData\…\Addins\2027\` | Revit 2027 siguió con la versión antigua | **Revit 2027 se instala en `C:\Program Files\Autodesk\Revit\Addins\2027\`** |
| Quedó otra copia en `ProgramData\…\2027` (2026-11-03, también en un cliente) | «ID de complemento duplicado»: Revit 2027 **también lee `ProgramData`** | Una sola copia por año en todas las carpetas. Desde la 2026.10.13 el instalador aparta cualquier otra copia nuestra a `%ProgramData%\Cmcoordinator\copias\` y el complemento tiene identificador propio (`b3ca797e-…`) |
| El manifiesto de SaraIA para 2027 se puso en `ProgramData` | SaraIA no aparecía en Revit 2027 | Lo mismo: los manifiestos de 2027 van en `Program Files` |
| La editora seguía con la versión antigua | Su envío sin versiones reemplazó el trabajo del administrador | **Todos los equipos** del modelo, con la misma versión |
| Se compiló sin `-p:Platform=x64` | La salida no fue a `bin\x64\…`, donde la busca el instalador | Compilar siempre con `-p:Platform=x64` |
| La compilación quitó `GeneratedInternalTypeHelper` | Pareció que faltaba un tipo | Ver el apartado «Comparar» |
| Se instaló antes de subir `<Version>` | El panel mostraba 2026.10.2 con el código de la 2026.10.3 | Subir la versión **antes** de compilar para instalar |

## Dónde carga cada Revit

| Revit | Manifiestos `.addin` que lee | Cmcoordinator | SaraIA |
|---|---|---|---|
| 2026 | `C:\ProgramData\Autodesk\Revit\Addins\2026\` | `…\Addins\2026\Cmcoordinator\` | `C:\Program Files\SaraIA Revit\2026\` |
| 2027 | `C:\Program Files\Autodesk\Revit\Addins\2027\` (y también `ProgramData\…\2027`: no dejar copias ahí) | `C:\Program Files\Autodesk\Revit\Addins\2027\Cmcoordinator\` | `C:\Program Files\SaraIA Revit\2027\` |

- **Comprobar la carpeta y la versión reales**, con Revit abierto:
  `Get-Process Revit | % { $_.MainWindowTitle; $_.Modules | ? ModuleName -in 'OpenProject.Revit.dll','Bibim.Core.dll' | % { $_.FileName + ' ' + $_.FileVersionInfo.FileVersion } }`
  Si no aparece un módulo, Revit no lo cargó.
- **Diario de Revit:** `%LOCALAPPDATA%\Autodesk\Revit\Autodesk Revit <año>\Journals\journal.NNNN.txt`, el más reciente. Busca `won't be loaded`, `.addin`, `SaraIA` o `Cmcoordinator`. Ahí se ve por qué un complemento no se carga.
- **Los complementos solo se cargan al abrir Revit.** Después de instalar, hay que cerrarlo y volver a abrirlo.

## Señales de que la versión instalada no es la correcta
- En el CDE, el manifiesto de los envíos no lleva `catalogHash` (lógica 9).
- El primer «Sincronizar» de una copia vieja envía la copia entera, varios MB, como `merge` (lógica 8).
- En el registro de Cmcoordinator (`%LOCALAPPDATA%\Cmcoordinator\LiveSync\logs\sync.jsonl`), `appVersion` no es la esperada. Si hay dos Revit abiertos, cada uno escribe la suya.
- La fecha o la versión de `OpenProject.Revit.dll` cargada es anterior al commit que lleva la lógica.

Para el servidor: `.remote_work/server-scripts/envios_hoy.rb` (solo lectura).

## Cómo instalar Cmcoordinator
1. **Guardar el código:** commit local de los cambios y subir `<Version>` en `OpenProject.Revit.csproj` si se va a distribuir.
2. **Probar:** `dotnet test test\OpenProject.Tests\OpenProject.Tests.csproj`. Si alguna prueba falla, no se instala; si falla suelta, repítela sola para ver si es inestable.
3. **Cerrar Revit** en la versión donde vas a instalar. Sin ninguna ventana de ese año, porque con Revit abierto la DLL está bloqueada.
4. **Compilar las dos versiones, siempre con plataforma x64 y desde cero:**
   `dotnet build src\OpenProject.Revit\OpenProject.Revit.csproj -c Release-2026 -p:Platform=x64 --no-incremental`
   y lo mismo con `Release-2027`. La salida queda en `bin\x64\Release-2026\net8.0-windows` y `bin\x64\Release-2027\net10.0-windows7.0`.
5. **Comparar con lo instalado en la carpeta real** (ver la tabla de arriba):
   - **Tipos:** con el inspector de `0_Referencias/herramientas/inspector-dll_2026-10-30_074500Z`. No debe perderse ninguno.
     - **Excepción:** si desaparece `XamlGeneratedNamespace.GeneratedInternalTypeHelper`, mira `obj\x64\Release-<año>\…\GeneratedInternalTypeHelper.g.cs` y los tipos propios que usa el XAML. Si el archivo está vacío y esos tipos son públicos, WPF no lo necesita. Si el XAML usa un tipo `internal`, no instales.
   - **Archivos por huella:** normalmente cambian `OpenProject.Revit.dll`, `OpenProject.Shared.dll` y `OpenProject.Shared.pdb`, y a veces `OpenProject.Revit.deps.json`. Copia todos los que difieran.
6. **Hacer copia** de lo que vas a sustituir en `%LOCALAPPDATA%\Cmcoordinator\copias-complemento\<año>-<etiqueta>-<fecha>\`.
7. **Copiar** cada archivo pasando por `.new` y `Move-Item`, y verificar que el SHA-256 instalado es igual al compilado. Para 2026 **y** 2027, cada uno en su carpeta real.
8. **Abrir Revit y comprobar:** con los módulos, la versión cargada; en el diario, que no haya errores de carga. Después conectar y sincronizar una vez: el envío debe llevar `catalogHash`, ser pequeño y tener la `appVersion` esperada en el registro.

**Volver atrás:** con Revit cerrado, copia de vuelta los archivos de la carpeta de copia.

## Cómo instalar SaraIA en otra versión de Revit
- **Código:** el de la versión que hay que instalar. La 1.2.0, con la API de control, está en `C:\Users\Administrador\Downloads\DESARROLLO\saraia-revit-main\saraia-revit-main`. Las copias de `D:\Cmcoordinator\_analysis_saraia_revit` y `D:\saraia-revit-main` son la 1.1.0, **sin la API**. Comprueba la versión del `.csproj` y la de la DLL instalada (`ProductVersion`, que lleva el commit).
- **Compilar:** `dotnet build Bibim.Core\Bibim.Core.csproj -c R2027 -f net10.0-windows`; para 2026, `-c R2026 -f net8.0-windows`.
- **Copiar** toda la carpeta de salida a `C:\Program Files\SaraIA Revit\<año>\`.
- **Manifiesto** `SaraIA.Core.addin`, apuntando a esa DLL: en 2026, en `C:\ProgramData\Autodesk\Revit\Addins\2026\`; **en 2027, en `C:\Program Files\Autodesk\Revit\Addins\2027\`**.
- **Puerto de la API de control:**
  - desde el commit `14260f8` de SaraIA, cada versión usa el suyo: **2026 → 8757** y **2027 → 8758**, o lo que diga la lista `ports` de `%AppData%\Bibim\control_api.json`;
  - con una versión anterior, la segunda Revit que se abre se queda sin API.
- **Token:** está en `control_api.json`. No lo copies a archivos ni a informes.

## Los otros equipos
- **Cada equipo** que publique en el mismo modelo necesita la misma versión de Cmcoordinator. Un Cmcoordinator antiguo no manda versiones por elemento; el CDE lo acepta como antes y puede reemplazar el trabajo de otros.
- **Cómo llevarla:**
  - con el actualizador de Cmcoordinator, que necesita una Release con instalador autorizada por el usuario;
  - o copiando los mismos archivos verificados por SHA-256 con el procedimiento de arriba, en la **carpeta real** de cada Revit y con Revit cerrado.
- Antes de una prueba entre dos personas, confirma en el servidor que **todas** las conexiones envían `catalogHash`.

## Dos Revit abiertos a la vez
- **Comprueba cuál es cuál:** por el título de la ventana y por sus módulos. Pueden cargar versiones distintas de Cmcoordinator.
- **No conectes el mismo modelo desde los dos:** cada uno abre su sesión de publicación y una puede dejar a la otra en espera.
- **Navegador interno:** desde la 2026.10.2, cada año usa su propia caché (`BrowserCache-<año>`) y su propia sesión del CDE. Hay que iniciar sesión en cada Revit. Con un navegador antiguo, que comparte la caché, sale «El enlace o token no corresponde a la instancia y usuario de tu sesión CDE».

## Qué no hacer
- Pedir que se pruebe una lógica sin haber comprobado en los módulos que Revit carga la versión que la contiene.
- Instalar en `ProgramData` para Revit 2027.
- Copiar con Revit abierto, o solo para un año de Revit.
- Compilar sin `-p:Platform=x64`.
- Instalar sin `dotnet test` en verde, o sin copia de lo anterior.
- Publicar una Release, generar el instalador o subir a GitHub sin autorización del usuario.

## Errores que cometimos la noche del 2026-10-30
| Error | Consecuencia | Regla |
|---|---|---|
| Se mató Revit y quedaron `OpenProject.Browser.exe` huérfanos | El navegador nuevo pasó sus argumentos al viejo: pestañas `ipc/` y Revit sin sesión del CDE | Desde el commit 1191149 se cierran solos. Con una versión anterior, ciérralos a mano comprobando que su Revit ya no existe |
| Se encadenó `dotnet test` e instalación en una sola orden | Se instaló con 2 pruebas en rojo | Lee el resultado de las pruebas **antes** de cerrar Revit o instalar |
| Solo se copiaron los archivos de primer nivel | El navegador instalado siguió siendo el del 27/10 | Compara también la subcarpeta `OpenProject.Browser` |

## Al abrir Revit después de instalar
- **Aviso «Complemento sin firmar»:** bloquea Revit hasta responder. Pulsa «Cargar una vez», comprobando que el diálogo nombra a Cmcoordinator o SaraIA.
- **Sesión del CDE:** hay que pulsar «Abrir» en la pantalla «Tus instancias del CDE» del navegador interno. Sin eso, Revit no captura.
- **Aviso «Proyecto no guardado recientemente»:** bloquea la API de SaraIA. Se cierra con Cancelar.
- **`SaveAs` por la API de SaraIA:** no funciona, porque ejecuta dentro de un grupo de transacciones.
- **Probar sobre copias** del `.rvt`, nunca sobre el original.
