// Sonda Qt3D en Haiku - Lisa 2026-12-02 (v2: escribe resultado en archivo)
#include <QGuiApplication>
#include <QImage>
#include <QElapsedTimer>
#include <QThread>
#include <Qt3DCore/QEntity>
#include <Qt3DCore/QTransform>
#include <Qt3DExtras/Qt3DWindow>
#include <Qt3DExtras/QForwardRenderer>
#include <Qt3DExtras/QCuboidMesh>
#include <Qt3DExtras/QPhongMaterial>
#include <Qt3DRender/QRenderCapture>
#include <Qt3DRender/QRenderCaptureReply>
#include <cstdio>
#include <cstdarg>
#include <cstdlib>

static int g_frames = 10;
static const char *LOG_PATH = "/boot/home/qt3d-test/result.txt";

static void LOG(const char *fmt, ...)
{
    FILE *f = fopen(LOG_PATH, "a");
    if (!f) return;
    va_list ap; va_start(ap, fmt);
    vfprintf(f, fmt, ap);
    va_end(ap);
    fflush(f);
    fclose(f);
}

int main(int argc, char **argv)
{
    LOG("--- ejecucion nueva ---\n");
    if (argc > 1) g_frames = atoi(argv[1]);

    QGuiApplication app(argc, argv);
    LOG("QGuiApplication OK; plataforma=%s\n", qPrintable(QGuiApplication::platformName()));

    Qt3DExtras::Qt3DWindow view;
    view.defaultFrameGraph()->setClearColor(QColor(18, 20, 28));
    view.resize(1280, 720);
    LOG("Qt3DWindow creada\n");

    Qt3DCore::QEntity *root = new Qt3DCore::QEntity();
    for (int i = 0; i < 50; ++i) {
        Qt3DCore::QEntity *e = new Qt3DCore::QEntity(root);
        Qt3DExtras::QCuboidMesh *m = new Qt3DExtras::QCuboidMesh();
        Qt3DExtras::QPhongMaterial *mat = new Qt3DExtras::QPhongMaterial();
        mat->setDiffuse(QColor(60 + (i * 8) % 190, 180, 220));
        Qt3DCore::QTransform *t = new Qt3DCore::QTransform();
        t->setTranslation(QVector3D((i % 10) * 1.6f - 8.0f, (i / 10) * 1.6f - 2.0f, -float((i * 37) % 20)));
        e->addComponent(m);
        e->addComponent(mat);
        e->addComponent(t);
    }
    LOG("escena creada: 50 cubos\n");

    Qt3DRender::QRenderCapture *capture = new Qt3DRender::QRenderCapture();
    view.defaultFrameGraph()->setParent(capture);
    capture->setParent(view.defaultFrameGraph());

    view.setRootEntity(root);
    view.show();
    LOG("ventana mostrada; empieza la captura de %d cuadros\n", g_frames);

    int ok = 0;
    QElapsedTimer total;
    total.start();
    for (int i = 0; i < g_frames; ++i) {
        Qt3DRender::QRenderCaptureReply *reply = capture->requestCapture();
        QElapsedTimer wait;
        wait.start();
        while (!reply->isComplete() && wait.elapsed() < 8000) {
            QCoreApplication::processEvents();
            QThread::msleep(1);
        }
        if (reply->isComplete()) {
            ++ok;
            if (i == g_frames - 1) {
                bool saved = reply->image().save("/boot/home/qt3d-test/frame.png");
                LOG("ultimo cuadro: imagen %s (%dx%d)\n", saved ? "guardada" : "NO guardada",
                    reply->image().width(), reply->image().height());
            }
        } else {
            LOG("cuadro %d NO completo tras 8 s\n", i);
        }
        reply->deleteLater();
    }

    long long ms = total.elapsed();
    double per = ok ? double(ms) / ok : 0.0;
    LOG("RESUMEN cuadros=%d/%d total_ms=%lld ms_por_cuadro=%.1f fps=%.2f\n",
        ok, g_frames, ms, per, per > 0 ? 1000.0 / per : 0.0);
    return 0;
}
