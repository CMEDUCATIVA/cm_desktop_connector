---
version: "0002"
fecha: "2026-12-16"
---

# Solicitud 0009 · Al conectar se crean las carpetas de todos los proyectos sin haber marcado ninguno

Versión del documento: 0002 (la 0001 recogía los pedidos 1 y 2)

Pedido del usuario del 16/12/2026, con captura de la ventana (913 proyectos, «0 de 913», «En pausa», «Última sinc.: hoy 11:39») y del Explorador con la carpeta F:\NUBE_CDE_001 llena de carpetas con icono de nube:

1. «Al darle Conectar, crea carpetas y empieza a sincronizar pese a que no seleccioné cuál sincronizar; investiga.» Se investigó: la carpeta nueva nacía en pausa a la espera de la lista de proyectos, pero esa pausa la quita el botón de reanudar, «Reanudar ahora» o el temporizador de «Pausar durante…», y una sincronización antes de que llegue la lista (54 s en la captura) crea un marcador por cada carpeta del CDE. Se propuso que la espera no dependa de la pausa.
2. «Hazlo»: se desarrolló (ajuste 3t del seguimiento 0004).
3. Tras instalar el 3t y dar de alta la cuenta de nuevo (12:31): «Sigue apareciendo proyectos y se sincroniza, además analiza la lista, pero ni siquiera seleccioné qué proyectos; no debería pasar eso» (captura: panel «Esperando la lista de proyectos del CDE», «Actualizando la lista desde el CDE… (12 s)», Explorador con F:\NUBE_CDE_001 llena de carpetas con icono de nube). Se investigó: no hubo ninguna sincronización; las carpetas las creó la población bajo demanda de Windows (el Explorador abre la carpeta y pide su contenido al proveedor de archivos en la nube), que no pasa por la sincronización ni por la espera. Se corrige (ajuste 3u).

## Criterio de aceptación

- Una carpeta recién creada no sincroniza por ningún camino (reanudar, F5, temporizador) hasta que llega la lista de proyectos y todos quedan excluidos; la espera sobrevive a un reinicio.
- Mientras espera, abrir la carpeta en el Explorador no crea nada: la población bajo demanda devuelve una carpeta vacía (pedido 3).
- Mientras espera, el panel de control dice «Esperando la lista de proyectos del CDE» y no ofrece pausar, reanudar ni sincronizar.
- Cuando llega la lista, la primera sincronización retira de este equipo las carpetas de proyectos no marcados, y los proyectos que se marquen se sincronizan como hasta ahora.
