/* Copyright (C) 2026 OpenXTalk-Beyond Haiku Contributors.
 * Licensed under GNU GPL v3.
 *
 * B0 skeleton: BApplication bootstrap + standalone B0/B2 smoke harness.
 */

#include "haiku-platform.h"

#ifdef __HAIKU__

#ifdef OXT_HAIKU_STANDALONE_SMOKE
#include <cstdio>

class OxtSmokeApp : public BApplication
{
public:
    OxtSmokeApp(void)
        : BApplication("application/x-vnd.OXT-HaikuBackendSmoke"),
          fWin(nullptr)
    {
    }

    virtual void ReadyToRun(void) override
    {
        fWin = new MCHaikuPlatformWindow();
        fWin->DoRealize();
        fWin->SetDebugText("hola");
        fWin->DoShow();
        fWin->DoUpdate();
        printf("B0_SMOKE_WINDOW_READY=OK\n");
        fflush(stdout);
        PostMessage(B_QUIT_REQUESTED);
    }

    virtual ~OxtSmokeApp(void)
    {
        delete fWin;
    }

private:
    MCHaikuPlatformWindow *fWin;
};

int main(void)
{
    OxtSmokeApp app;
    app.Run();
    return 0;
}
#endif // OXT_HAIKU_STANDALONE_SMOKE

#endif // __HAIKU__
