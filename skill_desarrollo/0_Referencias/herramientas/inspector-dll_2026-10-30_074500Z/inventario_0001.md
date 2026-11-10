---
version: "0001"
---

# Inspector de DLL (tipos y modo de compilación)

Versión del documento: 0001

- **Qué hace:** lista los tipos de una DLL de .NET y si se compiló sin optimizar. Sirve para comparar la DLL nueva de Cmcoordinator con la instalada antes de reemplazarla, sin perder ningún tipo (ver `0_Referencias/recordatorio_revit_0002.md`).
- **Preparación:** `dotnet build scripts -o <scratchpad>\insp\bin`. Usa .NET 8 y `System.Reflection.Metadata`, que viene con el SDK.
- **Uso:** `insp.exe <dll> <salida.txt>`. La primera línea da `tipos=N modo=…` y las siguientes, un tipo por línea. Para comparar dos DLL, pasa las dos salidas por `Compare-Object`.
- **Comprobado:** 2026-10-30, con el SDK 10.0.203. La DLL instalada del 27/10 tenía 139 tipos; la nueva, 140 (`ISyncRejection`).
