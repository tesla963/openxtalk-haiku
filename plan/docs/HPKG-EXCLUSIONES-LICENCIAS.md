# Manifiesto de Inclusiones y Exclusiones de Licencias para `.hpkg` (A3 y A4)

- **Fecha:** 2026-12-03 · **Autor:** Antigravity (ejecución de A3 y A4 de `plan/docs/EXPEDIENTE-LICENCIAS.md`)
- **Propósito:** lista cerrada y verificable que el script de empaquetado `.hpkg` de Haiku debe cumplir (y validar automáticamente antes de emitir el paquete).

---

## 1. Archivos legales OBLIGATORIOS dentro de todo `.hpkg` (A1 y A4)

| Archivo en el repo | Destino en el `.hpkg` | Motivo legal |
|---|---|---|
| `LICENSE` | `data/licenses/OpenXTalk-Beyond/LICENSE` | Texto íntegro de GNU GPL v3 (obligatorio) |
| `LICENSE-EXCEPTION.md` | `data/licenses/OpenXTalk-Beyond/LICENSE-EXCEPTION.md` | Permiso adicional GPLv3 §7 (ATL y OpenSSL) |
| `NOTICE` | `data/licenses/OpenXTalk-Beyond/NOTICE` | Avisos BSD/MIT/IJG/libpng/zlib/Bullet/Qt3D + oferta de código fuente GPLv3 §6; también mostrado en el diálogo «Acerca de» de `OxtIDE` |
| `NOTICE-OF-MODIFICATIONS.md` | `data/licenses/OpenXTalk-Beyond/NOTICE-OF-MODIFICATIONS.md` | Registro de modificaciones exigido por GPLv3 §5(a) |

---

## 2. Rutas EXCLUIDAS obligatoriamente de todo `.hpkg` de Haiku (A3)

El empaquetador `.hpkg` **debe fallar con `EXIT != 0`** si cualquiera de estas rutas o binarios aparece en el árbol de empaquetado:

| Ruta / binario excluido | Motivo |
|---|---|
| `ide/` | IDE legado de OpenXTalk Lite (contiene ítems sin licencia y cláusula anti-LiveCode); reemplazado por `ide-haiku/` (GPLv3 propio) |
| `toolchain/gentle/`, `gentle*` | GENTLE 97 Campus Edition: prohibida su redistribución y uso comercial |
| `toolchain/reflex/`, `reflex*` | Parte de GENTLE 97 |
| `lc-compile`, `lc-compile-ffi-java` | Contienen código/runtime generado por GENTLE (GPLv2) hasta completar `PLAN-SUSTITUCION-GENTLE.md` |
| `thirdparty/libcef/` | No existe para Haiku; fuera de alcance |
| `thirdparty/headers/` | Cabeceras solo de Linux |
| `thirdparty/tools/` | Herramientas build-time Android (`apkbuilder`) y `perfect.c` sin texto de licencia |
| `thirdparty/libskia/` *(a partir de F2)* | Retirado en fase F2 al pasar 100 % a widgets nativos de Haiku |
