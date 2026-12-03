# P4 — MEDICIÓN REAL DE VOLCADO `BBitmap` → `BView` EN HAIKU (Antigravity, 2026-12-02)

- **Entorno medido:** VM Haiku OS `R1~beta6` (`x86_64`), pantalla real `BScreen = 1280x720`, `g++ 15.3.0`.
- **Ubicación del benchmark en VM:** `/tmp/p4_blit_bench.cpp` → `/tmp/p4_blit_bench` (sin tocar `/boot/home/oxt-beyond` ni instalar paquetes).
- **Comando de compilación:** `g++ -O2 -std=c++17 /tmp/p4_blit_bench.cpp -o /tmp/p4_blit_bench -lbe` (`COMPILE_EXIT=0`, `RUN_EXIT=0`).
- **Metodología:** ventana `BWindow` de `1280x720` con `BView` y `BBitmap` (`B_RGBA32`, 3,69 MB), ruido xorshift32 pintado en el bitmap, **10 iteraciones de calentamiento + 120 repeticiones medidas** con `system_time()` (µs). Se incluye `BView::Sync()` en cada fotograma para medir el volcado real completado por `app_server` (no solo encolado IPC), además de la variante `DrawBitmapAsync + Flush` con `Sync()` al final del lote.

---

## 1. Tabla de resultados medidos (120 repeticiones)

| Caso | min (ms) | mediana (ms) | media (ms) | p95 (ms) | max (ms) | FPS (media) |
|---|---:|---:|---:|---:|---:|---:|
| **0a.** Relleno ruido CPU `1280x720` (sin blit) | 2.267 | 2.335 | 2.361 | 2.380 | 5.434 | 423.5 |
| **0b.** Relleno ruido CPU `200x100` (sin blit) | 0.046 | 0.051 | 0.051 | 0.052 | 0.193 | 19423.8 |
| **1a.** Volcado completo `1280x720` `DrawBitmap+Sync` (`BLooper`) | 12.169 | 12.571 | 13.800 | 14.461 | 67.066 | **72.5** |
| **1b.** Completo `1280x720` ruido + `DrawBitmap+Sync` (end-to-end) | 14.647 | 15.113 | 15.448 | 16.878 | 22.468 | **64.7** |
| **1c.** Completo `1280x720` `DrawBitmapAsync+Flush` (lote + `Sync`) | — | — | 13.943 | — | — | **71.7** |
| **2a.** Región sucia `200x100` `DrawBitmap+Sync` (`BLooper`) | 0.288 | 0.312 | 0.315 | 0.343 | 0.465 | **3169.9** |
| **2b.** Región sucia `200x100` ruido + `DrawBitmap+Sync` (end-to-end) | 0.356 | 0.374 | 0.441 | 0.928 | 1.414 | **2266.6** |
| **2c.** Región sucia `200x100` `DrawBitmapAsync+Flush` (lote + `Sync`) | — | — | 0.086 | — | — | **11640.3** |
| **3a.** Otro hilo: `LockLooper + UnlockLooper` (solo lock) | 0.001 | 0.001 | 0.004 | 0.002 | 0.381 | 225563.9 |
| **3b.** Otro hilo: `LockLooper + Full 1280x720 + Sync + Unlock` | 12.267 | 12.535 | 12.648 | 13.302 | 15.696 | **79.1** |
| **3c.** Otro hilo: `LockLooper + Dirty 200x100 + Sync + Unlock` | 0.289 | 0.308 | 0.311 | 0.330 | 0.423 | **3213.8** |

---

## 2. Salida literal del binario en Haiku

