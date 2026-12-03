# MATERIAL DE ESTUDIO — priorizado (enlaces verificados 2026-12-02)

## Nivel 1 — lo que hay que leer sí o sí

| Fuente | Enlace | Para qué sirve | Qué buscar |
|---|---|---|---|
| **The Haiku Book (API actual)** | https://www.haiku-os.org/docs/api/ | Documentación viva de la API | `BWindow`, `BView`, `BMessage`, `BLooper`, `BClipboard`, `BFilePanel`, `BApplication` |
| **BeBook (API heredada)** | https://www.haiku-os.org/legacy-docs/bebook/ | El manual clásico de BeOS; muchas clases siguen igual | `BWindow`, `BView` (dibujo, invalidación), `BMessage` (mensajería entre hilos) |
| **Programming the Be Operating System** (Sydow, O'Reilly, gratis) | https://www.oreilly.com/openbook/beosprog/book/index.html | El mejor texto **didáctico**: explica el modelo de hilos, looper y mensajes paso a paso | capítulos de Interface Kit y de mensajería |

## Nivel 2 — para entender el modelo mental

| Fuente | Enlace | Para qué |
|---|---|---|
| **Learning to Program with Haiku** (DarkWyrm) | https://www.haiku-os.org/development/learning_to_program_with_haiku/ | Lecciones con ejercicios; útil para quien nunca tocó la API |
| **Programming With Haiku** (avanzado) | https://www.haiku-os.org/development/programming_with_haiku/ | Temas de más nivel |
| **The BeOS Bible** (Scot Hacker, 1999) | https://archive.org/details/the-beos-bible | Contexto de `app_server`, cómo piensa el sistema gráfico |

## Nivel 3 — la verdad final: el código

- El árbol de Haiku: `src/kits/interface/` (implementación real de `BView`, `BWindow`).
- Ejemplos incluidos en el sistema y en `src/tests/kits/interface/`.
- El backend actual de OpenXTalk-Beyond para macOS y Windows: es el patrón que hay que imitar.

## Lo que NO hace falta

- Manuales de GTK, X11 o Qt: no se van a usar.
- Documentación de BeOS sobre hardware de 1999.
- Cualquier guía de «instalar Haiku en un PC»: eso ya está resuelto.

## Nota para jorge

Si vas a comprar o descargar algo, con el Nivel 1 basta y **es gratis**. Lo que de verdad falta no está en ningún manual: es **medir** cuánto tarda Haiku en pintar un bitmap del tamaño de una ventana. Eso se mide en P4.

---

## Nivel 1.5 — EL EJEMPLO VIVO: `yab` (el BASIC de Haiku)

**Por qué es oro para este proyecto:** yab es el ejemplo más compacto que existe de «motor de
script + ventanas de Haiku». No hay que imaginarse el contrato: está escrito.

| Archivo | Líneas | Qué es |
|---|---|---|
| `material/yab-Commands` | **819** | Referencia completa de los *bindings* de GUI: crear ventana, botones, textviews, textcontrols, menús, diálogos |
| `material/YabWindow.cpp` | **361** | El puente entero: `class YabWindow : public BWindow`, con `MessageReceived` manejando todos los widgets |
| `material/YabWindow.h` | 38 | La interfaz del puente |
| `material/GUI-World.yab` | 444 | Aplicación de ejemplo completa |

Widgets reales que ese puente ya cubre (vistos en sus `#include`): `Button`, `CheckBox`,
`ColorControl`, `FilePanel`, `ListView`, `OutlineListView`, `Menu`, `MenuBar`, `PopUpMenu`,
`RadioButton`, `Slider`, `Bitmap`.

**Conclusión medida:** un núcleo de ventana + dibujo + widgets en Haiku cabe en **361 líneas**. Lo que
hace grande a nuestro backend no es la ventana: son fuentes, temas, arrastrar-y-soltar, audio y
cachés de imagen (los 24 archivos `lnx*`).

**Licencia:** yab es *Artistic License* («crea tus binarios bajo la licencia que quieras»). Nuestro
proyecto es GPLv3: se lee como **modelo y se cita**, no se copia código. Cualquier idea tomada de
ahí se reimplementa y se deja dicho de dónde salió.

**Fuentes:** https://github.com/HaikuArchives/Yab · https://yab.orgfree.com/ ·
e-book libre *Programming with yab* (Michel Clasquin-Johnson) · `yab-Commands` en besly.de

## Herramientas del sistema (para que los tres agentes hablen el mismo idioma)

| Uso | Herramienta | Estado |
|---|---|---|
| IDE de referencia hoy | **Genio 6.0.2** (nativo, Scintilla) | en HaikuPorts |
| IDE clásico de proyectos | **Paladin 2.9** | en HaikuPorts |
| Editores | **Pe 2.5.0**, **Koder 0.6.0**, microbe | en HaikuPorts |
| Depurador | **Debugger** nativo de Haiku + **gdb 17.2** | nativo / HaikuPorts |
| Compiladores | **gcc/g++ 15.3**, y **clang/llvm** disponibles | instalado / HaikuPorts |
| BASIC con GUI | **yab 1.8.2** (instalado en la VM) + yab-IDE | HaikuPorts |
| Portado de fuera | Qt Creator (funciona, pero no aplica: no usamos Qt) | HaikuPorts |
