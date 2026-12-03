/* Copyright (C) 2026 OpenXTalk-Beyond Haiku Contributors.
 * Licensed under GNU GPL v3.
 *
 * B0/B1/B2 skeleton: 16 MCPlatformWindow methods mapped to BWindow + BView.
 */

#include "haiku-platform.h"

#ifdef __HAIKU__
#include <String.h>

class OxtHaikuView : public BView
{
public:
    explicit OxtHaikuView(BRect frame)
        : BView(frame, "oxt_canvas", B_FOLLOW_ALL_SIDES,
                B_WILL_DRAW | B_FRAME_EVENTS | B_FULL_UPDATE_ON_RESIZE)
    {
        SetViewColor(ui_color(B_PANEL_BACKGROUND_COLOR));
    }

    void SetDebugText(const char *p_text)
    {
        if (LockLooper())
        {
            fDebugText = p_text ? p_text : "";
            Invalidate();
            UnlockLooper();
        }
    }

    virtual void Draw(BRect updateRect) override
    {
        SetHighColor(ui_color(B_PANEL_BACKGROUND_COLOR));
        FillRect(updateRect);
        if (fDebugText.Length() > 0)
        {
            SetHighColor(ui_color(B_PANEL_TEXT_COLOR));
            DrawString(fDebugText.String(), BPoint(24.0f, 48.0f));
        }
    }

    virtual void FrameResized(float newWidth, float newHeight) override
    {
        BView::FrameResized(newWidth, newHeight);
        // B1/B4: enqueue reshape event to engine looper
    }

    virtual void MouseDown(BPoint where) override
    {
        BView::MouseDown(where);
        // B4: enqueue mouse down event to engine looper
    }

    virtual void KeyDown(const char *bytes, int32 numBytes) override
    {
        BView::KeyDown(bytes, numBytes);
        // B4: enqueue key down event to engine looper
    }

private:
    BString fDebugText;
};

class OxtHaikuWindow : public BWindow
{
public:
    OxtHaikuWindow(BRect frame, const char *title)
        : BWindow(frame, title, B_TITLED_WINDOW, 0)
    {
    }

    virtual bool QuitRequested(void) override
    {
        be_app->PostMessage(B_QUIT_REQUESTED);
        return true;
    }
};

MCHaikuPlatformWindow::MCHaikuPlatformWindow(void)
    : m_window(nullptr), m_view(nullptr), m_surface(nullptr), m_realized(false)
{
}

MCHaikuPlatformWindow::~MCHaikuPlatformWindow(void)
{
    delete m_surface;
    m_surface = nullptr;
    if (m_window != nullptr)
    {
        if (m_window->LockLooper())
            m_window->Quit();
        m_window = nullptr;
        m_view = nullptr;
    }
}

void MCHaikuPlatformWindow::DoRealize(void)
{
    if (m_realized)
        return;
    BRect rect(100, 100, 500, 300);
    m_window = new OxtHaikuWindow(rect, "OpenXTalk-Beyond Haiku");
    m_view = new OxtHaikuView(m_window->Bounds());
    m_window->AddChild(m_view);
    m_surface = new MCHaikuPlatformSurface(m_view);
    m_realized = true;
}

void MCHaikuPlatformWindow::DoSynchronize(void)
{
    if (!m_realized || m_window == nullptr)
        return;
    // B1: synchronize pending title/rect/style properties under LockLooper()
}

bool MCHaikuPlatformWindow::DoSetProperty(MCPlatformWindowProperty property, MCPlatformPropertyType type, const void *value)
{
    (void)property;
    (void)type;
    (void)value;
    return false;
}

bool MCHaikuPlatformWindow::DoGetProperty(MCPlatformWindowProperty property, MCPlatformPropertyType type, void *r_value)
{
    (void)property;
    (void)type;
    (void)r_value;
    return false;
}

void MCHaikuPlatformWindow::DoShow(void)
{
    if (!m_realized)
        DoRealize();
    if (m_window != nullptr)
        m_window->Show();
}

void MCHaikuPlatformWindow::DoShowAsSheet(MCPlatformWindowRef parent)
{
    (void)parent;
    DoShow();
}

void MCHaikuPlatformWindow::DoHide(void)
{
    if (m_window != nullptr && m_window->LockLooper())
    {
        m_window->Hide();
        m_window->UnlockLooper();
    }
}

void MCHaikuPlatformWindow::DoFocus(void)
{
    if (m_window != nullptr && m_window->LockLooper())
    {
        m_window->Activate(true);
        if (m_view != nullptr)
            m_view->MakeFocus(true);
        m_window->UnlockLooper();
    }
}

void MCHaikuPlatformWindow::DoRaise(void)
{
    if (m_window != nullptr && m_window->LockLooper())
    {
        m_window->Activate(true);
        m_window->UnlockLooper();
    }
}

void MCHaikuPlatformWindow::DoUpdate(void)
{
    if (m_view != nullptr && m_view->LockLooper())
    {
        m_view->Invalidate();
        m_window->UpdateIfNeeded();
        m_view->UnlockLooper();
    }
}

void MCHaikuPlatformWindow::DoIconify(void)
{
    if (m_window != nullptr && m_window->LockLooper())
    {
        m_window->Minimize(true);
        m_window->UnlockLooper();
    }
}

void MCHaikuPlatformWindow::DoUniconify(void)
{
    if (m_window != nullptr && m_window->LockLooper())
    {
        m_window->Minimize(false);
        m_window->UnlockLooper();
    }
}

void MCHaikuPlatformWindow::DoConfigureTextInput(void)
{
    // Stub (IME out of minimum backend scope)
}

void MCHaikuPlatformWindow::DoResetTextInput(void)
{
    // Stub (IME out of minimum backend scope)
}

void MCHaikuPlatformWindow::DoMapContentRectToFrameRect(MCRectangle content, MCRectangle& r_frame)
{
    r_frame = content;
}

void MCHaikuPlatformWindow::DoMapFrameRectToContentRect(MCRectangle frame, MCRectangle& r_content)
{
    r_content = frame;
}

void MCHaikuPlatformWindow::SetDebugText(const char *p_text)
{
    if (m_view != nullptr)
        m_view->SetDebugText(p_text);
}

#endif // __HAIKU__
