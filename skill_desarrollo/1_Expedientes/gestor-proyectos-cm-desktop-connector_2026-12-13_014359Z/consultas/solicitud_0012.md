---
version: "0002"
fecha: "2026-12-16"
---

# Solicitud 0012 · El alta exige una carpeta vacía; debería revisar y poner al día con el CDE en los dos sentidos

Versión del documento: 0002 (la 0001: diagnóstico y propuesta; la 0002: decisión del usuario, respuesta sobre las versiones y desarrollo como ajuste 3z)

Pedido del usuario del 16/12/2026 (captura del paso «Dónde guardar tus proyectos» con «Por favor, elije una carpeta vacía para la sincronización local» y el Explorador con F:\NUBE_CDE_001 que ya contiene «CMEDUCATIVA CONSTRUCTORA»): «Me sale así. Lo que debe hacer, creo, es revisar y empezar a actualizar de acuerdo al CDE y viceversa, como funciona Nextcloud. Investiga.»

## Diagnóstico

1. **El aviso es del asistente nuevo de Nextcloud 35, no del fork.** `AccountWizardController::updateLocalSyncFolderState` (`src/gui/wizard/accountwizardcontroller.cpp:1554-1557`) rechaza la carpeta si tiene cualquier entrada (`localFolderContainsData`), salvo cuando la carpeta la impone el administrador. La pestaña de alta del fork solo muestra ese error (`accountsetuptab.cpp:532`). El asistente clásico de Nextcloud (el de ventanas Qt, retirado en la 35) ofrecía en este caso dos opciones: «Conservar los datos locales» (sincroniza y funde) o «Empezar de cero» (vacía la carpeta); la 35 se quedó solo con exigir carpeta vacía.
2. **Por qué el usuario llega aquí:** «Cerrar sesión» quita la cuenta y la carpeta de sincronización, pero deja los archivos en el disco (decidido en la solicitud 0006; además ahora los proyectos marcados están descargados enteros, ajuste 3y). Al dar de alta la cuenta otra vez en la misma carpeta, el asistente la ve con datos y la rechaza. Lo mismo le pasaría a cualquiera que quiera usar una carpeta donde ya tiene su trabajo.
3. **El motor ya sabe «revisar y poner al día en los dos sentidos»:** es lo que hace su descubrimiento cuando una carpeta tiene archivos sin registro en el diario (`src/libsync/discovery.cpp`, `processFileAnalyzeRemoteInfo` / `processFileAnalyzeLocalInfo` / `processFileConflict`):
   - archivo igual en el equipo y en el CDE (mismo tamaño y fecha, o misma suma de comprobación): se da por sincronizado, sin transferir nada;
   - archivo distinto en los dos lados: se conserva el del CDE y el local queda como copia de conflicto («… (conflicted copy …)»), que la pestaña Archivos ya marca como Conflicto;
   - archivo solo en el equipo, dentro de un proyecto marcado: se sube al CDE;
   - archivo solo en el CDE: se descarga (o queda como marcador si el proyecto no está fijado);
   - archivo solo en el equipo dentro de un proyecto **no marcado** (en la lista de exclusión): se ignora y se conserva, no se sube ni se borra (`processBlacklisted`: sin registro en el diario → `IGNORE`).
   Con archivos virtuales, los archivos existentes que ya coinciden se convierten en marcadores hidratados (`convertToPlaceholder` en `syncengine.cpp:377` y `propagatedownload.cpp:511`), así que la carpeta queda como si la hubiera descargado el programa.
4. **Lo que el fork hace en el primer arranque encaja con eso:** la carpeta nueva espera la lista de proyectos (3t) y excluye todo hasta que la persona marca; las carpetas de proyectos que ya estaban en el disco quedan ignoradas (no se borran) hasta que se marca su proyecto; entonces el motor las funde con el CDE como se describe arriba y, con el 3y, las fija en este equipo.
5. **Riesgos a tener en cuenta:** (a) una carpeta que no es de proyectos (por ejemplo «Documentos» entera) sincronizaría todo lo que haya en una carpeta cuyo nombre coincida con un proyecto; (b) una carpeta que fue raíz de CfApi de otra cuenta puede conservar marcadores sin hidratar de aquella, que Windows ya no sabe leer (al quitar la cuenta se desregistra la raíz, `VfsCfApi::unregisterFolder`, sin convertir los marcadores); hoy no es el caso del usuario porque los proyectos marcados están descargados enteros; (c) `Vfs::checkAvailability` sigue comprobando que la carpeta pueda ser raíz de CfApi.

