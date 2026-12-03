# 3D Y RENDERIZADO EN HAIKU — qué hay, qué no, y qué significa para OXT-B

**Pregunta de jorge (2026-12-02):** recuerda que BeOS tenía «3D World» o algo así, que no era OpenGL, y
supone que el renderizador de Haiku maneja archivos 3D, y que OXT-B podría mandárselos.

## 1. Su recuerdo es correcto: BeOS tenía un 3D Kit

| Hecho | Evidencia |
|---|---|
| BeOS traía un **3D Kit** con una clase **`B3dView`** | transcripción de la Be Developer Conference: «wView is a subclass of `B3dView`, which represents the way you integrate 3D in a view, just like the 3D view for OpenGL» |
| Era un **renderizador 3D por software**, con API propia: `B3DObject`, mallas de polígonos, transformaciones, sombreado simple | documentación del formato B3D y los ejemplos de la época |
| **No era OpenGL** | la propia transcripción lo compara con OpenGL, es decir, era la alternativa de Be |

## 2. Haiku NO lo tiene

| Búsqueda en el árbol de Haiku | Resultado |
|---|---|
| `3DKit`, `B3D`, `lib3d` | **0 archivos** |
| `Game Kit` (que usaba parte del 3D) | nunca implementado (lo confirman los foros de Haiku) |
| Lo que sí hay | **OpenGL**: `BGLView`, `Mesa`, `GLUT` (88 archivos relacionados) |

## 3. El matiz que cambia la conclusión

**Ni el 3D Kit de BeOS ni Haiku leen archivos 3D.** El 3D Kit era una **API de polígonos**: el programa
construía la escena en código (objetos, mallas, transformaciones) y el sistema la rasterizaba. No había
cargador de `.obj`, `.3ds` ni `.gltf`.

O sea: **Haiku no «maneja archivos 3D»**. No tiene motor de escenas ni cargador de formatos, igual que no
tiene un editor de video: tiene las piezas para que un programa lo haga.

## 4. Las tres formas de mostrar 3D en Haiku (y su coste)

| Camino | Qué es | Coste | Para qué |
|---|---|---|---|
| **A. Imagen pre-renderizada** | Blender produce un PNG/JPG y OXT lo muestra como imagen del stack | **horas** (ya funciona) | ilustraciones de anatomía, láminas, tours |
| **B. OpenGL** (`BGLView`) | el programa dibuja la escena en una vista GL; incluye cargar el modelo tú mismo | semanas-meses | visor interactivo, rotar y hacer zoom |
| **C. Rasterizador propio** | portar una librería 3D pequeña por software | semanas | cuando no hay GPU ni GL suficiente |

## 5. Qué significa para OpenXTalk-Beyond

- **No puede «mandar archivos 3D al motor de Haiku»**, porque ese motor no existe. Mandaría el archivo a la
  nada.
- **Sí puede mostrar el resultado**: la ruta A es inmediata y encaja con el modelo actual (imagen del stack).
- Un **visor interactivo** sería un control nuevo (`BGLView`) en el puente nativo: fase posterior, y solo si
  jorge lo necesita.
- Con la GPU de Haiku en estado experimental (Nvidia Turing+), un visor GL iría por **software** en la mayoría
  de equipos: lento para modelos grandes.

## 6. Recomendación para los proyectos de jorge

| Necesidad | Ruta |
|---|---|
| Láminas de anatomía, músculos, puntos gatillo | **A**: Blender → PNG → stack |
| Tours y fotogrametría | **A** (panoramas y ortofotos ya son imágenes) |
| Modelo 3D que el usuario gire | **B**, y solo como proyecto aparte |
| Visor 3D dentro del IDE | no ahora: primero la ventana nativa y los controles |
