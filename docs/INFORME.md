# INFORME — Hermes Agent ejecutando un turno real dentro de Haiku OS

**Fecha:** 2026-12-02  
**Entorno verificado:** `Haiku shredder R1~beta6 hrev59866+79 Aug 25 2026 03:02: x86_64 x86_64 Haiku` · Python `3.14.7` (`/boot/system/bin/python3`)  
**Objetivo:** que `cd /boot/home && hermes chat -q "Responde solo: ok" -Q; echo "EXIT=$?"` funcione nativamente dentro de Haiku OS y devuelva `ok` con `EXIT=0`.  
**Estado:** **CUMPLIDO** (`ok`, `EXIT=0`).

---

## 1. Causa raíz (con `archivo:línea`)

El bloqueo no era un solo fallo, sino **tres causas encadenadas** (y el error de `uv` del expediente resultó ser un síntoma paralelo en `default-plugins.log`, no el bloqueo directo de `hermes chat`):

1. **Plataforma sin supervisor no reconocida (`unsupported_supervisor_platform`)**
   - **Ubicación:** `/boot/home/hermes-agent/hermes_cli/gateway_runtime_service.py:312-318`
   - `discover_existing_gateway_service()` busca `sys.platform` en `{"linux": _systemd, "darwin": _launchd, "win32": _windows, "android": _no_supervisor}`.
   - En Haiku, Python 3.14.7 reporta `sys.platform == 'haiku'`. Al no existir clave `"haiku"`, `backend` resulta `None` y la línea `318` lanza `RuntimeStartError("unsupported_supervisor_platform")`, impidiendo que `ensure_gateway_runtime()` (`hermes_cli/gateway_runtime.py:527-543`) llegue a `spawn_unmanaged_gateway()`.

2. **Detección errónea de target en `pm` y selección de un Python Linux x64 para el gateway**
   - **Ubicaciones:**
     - `/boot/home/hermes-agent/pm/store.py:176-192` (`current_target()`)
     - `/boot/home/hermes-agent/pm/packages.py:74,197,232-240` (`Uv.probe_version = True`, `Python.probe_version = False`)
     - `/boot/home/hermes-agent/pm/install.py:545-549`
     - `/boot/home/hermes-agent/hermes_cli/_launchers.py:159-176` (`_store_python()`)
     - `/boot/home/hermes-agent/hermes_cli/gateway.py:2840-2843` (`get_python_path()`)
     - `/boot/home/hermes-agent/hermes_cli/gateway_runtime_start.py:100-104`
   - `pm/store.py:184-192` solo distingue `win*` y `darwin`, cayendo por defecto en `linux-x64` para Haiku.
   - Al intentar instalar plugins por defecto (`qqbot`, `weixin`, visible en `/boot/home/.hermes/logs/default-plugins.log`), `pm` descargó artefactos `linux-x64`:
     - `python-3.14.9+20261021-linux-x64` quedó registrado en `/boot/home/.hermes/tools/facts.json` porque `Python.probe_version = False` (`pm/packages.py:240`) no ejecuta el binario para verificarlo.
     - `uv` sí tiene `probe_version = True` (`pm/packages.py:74`), por lo que `pm/install.py:549` falló con `uv --version exited 16` al intentar ejecutar un ELF de Linux en Haiku.
   - Al resolver el bloqueo (1), `spawn_unmanaged_gateway()` llamó `get_python_path()` -> `_store_python()`, que devolvió `/boot/home/.hermes/tools/python-3.14.9+20261021-linux-x64/bin/python3` sin validar su campo `target`. El `runtime_loader` de Haiku abortó inmediatamente con `Troubles handling dynamic section`.

3. **Dependencia faltante para el control socket del gateway (`aiohttp`)**
   - **Ubicación:** `/boot/home/hermes-agent/gateway/run_bootstrap.py:1010-1012` (y `gateway/control_socket.py`)
   - Al arrancar el gateway con el Python nativo `/boot/system/bin/python3`, falló `_start_gateway_start_control_socket()` con `No module named 'aiohttp'` (instalado originalmente con `pip install -e . --no-deps`).

