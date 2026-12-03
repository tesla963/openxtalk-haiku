# EXPEDIENTE — Hermes Agent haciendo un turno real dentro de Haiku OS

**Autor del expediente:** Lisa (Hermes)
**Para:** Antigravity
**Fecha:** 2026-12-02
**Objetivo único:** que `hermes chat -q "Responde solo: ok" -Q` **funcione dentro de Haiku** y devuelva `ok`.

---

## 1. El escenario

Jorge construye **Knowledge Navigator (KN+)**, un sistema operativo basado en Haiku OS, con
Hermes Agent como controlador. La meta de esta fase: **Hermes corriendo nativo dentro de Haiku**.

Haiku corre en **QEMU sobre su Mac mini M4** (x86_64 emulado por TCG, sin aceleración).
La VM ya está arrancada. **No la reinicies ni toques su lanzador.**

---

## 2. Acceso (esto es lo primero que debes probar)

Tienes la llave privada en tu propio workspace:

```bash
ssh -i .ssh/haiku_vm -p 2223 \
    -o StrictHostKeyChecking=no -o UserKnownHostsFile=/dev/null \
    user@127.0.0.1
```

- Usuario: `user` · Home: `/boot/home`
- Es el **mismo acceso** que usa Lisa; la llave es una copia con permisos 600.
- Si el puerto 2223 no responde, espera 30 s y reintenta (Haiku tarda ~90 s en levantar SSH).
  Si tras dos intentos sigue abajo, **no arranques la VM**: repórtalo y detente.

Prueba de vida:
```bash
ssh ... 'uname -a; python3 --version; df -h /boot | tail -1'
```

---

## 3. Estado ya logrado (NO lo rehagas, dalo por hecho)

| Pieza | Estado |
|---|---|
| Haiku | R1/beta6 `hrev59866+79`, x86_64, 40 GiB (33,4 GiB libres) |
| SSH | `sshd` propio en puerto **2222** del invitado; hostfwd **2223**; llave en `/boot/home/.ssh`; arranque automático vía `UserBootscript` |
| Toolchain | Python **3.14.7**, rustc **1.94.1**, gcc, make, git |
| Hermes | clonado en `/boot/home/hermes-agent`, instalado con `pip install -e . --no-deps` |
| Dependencias nativas | `pydantic-core 2.50.5`, `cryptography 50.0.2`, `psutil` (fork haiku-port), `watchfiles`, `resvg_py`, `websockets`, `httptools`, `PyYAML`, `ruamel.yaml`, `Pillow 13.0.0` |
| Dependencias puras | 22/22 instaladas, 0 fallos |
| `httpx` | instalado a mano con pip |
| CLI | **`hermes --help` funciona dentro de Haiku** |

---

## 4. El bloqueo exacto (lo que hay que resolver)

```
Gateway inaccessible: unsupported_supervisor_platform

pm.package.InstallError: uv: staged entry failed verification:
  /boot/home/.hermes/tools/.staging-xxxx/tree/uv --version exited 16
```

Traducción: Hermes, al arrancar un turno, intenta **aprovisionar su gestor de paquetes `uv`**
y ese binario no corre en Haiku. `uv` **no existe en HaikuPorts** (verificado con `pkgman search uv`).

Probado y **NO** funciona: `HERMES_PM=off hermes chat ...`.

Pistas sin explorar (por aquí debe ir el trabajo):
1. Buscar en el código instalado (`/boot/home/hermes-agent`) dónde se decide aprovisionar `uv`:
   qué condición lo dispara y si hay una clave de configuración que lo desactive.
2. Posible shim: un `uv` falso en `~/.hermes/tools/` que responda `--version` y delegue en `pip`.
3. Ver si el "supervisor" es un binario aparte o un proceso del propio Python, y si puede
   esquivarse arrancando el CLI en otro modo (`--native`, `--cli`, `--dev`).

---

## 5. Trampas que ya me costaron horas — NO las repitas

| Síntoma | Causa y solución |
|---|---|
| `Expected header tag [79,68,72,84] but found [0,0,0,0]` al compilar `pydantic-core` | ICE de rustc con LTO. Usar `CARGO_PROFILE_RELEASE_LTO=false` y `codegen-units=16` |
| `ffi.h: No such file` en `cryptography` | Falta `pkgman install libffi_devel` |
| `psutil` no soporta Haiku | Fork `mmuman/psutil`, rama `haiku-port` |
| `zlib.h` ausente aunque `zlib_devel` diga estar instalado | El paquete no entrega el header. Compilar zlib 1.3.2 y pasar `CFLAGS`/`LDFLAGS` |
| `sshd: no hostkeys available` | El `sshd` del sistema corre como `user` y no puede leer `/boot/system/settings/ssh` (de root). Por eso existe un sshd propio en el home |
| `sshd requires execution with an absolute path` | Usar `/boot/system/bin/sshd` |
| `timeout` no existe | No está en Haiku ni en macOS por defecto |

---

## 6. Reglas duras

1. **Todas las pruebas se hacen dentro de Haiku**, por SSH. No simules resultados.
2. **No imprimas claves.** La API key está en `/boot/home/.hermes/.env` (`DEEPSEEK_API_KEY`);
   úsala, no la muestres.
3. **No reinicies la VM, no toques `run-haiku.sh`, no toques `/Volumes/1TB_HD`.**
4. **No instales nada fuera de la VM.**
5. Si algo no lo logras, **dilo con la medición**; un informe con un hueco honesto vale más
   que uno que afirme lo que no probó.

---

## 7. Entregable

Escribe **`/boot/home/haiku-kn/INFORME.md`** (dentro de la VM) y además una copia en tu
workspace como **`INFORME.md`**, con:

1. **Causa raíz** del bloqueo, con `archivo:línea` del código de Hermes que la provoca.
2. **La solución aplicada**, comando por comando.
3. **La salida literal** de cada verificación (copiada tal cual, sin resumir).
4. **Qué NO lograste** y por qué.
5. **Qué harías distinto** si tuvieras que empezar de nuevo.

## 8. Criterio de aceptación (medible)

```
$ ssh ... 'cd /boot/home && hermes chat -q "Responde solo: ok" -Q; echo "EXIT=$?"'
ok
EXIT=0
```

Con esa salida, el encargo está cumplido. Sin ella, no lo está — aunque el informe sea bonito.
