/* Copyright (C) 2026 OpenXTalk-Beyond Haiku Contributors.
 *
 * This file is part of OpenXTalk-Beyond (Haiku OS Edition).
 *
 * OpenXTalk-Beyond is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License v3 as published by the Free
 * Software Foundation.
 *
 * B0 skeleton: declares the 16 MCPlatformWindow + 8 MCPlatformSurface methods
 * mapped to Haiku OS (BWindow / BView / BBitmap / BApplication).
 */

#ifndef __MC_HAIKU_PLATFORM__
#define __MC_HAIKU_PLATFORM__

#ifdef __HAIKU__
#include <Application.h>
#include <Bitmap.h>
#include <Cursor.h>
#include <Rect.h>
#include <View.h>
#include <Window.h>
#include <OS.h>
#endif

#ifndef OXT_HAIKU_STANDALONE_SMOKE
#include "platform.h"
#include "platform-internal.h"
#else
// Minimal type shims for B0 standalone compilation test against libbe.so
#include <cstdint>
struct MCGIntegerRectangle { int32_t origin_x, origin_y, width, height; };
struct MCGRectangle { float origin_x, origin_y, width, height; };
struct MCRectangle { int16_t x, y; uint16_t width, height; };
struct MCGRaster { uint32_t format; uint32_t width, height, stride; void *pixels; };
typedef void *MCGContextRef;
typedef void *MCGImageRef;
typedef float MCGFloat;
typedef uint32_t MCGBlendMode;
typedef uint32_t MCPlatformWindowProperty;
typedef uint32_t MCPlatformPropertyType;
class MCPlatformWindow;
typedef MCPlatformWindow *MCPlatformWindowRef;

class MCPlatformSurface {
public:
    MCPlatformSurface(void) {}
    virtual ~MCPlatformSurface(void) {}
    virtual bool LockGraphics(MCGIntegerRectangle area, MCGContextRef& r_context, MCGRaster &r_raster) = 0;
    virtual void UnlockGraphics(MCGIntegerRectangle area, MCGContextRef context, MCGRaster &raster) = 0;
    virtual bool LockPixels(MCGIntegerRectangle area, MCGRaster& r_raster, MCGIntegerRectangle &r_locked_area) = 0;
    virtual void UnlockPixels(MCGIntegerRectangle area, MCGRaster& raster) = 0;
    virtual bool LockSystemContext(void*& r_context) = 0;
    virtual void UnlockSystemContext(void) = 0;
    virtual bool Composite(MCGRectangle dst_rect, MCGImageRef src_image, MCGRectangle src_rect, MCGFloat opacity, MCGBlendMode blend) = 0;
    virtual MCGFloat GetBackingScaleFactor(void) = 0;
};

class MCPlatformWindow {
public:
    MCPlatformWindow(void) {}
    virtual ~MCPlatformWindow(void) {}
    virtual void DoRealize(void) = 0;
    virtual void DoSynchronize(void) = 0;
    virtual bool DoSetProperty(MCPlatformWindowProperty property, MCPlatformPropertyType type, const void *value) = 0;
    virtual bool DoGetProperty(MCPlatformWindowProperty property, MCPlatformPropertyType type, void *r_value) = 0;
    virtual void DoShow(void) = 0;
    virtual void DoShowAsSheet(MCPlatformWindowRef parent) = 0;
    virtual void DoHide(void) = 0;
    virtual void DoFocus(void) = 0;
    virtual void DoRaise(void) = 0;
    virtual void DoUpdate(void) = 0;
    virtual void DoIconify(void) = 0;
    virtual void DoUniconify(void) = 0;
    virtual void DoConfigureTextInput(void) = 0;
    virtual void DoResetTextInput(void) = 0;
    virtual void DoMapContentRectToFrameRect(MCRectangle content, MCRectangle& r_frame) = 0;
    virtual void DoMapFrameRectToContentRect(MCRectangle frame, MCRectangle& r_content) = 0;
};
#endif

#ifdef __HAIKU__
class OxtHaikuView;
class OxtHaikuWindow;
#endif

class MCHaikuPlatformSurface : public MCPlatformSurface
{
public:
#ifdef __HAIKU__
    explicit MCHaikuPlatformSurface(BView *p_view);
#else
    MCHaikuPlatformSurface(void);
#endif
    virtual ~MCHaikuPlatformSurface(void);

    virtual bool LockGraphics(MCGIntegerRectangle area, MCGContextRef& r_context, MCGRaster &r_raster) override;
    virtual void UnlockGraphics(MCGIntegerRectangle area, MCGContextRef context, MCGRaster &raster) override;

    virtual bool LockPixels(MCGIntegerRectangle area, MCGRaster& r_raster, MCGIntegerRectangle &r_locked_area) override;
    virtual void UnlockPixels(MCGIntegerRectangle area, MCGRaster& raster) override;

    virtual bool LockSystemContext(void*& r_context) override;
    virtual void UnlockSystemContext(void) override;

    virtual bool Composite(MCGRectangle dst_rect, MCGImageRef src_image, MCGRectangle src_rect, MCGFloat opacity, MCGBlendMode blend) override;
    virtual MCGFloat GetBackingScaleFactor(void) override;

private:
#ifdef __HAIKU__
    BView *m_view;
    BBitmap *m_bitmap;
    bool EnsureBitmap(int32_t p_width, int32_t p_height);
#endif
};

class MCHaikuPlatformWindow : public MCPlatformWindow
{
public:
    MCHaikuPlatformWindow(void);
    virtual ~MCHaikuPlatformWindow(void);

    virtual void DoRealize(void) override;
    virtual void DoSynchronize(void) override;

    virtual bool DoSetProperty(MCPlatformWindowProperty property, MCPlatformPropertyType type, const void *value) override;
    virtual bool DoGetProperty(MCPlatformWindowProperty property, MCPlatformPropertyType type, void *r_value) override;

    virtual void DoShow(void) override;
    virtual void DoShowAsSheet(MCPlatformWindowRef parent) override;
    virtual void DoHide(void) override;
    virtual void DoFocus(void) override;
    virtual void DoRaise(void) override;
    virtual void DoUpdate(void) override;
    virtual void DoIconify(void) override;
    virtual void DoUniconify(void) override;
    virtual void DoConfigureTextInput(void) override;
    virtual void DoResetTextInput(void) override;

    virtual void DoMapContentRectToFrameRect(MCRectangle content, MCRectangle& r_frame) override;
    virtual void DoMapFrameRectToContentRect(MCRectangle frame, MCRectangle& r_content) override;

    // B2 helper: direct native text smoke test before full B3 raster pipeline
    void SetDebugText(const char *p_text);

private:
#ifdef __HAIKU__
    OxtHaikuWindow *m_window;
    OxtHaikuView *m_view;
    MCHaikuPlatformSurface *m_surface;
#endif
    bool m_realized;
};

#endif // __MC_HAIKU_PLATFORM__
