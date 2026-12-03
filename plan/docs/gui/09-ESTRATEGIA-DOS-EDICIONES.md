# ESTRATEGIA DE LAS DOS EDICIONES (jorge, 2026-12-02)

## La estrategia, tal como la planteó jorge

| Edición | Dónde corre | Qué hace |
|---|---|---|
| **Edición completa** | macOS | Desarrolla **multiplataforma**: macOS, Windows, Linux, Android, iOS **y Haiku** |
| **Edición Haiku** | Haiku OS | Genera **sólo para Haiku**. Sin rastro de otras plataformas |

Y la idea de fondo: la edición Haiku no arrastra peso que no necesita. Nada de Android, iOS, Windows,
Linux ni macOS en esa versión.

## Mi veredicto

**La estrategia es correcta** y resuelve tres problemas reales de golpe:

1. **Elimina cadenas de herramientas imposibles en Haiku**: sin NDK, sin `d8` (Java), sin Xcode. La
   meta 3 deja de ser un muro y pasa a ser «se hace en la Mac».
2. **Reduce la superficie de compilación** de la edición Haiku a un solo destino: menos cosas que
   pueden romperse, builds más cortos (importante en la VM).
3. **No pierde nada**: lo que se necesita para las metas 1 y 2 (motor, drawing, ventana, player) está
   dentro, no fuera.

## La palabra que cambio: NO se «tira» el código, se **excluye del build**

jorge dijo «tirar todo el código viejo que no nos sirva». El instinto es correcto, la acción no:

| Acción | Efecto inmediato | Efecto a 3 meses |
|---|---|---|
| **Borrar** los backends de otras plataformas | se ve más limpio | **cada actualización de upstream es un conflicto**; se pierden correcciones que también valen para Haiku; imposible rebasar |
| **Excluir del build** (condicionales en los `.gyp`) | mismo resultado práctico: no se compila nada de otros sistemas | los merges siguen siendo baratos; se puede rebasar; el código ajeno sigue disponible como referencia |

Regla: **una sola copia del código, tres presets de compilación.**

| Preset | Compila |
|---|---|
| `mac-full` | todo (macOS, Windows, Linux, Android, iOS, y el backend Haiku) |
| `mac-mobile` | macOS + Android + iOS (para empaquetar y firmar desde la Mac) |
| `haiku-only` | **sólo Haiku**: motor, drawing, ventana, player, IDE |

El preset `haiku-only` **no debe ni intentar** compilar otro destino. Eso se verifica: si en el build de
Haiku aparece una referencia a Windows, GTK, Android o iOS, es un fallo del preset, no una curiosidad.

## El cerco de alcance (lo que vigilo yo)

Documento vivo. Todo lo que entra al proyecto se revisa contra esta lista.

**Dentro (edición Haiku):** motor, capa de dibujo, capa de ventana (`BWindow`), eventos y foco,
portapapeles, menús y `BFilePanel`, modo player, empaquetado Haiku.

**Fuera (edición Haiku):** backends GTK/X11, Win32, Cocoa, Android, iOS; empaquetadores de `.app`,
`.exe`, `.apk`, `.ipa`; toolchains de otras plataformas; actualizadores y firmas ajenas.

**Fuera (todas las ediciones):** cualquier target nuevo que jorge no haya pedido.

## Riesgos y su antídoto

| Riesgo | Antídoto |
|---|---|
| Divergencia con upstream | preset, no fork de código; rebase periódico |
| «Ya que estamos, arreglemos esto otro» | el cerco de alcance se revisa en cada propuesta |
| Dos ediciones = doble validación | el preset Haiku se prueba con una sola lista de comprobación (G1–G5) |
| Backend Haiku se usa también en la Mac | es deseable: la edición completa puede **generar para Haiku desde macOS** |
| Código viejo que estorba la lectura | se ignora por preset; sólo se limpia si estorba al build, y entonces se documenta |

## Nota sobre la meta 3, después de esta estrategia

Con la edición completa en macOS, Android e iOS **dejan de necesitar Haiku**: se generan y empaquetan
en la Mac. Haiku queda para lo suyo: Haiku. Eso convierte la meta 3 en trabajo de integración
(KN+ orquesta la Mac), no de port.
