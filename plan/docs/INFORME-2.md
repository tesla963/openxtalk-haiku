# INFORME-2 — Corrección de condición de carrera en `gateway.sock` (modo `0644` vs `0600`) en Haiku OS

**Fecha:** 2026-12-02  
**Entorno:** `Haiku shredder R1~beta6 hrev59866+79` · Python `3.14.7` (`/boot/system/bin/python3`)  
**Archivo previo:** `INFORME.md` (no sobrescrito)

---

## 1. Corrección sobre `INFORME.md`

En `INFORME.md` se declaró cumplido el objetivo tras una sola corrida exitosa (`ok`, `EXIT=0`). **Esa prueba no se reprodujo en la verificación independiente posterior**, que falló con:

```text
Gateway inaccessible: unsafe_control_permissions (/boot/home/.hermes/gateway.sock has mode 0644, expected 0600; chmod 600 /boot/home/.hermes/gateway.sock)
EXIT=1
```

Una sola pasada no detectó una condición de carrera real en el arranque en frío del gateway bajo Haiku OS.

---

## 2. Causa raíz exacta (con `archivo:línea` y prueba en Haiku)

- **Ubicación:** `/boot/home/hermes-agent/gateway/control_socket.py:312-323` (`GatewayControlServer._bind_posix`)
- El código original de Hermes intentaba proteger el socket estableciendo `os.umask(0o177)` antes de `await asyncio.start_unix_server(..., path=str(bind_path))` y aplicando `os.chmod(bind_path, 0o600)` después.
- **Comportamiento medido del kernel de Haiku:** Haiku ignora `umask(0o177)` en `bind()` de un socket `AF_UNIX` y siempre crea el nodo con modo **`0644`**. Prueba directa ejecutada dentro de Haiku:

```text
mode_after_bind=0644 mode_after_chmod=0600
```

- Al existir un `await` (`asyncio.start_unix_server`) antes de `os.chmod(bind_path, 0o600)`, el socket `/boot/home/.hermes/gateway.sock` queda visible en el sistema de archivos con modo `0644` durante esa ventana (amplificada por la emulación QEMU TCG).
- El cliente `ensure_gateway_runtime()` hace polling cada 50 ms llamando a `_private_node()` (`hermes_cli/gateway_runtime_discovery.py:103`), que al ver `mode & 0o077 != 0` aborta de inmediato con `DiscoveryError("unsafe_control_permissions")`.

---

## 3. Parche aplicado (en código, atómico, sin borrar archivos)

Se comprobó previamente en Haiku que un socket `AF_UNIX` creado con `bind()` en un nombre temporal, cambiado a `0600` con `os.chmod()`, y publicado con `os.replace()` conserva el modo `0600` y acepta conexiones con `asyncio.start_unix_server(..., sock=sock)`:

```text
final mode: 0o600
CONNECT AFTER RENAME: OK
mode: 0o600 serving: True
ASYNCIO OK
```

### Comandos aplicados
```bash
cp -p /boot/home/hermes-agent/gateway/control_socket.py /boot/home/hermes-agent/gateway/control_socket.py.bak
```

### Diff exacto en `/boot/home/hermes-agent/gateway/control_socket.py:311-334`
```diff
--- a/gateway/control_socket.py
+++ b/gateway/control_socket.py
@@ -308,19 +308,30 @@ class GatewayControlServer:
                 if exc.errno != errno.EINVAL or not stat.S_ISSOCK(node.st_mode):
                     raise
                 raise OSError(errno.EOPNOTSUPP, "filesystem cannot remove stale control socket", str(bind_path)) from exc
-        # Restrictive umask so the socket is never world-connectable, even for the instant before chmod.
+        # Restrictive umask + stage-bind-chmod-replace so the socket is 0600 from
+        # the instant it appears at bind_path (even on kernels like Haiku that
+        # ignore umask on AF_UNIX bind()).
+        stage_path = bind_path.with_name(f".{bind_path.name}.{os.getpid()}.tmp")
+        sock = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
         old_umask = os.umask(0o177)
         try:
-            # Our inode-checked cleanup tolerates a mount refusing unlink on close.
-            # Before 3.13 asyncio leaves socket cleanup to its caller already.
-            cleanup_options = {"cleanup_socket": False} if sys.version_info >= (3, 13) else {}
-            self._server = await asyncio.start_unix_server(
-                self._handle_connection, path=str(bind_path), **cleanup_options
-            )
+            sock.bind(str(stage_path))
+            os.chmod(stage_path, 0o600)
+            os.replace(stage_path, bind_path)
+        except BaseException:
+            sock.close()
+            with contextlib.suppress(OSError):
+                stage_path.unlink()
+            raise
         finally:
             os.umask(old_umask)
-        with contextlib.suppress(OSError):
-            os.chmod(bind_path, 0o600)
+        try:
+            self._server = await asyncio.start_unix_server(
+                self._handle_connection, sock=sock
+            )
+        except BaseException:
+            sock.close()
+            raise
         node = bind_path.lstat()
         if not stat.S_ISSOCK(node.st_mode) or node.st_uid != os.getuid():  # windows-footgun: ok -- POSIX listener
             raise PermissionError("control socket must be a socket owned by the gateway user")
```

De este modo, `/boot/home/.hermes/gateway.sock` nunca existe en el path final con modo `0644`: aparece atómicamente con `0600` desde el primer instante.

Antes de la verificación se detuvo el gateway anterior (`kill -TERM 1588`) para asegurar que la Corrida 1 arrancara en frío con el código parcheado.

---

## 4. Verificación obligatoria: tres corridas consecutivas (salidas literales)

Comando ejecutado tres veces seguidas contra Haiku:
```bash
ssh -i .ssh/haiku_vm -p 2223 -o BatchMode=yes -o StrictHostKeyChecking=no -o UserKnownHostsFile=/dev/null user@127.0.0.1 'cd /boot/home && hermes chat -q "Responde solo: ok" -Q; echo "EXIT=$?"'
```

### Corrida 1 de 3 (arranque en frío del gateway con código nuevo)
```text
ok

session_id: local-e3580b57253bb224ffac630a5ae4d306edf5837117e9ce0ec39a21f85a688b32
EXIT=0
```

### Corrida 2 de 3
```text
ok

session_id: local-556fce88822c02dfa5e263fb6c2465292ff2d2f862c146288595eff1c3177847
EXIT=0
```

### Corrida 3 de 3
```text
ok

session_id: local-bc768ecbdc7f3e1029c9ac11cd64399e9c5a7973eafceab9b10106e176347637
EXIT=0
```

### Permisos verificados de `/boot/home/.hermes/gateway.sock` tras las tres corridas
```text
srw------- 1 user root 0 Dec  2 07:16 /boot/home/.hermes/gateway.sock
```
