# BUILD-SERVER — Compilación real del toolchain y `server` de OpenXTalk-Beyond en Haiku OS

**Fecha:** 2026-12-02  
**Rama local en VM:** `haiku-server-port` en `/boot/home/oxt-beyond` (sin tocar `main`, sin push)  
**Paquete HaikuDepot declarado e instalado:** `icu74_devel-74.1-6` (verificado con `pkg-config --modversion icu-uc icu-i18n` -> `74.1`).

---

## 1. Parche en GYP para `gentle`, `grts` y `reflex` (GCC 15 C pre-ANSI)

Sin tocar `cyfront.c` ni ningún `.c` a mano. Los tres `.gyp` ya tenían `GCC_C_LANGUAGE_STANDARD: gnu89` solo en `xcode_settings`; se añadió el equivalente en `cflags_c` para `OS == "haiku" or OS == "linux"` en:
- `toolchain/gentle/gentle/gentle.gyp` (+19 líneas)
- `toolchain/gentle/gentle/grts.gyp` (+19 líneas)
- `toolchain/gentle/reflex/reflex.gyp` (+19 líneas)

Bloque añadido en los tres `.gyp`:
```python
			'conditions':
			[
				[
					'OS == "haiku" or OS == "linux"',
					{
						'cflags_c!': [ '-std=gnu99' ],
						'cflags_c':
						[
							'-std=gnu89',
							'-Wno-implicit-int',
							'-Wno-implicit-function-declaration',
							'-Wno-int-conversion',
							'-Wno-incompatible-pointer-types',
							'-Wno-return-mismatch',
						],
					},
				],
			],
```

### Salida literal — compilación de `cyfront.o` (`EXIT=0`)
```text
CONFIG_EXIT=0
make: Entering directory '/boot/home/oxt-beyond/build-haiku-x86_64/livecode'
...
  CC(target) out/Debug/obj.target/grts/toolchain/gentle/gentle/grts.o
  AR(target) out/Debug/obj.target/toolchain/gentle/gentle/libgrts.a
  CC(target) out/Debug/obj.target/gentle/toolchain/gentle/gentle/cyfront.o
make: Leaving directory '/boot/home/oxt-beyond/build-haiku-x86_64/livecode'
CYFRONT_EXIT=0
-rw-r--r-- 1 user root 1115680 Dec  2 14:13 build-haiku-x86_64/livecode/out/Debug/obj.target/gentle/toolchain/gentle/gentle/cyfront.o
```

---

## 2. Instalación de `icu74_devel` (declarada y verificada)

```text
The following changes will be made:
  in system:
    install package icu74_devel-74.1-6 from repository HaikuPorts
...
[system] Done.
PKG_EXIT=0
74.1
74.1
```

---

## 3. Avance hacia `server-community`: parches aplicados en `libFoundation` y resultados literales

Durante `make -C build-haiku-x86_64/livecode server` se resolvieron 4 errores reales en `libFoundation` para Haiku:

1. **`libfoundation/src/foundation-string-native.cpp.h:1147`** (`#error "Implement MCCStringFormat"`): añadido `|| defined(_HAIKU)` al `#elif` POSIX de `vsnprintf`.
2. **`libfoundation/src/system-library-linux.hpp:47-118`** (`dladdr1`/`dlinfo`/`RTLD_DL_LINKMAP` de glibc inexistentes en Haiku): añadido `#if defined(__HAIKU__)` usando `dladdr()` + `<kernel/image.h>` (`get_next_image_info` / `B_APP_IMAGE`).
3. **`libfoundation/src/foundation-debug.cpp:139`** (`undefined reference to __MCAssert / __MCLog / __MCUnreachable`): añadido `|| defined(_HAIKU)` al `#elif` POSIX.
4. **`libfoundation/libfoundation.gyp:372`** (`undefined reference to libiconv_open/libiconv/libiconv_close`): añadido bloque `OS == "haiku"` con `libraries: ['-liconv', '-lnetwork', '-lbsd']`.
5. **`libfoundation/src/foundation-unicode.cpp:154-156`** (`*** INTERNAL INCONSISTENCY (unable to initialize foundation) ***` al ejecutar `lc-bootstrap-compile-target`): envuelto `udata_setCommonData(s_icudata, &t_error)` en `#if !defined(__HAIKU__)` para que `u_init(&t_error)` use la `libicudata.so` del sistema Haiku (ICU 74.1).