---

## 2. Solución aplicada (comando por comando)

No se modificó `facts.json`, no se borró nada en `/boot/home/.hermes/tools/`, no se reinició la VM ni se tocó `run-haiku.sh`. Antes de cada parche se creó copia `.bak`.

### Paso 1: Backup y parche en `hermes_cli/gateway_runtime_service.py`
```bash
cp -p /boot/home/hermes-agent/hermes_cli/gateway_runtime_service.py /boot/home/hermes-agent/hermes_cli/gateway_runtime_service.py.bak
python3 -c 'from pathlib import Path; p = Path("/boot/home/hermes-agent/hermes_cli/gateway_runtime_service.py"); s = p.read_text(); old = "\"android\": _no_supervisor}.get(sys.platform)"; new = "\"android\": _no_supervisor, \"haiku\": _no_supervisor}.get(sys.platform)"; assert s.count(old) == 1; p.write_text(s.replace(old, new, 1))'
```

### Paso 2: Backup y parche en `pm/store.py`
```bash
cp -p /boot/home/hermes-agent/pm/store.py /boot/home/hermes-agent/pm/store.py.bak
python3 -c 'from pathlib import Path; p = Path("/boot/home/hermes-agent/pm/store.py"); s = p.read_text(); old = "    if sys.platform == \"darwin\":\n        return f\"darwin-{arch}\""; new = old + "\n    if sys.platform.startswith(\"haiku\"):\n        return f\"haiku-{arch}\""; assert s.count(old) == 1; p.write_text(s.replace(old, new, 1))'
```

### Paso 3: Backup y parche en `hermes_cli/_launchers.py`
```bash
cp -p /boot/home/hermes-agent/hermes_cli/_launchers.py /boot/home/hermes-agent/hermes_cli/_launchers.py.bak
python3 -c 'from pathlib import Path; p = Path("/boot/home/hermes-agent/hermes_cli/_launchers.py"); s = p.read_text(); old = "            entry = (packages.get(\"python\") or {}).get(\"entry\")"; new = "            py_record = packages.get(\"python\") or {}\n            from pm.store import current_target\n            target = py_record.get(\"target\")\n            entry = py_record.get(\"entry\") if (not target or target == current_target()) else None"; assert s.count(old) == 1; p.write_text(s.replace(old, new, 1))'
```

### Paso 4: Instalación en Python puro de `aiohttp` y `PyJWT` dentro de Haiku
```bash
AIOHTTP_NO_EXTENSIONS=1 YARL_NO_EXTENSIONS=1 MULTIDICT_NO_EXTENSIONS=1 FROZENLIST_NO_EXTENSIONS=1 PROPCACHE_NO_EXTENSIONS=1 python3 -m pip install aiohttp
python3 -m pip install PyJWT
```

---

## 3. Salidas literales de cada verificación

### 3.1 Prueba de vida SSH
```text
Haiku shredder R1~beta6 hrev59866+79 Aug 25 2026 03:02: x86_64 x86_64 Haiku
Python 3.14.7
   Root Inode: 524288
```

### 3.2 Reproducción inicial del bloqueo
```text
Hermes couldn't start the model connection: Gateway inaccessible: 
unsupported_supervisor_platform. Your message was not sent. Run `hermes doctor` 
to check the setup, or /model to pick a different provider.
EXIT=1
```

### 3.3 Verificación de plataforma y `get_python_path()` antes de los parches 2 y 3
```text
sys.platform= 'haiku' platform.system= 'Haiku' machine= 'x86_64'
sys.executable: /boot/system/bin/python3
has SO_PEERCRED: True
get_python_path(): /boot/home/.hermes/tools/python-3.14.9+20261021-linux-x64/bin/python3
```

### 3.4 Tras parche 1 (`gateway_runtime_service.py`)
```text
Hermes couldn't start the model connection: Gateway connection failed; no local 
fallback (SystemError). Your message was not sent. Run `hermes doctor` to check 
the setup, or /model to pick a different provider.
EXIT=1
```
Salida literal en `/boot/home/.hermes/logs/gateway-stdio.log`:
```text
runtime_loader: /boot/home/.hermes/tools/python-3.14.9+20261021-linux-x64/bin/python3.14: Troubles handling dynamic section
```

