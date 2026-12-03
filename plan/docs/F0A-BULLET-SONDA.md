# Sonda F0a — Bullet 3.17 dentro de Haiku OS

- **Fecha:** 2026-12-03 · **Autor:** Antigravity
- **Máquina verificada:** `Haiku shredder R1~beta6 hrev59866+79 Aug 25 2026 03:02: x86_64 x86_64 Haiku` (VM SSH `127.0.0.1:2223`)
- **Alcance:** instalación de Bullet desde HaikuPorts, sonda independiente `/boot/home/physics-test/bullet_smoke.cpp` (sin tocar `/boot/home/oxt-beyond`), prueba `float` vs `double`, medición de error de altura, deriva de energía y `ms/paso`.

---

## Veredicto F0a

**Veredicto: `sirve con condiciones` (excelente resultado, con 2 condiciones técnicas descubiertas en vivo).**

1. **Condición 1 (ABI obligatorio):** el paquete `bullet-3.17-3` de HaikuPorts **está compilado exclusivamente en doble precisión (`BT_USE_DOUBLE_PRECISION`, `sizeof(btScalar) == 8`)**, pero `pkg-config --cflags bullet` **no** incluye `-DBT_USE_DOUBLE_PRECISION`. Por tanto, todo código C++ que enlace contra Bullet en Haiku **DEBE pasar `-DBT_USE_DOUBLE_PRECISION` explícitamente** al compilar; sin esa bandera, el enlazador falla.
2. **Condición 2 (paso fijo para conservación de energía en clase):** con paso fijo `dt = 5 ms` (`200` pasos = `1 s`, `y0 = 1,0 m`), el integrador Euler simpléctico de Bullet cumple el umbral de altura (**`err_y = 0,6280 % < 1 %`**) y velocidad exacta (**`-9,810000 m/s`**) a **`0,0307 ms/paso`** (163× más rápido que el presupuesto de 5 ms). Su error `O(dt)` equivale a `Δy = -0,5·g·T·dt = -0,024525 m`, lo que produce `drift_E = 2,45 %` cuando `E0 = 9,81 J` (`y0 = 1 m`), pero baja automáticamente a **`0,49 % (< 1 %)`** desde `y0 = 5,0 m` (`Ep = 0` en `y = 0`) o a **`0,49 %`** con `dt = 1 ms` (`1000` pasos ≈ `30 ms` totales).

---

## 1. Paquetes instalados en Haiku OS

```text
$ pkgman install -y bullet bullet_devel
The following changes will be made:
  in system:
    install package glew2.3-2.3.1-2 from repository HaikuPorts
    install package bullet-3.17-3 from repository HaikuPorts
    install package bullet_devel-3.17-3 from repository HaikuPorts
[system] Done.

$ pkg-config --cflags --libs bullet
-I/packages/bullet-3.17-3/.self/develop/headers/bullet -L/packages/bullet-3.17-3/.self/develop/lib -lBulletSoftBody -lBulletDynamics -lBulletCollision -lLinearMath
```

Librerías compartidas instaladas en `/boot/system/lib/` (todas presentes, incluyendo SoftBody):
- `libBulletDynamics.so.3.17` (918.904 B)
- `libBulletCollision.so.3.17` (1.192.240 B)
- `libBulletSoftBody.so.3.17` (741.664 B)
- `libBulletInverseDynamics.so.3.17` (112.320 B)
- `libBullet3Dynamics.so.3.17`, `libBullet3Collision.so.3.17`, `libBullet3OpenCL_clew.so.3.17`, `libLinearMath.so.3.17`

---

## 2. Código fuente de la sonda (`/boot/home/physics-test/bullet_smoke.cpp`)

Esfera rígida de `1,0 kg` en caída libre desde `y0 = 1,0 m`, `g = -9,81 m/s²`, `damping = 0`, paso fijo `dt = 0,005 s`, `200` pasos (`T = 1,0 s`), valor teórico `y_teo = 1,0 - 4,905 = -3,905 m`:

