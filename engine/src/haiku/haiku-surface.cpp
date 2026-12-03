/* Copyright (C) 2026 OpenXTalk-Beyond Haiku Contributors.
 * Licensed under GNU GPL v3.
 *
 * B0 skeleton: 8 MCPlatformSurface methods backed by BBitmap(B_RGBA32) + BView.
 */

#include "haiku-platform.h"

#ifdef __HAIKU__

MCHaikuPlatformSurface::MCHaikuPlatformSurface(BView *p_view)
    : m_view(p_view), m_bitmap(nullptr)
{
}

MCHaikuPlatformSurface::~MCHaikuPlatformSurface(void)
{
    delete m_bitmap;
    m_bitmap = nullptr;
}

bool MCHaikuPlatformSurface::EnsureBitmap(int32_t p_width, int32_t p_height)
{
    if (p_width <= 0 || p_height <= 0)
        return false;
    if (m_bitmap != nullptr)
    {
        BRect b = m_bitmap->Bounds();
        if (b.IntegerWidth() + 1 == p_width && b.IntegerHeight() + 1 == p_height)
            return true;
        delete m_bitmap;
        m_bitmap = nullptr;
    }
    m_bitmap = new BBitmap(BRect(0, 0, p_width - 1, p_height - 1), B_RGBA32);
    return m_bitmap != nullptr && m_bitmap->InitCheck() == B_OK;
}

bool MCHaikuPlatformSurface::LockGraphics(MCGIntegerRectangle area, MCGContextRef& r_context, MCGRaster &r_raster)
{
    // B3: wrap m_bitmap->Bits() in MCGContextCreateWithRaster
    (void)area;
    r_context = nullptr;
    r_raster.pixels = nullptr;
    return false;
}

void MCHaikuPlatformSurface::UnlockGraphics(MCGIntegerRectangle area, MCGContextRef context, MCGRaster &raster)
{
    // B3: release MCGContext and blit dirty rect with m_view->DrawBitmap()
    (void)area;
    (void)context;
    (void)raster;
}

bool MCHaikuPlatformSurface::LockPixels(MCGIntegerRectangle area, MCGRaster& r_raster, MCGIntegerRectangle &r_locked_area)
{
    if (m_view == nullptr)
        return false;
    int32_t w = area.width > 0 ? area.width : 1;
    int32_t h = area.height > 0 ? area.height : 1;
    if (!EnsureBitmap(w, h))
        return false;
    r_raster.width = static_cast<uint32_t>(w);
    r_raster.height = static_cast<uint32_t>(h);
    r_raster.stride = static_cast<uint32_t>(m_bitmap->BytesPerRow());
    r_raster.pixels = m_bitmap->Bits();
    r_locked_area = area;
    return true;
}

void MCHaikuPlatformSurface::UnlockPixels(MCGIntegerRectangle area, MCGRaster& raster)
{
    (void)raster;
    if (m_view == nullptr || m_bitmap == nullptr)
        return;
    if (m_view->LockLooper())
    {
        BRect r(area.origin_x, area.origin_y,
                area.origin_x + area.width - 1,
                area.origin_y + area.height - 1);
        m_view->DrawBitmap(m_bitmap, r, r);
        m_view->Sync();
        m_view->UnlockLooper();
    }
}

bool MCHaikuPlatformSurface::LockSystemContext(void*& r_context)
{
    if (m_view == nullptr || !m_view->LockLooper())
        return false;
    r_context = static_cast<void*>(m_view);
    return true;
}

void MCHaikuPlatformSurface::UnlockSystemContext(void)
{
    if (m_view != nullptr)
    {
        m_view->Flush();
        m_view->UnlockLooper();
    }
}

bool MCHaikuPlatformSurface::Composite(MCGRectangle dst_rect, MCGImageRef src_image, MCGRectangle src_rect, MCGFloat opacity, MCGBlendMode blend)
{
    // B3: alpha-blended DrawBitmap composition
    (void)dst_rect;
    (void)src_image;
    (void)src_rect;
    (void)opacity;
    (void)blend;
    return false;
}

MCGFloat MCHaikuPlatformSurface::GetBackingScaleFactor(void)
{
    return 1.0f;
}

#endif // __HAIKU__
