# FIX-TAB — Corrección del tab perdido en `gyp/pylib/gyp/generator/make.py` y verificación real de Hito 1 con `make -n server`

**Fecha:** 2026-12-02  
**Rama local en VM:** `haiku-server-port` en `/boot/home/oxt-beyond`  
**Nota:** Se reconoce explícitamente que declarar Hito 1 completado únicamente por `config.py` -> `EXIT=0` fue prematuro; la verificación independiente con `make -n server` demostró que los Makefiles generados no parseaban (`engine/development.target.mk:131: *** empty variable name. Stop.`).

---

## 1. Causa exacta del tab perdido en el generador

Durante el port inicial a Python 3.14 de `gyp/pylib/gyp/generator/make.py`, Python reportó un `TabError` en la línea 1371 (indentación mixta de tabs y espacios en las líneas 1369–1372).  
Para resolverlo se aplicó `s.expandtabs(8)` de forma global sobre todo el archivo `make.py`.

**Efecto colateral:** `make.py` contiene plantillas de texto multilínea con recetas de Makefile (como las *suffix rules*) que llevan caracteres `\t` literales al inicio de línea. `expandtabs(8)` convirtió esos `\t` literales en 8 espacios, generando recetas inválidas en los `.target.mk` (por ejemplo, línea 131 de `engine/development.target.mk`).

---

## 2. Parche aplicado en `gyp/pylib/gyp/generator/make.py` (y ajuste en `prebuilt/libicu.gyp`)

### 2.1 Restauración de tabs y parche quirúrgico en `gyp/pylib/gyp/generator/make.py`
Se restauró el archivo original con `git checkout -- gyp/pylib/gyp/generator/make.py` (preservando intactos todos los `\t` literales de las plantillas Makefile) y se corrigió únicamente la indentación mixta de las líneas 1369–1372 junto con los cambios de Python 3 (`items()`, `range()`, `print()`, `list(map(...))`, `list(filter(...))`).