### 3.5 Verificación tras parches 2 y 3 (`pm/store.py` y `hermes_cli/_launchers.py`)
```text
current_target: haiku-x64
get_python_path: /boot/system/bin/python3
```

### 3.6 Turno real antes de instalar `aiohttp`
```text
Hermes couldn't start the model connection: Gateway could not start: the gateway
exited with status 1 before it could serve:. Your message was not sent. Run 
`hermes doctor` to check the setup, or /model to pick a different provider.
EXIT=1
```
Salida literal en `/boot/home/.hermes/logs/errors.log`:
```text
2026-12-02 06:33:10,941 ERROR gateway.run: Control socket startup failed; the gateway cannot start without it: No module named 'aiohttp'
```

### 3.7 Instalación de `aiohttp` (Python puro) y `PyJWT`
```text
Successfully installed aiohappyeyeballs-2.7.1 aiohttp-3.14.5 aiosignal-1.4.0 attrs-26.1.0 frozenlist-1.8.0 multidict-7.2.1 propcache-0.5.4 yarl-1.25.1
```
```text
Successfully installed PyJWT-2.15.1
```

### 3.8 Criterio de aceptación final (turno real dentro de Haiku)
Comando ejecutado:
```bash
ssh -i .ssh/haiku_vm -p 2223 -o BatchMode=yes -o StrictHostKeyChecking=no -o UserKnownHostsFile=/dev/null user@127.0.0.1 'cd /boot/home && hermes chat -q "Responde solo: ok" -Q; echo "EXIT=$?"'
```
Salida literal:
```text
ok

session_id: local-b455f607de3c9e123fe3e33cecb4670649b909e5abb942ea07ed31bf4985e4fc
EXIT=0
```

---

## 4. Qué NO logré y por qué

- **Plugins por defecto gestionados por `pm` (`qqbot`, `weixin`) y aprovisionamiento de `uv`:** `pm/lock.json` no tiene artefactos compilados para `haiku-x64` y `uv` no está disponible para Haiku. Con el parche en `pm/store.py`, `pm` falla limpiamente indicando ausencia de artefacto para `haiku-x64` en lugar de descargar binarios ELF de Linux. No afecta a `hermes chat`.
- **Dependencias opcionales no requeridas para el turno:** quedaron sin instalar `qrcode`, `browser-harness` y `pillow-heif` (esta última requiere compilación C/libheif), así como las dependencias exclusivas de Windows/Android/Linux/macOS.
- **Limpieza de `/boot/home/.hermes/tools/python-3.14.9+20261021-linux-x64` y `facts.json`:** por indicación explícita no se borró ningún directorio ni se tocó `facts.json`; el parche en `_launchers.py` neutraliza la entrada Linux x64 sin mutar disco.
- **Aviso de SQLite 3.50.4 (WAL):** `/boot/system/bin/python3` enlaza SQLite 3.50.4 y Hermes desactiva WAL automáticamente (`journal_mode=DELETE`) como medida segura.

---

## 5. Qué haría distinto si empezara de nuevo

1. **Separar desde el inicio los dos errores del expediente:** comprobar `gateway-stdio.log`, `default-plugins.log` y `errors.log` antes de asumir que el fallo de `uv` era la causa directa de `hermes chat`.
2. **Parchear `pm/store.py` antes del primer arranque de Hermes en una plataforma nueva**, para evitar que `pm` caiga en `linux-x64` y contamine `facts.json` con binarios de otro sistema operativo.
3. **Auditar las dependencias declaradas en `pyproject.toml` justo después de `pip install -e . --no-deps`** para detectar módulos puros faltantes (`aiohttp`, `PyJWT`) antes de depurar fallos de arranque del gateway.
4. **Proponer siempre un parche por archivo, con `.bak` previo y sin encadenar limpiezas ni mutaciones de estado (`facts.json`, `rm -rf`).**
