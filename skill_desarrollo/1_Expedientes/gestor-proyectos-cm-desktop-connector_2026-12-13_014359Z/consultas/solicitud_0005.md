---
version: "0001"
fecha: "2026-12-15"
---

# Solicitud 0005 · Cerrar sesión e iniciar sesión dentro del cuerpo

Versión del documento: 0001

Pedidos del usuario del 15/12/2026, en orden:

1. «Vamos a resolver algunas cosas pero primero a que agregar el cerrar sesión, en lo cual tenemos que agregar arriba de "Ir a la carpeta"» (con captura de la ventana). Se añadió el botón «Cerrar sesión» al panel de cuenta (ajuste 3m del seguimiento 0004).
2. «No crees el instalador, compila aquí mismo directo»: las entregas se instalan con `compilar_ninja.ps1`; no se genera instalador.
3. Con una captura tras pulsar el botón: «No está cerrando la sesión actual y creaste un inicio de sesión externo; si te acuerdas, el cuerpo tiene un inicio de sesión. Investiga y dime qué sugieres, aún no desarrolles». Diagnóstico y propuesta en el seguimiento 0004 (ajuste 3n).
4. «¿Me estás diciendo que va a haber otra ventana en vez de usar el cuerpo?»: aclarado que no; todo va en el cuerpo.
5. «Hazlo» y «haz el desarrollo y documenta como expediente».

- **Modo:** implementación autorizada en `D:\cm_desktop_connector`, con compilación e instalación local directa (sin instalador) y documentación en este expediente.
- **Qué se pide:** que «Cerrar sesión» se note en toda la ventana y que «Iniciar sesión» (y cualquier petición de credenciales del CDE) se resuelva en el cuerpo de la ventana principal, con el mismo formulario del paso 2 del alta, sin cuadros ni ventanas de navegador aparte.
- **Decisión del usuario:** opción B de la propuesta (la cuenta y lo marcado se conservan; no se quita la cuenta).
- **Fuera de lo autorizado:** subir a GitHub, abrir PR, publicar o generar instalador; crear cuentas, iniciar sesión o cerrar la sesión real del usuario sin su permiso.