Diff exacto (bloque de indentación y cambios Python 3 en `gyp/pylib/gyp/generator/make.py`):
```diff
--- a/gyp/pylib/gyp/generator/make.py
+++ b/gyp/pylib/gyp/generator/make.py
@@ -656,3 +656,3 @@ def _ValidateSourcesForOSX(spec, all_sources):
-  for basename, files in basenames.iteritems():
+  for basename, files in basenames.items():
@@ -804,3 +804,3 @@
-      sources = filter(Compilable, all_sources)
+      sources = list(filter(Compilable, all_sources))
@@ -933,3 +933,3 @@
-      outputs = map(self.Absolutify, outputs)
+      outputs = list(map(self.Absolutify, outputs))
@@ -957,3 +957,3 @@
-      self.WriteDoCmd(outputs, map(Sourceify, map(self.Absolutify, inputs)),
+      self.WriteDoCmd(outputs, list(map(Sourceify, map(self.Absolutify, inputs))),
@@ -1023,3 +1023,3 @@
-        outputs = map(self.Absolutify, outputs)
+        outputs = list(map(self.Absolutify, outputs))
@@ -1129,3 +1129,3 @@
-    self.WriteLn('%s = %s' % (variable, ' '.join(map(QuoteSpaces, outputs))))
+    self.WriteLn('%s = %s' % (variable, ' '.join(list(map(QuoteSpaces, outputs)))))
@@ -1140,3 +1140,3 @@
-        map(Sourceify, map(self.Absolutify, resources))):
+        list(map(Sourceify, map(self.Absolutify, resources)))):
@@ -1220,7 +1220,7 @@
-        includes = map(Sourceify, map(self.Absolutify, includes))
+        includes = list(map(Sourceify, map(self.Absolutify, includes)))
       self.WriteList(includes, 'INCS_%s' % configname, prefix='-I')
 
-    compilable = filter(Compilable, sources)
-    objs = map(self.Objectify, map(self.Absolutify, map(Target, compilable)))
+    compilable = list(filter(Compilable, sources))
+    objs = list(map(self.Objectify, map(self.Absolutify, map(Target, compilable))))
@@ -1296,3 +1296,3 @@
-    extra_link_deps += filter(Linkable, sources)
+    extra_link_deps += list(filter(Linkable, sources))
@@ -1368,6 +1368,6 @@
     if product_ext is not None:
-    	if product_ext:
-      		target_ext = '.' + product_ext
-      	else:
-      		target_ext = ''
+      if product_ext:
+        target_ext = '.' + product_ext
+      else:
+        target_ext = ''
@@ -1485,3 +1485,3 @@
-        library_dirs = map(Sourceify, map(self.Absolutify, library_dirs))
+        library_dirs = list(map(Sourceify, map(self.Absolutify, library_dirs)))
@@ -1530,3 +1530,3 @@
-      for i in xrange(len(postbuilds)):
+      for i in range(len(postbuilds)):
@@ -1547,3 +1547,3 @@
-      self.WriteList(map(QuoteSpaces, bundle_deps), 'BUNDLE_DEPS')
+      self.WriteList(list(map(QuoteSpaces, bundle_deps)), 'BUNDLE_DEPS')
@@ -1581,3 +1581,3 @@
-          ' '.join(map(QuoteSpaces, link_deps))))
+          ' '.join(list(map(QuoteSpaces, link_deps)))))
@@ -1603,3 +1603,3 @@
-            ' '.join(map(QuoteSpaces, link_deps))))
+            ' '.join(list(map(QuoteSpaces, link_deps)))))
@@ -1622,3 +1622,3 @@
-      print "WARNING: no output for", self.type, target
+      print("WARNING: no output for", self.type, target)
@@ -1727,4 +1727,4 @@
-    outputs = map(QuoteSpaces, outputs)
-    inputs = map(QuoteSpaces, inputs)
+    outputs = list(map(QuoteSpaces, outputs))
+    inputs = list(map(QuoteSpaces, inputs))
@@ -1820,3 +1820,3 @@
-    self.WriteList(map(self.Absolutify, filter(Compilable, all_sources)),
+    self.WriteList(list(map(self.Absolutify, list(filter(Compilable, all_sources)))),
@@ -1961,3 +1961,3 @@
-          'deps': ' '.join(map(Sourceify, build_files)),
+          'deps': ' '.join(list(map(Sourceify, build_files))),
@@ -1975,3 +1975,3 @@
-    print 'Building [%s]: %s' % (config, arguments)
+    print('Building [%s]: %s' % (config, arguments))
```

### 2.2 Fallo adicional descubierto al correr `make -n server` (resuelto en `prebuilt/libicu.gyp`)
Una vez reparados los tabs, el primer `make -n server` parseó todos los `.mk` sin errores de sintaxis, pero se detuvo en:
```text
make: *** No rule to make target '../../prebuilt/share/icudt78l.dat', needed by 'out/Debug/obj.target/minimal_icu_data/geni/data/icudata-full-list.txt'.  Stop.
```
En Haiku enlazamos contra el ICU del sistema (`-licui18n -licuio -licuuc -licudata`, cuya `libicudata` ya provee los datos completos). Se actualizó `prebuilt/libicu.gyp` para que, en `OS == "haiku"`, `libicu_link` enlace `-licui18n -licuio -licuuc -licudata` y `encode_minimal_icu_data` genere el stub `icudata-minimal.cpp` (`unsigned char s_icudata[1] = {0};`) sin requerir `prebuilt/share/icudt78l.dat`.

---

## 3. Regeneración y verificación de tabs

Comando de regeneración ejecutado dentro de la VM Haiku:
```bash
cd /boot/home/oxt-beyond && python3 config.py --platform haiku-x86_64
```
Resultado: `CONFIG_EXIT=0`.

Verificación de tabs en `build-haiku-x86_64/livecode/engine/development.target.mk`:
```text
=== TABS development.target.mk ===
85
0000000  \t   @   $   (   c   a   l   l       d   o   _   c   m   d   ,
0000020   c   x   x   ,   1   )  \n
0000027
```
La línea 131 empieza con `\t` real y `development.target.mk` contiene 85 líneas con tab coherentes.

---

## 4. Salida literal de `make -C build-haiku-x86_64/livecode -n server`

Comando ejecutado en la VM Haiku:
```bash
make -C /boot/home/oxt-beyond/build-haiku-x86_64/livecode -n server
```

