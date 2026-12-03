# CLI-MCP-FIX.md — Corrección de `--json` global y por subcomando en `oxt-cli`

- **Fecha:** 2026-12-02
- **Archivo parcheado en VM:** `/boot/home/oxt-cli/oxt_cli.py` (sin tocar ningún otro archivo ni informe previo).

## 1. Causa y arreglo

En `build_parser()`, tanto el parser raíz como los subparsers heredaban el mismo `dest="as_json"` con `action="store_true"`; al ejecutar `oxt-cli --json run archivo.lc`, el subparser `run` sobrescribía `args.as_json` a `False` porque `store_true` inicializa `default=False`.

**Arreglo:** separar los destinos en `dest="as_json_global"` (parser raíz) y `dest="as_json_sub"` (parent `common` de cada subparser) y combinarlos en `main()` mediante:

```python
as_json = bool(getattr(args, "as_json_global", False) or getattr(args, "as_json_sub", False))
```

Así `--json` funciona antes del subcomando, después del subcomando o al final del comando, y tanto `oxt-cli --help` como `oxt-cli <subcomando> --help` reflejan exactamente el comportamiento real.

## 2. Verificación literal en la VM Haiku

```text
=== 1. oxt-cli --json run /tmp/fix_42.lc ===
{"exit": 0, "stdout": "42", "stderr": ""}
EXIT=0
=== 2. oxt-cli run --json /tmp/fix_42.lc ===
{"exit": 0, "stdout": "42", "stderr": ""}
EXIT=0
=== 3. oxt-cli run /tmp/fix_42.lc --json ===
{"exit": 0, "stdout": "42", "stderr": ""}
EXIT=0
=== 4. oxt-cli --json eval "put 21*2" ===
{"exit": 0, "stdout": "42", "stderr": ""}
EXIT=0
=== 5. oxt-cli --help ===
usage: oxt-cli [-h] [--json] {run,new,eval,check,objects} ...

CLI wrapper for OpenXTalk-Beyond (oxt-server) on Haiku OS.

positional arguments:
  {run,new,eval,check,objects}
    run                 Execute a .lc script file
    new                 Create a minimal OpenXTalk project
    eval                Evaluate an inline OpenXTalk script
    check               Validate script execution (exit code only)
    objects             List stack cards and controls after loading script

options:
  -h, --help            show this help message and exit
  --json                Emit JSON output: {exit, stdout, stderr}
EXIT=0
=== 6. oxt-cli run --help ===
usage: oxt-cli run [-h] [--json] file

positional arguments:
  file        Path to .lc script (or project directory)

options:
  -h, --help  show this help message and exit
  --json      Emit JSON output: {exit, stdout, stderr}
EXIT=0
```
