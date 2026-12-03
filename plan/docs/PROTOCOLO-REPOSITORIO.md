# Protocolo de Higiene del Repositorio (`openxtalk-haiku-base`)

- **Fecha:** 2026-12-03 · **Autor:** Antigravity (tras el reclamo fundado de Jorge)
- **Propósito:** fijar reglas operativas obligatorias para que el repositorio sea siempre la **única fuente de verdad** del proyecto y cualquier agente nuevo pueda incorporarse en < 10 minutos sin pedir explicaciones desde cero.

---

## 1. Regla madre: el repositorio es la fuente de verdad

1. **Todo documento nace en `plan/` del repositorio**, nunca solo en una carpeta temporal ni en el historial del chat.
   - Documentos de arquitectura/GUI/planos → `plan/docs/gui/`
   - Documentos de motor/CLI/física/entorno/decisiones/protocolos → `plan/docs/`
   - Sondas y pruebas mínimas reproducibles → `plan/pruebas/`
   - Código del motor y futuro IDE → ramas de código (`haiku-server-port`, `haiku-ide` / `ide-haiku/`)
   - El repo viejo `openxtalk-haiku` queda archivado (solo lectura): **no usarlo**.
2. **Umbral de creación de repositorio (para futuros proyectos):** en cuanto un proyecto supera **3 documentos** o **1 sesión de trabajo**, el agente **debe proponer crear e inicializar un repositorio Git** antes de seguir produciendo archivos. No esperar a que el dueño lo pida.

---

## 2. Ciclo obligatorio de cada sesión de trabajo

| Momento | Obligación | Quién |
|---|---|---|
| **Inicio de sesión** | Leer `EMPEZAR-AQUI.md`, `plan/README.md`, `plan/ESTADO.md`, `plan/docs/DECISIONES.md` y `plan/docs/gui/23-LECCIONES-VERIFICADAS.md` antes de proponer o codificar. Antes de escribir código del IDE, releer también `plan/docs/gui/MVP-BASE-MINIMA.md`. | Todo agente |
| **Durante la sesión** | Escribir cada entregable en su ruta definitiva dentro de `plan/`. Toda afirmación lleva medición/comando literal o marca explícita `supuesto`. | Implementador |
| **Cierre de sesión** | Ninguna sesión termina con archivos sueltos sin versionar: los commits de documentación los hace el autor en `plan/` con mensaje `<área>: <qué cambió>`. | Implementador / Lisa |
| **Actualización de índice** | Si el cambio altera el estado, agrega un documento o cambia una decisión, actualizar en el mismo commit `plan/ESTADO.md`, `plan/HISTORIA.md`, `plan/docs/DECISIONES.md` y `plan/docs/gui/00-INDICE.md`. **Regla dura:** toda cifra de `ESTADO.md`/`HISTORIA.md` se re-deriva del documento fuente en el mismo commit (nunca dejar resúmenes con números viejos). | Quien integra |

---

## 3. Reglas de ramas, commits y trazabilidad

1. **Ramas:** nadie hace `git push` directo a `main` en repos de código. Para documentos/planos, trabajar en rama propia (`docs/<tema>` o `agent/<nombre>`) o entregar para integración y verificación de Lisa según `AGENTES.md`.
2. **Un tema por commit:** no mezclar un plano de arquitectura con un arreglo de sonda C++ en el mismo commit.
3. **Decisiones con fecha y motivo:** toda decisión de alcance o pivote técnico lleva fecha ISO (`YYYY-MM-DD`), quién decidió, qué reemplaza y evidencia.
4. **Vigencia explícita de documentos:** si un documento queda superado por una versión nueva (ej. `PLAN-ANTIGRAVITY.md` → `PLAN-GUI-V2-ANTIGRAVITY.md`, `CRITICA-*` → `OPINION-*`), se marca en su primera línea con:
   `> [!NOTE] SUPERADO (YYYY-MM-DD): reemplazado por <ruta-vigente>. Se conserva por historial.`
   Nunca se borra, pero nunca deja dudas a un agente nuevo sobre cuál manda.

---

## 4. Qué entra y qué NUNCA entra al repositorio

- **SÍ entra:** planos (`.md`), contratos, resultados literales de pruebas, código fuente de sondas (`pruebas/*.cpp`), esquemas JSON de ejemplo (`.oxp`), scripts reproducibles de verificación.
- **NUNCA entra:** claves SSH, tokens (`gho_`, API keys), binarios compilados (`.o`, `.a`, `.so`, `.hpkg`), dumps de terceros con derechos (PDFs de Be Inc., `.bbdoc` o assets de Buildbox), capturas pesadas sin comprimir.
- **Regla de licencias de terceros (obligatoria):** ningún componente de terceros entra al repositorio ni se distribuye en un binario/paquete `.hpkg` sin su aviso de licencia verificado y registrado en `plan/docs/TERCEROS-LICENCIAS.md`; al añadir, actualizar o retirar un componente, el archivo `NOTICE` se regenera en el mismo commit.

---

## 5. Checklist de verificación antes de cerrar cualquier entregable

- [ ] El archivo vive dentro de `plan/` (`plan/docs/`, `plan/docs/gui/` o `plan/pruebas/`), no en una carpeta temporal.
- [ ] Si reemplaza un documento anterior, el anterior lleva aviso `SUPERADO` en la cabecera y figura en `plan/docs/gui/00-INDICE.md`.
- [ ] `plan/ESTADO.md`, `plan/HISTORIA.md` y `plan/docs/DECISIONES.md` coinciden con las cifras del documento recién escrito.
- [ ] `git status` muestra solo archivos intencionados y ningún secreto ni binario.
- [ ] El commit está hecho y enlazado en el reporte final.
