# LAS TRES METAS (jorge, 2026-12-02) — alcance y límites técnicos

## Lo que jorge fijó

| # | Meta | Estado |
|---|---|---|
| **1** | Que OpenXTalk-Beyond **funcione en Haiku** con su GUI | prioridad actual |
| **2** | Que OpenXTalk-Beyond **en Haiku genere aplicaciones para Haiku** | siguiente |
| **3** | Después de 1 y 2: **generar aplicaciones para Android y iOS** | futura |

**Fuera de alcance, decisión explícita:** generar para macOS, Windows y Linux **no interesa**. No se
invierte nada ahí, aunque el código lo soporte.

## Por qué el orden es correcto (y no una preferencia)

La meta 2 **reutiliza exactamente el mismo trabajo** que la meta 1: el binario de ejecución de un
programa generado es el motor, con la misma capa de ventana y el mismo backend de dibujo, sólo que sin
el editor. Si se construye la meta 1 pensando en la 2, la segunda sale casi gratis. Si se construye la
1 pensando sólo en el IDE, la 2 obliga a rehacer la capa gráfica.

**Restricción de diseño que se anota desde hoy:** la capa de ventana debe servir a dos modos,
**IDE** y **player**, con el mismo código. Esto entra en el brief de los tres agentes.

## Meta 3: lo que hay que decir sin adornos

Generar para móviles **no es «un target más»**. Dos realidades:

### Android
| Pieza | Qué exige | Problema en Haiku |
|---|---|---|
| Compilación nativa | **NDK** (Android Native Development Kit) | hay que portar/instalar una cadena de compilación cruzada |
| Empaquetado **APK** | `aapt2` (recursos), **`d8`** (convierte bytecode a DEX), `apksigner` | **`d8` es Java**; jorge rechaza Java en sus proyectos |
| Firma | keystore | gestionable |

**La salida honesta:** en Haiku se **genera el proyecto**; el empaquetado final se hace donde exista la
cadena de herramientas (su Mac, o un contenedor). O se busca una ruta sin Java —existe, pero es
experimental y hay que probarla antes de prometerla.

### iOS
| Pieza | Qué exige | Realidad |
|---|---|---|
| Compilador | **Xcode** + toolchain de Apple | **sólo macOS**; no hay versión para Haiku ni la habrá |
| Firma y perfiles | `codesign` + cuenta de desarrollador | sólo macOS |
| Publicación | App Store Connect | sólo macOS |

**Conclusión:** «generar apps iOS desde Haiku» **no es posible**. Lo que sí es posible, y probablemente
lo que jorge quiere: **en Haiku se genera el proyecto entero y la Mac compila, firma y publica**. Su
Mac mini ya está ahí; KN+ puede orquestarlo.

## Cómo queda el plan

| Meta | Ruta técnica | Depende de |
|---|---|---|
| 1 | Backend de ventana + chrome mínimo (hitos G1–G5) | motor `server-community` compilado |
| 2 | Modo **player** + paquete Haiku (carpeta o `.hpkg`) + lanzador con tipo MIME | meta 1, con la restricción de diseño ya puesta |
| 3a Android | En Haiku se produce el proyecto; empaquetado donde haya SDK/NDK | meta 2 |
| 3b iOS | En Haiku se produce el proyecto; Xcode en la Mac compila y firma | meta 2 + Mac disponible |

## Regla de oro

Una meta a la vez. La 2 no se abre hasta G5. La 3 no se abre hasta que un programa generado para
Haiku corra en Haiku sin ayuda.