Estado y volumen de salida:
```text
CONFIG_EXIT=0
MAKE_N_EXIT=0
LINES=10876
```

Primeras 20 líneas literales:
```text
make: Entering directory '/boot/home/oxt-beyond/build-haiku-x86_64/livecode'
engine/encode_version.target.mk:13: warning: overriding recipe for target 'out/Debug/obj/gen/include/revbuild.h'
engine/encode_version.host.mk:13: warning: ignoring old recipe for target 'out/Debug/obj/gen/include/revbuild.h'
engine/engine_lcb_modules.target.mk:13: warning: overriding recipe for target 'out/Debug/obj/gen/engine_lcb_modules.cpp'
engine/engine_lcb_modules.host.mk:13: warning: ignoring old recipe for target 'out/Debug/obj/gen/engine_lcb_modules.cpp'
engine/engine_lcb_modules.target.mk:15: warning: overriding recipe for target 'out/Debug/modules/lci/com.livecode.type.lci'
engine/engine_lcb_modules.host.mk:15: warning: ignoring old recipe for target 'out/Debug/modules/lci/com.livecode.type.lci'
engine/engine_lcb_modules.target.mk:15: warning: overriding recipe for target 'out/Debug/modules'
engine/engine_lcb_modules.host.mk:15: warning: ignoring old recipe for target 'out/Debug/modules'
engine/quicktime_stubs.target.mk:13: warning: overriding recipe for target 'out/Debug/obj/gen/src/quicktimestubs.mac.cpp'
engine/quicktime_stubs.host.mk:13: warning: ignoring old recipe for target 'out/Debug/obj/gen/src/quicktimestubs.mac.cpp'
prebuilt/encode_minimal_icu_data.target.mk:13: warning: overriding recipe for target 'out/Debug/obj/gen/src/icudata-minimal.cpp'
prebuilt/encode_minimal_icu_data.host.mk:13: warning: ignoring old recipe for target 'out/Debug/obj/gen/src/icudata-minimal.cpp'
prebuilt/minimal_icu_data.target.mk:39: warning: overriding recipe for target 'out/Debug/obj/gen/data/icudata-minimal.dat'
prebuilt/minimal_icu_data.host.mk:39: warning: ignoring old recipe for target 'out/Debug/obj/gen/data/icudata-minimal.dat'
printf '%s\n' '  TOUCH out/Debug/obj.host/prebuilt/fetch.stamp'
mkdir -p "out/Debug/obj.host/prebuilt/" "out/Debug/.deps/out/Debug/obj.host/prebuilt/"
touch out/Debug/obj.host/prebuilt/fetch.stamp
printf '%s\n' 'cmd_out/Debug/obj.host/prebuilt/fetch.stamp := touch out/Debug/obj.host/prebuilt/fetch.stamp' > out/Debug/.deps/out/Debug/obj.host/prebuilt/fetch.stamp.d
printf '%s\n' '  TOUCH out/Debug/obj.host/prebuilt/libopenssl.stamp'
```

