# COMMIT-HAIKU.md — Commit local del port OpenXTalk-Beyond a Haiku OS x86_64

- **Fecha:** 2026-12-02
- **Repositorio en VM:** `/boot/home/oxt-beyond`
- **Rama:** `haiku-server-port` (sin tocar `main`, sin `git push`, sin borrar archivos, sin `--force`)
- **Commit local:** `2c3c77d1` (`47 files changed, 1008 insertions(+), 211 deletions(-)`)

---

## 1. Estado previo al commit (`git status` y `git diff --stat`)

```text
=== BRANCH ===
haiku-server-port
=== GIT STATUS ===
On branch haiku-server-port
Changes not staged for commit:
  (use "git add <file>..." to update what will be committed)
  (use "git restore <file>..." to discard changes in working directory)
	modified:   config.py
	modified:   config/arch.gypi
	modified:   config/crosscompile.gypi
	modified:   config/target_os.gypi
	modified:   engine/engine-sources.gypi
	modified:   engine/engine.gyp
	modified:   engine/src/foundation-legacy.cpp
	modified:   engine/src/globals.cpp
	modified:   engine/src/graphics_util.h
	modified:   engine/src/notify.cpp
	modified:   engine/src/opensslsocket.cpp
	modified:   engine/src/socket_resolve.cpp
	modified:   engine/src/srvcgi.cpp
	modified:   engine/src/sysdefs.h
	modified:   engine/src/sysspec.cpp
	modified:   engine/src/sysunxdate.cpp
	modified:   engine/src/sysunxnetwork.cpp
	modified:   gyp/pylib/gyp/__init__.py
	modified:   gyp/pylib/gyp/common.py
	modified:   gyp/pylib/gyp/flock_tool.py
	modified:   gyp/pylib/gyp/generator/make.py
	modified:   gyp/pylib/gyp/input.py
	modified:   gyp/pylib/gyp/simple_copy.py
	modified:   gyp/pylib/gyp/xcode_emulation.py
	modified:   libfoundation/libfoundation.gyp
	modified:   libfoundation/src/foundation-debug.cpp
	modified:   libfoundation/src/foundation-string-native.cpp.h
	modified:   libfoundation/src/foundation-unicode.cpp
	modified:   libfoundation/src/system-library-linux.hpp
	modified:   libgraphics/include/graphics.h
	modified:   livecode.gyp
	modified:   prebuilt/libcurl.gyp
	modified:   prebuilt/libicu.gyp
	modified:   prebuilt/libopenssl.gyp
	modified:   prebuilt/thirdparty.gyp
	modified:   thirdparty/libffi/libffi.gyp
	modified:   thirdparty/libopenssl/libopenssl.gyp
	modified:   thirdparty/libskia/include/core/SkPreConfig.h
	modified:   thirdparty/libskia/libskia.gyp
	modified:   thirdparty/libskia/src/core/SkSmallAllocator.h
	modified:   toolchain/gentle/gentle/gentle.gyp
	modified:   toolchain/gentle/gentle/grts.gyp
	modified:   toolchain/gentle/reflex/reflex.gyp

Untracked files:
  (use "git add <file>..." to include in what will be committed)
	config/haiku-settings.gypi
	config/haiku.gypi
	engine/src/haiku-server-system.cpp
	engine/src/srvflst.h
	prebuilt/prebuilt_libicu_gyp_encode_minimal_icu_data_target_encode_minimal_icu_data_haiku_stub

no changes added to commit (use "git add" and/or "git commit -a")
=== GIT DIFF STAT ===
 config.py                                        |  20 +++-
 config/arch.gypi                                 |   8 +-
 config/crosscompile.gypi                         |   2 +-
 config/target_os.gypi                            |   9 ++
 engine/engine-sources.gypi                       |  12 ++-
 engine/engine.gyp                                |   1 +
 engine/src/foundation-legacy.cpp                 |   6 +-
 engine/src/globals.cpp                           |   2 +-
 engine/src/graphics_util.h                       |   2 +-
 engine/src/notify.cpp                            |   2 +-
 engine/src/opensslsocket.cpp                     |   2 +-
 engine/src/socket_resolve.cpp                    |   2 +-
 engine/src/srvcgi.cpp                            |   2 +-
 engine/src/sysdefs.h                             |   8 +-
 engine/src/sysspec.cpp                           |   4 +-
 engine/src/sysunxdate.cpp                        |   5 +-
 engine/src/sysunxnetwork.cpp                     |   6 ++
 gyp/pylib/gyp/__init__.py                        |  22 ++---
 gyp/pylib/gyp/common.py                          |  13 +--
 gyp/pylib/gyp/flock_tool.py                      |   2 +-
 gyp/pylib/gyp/generator/make.py                  |  52 +++++-----
 gyp/pylib/gyp/input.py                           | 119 +++++++++++------------
 gyp/pylib/gyp/simple_copy.py                     |   6 +-
 gyp/pylib/gyp/xcode_emulation.py                 |  21 ++--
 libfoundation/libfoundation.gyp                  |   6 ++
 libfoundation/src/foundation-debug.cpp           |   2 +-
 libfoundation/src/foundation-string-native.cpp.h |   2 +-
 libfoundation/src/foundation-unicode.cpp         |   2 +
 libfoundation/src/system-library-linux.hpp       |  51 ++++++++++
 libgraphics/include/graphics.h                   |   2 +-
 livecode.gyp                                     |  38 ++++----
 prebuilt/libcurl.gyp                             |   8 +-
 prebuilt/libicu.gyp                              |  74 ++++++++------
 prebuilt/libopenssl.gyp                          |  10 +-
 prebuilt/thirdparty.gyp                          |  43 ++++++++
 thirdparty/libffi/libffi.gyp                     |   8 ++
 thirdparty/libopenssl/libopenssl.gyp             |   2 +-
 thirdparty/libskia/include/core/SkPreConfig.h    |   2 +-
 thirdparty/libskia/libskia.gyp                   |  22 ++++-
 thirdparty/libskia/src/core/SkSmallAllocator.h   |   9 +-
 toolchain/gentle/gentle/gentle.gyp               |  19 ++++
 toolchain/gentle/gentle/grts.gyp                 |  19 ++++
 toolchain/gentle/reflex/reflex.gyp               |  19 ++++
 43 files changed, 455 insertions(+), 211 deletions(-)
```

