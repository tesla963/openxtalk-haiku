# ETAPA 2 (a observar, no a ejecutar aún) — que OpenXTalk-Beyond genere programas para Haiku

Prioridad actual: que la aplicación funcione en Haiku con su GUI.
Este documento existe para **ir anotando** lo que la etapa 2 va a necesitar, sin desviar el trabajo.

## Lo que ya hace OpenXTalk-Beyond

Genera **standalones** para macOS, Linux, Windows, Android e iOS: empaqueta el motor del producto con
la pila del usuario y produce un ejecutable autónomo por plataforma.

## Lo que un standalone de Haiku necesitaría (hipótesis a verificar)

| Pieza | Qué se necesita | Cómo se verifica |
|---|---|---|
| Motor de ejecución para Haiku | el mismo binario de la app, en modo «player» (sin IDE) | que un `.lc` corra sin menús ni editor |
| Formato del paquete | carpeta con ejecutable + pila, o `.hpkg` instalable | `pkgman install` lo deja en el menú de aplicaciones |
| Lanzador | entrada con icono y tipo MIME propio para las pilas | doble clic en la pila abre la app |
| Metadatos | `rdef`/recursos de aplicación (icono, firma, versión) | `uname`/`ls` de recursos del binario |
| Firma y actualización | Haiku no exige firma; sí conviene versión y sumas | — |
| Rutas y permisos | respetar `~/config` y `B_PATH` en vez de rutas fijas | app instalada corre desde cualquier directorio |

## Observaciones que hay que ir tomando mientras se hace la etapa 1

1. Cómo resuelve el motor las rutas de sus recursos (fuentes, iconos, plantillas) y si asume POSIX.
2. Qué partes del IDE quedan fuera del binario de ejecución (esto define el tamaño del standalone).
3. Si el «player» necesita el mismo backend de ventana que el IDE (**probablemente sí**, y entonces la
   capa 1 de la GUI se reutiliza tal cual).
4. Qué pasa con los permisos del sistema al abrir archivos fuera del home.
5. Cómo se comporta el ejecutable generado en una instalación limpia de Haiku (sin las dependencias
   de desarrollo que hoy tiene la VM).

## Regla de oro para la etapa 2

**No se empieza hasta que G5 esté cumplido.** Anotar aquí lo observado es trabajo válido; abrir un
frente nuevo antes de tiempo, no.
