# ENCARGO — Ingeniería inversa de Buildbox (para Antigravity)

**Emitido por:** Lisa, por orden de jorge · **Fecha:** 2026-12-02, noche
**Presupuesto de trabajo:** **2 horas de investigación activa** (ni más, ni menos). Escribe notas parciales cada 15 minutos.
**Autorización de jorge:** amplia y explícita. Puedes abrir Buildbox, ejecutarlo, inspeccionarlo, copiar el proyecto de prueba a un directorio de trabajo, leer su bundle, leer sus preferencias, usar la red y YouTube. **No hay trabas.** Las únicas reglas están en §6.

---

## 1 · Objetivo

Producir un **informe exhaustivo** que responda una sola pregunta:

> ¿Qué hay que saber y qué hay que construir para hacer un *equivalente* de Buildbox 3 (y entender el 2) con **Python + Qt3D** sobre Haiku?

No es «copiar Buildbox». Es **entender su modelo mental, sus piezas y sus requisitos**, para diseñar el nuestro.

---

## 2 · Qué tienes delante (datos verificados por Lisa)

| Cosa | Ruta / dato |
|---|---|
| App | `/Applications/Buildbox.app` — 412 MB |
| Ejecutable | `Contents/MacOS/Buildbox` — 176.812.320 B, compilado 28-jul-2021 (Intel, corre por Rosetta 2) |
| Versión | **3.4.2.5221** · bundle `com.eightcell.buildbox` |
| Frameworks | `Contents/Frameworks/` — **33 de Qt**, incluidos `Qt3DCore`, `Qt3DRender`, `Qt3DExtras`, `Qt3DAnimation`, `Qt3DInput`, `Qt3DLogic`, `QtOpenGL`, `QtWebEngine*`, `QtMultimedia`, `QtGamepad` |
| Datos / preferencias | `~/Library/Preferences/com.eightcell.buildbox3/` |
| Proyecto de prueba | `~/Documents/preuba buildbox.bbdoc` — 2.022.155 B (20-sep-2026) |
| Manual oficial | https://www.buildbox.com/help/buildbox-3-manual/ |
| Páginas ya vistas | `general-workspace-overview` · `mind-map` |
| Historial | sesión del 20-sep-2026: se usó el tutorial y se vio el botón **+ Add Brainbox**, el modelo *World → Scene → Scene Tree*, Smart Assets, Node Map |

**Punto de partida técnico ya establecido**: el 3D de Buildbox **es Qt3D sobre OpenGL**. Eso significa que el motor de render de nuestro clon ya existe; lo que hay que replicar es **el estudio** (editor, modelo de datos, lógica, exportación).

---

## 3 · Plan de las 2 horas (sugerido, puedes reordenar)

| Tramo | Trabajo | Producto parcial |
|---|---|---|
| 0:00–0:15 | Inventario del bundle: `Info.plist`, frameworks, `strings` selectivo, `otool -L`, recursos, idiomas, extensiones de archivo declaradas | lista de componentes |
| 0:15–0:45 | **Manual 3.x**: recorrer el índice completo y resumir cada sección (Workspace, World, Scene, Asset, Options, Mind Map, Node panels, Animation, Atlas, Export, Project Settings) | mapa conceptual oficial |
| 0:45–1:15 | **Buildbox abierto**: crear un proyecto, añadir escena, assets, un Brainbox, guardar; **capturas de pantalla** de cada panel; anotar cada campo del panel de opciones | modelo de datos observable + capturas |
| 1:15–1:40 | **Anatomía de `.bbdoc`**: ¿ZIP? ¿plists? ¿packs `PTModel*`? ¿JavaScript embebido? Abrirlo como contenedor (sin descompilar binarios) y describir la estructura | esquema del contenedor |
| 1:40–2:00 | **YouTube**: 3–5 videos de Buildbox 3 (y 1–2 de Buildbox 2) con `yt-dlp` para subtítulos; anotar funciones que no están en el manual | lista de videos + hallazgos |
| cierre | Escribir el informe con lo que haya. **Mejor un informe honesto e incompleto que uno inventado y completo.** | informe |

Si en algún tramo te atascas más de 15 minutos, **anota el muro y sigue** con el tramo siguiente.

---

## 4 · Qué debe contener el informe (secciones obligatorias)

