---
version: "0002"
fecha: "2026-12-16"
---

# Solicitud 0014 · En la carpeta del proyecto no se puede crear, renombrar ni modificar

Versión del documento: 0002 (la 0001: diagnóstico desde el PC; la 0002: causa confirmada en el servidor del CDE)

Pedido del usuario del 16/12/2026: «Ahora no puedo crear, cambiar nombre, en la carpeta del archivo de la PC, ni modificar. Investiga.»

## Diagnóstico

1. **Windows lo impide a propósito.** `F:\NUBE_CDE_001\CMEDUCATIVA CONSTRUCTORA`, sus subcarpetas y sus archivos tienen una regla que deniega a «Usuarios» borrar, escribir, añadir archivos o subcarpetas y borrar contenido (`icacls`: `BUILTIN\Usuarios:(DENY)(D,WD,AD,WEA,DC)`), y el atributo de solo lectura. La raíz `F:\NUBE_CDE_001` no la tiene.
2. **La pone Nextcloud porque el CDE dice que es de solo lectura.** Cada carpeta y archivo llega del CDE con sus permisos (`oc:permissions`). Para todo «CMEDUCATIVA CONSTRUCTORA» llega `G` (solo lectura), y Nextcloud lo aplica en el disco: `setFolderPermissions(…, ReadOnly)` cuando faltan los permisos de escritura (`src/libsync/owncloudpropagator.cpp:1538-1548`). Lo hace igual el Nextcloud oficial.
3. **No es de un proyecto solo, ni de hoy.** En todas las pasadas del 16/12 (11:34, 13:00, 13:21, 14:31, 14:48, 14:54 y 16:49), las 32 carpetas de la raíz y todo su contenido llegan con `G`. La regla de denegación ya se detectaba a las 13:21 («Detected access denied ACL: assuming read-only»). Los cambios de hoy en el programa no tocan los permisos.
4. **Nunca se ha escrito en el CDE desde el programa.** En los registros no hay ni un `PUT`, `MKCOL`, `MOVE` ni `DELETE` de archivos; los únicos `DELETE` son de la contraseña de aplicación al cerrar sesión.
5. **Qué significa `G` en la pasarela del CDE** (`conectar-almacenamiento…/consultas/solucion_0005.md`, apartado 3.4): nivel «Descargar» o «Revisar» en la carpeta. «Cargar» daría `GCK` (crear) y «Editar» o «Administrar» `GWDNVCK` (todo). Las letras salen de la matriz de permisos del CDE. La escritura (subir, crear carpeta, renombrar, borrar) es la fase 2 de esa pasarela; no consta en el expediente que esté terminada.
6. **Afecta a lo prometido en el ajuste 3z.** El aviso de la carpeta con contenido dice que «lo que solo esté aquí se sube», y las copias de conflicto se suben. Con `G`, Nextcloud no sube nada a esas carpetas: lo local queda como error de permiso o se restaura.

No se pudo comprobar desde aquí cuál es la causa en el CDE: si el usuario tiene «Descargar» en esos proyectos, o si la pasarela da `G` siempre porque la escritura no está activada. Hace falta mirar el CDE.

## Sugerencias

- **A (recomendada). Revisarlo en el CDE.** Ver el nivel del usuario en «CMEDUCATIVA CONSTRUCTORA» y qué letras devuelve la pasarela para él. Si la escritura (fase 2) no está desplegada, ese es el trabajo pendiente; si está, ajustar el nivel o la matriz. Cuando el CDE dé `GWDNVCK`, Nextcloud quita solo la regla de denegación en la siguiente pasada, sin tocar el programa. Necesita acceso al CDE o a quien lo mantiene.
- **B (complementaria, en el programa). Decirlo.** En la pestaña Proyectos y en el detalle, «Solo lectura en el CDE» cuando el proyecto llega sin permisos de escritura; y que el aviso del alta diga «se sube si tienes permiso de escritura en el CDE».
- **No recomendado:** quitar la regla en el PC. Lo hecho en local no llegaría al CDE y Nextcloud lo trataría como error o lo restauraría.

## Mientras tanto

Para subir o cambiar archivos de ese proyecto, el navegador del CDE (si allí el nivel lo permite), o trabajar en una carpeta fuera de F:\NUBE_CDE_001.

## Causa confirmada en el servidor (16/12/2026, lectura por SSH en 192.168.1.50, autorizada por el usuario)

Solo se leyó; no se cambió nada. La contraseña la dio el usuario en la conversación y no se guarda en el expediente.

- **La pasarela del escritorio está en la fase 1, solo bajada.** `plugins/almacenamiento/app/services/almacenamiento/escritorio/listado.rb`, cabecera: «Fase 1 (solo bajada): todo con el permiso "G" (leer); el cliente no intenta subir, renombrar ni borrar». La constante `LEER = "G"` se pone a la raíz, a cada proyecto, a cada carpeta y a cada archivo (líneas 90, 97, 103 y 107), sea cual sea el nivel de la persona.
- **Tampoco admite escrituras.** `config/routes.rb:318`: `remote.php/dav/files/:login(/*ruta)` solo con `propfind`, `get` y `head`. No hay `PUT`, `MKCOL`, `MOVE` ni `DELETE`; un `PUT` del programa no llegaría al Almacenamiento.
- **Conclusión:** no depende del nivel del usuario ni del programa. Mientras la pasarela sea de solo bajada, ninguna carpeta del escritorio se puede modificar, para nadie.

## Qué falta (en el CDE, no en el programa)

La fase 2 del plan de la pasarela (`conectar-almacenamiento…/consultas/solucion_0005.md`, apartado 3.8):

1. Permisos reales: las letras salen de la matriz de cada acción (`Acceso#puede_accion?`): «Descargar/Revisar» `G`; «Cargar» `G` en archivos y `GCK` en carpetas; «Editar/Administrar» `GWDNV` y `GWDNVCK`; carpetas del sistema sin `D N V`.
2. `PUT` (subir y nueva versión), `MKCOL` (carpeta nueva), `MOVE` (renombrar y mover), `DELETE` (a la papelera), con versiones, quién y cuándo, `412` si el archivo cambió en el CDE y `507` con la cuota llena.
3. Que un cambio de permisos cambie los `etag` afectados, para que el programa quite o ponga el bloqueo.
4. Después, fase 3: subida por trozos y fecha de modificación (archivos grandes, reanudar).

En el programa no hace falta tocar nada para esto: cuando el CDE dé otras letras, Nextcloud quita la regla de denegación en la siguiente pasada. La sugerencia B (decir «Solo lectura en el CDE» y corregir el aviso del alta) sigue valiendo mientras tanto.