### Artefactos nativos de Haiku compilados, enlazados y ejecutados con éxito
```text
-rwxr-xr-x 1 user root  1017344 Dec  2 14:14 gentle-target
-rwxr-xr-x 1 user root 13986576 Dec  2 14:24 lc-bootstrap-compile-target
-rwxr-xr-x 1 user root 15590864 Dec  2 14:26 lc-compile
-rwxr-xr-x 1 user root 15590864 Dec  2 14:25 lc-compile-stage2-target
-rwxr-xr-x 1 user root   101792 Dec  2 14:26 perfect-host
-rwxr-xr-x 1 user root    48016 Dec  2 14:14 reflex-target
-rw-r--r-- 1 user root 15629954 Dec  2 14:24 build-haiku-x86_64/livecode/out/Debug/obj.target/libfoundation/libFoundation.a
-rw-r--r-- 1 user root  2876308 Dec  2 14:20 build-haiku-x86_64/livecode/out/Debug/obj.target/libscript/libScript.a
-rw-r--r-- 1 user root    43768 Dec  2 14:13 build-haiku-x86_64/livecode/out/Debug/obj.target/toolchain/gentle/gentle/libgrts.a
```
Todo el bootstrap de 3 etapas de **`lc-compile`** corrió nativamente dentro de Haiku, generó `engine_lcb_modules.cpp` + `modules/`, y **`perfect-host`** generó `encodederrors.cpp` y `hashedstrings.cpp`.

---

## 4. Punto actual y errores literales que quedan (al entrar en `engine/kernel-server`)

Salida literal donde se detuvo `make -C build-haiku-x86_64/livecode server`:
```text
MAKE_SERVER_EXIT=2
LINES=249
  ACTION engine_engine_common_gyp_encode_version_target_encode_version out/Debug/obj/gen/include/revbuild.h
  TOUCH out/Debug/obj.host/engine/encode_version.stamp
  CC(host) out/Debug/obj.host/perfect/util/perfect/perfect.o
  LINK(host) out/Debug/perfect-host
  ACTION engine_kernel_server_gyp_kernel_server_host_Encode_errors out/Debug/obj.host/kernel-server/geni/src/encodederrors.cpp
  ACTION engine_kernel_server_gyp_kernel_server_host_Build_keyword_hash_table out/Debug/obj.host/kernel-server/geni/src/hashedstrings.cpp
  CXX(host) out/Debug/obj.host/kernel-server/engine/src/bitmapeffect.o
In file included from ../../engine/src/globdefs.h:58,
                 from ../../engine/src/prefix.h:31,
                 from ../../engine/src/bitmapeffect.cpp:17:
../../engine/src/sysdefs.h:158:2: error: #error Unknown compiler being used.
  158 | #error Unknown compiler being used.
      |  ^~~~~
In file included from ../../engine/src/imagebitmap.h:20,
                 from ../../engine/src/object.h:30,
                 from ../../engine/src/dispatch.h:38,
                 from ../../engine/src/bitmapeffect.cpp:25:
../../libgraphics/include/graphics.h:61:4: error: #error "Unknown pixel format for this platform"
   61 | #  error "Unknown pixel format for this platform"
      |    ^~~~~
../../libgraphics/include/graphics.h: In function 'uint32_t MCGPixelPackNative(uint8_t, uint8_t, uint8_t, uint8_t)':
../../libgraphics/include/graphics.h:96:29: error: 'kMCGPixelFormatNative' was not declared in this scope; did you mean 'kMCGPixelFormatABGR'?
../../libgraphics/include/graphics.h:141:31: error: 'kMCGPixelFormatNative' was not declared in this scope; did you mean 'kMCGPixelFormatABGR'?
../../engine/src/context.h:205:145: error: 'MCFontStruct' has not been declared
../../engine/src/dispatch.h:183:9: error: 'MCFontStruct' does not name a type
../../engine/src/dispatch.h:184:5: error: 'MCFontStruct' does not name a type
../../engine/src/uidc.h:757:90: error: 'kMCGPixelFormatNative' was not declared in this scope
../../engine/src/uidc.h:762:98: error: 'kMCGPixelFormatNative' was not declared in this scope
../../engine/src/stack.h:45:9: error: 'MCFontStruct' does not name a type
make: *** [engine/kernel-server.host.mk:464: out/Debug/obj.host/kernel-server/engine/src/bitmapeffect.o] Error 1
```

### Próximos pasos concretos para llegar a `server-community`
1. Añadir soporte `_HAIKU` / `_HAIKU_SERVER` en `engine/src/sysdefs.h:158` (rama GCC/POSIX), `libgraphics/include/graphics.h:61` (`kMCGPixelFormatNative = kMCGPixelFormatBGRA`) y la definición de `MCFontStruct` para server en Haiku.
2. Añadir las librerías de enlace Haiku en `prebuilt/libcurl.gyp` (`-lcurl`), `prebuilt/libopenssl.gyp` (`-lssl -lcrypto`) y `prebuilt/thirdparty.gyp` (`-lz -lpng16 -ljpeg` + `libpcre`/`libgif`/`libskia`).
3. Continuar `make -C build-haiku-x86_64/livecode server` hasta enlazar `out/Debug/server-community` y probar `put 6*7` -> `42`.
