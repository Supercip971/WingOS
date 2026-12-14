#include "app/compositor/DE.hpp"
#include <string.h>

#include "libcore/fmt/fmt_str.hpp"
#include "protocols/hi/human_interface.hpp"

#include "app/compositor/cursor.hpp"
#include "gfx/color.hpp"
#include "gfx/event/event.hpp"
#include "gfx/geometry/rect.hpp"
#include "iol/wingos/space.hpp"
#include "libcore/logic.hpp"
#include "libcore/optional.hpp"
#include "ui/font-manager.hpp"
#include "ui/widgets/bitmap.hpp"
#include "ui/widgets/padded.hpp"
#include "ui/widgets/stacked.hpp"
#include "ui/widgets/window.hpp"
#include "wingos-headers/asset.h"

void DesktopWindow::mark_dirty()
{
    dirty = true;
}

DesktopWindowWidget::DesktopWindowWidget(DesktopWindowState state)
    : fc::Statefull<DesktopWindowState>()
{
    window = state.window;
    tick = state.tick;
}

wgfx::GRect DesktopWindowWidget::layout(const fc::UiContext &ctx, wgfx::GRect constraint)
{
    auto res = fc::Widget::layout(ctx, constraint);
    if (window)
    {
        window->rendered_rect = res;
    }
    return res;
}

fc::SharedPtr<fc::Widget> DesktopWindowWidget::build(const fc::UiContext &ctx)
{
    (void)ctx;

    auto bitmap = $<fc::BitmapWidget>(
        window->framebuffer_mapped.ptr(),
        window->rect.only_bounds(),
        (size_t)window->rect.width());

    if (window->flags & prot::COMPOSITOR_WINDOW_FLAG_IS_DESKTOP)
    {
        return bitmap;
    }

    return $<fc::WindowWidget>(
        fc::WindowWidgetParams()
            .width(window->rect.width())
            .height(window->rect.height())
            .title("Wingos desktop window"),
        bitmap);
}

fc::SharedPtr<fc::Widget> DesktopEnvironnementWidgets::build(const fc::UiContext &ctx)
{
    (void)ctx;

    auto stacked = fc::SharedPtr<fc::Stacked>::make();

    if (windows != nullptr)
    {
        for (size_t i = 0; i < windows->len(); i++)
        {
            auto &w = (*windows)[i];

            if (!w)
            {
                continue;
            }

            auto widget = $<fc::LPadded>(
                fc::Padded().left(w->rect.start.x).top(w->rect.start.y),
                $<DesktopWindowWidget>(DesktopWindowState{w, 0}));
            widget->_key = w->key.view();

            stacked->insertChild(widget);
        }
    }

    return stacked.static_pointer_cast<fc::Widget>();
}

void DesktopEnvironnement::record_commands()
{
    raster_canvas.clear(wgfx::SLATE_DARK);

    desktop_widgets.rerender(ctx, raster_canvas);

    raster_canvas.drawRaster(
        (wgfx::Rgba8 *)cursor.data(),
        wgfx::GRect{{0, 0}, {ICONS8_CURSOR_32_WIDTH, ICONS8_CURSOR_32_HEIGHT}},
        wgfx::GRect{{mouse_rect.start.x, mouse_rect.start.y}, {mouse_rect.start.x + ICONS8_CURSOR_32_WIDTH, mouse_rect.start.y + ICONS8_CURSOR_32_HEIGHT}},
        true,
        ICONS8_CURSOR_32_WIDTH);
}

void DesktopEnvironnement::swapped_raster(wgfx::GRect const &rendered)
{
    wgfx::GRect clipped = rendered.intersect(wgfx::GRect(0, 0, display_width, display_height));
    if (clipped.width() <= 0 || clipped.height() <= 0)
    {
        return;
    }

    raster_canvas.render_part(clipped);

    for (size_t i = 0; i < (size_t)clipped.height() && i + (size_t)clipped.start.y < display_height; i++)
    {
        size_t origin_y = ((size_t)clipped.start.y + i) * display_width * 4;

        memcpy((void *)((uintptr_t)mapped_back_buffer + origin_y + ((size_t)clipped.start.x * 4)),
               (void *)((uintptr_t)front_buffer + origin_y + ((size_t)clipped.start.x * 4)),
               (size_t)(clipped.width() * 4)); // copy scanline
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

    fc::FontsRepo::the().load(fc::WStr::copy("oswald@32"), "/meta/assets/oswald.ttf", 32);

    ctx = {};
    ctx.theme = fc::Theme::wingos();
    ctx.dpi = 1.f;

    desktop_widgets.windows = &this->windows;
    desktop_widgets.mount(ctx);
    desktop_widgets.relayout(ctx, wgfx::GRect(0, 0, display_width, display_height));

    record_commands();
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
        wgfx::UEvent evU = {};
        evU.at = mouse_rect.start;

        evU.mouse.absx = mouse_rect.start.x;
        evU.mouse.absy = mouse_rect.start.y;
        evU.mouse.offx = (mouse_rect.start - mouse_rect_prev.start).x;
        evU.mouse.offy = (mouse_rect.start - mouse_rect_prev.start).y;
        evU.mouse.left = ev.mouse.buttons & prot::HI_MOUSE_BUTTON_LEFT;
        evU.mouse.right = ev.mouse.buttons & prot::HI_MOUSE_BUTTON_RIGHT;
        evU.mouse.middle = ev.mouse.buttons & prot::HI_MOUSE_BUTTON_MIDDLE;
        if (ev.mouse.buttons != 0)
        {
            evU.kind = wgfx::UEvent::Kind::MOUSE_CLICK;
        }
        else
        {
            evU.kind = wgfx::UEvent::Kind::MOUSE_RELEASE;
        }
        if (ev.mouse.dx != 0 || ev.mouse.dy != 0)
        {
            evU.kind = wgfx::UEvent::Kind::MOUSE_MOVE;
        }

        this->desktop_widgets.distributeEvent(evU);
        wgfx::GRect refreshed_rect = mouse_rect.merge(mouse_rect_prev);
        record_commands();
        swapped_raster(refreshed_rect);
    }
}

void DesktopEnvironnement::render_dirty()
{
    if (desktop_widgets.update_dirty(ctx))
    {
        desktop_widgets.update_layout(ctx, wgfx::GRect(0, 0, display_width, display_height));
        record_commands();
    }

    fc::Optional<wgfx::GRect> dirty_rect;
    for (size_t i = 0; i < windows.len(); i++)
    {
        auto &window = windows[i];
        if (window->dirty)
        {
            dirty_rect = dirty_rect.has_value() ? dirty_rect.value().merge(window->rendered_rect) : window->rendered_rect;
            window->dirty = false;
        }
    }

    if (dirty_rect.has_value())
        swapped_raster(dirty_rect.value());
}

fc::SharedPtr<DesktopWindow> DesktopEnvironnement::create_window(prot::CompositorWindowCreationFlags flags)
{
    fc::SharedPtr<DesktopWindow> wnd = fc::SharedPtr<DesktopWindow>::make();

    wnd->uid = window_uid++;
    wnd->flags = flags;
    wnd->key = fmt::format_str("{}", wnd->uid).take();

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

    wnd->rendered_rect = wnd->rect;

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

    desktop_widgets.notify();
    desktop_widgets.update_dirty(ctx);
    desktop_widgets.update_layout(ctx, wgfx::GRect(0, 0, display_width, display_height));

    record_commands();

    return wnd;
}
