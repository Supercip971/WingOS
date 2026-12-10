#include "app/compositor/DE.hpp"
#include <string.h>

#include "app/compositor/cursor.hpp"
#include "gfx/color.hpp"
#include "iol/wingos/space.hpp"
#include "libcore/logic.hpp"
#include "wingos-headers/asset.h"

void DesktopWindow::mark_dirty()
{
    dirty = true;
}

void DesktopEnvironnement::record_commands()
{
    raster_canvas.clear(wgfx::SLATE_DARK);

    for (size_t i = 0; i < windows.len(); i++)
    {
        auto &window = windows[i];

        raster_canvas.drawRaster(
            (wgfx::Rgba8 *)
                window->framebuffer_mapped.ptr(),
            wgfx::GRect{
                {0, 0},
                {window->rect.width(), window->rect.height()}},
            window->rect,
            false,
            window->rect.width());
    }

    raster_canvas.drawRaster(
        (wgfx::Rgba8 *)cursor.data(),
        wgfx::GRect{{0, 0}, {ICONS8_CURSOR_32_WIDTH, ICONS8_CURSOR_32_HEIGHT}},
        wgfx::GRect{{mouse_rect.start.x, mouse_rect.start.y}, {mouse_rect.start.x + ICONS8_CURSOR_32_WIDTH, mouse_rect.start.y + ICONS8_CURSOR_32_HEIGHT}},
        true,
        ICONS8_CURSOR_32_WIDTH);
}

void DesktopEnvironnement::swapped_raster(wgfx::GRect const &rendered)
{
    raster_canvas.render_part(rendered);

    for (size_t i = 0; i < rendered.height() && i + rendered.start.y < display_height; i++)
    {
        size_t origin_y = ((size_t)rendered.start.y + i) * display_width * 4;

        memcpy((void *)((uintptr_t)mapped_back_buffer + origin_y + ((size_t)rendered.start.x * 4)),
               (void *)((uintptr_t)front_buffer + origin_y + ((size_t)rendered.start.x * 4)),
               (size_t)(rendered.width() * 4)); // copy scanline
    }
}

DesktopEnvironnement::DesktopEnvironnement(size_t width, size_t height, void *_mapped_back_buffer, void *_front_buffer)
    : display_width(width), display_height(height), mapped_back_buffer(_mapped_back_buffer), front_buffer(_front_buffer)
{
    size_t cursor_len = sizeof(icons8_cursor_32) / sizeof(icons8_cursor_32[0]);
    cursor.reserve(cursor_len);
    for (size_t i = 0; i < cursor_len; i++)
    {
        uint32_t a = icons8_cursor_32[i] & 0xff;
        cursor.push((a << 24) | 0x00ffffff); // white
    }
    mouse_rect.start.x = (float)width / 2;
    mouse_rect.start.y = (float)height / 2;
    mouse_rect.end.x = mouse_rect.start.x + ICONS8_CURSOR_32_WIDTH;
    mouse_rect.end.y = mouse_rect.start.y + ICONS8_CURSOR_32_HEIGHT;

    raster_canvas = wgfx::RasterCanvas((wgfx::Rgba8 *)front_buffer, width, height, 4);

    memset(mapped_back_buffer, 0xff, display_width * display_height * 4);
}

void DesktopEnvironnement::handle_input_event(prot::HIEvent &ev)
{
    if (ev.type == prot::EventType::HI_EVENT_TYPE_MOUSE)
    {
        wgfx::GRect mouse_rect_prev = mouse_rect;
        mouse_rect.start.x += ev.mouse.dx;
        mouse_rect.start.y -= ev.mouse.dy;
        mouse_rect.start.x = fc::clamp(mouse_rect.start.x, 0l, (long)display_width - ICONS8_CURSOR_32_WIDTH - 1);
        mouse_rect.start.y = fc::clamp(mouse_rect.start.y, 0l, (long)display_height - ICONS8_CURSOR_32_HEIGHT - 1);
        mouse_rect.end.x = mouse_rect.start.x + ICONS8_CURSOR_32_WIDTH;
        mouse_rect.end.y = mouse_rect.start.y + ICONS8_CURSOR_32_HEIGHT;
        wgfx::GRect refreshed_rect = mouse_rect.merge(mouse_rect_prev);
        record_commands();
        swapped_raster(refreshed_rect);
    }
}

void DesktopEnvironnement::render_dirty()
{
    for (size_t i = 0; i < windows.len(); i++)
    {
        auto &window = windows[i];
        if (window->dirty)
        {
            swapped_raster(window->rect);
            window->dirty = false;
        }
    }
}

fc::SharedPtr<DesktopWindow> DesktopEnvironnement::create_window(prot::CompositorWindowCreationFlags flags)
{
    fc::SharedPtr<DesktopWindow> wnd = fc::SharedPtr<DesktopWindow>::make();

    wnd->uid = window_uid++;

    if (flags & prot::COMPOSITOR_WINDOW_FLAG_IS_DESKTOP)
    {
        wnd->rect.start.x = 0;
        wnd->rect.start.y = 0;
        wnd->rect.end.x = display_width;
        wnd->rect.end.y = display_height;
    }
    else
    {
        wnd->rect.start.x = (float)display_width / 4;
        wnd->rect.start.y = (float)display_height / 4;
        wnd->rect.end.x = 3.0 * display_width / 4;
        wnd->rect.end.y = 3.0 * display_height / 4;
    }

    auto window_mem = Wingos::Space::self().allocate_physical_memory((long)(wnd->rect.width() * wnd->rect.height() * 4));
    auto window_map = Wingos::Space::self().map_memory(window_mem, ASSET_MAPPING_FLAG_READ | ASSET_MAPPING_FLAG_WRITE);

    wnd->framebuffer_asset = window_mem;
    wnd->depth = flags & prot::COMPOSITOR_WINDOW_FLAG_IS_DESKTOP ? 0 : (windows.len() + 1);
    wnd->framebuffer_mapped = window_map;

    windows.add_sorted([](auto left, auto right)
                       {
                           // weird compiler error "nullptr left/right"
                           if (!left)
                               return 1;
                           if (!right)
                               return -1;
                           return left->depth - right->depth; },
                       wnd);

    record_commands();

    return wnd;
}