```text
COMPILE_EXIT=0
Haiku BScreen frame: 1280x720 | Window: 1280x720 | Dirty: 200x100 | Iters: 120 (warmup 10)
Caso                                           |  min ms |  med ms |  avg ms |  p95 ms |  max ms | FPS(avg)
-----------------------------------------------+---------+---------+---------+---------+---------+---------
0a. CPU noise fill 1280x720 (sin blit)         |   2.267 |   2.335 |   2.361 |   2.380 |   5.434 |    423.5
0b. CPU noise fill 200x100 (sin blit)          |   0.046 |   0.051 |   0.051 |   0.052 |   0.193 |  19423.8
1a. Full 1280x720 DrawBitmap+Sync (BLooper)    |  12.169 |  12.571 |  13.800 |  14.461 |  67.066 |     72.5
1b. Full 1280x720 noise+DrawBitmap+Sync        |  14.647 |  15.113 |  15.448 |  16.878 |  22.468 |     64.7
1c. Full 1280x720 DrawBitmapAsync+Flush(batch) |       - |       - |  13.943 |       - |       - |     71.7
2a. Dirty 200x100 DrawBitmap+Sync (BLooper)    |   0.288 |   0.312 |   0.315 |   0.343 |   0.465 |   3169.9
2b. Dirty 200x100 noise+DrawBitmap+Sync        |   0.356 |   0.374 |   0.441 |   0.928 |   1.414 |   2266.6
2c. Dirty 200x100 DrawBitmapAsync+Flush(batch) |       - |       - |   0.086 |       - |       - |  11640.3
3a. Cross-thread LockLooper+Unlock (solo lock) |   0.001 |   0.001 |   0.004 |   0.002 |   0.381 | 225563.9
3b. Cross-thread Lock+Full1280x720+Sync+Unlock |  12.267 |  12.535 |  12.648 |  13.302 |  15.696 |     79.1
3c. Cross-thread Lock+Dirty200x100+Sync+Unlock |   0.289 |   0.308 |   0.311 |   0.330 |   0.423 |   3213.8
RUN_EXIT=0
```

---

## 3. Lectura técnica de los números

1. **El volcado por bitmap NO mata el proyecto:** incluso a pantalla completa (`1280x720`, 3,69 MB por fotograma) dentro de QEMU, `DrawBitmap + Sync` toma **12,57 ms de mediana (~72,5 FPS)**, y con relleno completo de ruido en CPU baja solo a **15,11 ms de mediana (~64,7 FPS)**.
2. **Regiones sucias son ~40× más rápidas:** un rectángulo de `200x100` tarda **0,312 ms de mediana (3.169,9 FPS)** síncrono y **0,086 ms (11.640 FPS)** en lote con `DrawBitmapAsync + Flush`. Esto encaja directamente con `MCPlatformSurface::LockPixels(area, ...)` que ya opera por `m_update_rgn`.
3. **Coste de `LockLooper()` desde otro hilo:** sin contención, `LockLooper + UnlockLooper` cuesta **0,001 ms de mediana (1 µs)** y los tiempos de volcado desde otro hilo (`12,535 ms` completo / `0,308 ms` sucio) son indistinguibles de los medidos dentro del `BLooper`. *(Matiz: esta prueba mide el `LockLooper` sin contención simultánea de eventos/resize; el diseño de P1 aún debe garantizar ausencia de interbloqueo cuando el `BLooper` y el hilo del motor interactúen).*

---

## 4. Código C++ completo usado (`/tmp/p4_blit_bench.cpp`)

