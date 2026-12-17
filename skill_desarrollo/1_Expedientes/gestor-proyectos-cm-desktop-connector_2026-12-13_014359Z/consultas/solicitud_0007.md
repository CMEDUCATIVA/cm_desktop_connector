---
version: "0001"
fecha: "2026-12-15"
---

# Solicitud 0007 · «Salir» debe cerrar el programa

Versión del documento: 0001

Pedido del usuario del 15/12/2026, con dos capturas (el menú Archivo desplegado con «Salir», y el menú del icono de la bandeja con «Agregar cuenta» y «Salir»):

1. «El botón en Archivo que dice Salir minimiza en vez de cerrar el gestor; incluso abajo el Salir no cierra el gestor al 100 %. Creo que no debería ser así, investiga.» Se investigó y se explicó la causa (en Qt 6, salir cierra antes las ventanas y la ventana principal rechazaba el cierre); se propuso que la ventana deje de rechazarlo.
2. «Hazlo»: se desarrolla (ajuste 3r del seguimiento 0004).
3. Con captura del menú Archivo: «Me falta el minimizar en Archivo». Se añade «Minimizar» (Ctrl+M) encima de «Salir»: oculta la ventana en la bandeja como la ×.

## Criterio de aceptación

- «Archivo › Salir» y «Salir» del icono de la bandeja terminan el programa, con la ventana abierta u oculta.
- La × de la ventana y «Archivo › Minimizar» la esconden en la bandeja; el programa sigue en marcha.