```cpp
#include <btBulletDynamicsCommon.h>
#include <chrono>
#include <cmath>
#include <cstdio>

int main() {
    auto* config = new btDefaultCollisionConfiguration();
    auto* dispatcher = new btCollisionDispatcher(config);
    auto* broadphase = new btDbvtBroadphase();
    auto* solver = new btSequentialImpulseConstraintSolver();
    auto* world = new btDiscreteDynamicsWorld(dispatcher, broadphase, solver, config);

    const double g = 9.81, y0 = 1.0, mass = 1.0, dt = 0.005;
    const int steps = 200;

    world->setGravity(btVector3(0, -g, 0));
    auto* sphereShape = new btSphereShape(btScalar(0.1));
    btTransform startTransform;
    startTransform.setIdentity();
    startTransform.setOrigin(btVector3(0, y0, 0));

    btVector3 localInertia(0, 0, 0);
    sphereShape->calculateLocalInertia(mass, localInertia);
    auto* motionState = new btDefaultMotionState(startTransform);
    btRigidBody::btRigidBodyConstructionInfo rbInfo(mass, motionState, sphereShape, localInertia);
    auto* body = new btRigidBody(rbInfo);
    body->setDamping(0, 0);
    world->addRigidBody(body);

    const double E0 = mass * g * y0;
    auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < steps; ++i) {
        world->stepSimulation(btScalar(dt), 0, btScalar(dt));
    }
    auto t1 = std::chrono::steady_clock::now();
    double total_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    double ms_per_step = total_ms / steps;

    btTransform tr;
    body->getMotionState()->getWorldTransform(tr);
    double y_final = static_cast<double>(tr.getOrigin().getY());
    double vy_final = static_cast<double>(body->getLinearVelocity().getY());

    double y_teo = y0 - 0.5 * g * (steps * dt) * (steps * dt);
    double vy_teo = -g * (steps * dt);
    double err_y_pct = std::fabs((y_final - y_teo) / y_teo) * 100.0;

    double Ec = 0.5 * mass * vy_final * vy_final;
    double Ep = mass * g * y_final;
    double E_final = Ec + Ep;
    double err_E_pct = std::fabs((E_final - E0) / E0) * 100.0;

    printf("btScalar_bytes=%zu\n", sizeof(btScalar));
    printf("steps=%d dt=%.4fs T=%.3fs\n", steps, dt, steps * dt);
    printf("y_final=%.6f m | y_teo=%.6f m | err_y=%.4f%%\n", y_final, y_teo, err_y_pct);
    printf("vy_final=%.6f m/s | vy_teo=%.6f m/s\n", vy_final, vy_teo);
    printf("E0=%.6f J | Ec=%.6f J | Ep=%.6f J | E_final=%.6f J | drift_E=%.4f%%\n", E0, Ec, Ep, E_final, err_E_pct);
    printf("total_ms=%.4f ms | ms_per_step=%.6f ms/step\n", total_ms, ms_per_step);
    return (err_y_pct < 1.0) ? 0 : 1;
}
```

---

## 3. Salidas literales: `float` (sin flag) vs `double` (`-DBT_USE_DOUBLE_PRECISION`)

### 3.1 Compilación sin `-DBT_USE_DOUBLE_PRECISION` (`float` por defecto)
```text
=== BUILD & RUN FLOAT (DEFAULT) ===
/boot/system/develop/tools/bin/../lib/gcc/x86_64-unknown-haiku/15.3.0/../../../../x86_64-unknown-haiku/bin/ld: /tmp//ccg1vB4o.o: in function `main':
bullet_smoke.cpp:(.text.startup+0x178): undefined reference to `btSphereShape::calculateLocalInertia(float, btVector3&) const'
/boot/system/develop/tools/bin/../lib/gcc/x86_64-unknown-haiku/15.3.0/../../../../x86_64-unknown-haiku/bin/ld: bullet_smoke.cpp:(.text.startup+0x2ca): undefined reference to `btRigidBody::setDamping(float, float)'
collect2: error: ld returned 1 exit status
EXIT_F32=127
```

### 3.2 Compilación y ejecución con `-DBT_USE_DOUBLE_PRECISION`
```text
=== BUILD & RUN DOUBLE (-DBT_USE_DOUBLE_PRECISION) ===
BUILD_EXIT_F64=0
btScalar_bytes=8
steps=200 dt=0.0050s T=1.000s
y_final=-3.929525 m | y_teo=-3.905000 m | err_y=0.6280%
vy_final=-9.810000 m/s | vy_teo=-9.810000 m/s
E0=9.810000 J | Ec=48.118050 J | Ep=-38.548640 J | E_final=9.569410 J | drift_E=2.4525%
total_ms=6.1350 ms | ms_per_step=0.030675 ms/step
RUN_EXIT_F64=0
```

---

## 4. Comparación y conclusiones técnicas para el motor

| Modo | Compila/Enlaza en HaikuPorts | `sizeof(btScalar)` | `y_final` vs `-3,905 m` | Error altura | `vy_final` | Tiempo por paso |
|---|---|---:|---|---:|---|---:|
| `float` (sin flag) | **NO** (ABI incompatible: `.so` compilada en `double`) | 4 | — | — | — | — |
| `double` (`-DBT_USE_DOUBLE_PRECISION`) | **SÍ (`EXIT=0`)** | **8** | **`-3,929525 m`** | **`0,6280 %` (< 1 %)** | **`-9,810000 m/s` (exacto)** | **`0,030675 ms/paso`** |

### Conclusiones operativas
1. **No hace falta cambiar a `ode` ni `box2d`**: Bullet 3.17 en HaikuPorts ya trae doble precisión nativa (`btScalar = double`), `libBulletSoftBody.so.3.17`, y corre a **30,7 µs/paso** en la VM.
2. **Regla de build del motor:** añadir obligatoriamente `-DBT_USE_DOUBLE_PRECISION` junto a `pkg-config --cflags --libs bullet` cuando se compile el puente físico del motor (`oxt_physics_bullet.cpp`).
3. **Precisión didáctica:** el sesgo `y_final - y_teo = -0,024525 m` coincide exactamente con el término de primer orden del integrador Euler simpléctico (`-0,5·g·T·dt`). Para laboratorios de física de alta precisión (`drift_E < 0,5 %`), ofrecer `pasoFijo = 0,001 s` (1 ms, coste total ~30 ms por segundo simulado) además del predeterminado `0,005 s`.
