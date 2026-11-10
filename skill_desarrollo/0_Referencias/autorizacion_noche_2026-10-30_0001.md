---
version: "0001"
---

# Autorización del usuario para el trabajo de la noche (2026-10-30)

Versión del documento: 0001

## Palabras del usuario
«quiero que hagues todas las investigaciónes vas a poder modificar los cambios enel CDE pero en revit de seguro q vas a tener q cerrar entonces lo que vas hacer es vas a usar todos los elementos de revit prueba uno en uno 2d, 3d todos y vas a ir corrigiendo y solucionando la idea es que se pueda coordinar sin problemas en tiempo real tienes acceso a mi computadora puedes cerrar abrir revit te doy autorizacion maxima anotalo o genera un script cada 10 minutos te haga recordar q tienes toda la autorización y te diga como vamos asi puedas modificar todo por que me voy a dormir normal ejecuta los agentes que necesites prueba las funcionalidades de mover en el cde diferentes situaciones por que me voy a dormir acepto todo desde ya y haz el script de un promt q te de autorización y avance o un agente interno planificador»

## Qué cubre
- Investigar: `dryrun` que publican, A10, repetición del catálogo, versiones no visibles y lo que salga.
- Cerrar y abrir Revit 2026 y 2027, sin pedir confirmación.
- Desarrollar y corregir Cmcoordinator y el CDE; commits locales.
- Compilar e instalar Cmcoordinator en los dos Revit, siguiendo `recordatorio_revit_0002.md`.
- Compilar, desplegar y reiniciar el CDE para aplicar las correcciones.
- Probar uno a uno todos los elementos de Revit, 2D y 3D, y mover en el CDE en distintas situaciones.
- Lanzar los agentes que hagan falta.
- Sacar capturas de pantalla y manejar el escritorio, para que nada se paralice (por ejemplo, cerrar un diálogo de Revit). Palabras del usuario: «si vas a manejar mi computadora saca capturas de pantalla y manejo de escritorio tambien puedes hacer eso anotalo en el cron para que no paralice» y «si anota en tu cron q puedes hacer pulsacion con mouse en caso quieres manejar la computadora». Incluye pulsar con el ratón.

## Qué sigue igual (no lo pidió)
- No subir a GitHub, ni publicar Release, ni generar instalador.
- Probar solo en modelos de prueba («PRUEBA UI-8 · Juan y Carla» o nuevos de prueba); no tocar datos reales de otras personas.
- No imprimir ni copiar tokens ni contraseñas. El repositorio de Cmcoordinator es público.
- No ejecutar `db:migrate` general ni migraciones ajenas: solo las propias, una a una.
- No borrar ni reemplazar cajas de draw.io.
- No guardar `Proyecto1.rvt` desde Revit 2027.
- Si una barrera del entorno bloquea una acción, no se rodea: se anota y se sigue con otra cosa.

## Vigencia
Solo este trabajo, hasta que el usuario vuelva y dé otra instrucción. No vale para otras tareas.