## Sugerencias

- **A (recomendada). Admitir la carpeta con contenido y decirlo, como hacía el asistente clásico con «Conservar los datos locales».** En el fork, en vez del error: un aviso en el paso de la carpeta, «Esta carpeta ya tiene archivos: se conservan y se comparan con el CDE. Lo que esté igual se da por sincronizado; lo que solo esté aquí se sube cuando marques su proyecto; si un archivo cambió en los dos sitios, se guardan las dos versiones», y se puede continuar. El motor hace el resto, sin código nuevo de fusión. Cambio: en `AccountWizardController` sustituir el error por un estado «carpeta con contenido» (propiedad nueva), y en `AccountSetupTab` mostrarlo como aviso, no como error; prueba en `testaccountwizardcontroller.cpp` (carpeta con archivos: sin error, aviso, se puede terminar) y en `testmainwindow.cpp` (la pestaña muestra el aviso y deja continuar); y una prueba con `FakeFolder` que demuestre la fusión: archivo igual sin transferencia, local nuevo subido, distinto en conflicto, local en proyecto excluido conservado.
- **B. Además de A, limpiar marcadores huérfanos de CfApi** al elegir una carpeta que fue raíz de otra cuenta: convertirlos a archivos normales o avisar. Solo si aparece el caso.
- **C. Mantener la exigencia de carpeta vacía** (lo de la 35) y que «Cerrar sesión» ofrezca vaciar la carpeta. Va contra lo que pidió el usuario (conservar los archivos al cerrar sesión).

De paso, con A: el texto del paso «Los archivos se descargan cuando los abres; hasta entonces no ocupan espacio» ya no es cierto desde el 3y para los proyectos marcados; pasaría a «Los proyectos que marques se descargan en este equipo; los demás no ocupan espacio».

## Criterio de aceptación (si se aprueba A)

- Con F:\NUBE_CDE_001 con «CMEDUCATIVA CONSTRUCTORA» dentro, el paso de la carpeta muestra el aviso y deja terminar el alta.
- Tras marcar ese proyecto: los archivos iguales no se vuelven a descargar ni subir; un archivo añadido solo en el equipo aparece en el CDE; uno cambiado en los dos sitios deja copia de conflicto; nada se borra.
- Una carpeta de proyecto que está en el disco pero cuyo proyecto no se marca sigue en el disco, sin subir ni borrar.

## Decisión del usuario (16/12/2026)

«Sí, me vale A. Así, ya sea si subo en mi PC o si está en la nube, todo se sincroniza y mantiene igualdad; esa es la idea. Si hay igualdad se va a fundir, y está bien; e incluso en la nube debe verse como versión nueva, ¿no crees?»

Respuesta dada:

- **Un archivo cambiado solo en el equipo** se sube, y el CDE guarda el anterior como versión (Nextcloud lo hace solo): en la nube se ve como versión nueva sin hacer nada más.
- **Un archivo cambiado en los dos sitios** no puede fundirse (son dos contenidos distintos): se queda el del CDE y el de este equipo pasa a copia de conflicto «… (conflicted copy …)». Nextcloud dejaba esa copia solo en el equipo salvo que el servidor anunciara la capacidad `uploadConflictFiles`; el fork la sube siempre, así los dos lados tienen los dos archivos y la persona decide en el CDE cuál vale.
- Lo igual se da por sincronizado sin transferir; lo que solo está en un lado se copia al otro (dentro de un proyecto marcado); nada se borra.

## Desarrollado como ajuste 3z (seguimiento 0004)

- `AccountWizardController`: estado «carpeta con contenido» (`localSyncFolderHasContent`) en vez del error; la carpeta queda válida.
- `AccountSetupTab`: aviso en el paso de la carpeta con el texto de la sugerencia A; texto del paso «Los proyectos que marques se descargan en este equipo; los demás no ocupan espacio».
- `Capabilities::uploadConflictFiles()` siempre verdadero (salvo `OWNCLOUD_UPLOAD_CONFLICT_FILES`).
- Pruebas: `folderWithContentIsKeptAndSaid`, `testFolderStepSaysThatTheFolderHasContent`, `testFolderWithContentIsMergedWithTheCde` (los cuatro casos del criterio de aceptación con `FakeFolder`, más la copia de conflicto en el CDE). Regresión demostrada; instalado el 16/12 a las 16:13.
- Sin desarrollar: B (marcadores huérfanos de CfApi de otra cuenta).
