# CLI-MCP.md — `oxt-cli` y `oxt-mcp` para OpenXTalk-Beyond en Haiku OS

- **Fecha:** 2026-12-02
- **Entorno VM:** Haiku OS `R1~beta6` (`x86_64`), Python `3.14.7` (stdlib pura, cero dependencias externas), motor `oxt-server` (`/boot/home/config/non-packaged/bin/oxt-server`).
- **Alcance respetado:** repo `/boot/home/oxt-beyond` **no modificado**, GUI/build intactos, sin `git push`. Todo vive en `/boot/home/oxt-cli/` e instalado en `/boot/home/config/non-packaged/bin/`.

---

## 1. Archivos creados y líneas

| Archivo en VM | Líneas | Rol |
|---|---:|---|
| `/boot/home/oxt-cli/oxt_cli.py` | 255 | CLI `oxt-cli` (`run`, `new`, `eval`, `check`, `objects`, modo `--json`, búsqueda de motor por `OXT_SERVER` o `PATH`) |
| `/boot/home/oxt-cli/oxt_mcp.py` | 234 | Servidor MCP stdio JSON-RPC 2.0 (`oxt_run_script`, `oxt_eval`, `oxt_new_project`, `oxt_check`, `oxt_list_objects`) |
| `/boot/home/oxt-cli/README.md` | 42 | Documentación de uso CLI, variables de entorno e invocación MCP |
| `/boot/home/oxt-cli/test_cli_mcp.py` | 100 | Suite de verificación punta a punta (CLI + MCP) |
| **Total** | **631** | |

Enlaces instalados en `PATH` (`/boot/home/config/non-packaged/bin/`):
```text
lrwxrwxrwx 1 user root 29 Dec  2 19:27 /boot/home/config/non-packaged/bin/oxt-cli -> /boot/home/oxt-cli/oxt_cli.py
lrwxrwxrwx 1 user root 29 Dec  2 19:28 /boot/home/config/non-packaged/bin/oxt-mcp -> /boot/home/oxt-cli/oxt_mcp.py
```

---

## 2. Salida literal de cada criterio de aceptación (VM Haiku)

### 2.1. CLI — `run` (normal y `--json`)
```text
42
EXIT=0
{"exit": 0, "stdout": "42", "stderr": ""}
EXIT=0
```

### 2.2. CLI — `new` seguido de `run`
```text
/tmp/acc_demo
/tmp/acc_demo/main.lc
/tmp/acc_demo/README.md
NEW_EXIT=0
Hello from acc_demo on Haiku!
RUN_EXIT=0
```

### 2.3. CLI — `eval` (normal y `--json`)
```text
42
EXIT=0
{"exit": 0, "stdout": "42", "stderr": ""}
EXIT=0
```

### 2.4. CLI — `check` (script válido y script con error `put 1/0`, silenciando ruido de stderr)
```text
CHECK_OK_EXIT=0
CHECK_FAIL_EXIT=1
```

### 2.5. CLI — `objects` (normal y `--json`)
```text
STACK:Home
CARD:1:card id 1002
CONTROL:1:1:button "HelloButton"
EXIT=0
{"exit": 0, "stdout": "STACK:Home\nCARD:1:card id 1002\nCONTROL:1:1:button \"HelloButton\"\n", "stderr": "", "objects": [{"type": "stack", "name": "Home"}, {"type": "card", "index": 1, "name": "card id 1002"}, {"type": "control", "card": 1, "index": 1, "name": "button \"HelloButton\""}]}
EXIT=0
```