```cpp
#include <Application.h>
#include <Bitmap.h>
#include <OS.h>
#include <Screen.h>
#include <View.h>
#include <Window.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <thread>
#include <vector>

static constexpr int kWidth = 1280;
static constexpr int kHeight = 720;
static constexpr int kDirtyW = 200;
static constexpr int kDirtyH = 100;
static constexpr int kWarmup = 10;
static constexpr int kIters = 120;

static uint32_t g_rng = 0x12345678u;
static inline uint32_t xorshift32() {
    uint32_t x = g_rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    g_rng = x;
    return x;
}

static void fill_noise_full(BBitmap* bmp) {
    uint32_t* bits = static_cast<uint32_t*>(bmp->Bits());
    int32_t bpr = bmp->BytesPerRow() / 4;
    for (int y = 0; y < kHeight; ++y) {
        uint32_t* row = bits + y * bpr;
        for (int x = 0; x < kWidth; ++x) {
            row[x] = xorshift32() | 0xFF000000u;
        }
    }
}

static void fill_noise_rect(BBitmap* bmp, int rx, int ry, int rw, int rh) {
    uint32_t* bits = static_cast<uint32_t*>(bmp->Bits());
    int32_t bpr = bmp->BytesPerRow() / 4;
    for (int y = ry; y < ry + rh; ++y) {
        uint32_t* row = bits + y * bpr;
        for (int x = rx; x < rx + rw; ++x) {
            row[x] = xorshift32() | 0xFF000000u;
        }
    }
}

struct Stats {
    double min_ms;
    double median_ms;
    double mean_ms;
    double p95_ms;
    double max_ms;
    double fps_mean;
    double fps_median;
};

static Stats compute_stats(std::vector<double> samples) {
    std::sort(samples.begin(), samples.end());
    double sum = 0.0;
    for (double v : samples) sum += v;
    size_t n = samples.size();
    Stats s{};
    s.min_ms = samples.front();
    s.max_ms = samples.back();
    s.mean_ms = sum / static_cast<double>(n);
    s.median_ms = (n % 2 == 1) ? samples[n / 2]
                               : 0.5 * (samples[n / 2 - 1] + samples[n / 2]);
    size_t p95_idx = static_cast<size_t>(std::ceil(0.95 * static_cast<double>(n))) - 1;
    if (p95_idx >= n) p95_idx = n - 1;
    s.p95_ms = samples[p95_idx];
    s.fps_mean = (s.mean_ms > 0.0) ? (1000.0 / s.mean_ms) : 0.0;
    s.fps_median = (s.median_ms > 0.0) ? (1000.0 / s.median_ms) : 0.0;
    return s;
}

static void print_row(const char* name, const Stats& s) {
    printf("%-46s | %7.3f | %7.3f | %7.3f | %7.3f | %7.3f | %8.1f\n",
           name, s.min_ms, s.median_ms, s.mean_ms, s.p95_ms, s.max_ms, s.fps_mean);
    fflush(stdout);
}

class BlitView : public BView {
public:
    BlitView(BRect frame)
        : BView(frame, "blit_view", B_FOLLOW_ALL, B_WILL_DRAW) {}

    void Draw(BRect /*updateRect*/) override {}
};

static constexpr uint32 kMsgRunInLooper = 0x72756E4Cu;

class BlitWindow : public BWindow {
public:
    BlitWindow()
        : BWindow(BRect(20, 40, 20 + kWidth - 1, 40 + kHeight - 1),
                  "P4 Blit Benchmark (1280x720)",
                  B_TITLED_WINDOW, B_NOT_RESIZABLE),
          fView(new BlitView(Bounds())),
          fBitmap(new BBitmap(BRect(0, 0, kWidth - 1, kHeight - 1), B_RGBA32)),
          fLooperDoneSem(create_sem(0, "looper_done")) {
        AddChild(fView);
        fill_noise_full(fBitmap);
    }

    ~BlitWindow() override {
        delete_sem(fLooperDoneSem);
        delete fBitmap;
    }

    void MessageReceived(BMessage* msg) override {
        if (msg->what == kMsgRunInLooper) {
            RunInLooperBenchmarks();
            release_sem(fLooperDoneSem);
            return;
        }
        BWindow::MessageReceived(msg);
    }

    void WaitForLooperBenchmarks() {
        acquire_sem(fLooperDoneSem);
    }

    void RunInLooperBenchmarks() {
        BRect fullRect(0, 0, kWidth - 1, kHeight - 1);
        BRect dirtyRect(100, 100, 100 + kDirtyW - 1, 100 + kDirtyH - 1);

        for (int i = 0; i < kWarmup; ++i) {
            fill_noise_full(fBitmap);
            fView->DrawBitmap(fBitmap, fullRect, fullRect);
            fView->Sync();
        }

        std::vector<double> noise_full(kIters);
        for (int i = 0; i < kIters; ++i) {
            bigtime_t t0 = system_time();
            fill_noise_full(fBitmap);
            bigtime_t t1 = system_time();
            noise_full[i] = (t1 - t0) / 1000.0;
        }
        print_row("0a. CPU noise fill 1280x720 (sin blit)", compute_stats(noise_full));

        std::vector<double> noise_dirty(kIters);
        for (int i = 0; i < kIters; ++i) {
            bigtime_t t0 = system_time();
            fill_noise_rect(fBitmap, 100, 100, kDirtyW, kDirtyH);
            bigtime_t t1 = system_time();
            noise_dirty[i] = (t1 - t0) / 1000.0;
        }
        print_row("0b. CPU noise fill 200x100 (sin blit)", compute_stats(noise_dirty));

        std::vector<double> full_sync(kIters);
        for (int i = 0; i < kIters; ++i) {
            fill_noise_full(fBitmap);
            bigtime_t t0 = system_time();
            fView->DrawBitmap(fBitmap, fullRect, fullRect);
            fView->Sync();
            bigtime_t t1 = system_time();
            full_sync[i] = (t1 - t0) / 1000.0;
        }
        print_row("1a. Full 1280x720 DrawBitmap+Sync (BLooper)", compute_stats(full_sync));

        std::vector<double> full_e2e(kIters);
        for (int i = 0; i < kIters; ++i) {
            bigtime_t t0 = system_time();
            fill_noise_full(fBitmap);
            fView->DrawBitmap(fBitmap, fullRect, fullRect);
            fView->Sync();
            bigtime_t t1 = system_time();
            full_e2e[i] = (t1 - t0) / 1000.0;
        }
        print_row("1b. Full 1280x720 noise+DrawBitmap+Sync", compute_stats(full_e2e));

        bigtime_t tb0 = system_time();
        for (int i = 0; i < kIters; ++i) {
            fView->DrawBitmapAsync(fBitmap, fullRect, fullRect);
            fView->Flush();
        }
        fView->Sync();
        bigtime_t tb1 = system_time();
        double batch_full_ms = (tb1 - tb0) / 1000.0 / kIters;
        printf("%-46s | %7s | %7s | %7.3f | %7s | %7s | %8.1f\n",
               "1c. Full 1280x720 DrawBitmapAsync+Flush(batch)", "-", "-", batch_full_ms, "-", "-", 1000.0 / batch_full_ms);

        std::vector<double> dirty_sync(kIters);
        for (int i = 0; i < kIters; ++i) {
            fill_noise_rect(fBitmap, 100, 100, kDirtyW, kDirtyH);
            bigtime_t t0 = system_time();
            fView->DrawBitmap(fBitmap, dirtyRect, dirtyRect);
            fView->Sync();
            bigtime_t t1 = system_time();
            dirty_sync[i] = (t1 - t0) / 1000.0;
        }
        print_row("2a. Dirty 200x100 DrawBitmap+Sync (BLooper)", compute_stats(dirty_sync));

        std::vector<double> dirty_e2e(kIters);
        for (int i = 0; i < kIters; ++i) {
            bigtime_t t0 = system_time();
            fill_noise_rect(fBitmap, 100, 100, kDirtyW, kDirtyH);
            fView->DrawBitmap(fBitmap, dirtyRect, dirtyRect);
            fView->Sync();
            bigtime_t t1 = system_time();
            dirty_e2e[i] = (t1 - t0) / 1000.0;
        }
        print_row("2b. Dirty 200x100 noise+DrawBitmap+Sync", compute_stats(dirty_e2e));

        tb0 = system_time();
        for (int i = 0; i < kIters; ++i) {
            fView->DrawBitmapAsync(fBitmap, dirtyRect, dirtyRect);
            fView->Flush();
        }
        fView->Sync();
        tb1 = system_time();
        double batch_dirty_ms = (tb1 - tb0) / 1000.0 / kIters;
        printf("%-46s | %7s | %7s | %7.3f | %7s | %7s | %8.1f\n",
               "2c. Dirty 200x100 DrawBitmapAsync+Flush(batch)", "-", "-", batch_dirty_ms, "-", "-", 1000.0 / batch_dirty_ms);
        fflush(stdout);
    }

    void RunCrossThreadBenchmarks() {
        BRect fullRect(0, 0, kWidth - 1, kHeight - 1);
        BRect dirtyRect(100, 100, 100 + kDirtyW - 1, 100 + kDirtyH - 1);

        std::vector<double> lock_only(kIters);
        for (int i = 0; i < kIters; ++i) {
            bigtime_t t0 = system_time();
            if (LockLooper()) {
                UnlockLooper();
            }
            bigtime_t t1 = system_time();
            lock_only[i] = (t1 - t0) / 1000.0;
        }
        print_row("3a. Cross-thread LockLooper+Unlock (solo lock)", compute_stats(lock_only));

        std::vector<double> xt_full(kIters);
        for (int i = 0; i < kIters; ++i) {
            fill_noise_full(fBitmap);
            bigtime_t t0 = system_time();
            if (LockLooper()) {
                fView->DrawBitmap(fBitmap, fullRect, fullRect);
                fView->Sync();
                UnlockLooper();
            }
            bigtime_t t1 = system_time();
            xt_full[i] = (t1 - t0) / 1000.0;
        }
        print_row("3b. Cross-thread Lock+Full1280x720+Sync+Unlock", compute_stats(xt_full));

        std::vector<double> xt_dirty(kIters);
        for (int i = 0; i < kIters; ++i) {
            fill_noise_rect(fBitmap, 100, 100, kDirtyW, kDirtyH);
            bigtime_t t0 = system_time();
            if (LockLooper()) {
                fView->DrawBitmap(fBitmap, dirtyRect, dirtyRect);
                fView->Sync();
                UnlockLooper();
            }
            bigtime_t t1 = system_time();
            xt_dirty[i] = (t1 - t0) / 1000.0;
        }
        print_row("3c. Cross-thread Lock+Dirty200x100+Sync+Unlock", compute_stats(xt_dirty));
    }

private:
    BlitView* fView;
    BBitmap* fBitmap;
    sem_id fLooperDoneSem;
};

class BenchApp : public BApplication {
public:
    BenchApp() : BApplication("application/x-vnd.oxt-p4-blit") {}

    void ReadyToRun() override {
        BScreen screen;
        BRect sf = screen.Frame();
        printf("Haiku BScreen frame: %.0fx%.0f | Window: %dx%d | Dirty: %dx%d | Iters: %d (warmup %d)\n",
               sf.Width() + 1, sf.Height() + 1, kWidth, kHeight, kDirtyW, kDirtyH, kIters, kWarmup);
        printf("%-46s | %7s | %7s | %7s | %7s | %7s | %8s\n",
               "Caso", "min ms", "med ms", "avg ms", "p95 ms", "max ms", "FPS(avg)");
        printf("-----------------------------------------------+---------+---------+---------+---------+---------+---------\n");
        fflush(stdout);

        BlitWindow* win = new BlitWindow();
        win->Show();
        snooze(100000);

        win->PostMessage(kMsgRunInLooper);
        win->WaitForLooperBenchmarks();

        std::thread worker([win]() {
            win->RunCrossThreadBenchmarks();
        });
        worker.join();

        if (win->LockLooper())
            win->Quit();
        PostMessage(B_QUIT_REQUESTED);
    }
};

int main() {
    BenchApp app;
    app.Run();
    return 0;
}
```