1. **Resumen ejecutivo** — 10 líneas, con veredicto.
2. **Inventario técnico del bundle** — frameworks, dependencias, recursos, tipos de archivo que declara, indicios del motor.
3. **Modelo conceptual del manual** — cómo Buildbox describe su propio mundo: World, Scene, Scene Tree, Asset, Node, Brainbox, Options, Animation, Atlas, Export. Con citas de la URL.
4. **Modelo de datos observable** — qué campos tiene cada tipo de objeto, con capturas. Esta es la sección más valiosa para nosotros.
5. **Anatomía del proyecto `.bbdoc`** — estructura del contenedor, nombres de los packs, qué parece ser cada cosa, dónde vive el JavaScript, cómo se relaciona con lo que se ve en la UI.
6. **Catálogo de Brainboxes y nodos** — inventario lo más completo posible, sacado de la interfaz (no del código): nombre, para qué sirve, campos.
7. **Requisitos funcionales para nuestro clon** — tabla con: requisito, prioridad (imprescindible / deseable / prescindible), complejidad, si Qt3D lo cubre.
8. **Exportación** — qué produce Buildbox al exportar, para qué plataformas, qué runtime usa, qué archivos deja.
9. **Buildbox 2 (2D)** — qué aporta distinto y qué se puede aprender de él.
10. **Hallazgos de YouTube** — tabla: URL, qué se vio, qué función muestra que no esté en el manual.
11. **Riesgos y límites legales** — breve: qué es legítimo (comportamiento, interoperabilidad) y qué no (copiar código, assets o su formato propietario).
12. **Veredicto de viabilidad con Python + Qt3D** — por pieza, con esfuerzo estimado y qué falta probar.
13. **Plan de tres etapas** para nuestro estudio de escenas.
14. **Fuentes** — todas las URLs, rutas y comandos usados.

---

## 5 · Entregables

| Entregable | Ruta |
|---|---|
| **Informe final** | `~/.hermes/work/haiku-kn/buildbox/INFORME-RE-BUILDBOX.md` |
| Notas parciales (cada 15 min, se añaden) | `~/.hermes/work/haiku-kn/buildbox/NOTAS-PARCIALES.md` |
| Capturas de pantalla | `~/.hermes/work/haiku-kn/buildbox/capturas/` |
| Transcripciones de videos | `~/.hermes/work/haiku-kn/buildbox/videos/` |
| Copia de trabajo del proyecto | `~/.hermes/work/haiku-kn/buildbox/proyecto/` |

Las notas parciales son obligatorias: si el tiempo se acaba, ahí queda todo.

---

## 6 · Reglas (las únicas)

1. **No modificar** `/Applications/Buildbox.app` (solo leer). Trabaja sobre **copias**.
2. **No borrar nada**. Si algo estorba, se mueve a `buildbox/cuarentena/`.
3. **No descompilar ni parchear** el binario. `strings`, `otool -L`, `file`, `ls`, lectura de plists y abrir contenedores: **sí**. Desensamblar o extraer código para reutilizarlo: **no**.
4. **No copiar assets, iconos ni plantillas** de Buildbox a nuestro proyecto. Se describen, no se llevan.
5. **No publicar** nada ni subir nada a ningún repositorio.
6. **No instalar** nada en el sistema. Si necesitas una herramienta, usa lo que ya existe (`yt-dlp`, `python3`, `unzip`, `plutil`, `sips`).
7. **Honestidad**: lo que no sepas, se marca «no determinado». Nada de rellenar huecos con suposiciones presentadas como hechos.
8. Tienes **2 horas**. Al terminarlas, cierras y entregas, aunque falten secciones.

---

## 7 · Contexto del proyecto (para que el informe sirva, no para que lo repitas)

- El destino es **Haiku OS** (KN+), con OpenXTalk-Beyond como IDE y **Python como goma**, y **Qt3D** como motor 3D. Ver `gui/15-QT3D-EN-HAIKU.md` y `gui/16-3D-AVANCE-INVESTIGACION.md`.
- jorge **no** necesita exportar a móviles ni a tiendas: solo Haiku.
- La prioridad real de negocio: **tours virtuales de bienes raíces, maquetas y anatomía**, no videojuegos de acción.
- Por eso, en §7 y §12 valora especialmente: **hot spots, etiquetas, navegación entre escenas, video dentro de la escena, texto y voz**. Eso es lo que se va a usar el primer día.