Últimas 20 líneas literales (compilación de `engine/src/main.cpp` y enlace de `out/Debug/server-community`):
```text
rm out/Debug/.deps/out/Debug/obj.target/server/gen/engine_lcb_modules.o.d.raw
printf '%s\n' '  CXX(target) out/Debug/obj.target/server/engine/src/main.o'
mkdir -p "out/Debug/obj.target/server/engine/src/" "out/Debug/.deps/out/Debug/obj.target/server/engine/src/"
c++ '-DHAVE___THREAD' '-D_FILE_OFFSET_BITS=64' '-DTARGET_PLATFORM_POSIX' '-D_HAIKU' '-DU_STATIC_IMPLEMENTATION=1' '-DUCHAR_TYPE=uint16_t' '-DCROSS_COMPILE_TARGET' '-D_DEBUG' -Iout/Debug/obj.target/server/geni/src -Iout/Debug/obj.target/server/geni/include -Iout/Debug/obj/gen/src -Iout/Debug/obj/gen/include -I../../libfoundation/include -I../../prebuilt/include -I../../libgraphics/include  -fPIC -fno-strict-aliasing -fvisibility=hidden -O0 -g3 -std=c++11 -fno-exceptions -fno-rtti -MMD -MF out/Debug/.deps/out/Debug/obj.target/server/engine/src/main.o.d.raw  -c -o out/Debug/obj.target/server/engine/src/main.o ../../engine/src/main.cpp
printf '%s\n' 'cmd_out/Debug/obj.target/server/engine/src/main.o := c++ '\''-DHAVE___THREAD'\'' '\''-D_FILE_OFFSET_BITS=64'\'' '\''-DTARGET_PLATFORM_POSIX'\'' '\''-D_HAIKU'\'' '\''-DU_STATIC_IMPLEMENTATION=1'\'' '\''-DUCHAR_TYPE=uint16_t'\'' '\''-DCROSS_COMPILE_TARGET'\'' '\''-D_DEBUG'\'' -Iout/Debug/obj.target/server/geni/src -Iout/Debug/obj.target/server/geni/include -Iout/Debug/obj/gen/src -Iout/Debug/obj/gen/include -I../../libfoundation/include -I../../prebuilt/include -I../../libgraphics/include  -fPIC -fno-strict-aliasing -fvisibility=hidden -O0 -g3 -std=c++11 -fno-exceptions -fno-rtti -MMD -MF out/Debug/.deps/out/Debug/obj.target/server/engine/src/main.o.d.raw  -c -o out/Debug/obj.target/server/engine/src/main.o ../../engine/src/main.cpp' > out/Debug/.deps/out/Debug/obj.target/server/engine/src/main.o.d
# The depfile may not exist if the input file didn't have any #includes.
touch out/Debug/.deps/out/Debug/obj.target/server/engine/src/main.o.d.raw
# Fixup path as in (1).
sed -e "s|^main.o|out/Debug/obj.target/server/engine/src/main.o|" out/Debug/.deps/out/Debug/obj.target/server/engine/src/main.o.d.raw >> out/Debug/.deps/out/Debug/obj.target/server/engine/src/main.o.d
# Add extra rules as in (2).
# We remove slashes and replace spaces with new lines;
# remove blank lines;
# delete the first line and append a colon to the remaining lines.
sed -e 's|\\||' -e 'y| |\n|' out/Debug/.deps/out/Debug/obj.target/server/engine/src/main.o.d.raw | grep -v '^$'                             | sed -e 1d -e 's|$|:|' >> out/Debug/.deps/out/Debug/obj.target/server/engine/src/main.o.d
rm out/Debug/.deps/out/Debug/obj.target/server/engine/src/main.o.d.raw
printf '%s\n' '  LINK(target) out/Debug/server-community'
mkdir -p "out/Debug/" "out/Debug/.deps/out/Debug/"
c++   -o out/Debug/server-community -Wl,--start-group out/Debug/obj.target/server/engine/src/stacksecurity.o out/Debug/obj.target/server/gen/engine_lcb_modules.o out/Debug/obj.target/server/engine/src/main.o out/Debug/obj.target/engine/libkernel-server.a out/Debug/obj.target/libfoundation/libFoundation.a out/Debug/obj.target/libgraphics/libGraphics.a out/Debug/obj.target/libscript/libScript.a out/Debug/obj.target/libscript/stdscript.a out/Debug/obj.target/libbrowser/libbrowser.a -Wl,--end-group -lffi -licui18n -licuio -licuuc -licudata
printf '%s\n' 'cmd_out/Debug/server-community := c++   -o out/Debug/server-community -Wl,--start-group out/Debug/obj.target/server/engine/src/stacksecurity.o out/Debug/obj.target/server/gen/engine_lcb_modules.o out/Debug/obj.target/server/engine/src/main.o out/Debug/obj.target/engine/libkernel-server.a out/Debug/obj.target/libfoundation/libFoundation.a out/Debug/obj.target/libgraphics/libGraphics.a out/Debug/obj.target/libscript/libScript.a out/Debug/obj.target/libscript/stdscript.a out/Debug/obj.target/libbrowser/libbrowser.a -Wl,--end-group -lffi -licui18n -licuio -licuuc -licudata' > out/Debug/.deps/out/Debug/server-community.d
make: Leaving directory '/boot/home/oxt-beyond/build-haiku-x86_64/livecode'
```
