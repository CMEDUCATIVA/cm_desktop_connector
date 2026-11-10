---
version: "0001"
---

# Runtime IFC local para Cmcoordinator

Versión del documento: 0001

Python3.14 instalado C:/Python314/python.exe; entorno dedicado C:/Users/Administrador/AppData/Local/Cmcoordinator/Runtime. Ejecutable Scripts/python.exe, ifcopenshell0.9.0.post1 oficialPyPI (rueda py314win64), dependencias aisladas numpy/shapely/lark/etc. No se modifica Python global. Fuente descargada bajo skill_desarrollo/IfcOpenShell-0.9.0 no es este runtime. Preparación reproducible tools/setup-ifc-runtime.cmd y requirements.txt fijado; exportador acepta COORDINATOR_PYTHON equivalente. Comprobado import y generación/reapertura/validación/geometry real de IFC. Evidencia de pip en ejecución cmcoordinator-bim-ifc_2026-10-16, privada y excluidaGit.