---

## 2. Creación del commit local y verificación literal

### 2.1. Salida del commit

```text
[haiku-server-port 2c3c77d1] Port OpenXTalk-Beyond server engine to Haiku OS x86_64
 47 files changed, 1008 insertions(+), 211 deletions(-)
 create mode 100644 config/haiku-settings.gypi
 create mode 100644 config/haiku.gypi
 create mode 100644 engine/src/haiku-server-system.cpp
 create mode 100644 engine/src/srvflst.h
=== COMMIT_EXIT=0 ===
```

### 2.2. `git log --oneline -1`

```text
2c3c77d1 Port OpenXTalk-Beyond server engine to Haiku OS x86_64
```

### 2.3. `git status`

```text
On branch haiku-server-port
Untracked files:
  (use "git add <file>..." to include in what will be committed)
	prebuilt/prebuilt_libicu_gyp_encode_minimal_icu_data_target_encode_minimal_icu_data_haiku_stub

nothing added to commit but untracked files present (use "git add" to track)
```

### 2.4. Resumen de archivos del commit (`git show --stat --oneline -1`)

```text
2c3c77d1 Port OpenXTalk-Beyond server engine to Haiku OS x86_64
 config.py                                        |  20 +-
 config/arch.gypi                                 |   8 +-
 config/crosscompile.gypi                         |   2 +-
 config/haiku-settings.gypi                       |  61 ++++
 config/haiku.gypi                                |  26 ++
 config/target_os.gypi                            |   9 +
 engine/engine-sources.gypi                       |  12 +-
 engine/engine.gyp                                |   1 +
 engine/src/foundation-legacy.cpp                 |   6 +-
 engine/src/globals.cpp                           |   2 +-
 engine/src/graphics_util.h                       |   2 +-
 engine/src/haiku-server-system.cpp               | 429 +++++++++++++++++++++++
 engine/src/notify.cpp                            |   2 +-
 engine/src/opensslsocket.cpp                     |   2 +-
 engine/src/socket_resolve.cpp                    |   2 +-
 engine/src/srvcgi.cpp                            |   2 +-
 engine/src/srvflst.h                             |  37 ++
 engine/src/sysdefs.h                             |   8 +-
 engine/src/sysspec.cpp                           |   4 +-
 engine/src/sysunxdate.cpp                        |   5 +-
 engine/src/sysunxnetwork.cpp                     |   6 +
 gyp/pylib/gyp/__init__.py                        |  22 +-
 gyp/pylib/gyp/common.py                          |  13 +-
 gyp/pylib/gyp/flock_tool.py                      |   2 +-
 gyp/pylib/gyp/generator/make.py                  |  52 +--
 gyp/pylib/gyp/input.py                           | 119 +++----
 gyp/pylib/gyp/simple_copy.py                     |   6 +-
 gyp/pylib/gyp/xcode_emulation.py                 |  21 +-
 libfoundation/libfoundation.gyp                  |   6 +
 libfoundation/src/foundation-debug.cpp           |   2 +-
 libfoundation/src/foundation-string-native.cpp.h |   2 +-
 libfoundation/src/foundation-unicode.cpp         |   2 +
 libfoundation/src/system-library-linux.hpp       |  51 +++
 libgraphics/include/graphics.h                   |   2 +-
 livecode.gyp                                     |  38 +-
 prebuilt/libcurl.gyp                             |   8 +-
 prebuilt/libicu.gyp                              |  74 ++--
 prebuilt/libopenssl.gyp                          |  10 +-
 prebuilt/thirdparty.gyp                          |  43 +++
 thirdparty/libffi/libffi.gyp                     |   8 +
 thirdparty/libopenssl/libopenssl.gyp             |   2 +-
 thirdparty/libskia/include/core/SkPreConfig.h    |   2 +-
 thirdparty/libskia/libskia.gyp                   |  22 +-
 thirdparty/libskia/src/core/SkSmallAllocator.h   |   9 +-
 toolchain/gentle/gentle/gentle.gyp               |  19 +
 toolchain/gentle/gentle/grts.gyp                 |  19 +
 toolchain/gentle/reflex/reflex.gyp               |  19 +
 47 files changed, 1008 insertions(+), 211 deletions(-)
```

---

## 3. Archivos que quedaron fuera del commit

- **`prebuilt/prebuilt_libicu_gyp_encode_minimal_icu_data_target_encode_minimal_icu_data_haiku_stub`** (34 bytes, sin seguimiento, conservado sin borrar): artefacto stub generado durante el paso `encode_minimal_icu_data` del build de Haiku; no es código fuente del port.