### 2.6. MCP — `initialize`, `tools/list`, `oxt_eval` (`put 6*7` → `42`, `exit: 0`) y `oxt_new_project` + `oxt_run_script`
```text
{"jsonrpc": "2.0", "id": 1, "result": {"protocolVersion": "2024-11-05", "capabilities": {"tools": {}}, "serverInfo": {"name": "oxt-mcp", "version": "0.1.0"}}}
{"jsonrpc": "2.0", "id": 2, "result": {"tools": [{"name": "oxt_run_script", "description": "Execute an OpenXTalk-Beyond script by file path or inline script text via oxt-cli run --json.", "inputSchema": {"type": "object", "properties": {"path": {"type": "string", "description": "Path to a .lc script file (or project directory containing main.lc)."}, "script": {"type": "string", "description": "Inline OpenXTalk script text (used if path is omitted)."}}}}, {"name": "oxt_eval", "description": "Evaluate a short OpenXTalk-Beyond expression or script via oxt-cli eval --json.", "inputSchema": {"type": "object", "properties": {"script": {"type": "string", "description": "OpenXTalk script or expression (e.g. put 6*7)."}}, "required": ["script"]}}, {"name": "oxt_new_project", "description": "Create a minimal OpenXTalk-Beyond project directory (main.lc + README.md) via oxt-cli new --json.", "inputSchema": {"type": "object", "properties": {"dir": {"type": "string", "description": "Destination directory for the new project."}}, "required": ["dir"]}}, {"name": "oxt_check", "description": "Validate that an OpenXTalk-Beyond script compiles and executes cleanly via oxt-cli check --json.", "inputSchema": {"type": "object", "properties": {"path": {"type": "string", "description": "Path to the .lc script file to check."}}, "required": ["path"]}}, {"name": "oxt_list_objects", "description": "List stack, cards, and controls created/loaded by an OpenXTalk-Beyond script via oxt-cli objects --json.", "inputSchema": {"type": "object", "properties": {"path": {"type": "string", "description": "Path to the .lc script file."}}, "required": ["path"]}}]}}
{"jsonrpc": "2.0", "id": 3, "result": {"content": [{"type": "text", "text": "{\"exit\": 0, \"stdout\": \"42\", \"stderr\": \"\"}"}], "structuredContent": {"exit": 0, "stdout": "42", "stderr": ""}, "isError": false}}
{"jsonrpc": "2.0", "id": 4, "result": {"content": [{"type": "text", "text": "{\"exit\": 0, \"stdout\": \"/tmp/acc_mcp_proj\\n/tmp/acc_mcp_proj/main.lc\\n/tmp/acc_mcp_proj/README.md\\n\", \"stderr\": \"\", \"created\": [\"/tmp/acc_mcp_proj\", \"/tmp/acc_mcp_proj/main.lc\", \"/tmp/acc_mcp_proj/README.md\"]}"}], "structuredContent": {"exit": 0, "stdout": "/tmp/acc_mcp_proj\n/tmp/acc_mcp_proj/main.lc\n/tmp/acc_mcp_proj/README.md\n", "stderr": "", "created": ["/tmp/acc_mcp_proj", "/tmp/acc_mcp_proj/main.lc", "/tmp/acc_mcp_proj/README.md"]}, "isError": false}}
{"jsonrpc": "2.0", "id": 5, "result": {"content": [{"type": "text", "text": "{\"exit\": 0, \"stdout\": \"Hello from acc_mcp_proj on Haiku!\\n\", \"stderr\": \"\"}"}], "structuredContent": {"exit": 0, "stdout": "Hello from acc_mcp_proj on Haiku!\n", "stderr": ""}, "isError": false}}
MCP_EXIT=0
```

### 2.7. Suite automatizada (`test_cli_mcp.py`)
```text
ALL_CLI_AND_MCP_TESTS_PASSED
TEST_SUITE_EXIT=0
```

---

## 3. Cómo invocar el MCP desde un cliente

- **Dentro de Haiku (stdio directo):**
  ```sh
  oxt-mcp
  ```
- **Desde macOS / cliente MCP remoto por SSH hacia la VM Haiku:**
  ```sh
  ssh -i /Users/tesla369/.hermes/work/haiku-kn/.ssh/haiku_vm -p 2223 -o BatchMode=yes user@127.0.0.1 oxt-mcp
  ```
- **Ejemplo de bloque de configuración MCP (`command` / `args`):**
  ```json
  {
    "command": "oxt-mcp",
    "args": []
  }
  ```
  *(Opcional: definir `OXT_SERVER` y/o `OXT_CLI` en `env` si se desea fijar rutas explícitas).*

---

## 4. Qué quedó fuera y por qué

- **API por socket contra un IDE abierto:** fuera de alcance de esta ronda (`EXPEDIENTE-CLI-MCP.md` §4); se abordará en la ronda 2 cuando exista GUI.
- **Embeber Python dentro del motor o añadir sintaxis nueva al lenguaje:** prohibido por el expediente; todo se ejecuta tal cual en `oxt-server`.
- **Inspección de pilas binarias `.oxtstack` / `.livecode` sin script wrapper:** `oxt-cli objects` opera vía `include "<archivo.lc>"` sobre el motor en ejecución; si más adelante se necesita listar pilas binarias cerradas, puede añadirse una rama `go stack` sin cambiar la interfaz.
- **Cualquier plataforma distinta de Haiku:** fuera de alcance.

---

## 5. Errores encontrados y cómo se resolvieron

1. **`oxt-server` devuelve `EXIT=0` incluso ante errores de sintaxis o ejecución:** al probar `<?lc if then end if ?>` y `<?lc put 1/0 ?>` directamente en la VM, `oxt-server` devolvió `EXIT=0` y reportó el fallo por `stderr` (`file "..."\n  row 1, col 1: numeric: divide by zero`). Además, en ejecuciones correctas siempre emite `[<pid>] Graphic object count = 0` por `stderr`.
   - **Resolución en `oxt_cli.py`:** se filtra la línea de ruido de debug (`^\[\d+\]\s+Graphic object count\s*=\s*\d+\s*$`) y se detectan los encabezados reales de error del motor (`file "..."` / `row N, col M:` / `ERROR:`) en `stderr` para devolver código de salida `1` en `check` (y en `run`/`eval`/`objects`), garantizando `0` en scripts válidos y `1` en scripts fallidos sin falsos positivos.
