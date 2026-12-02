#pragma once

#include <cstdint>
#include <stddef.h>
#include <string.h>

#include "protocols/hi/human_interface.hpp"
#include "protocols/server_helper.hpp"

#include "cursor.hpp"
#include "gfx/canvas/raster/rasterCanvas.hpp"
#include "gfx/color.hpp"
#include "gfx/geometry/rect.hpp"
#include "iol/wingos/asset.hpp"
#include "iol/wingos/ipc.hpp"
#include "libcore/ds/vec.hpp"
#include "libcore/fmt/log.hpp"
#include "libcore/logic.hpp"
#include "libcore/optional.hpp"
#include "libcore/result.hpp"
#include "protocols/compositor/window.hpp"
#include "protocols/init/init.hpp"
#include "wingos-headers/asset.h"
#include "wingos-headers/ipc.h"
class CompositorServer;

struct Window : public prot::ManagedServerConnectionHandler
{

    wgfx::GRect rect = {};
    CompositorServer *parent;

    Wingos::MemoryAsset framebuffer_asset;
    int depth;

    Wingos::VirtualMemoryAsset framebuffer_mapped;

    virtual bool init() { return true; }

    virtual void signal_disconnect(IpcMessage &msg)
    {
        (void)msg;
    };

    void after_swap(wgfx::GRect const &rendered);

    // return true on reply
    virtual fc::Result<void> call_received(IpcMessage &msg, fc::Optional<Wingos::IpcReplyObject> reply_obj [[maybe_unused]])
    {

        switch (msg.arg(0))
        {
        case prot::COMPOSITOR_CREATE_WINDOW:
        {
            ack(reply_obj);
            return {};
        }

        case prot::WINDOW_GET_ATTRIBUTE_SIZE:
        {
            prot::WindowGetAttributeSize resp{};
            resp.width = rect.width();
            resp.height = rect.height();

            IpcMessage reply = {};
            reply.arg(0, resp.width);
            reply.arg(1, resp.height);
            ret(reply);

            break;
        }
        case prot::WINDOW_GET_FRAMEBUFFER:
        {
            IpcMessage reply = {};
            reply.copy_handle(0, framebuffer_asset.handle);
            ret(reply);
            break;
        }
        case prot::WINDOW_SWAP_BUFFERS:
        {
            IpcMessage reply = {}; // ack message
            after_swap(this->rect);
            ret(reply);
            break;
        }
        default:
        {
            fmt::warn$("compositor: unknown window message type received: {}", msg.arg(0));
            break;
        }
        }

        return {};
    }
};

class CompositorServer : public prot::ManagedServer
{

public:
    size_t cdepth = 0;
    prot::InitQueryFbResponse fb;
    void *mapped_back_buffer;
    void *front_buffer;
    wgfx::GRect mouse_rect = {};
    fc::Vec<Window *> windows;
    bool dirty_buffer = false;
    wgfx::RasterCanvas raster_canvas = {};
    CompositorServer() = default;

    uint32_t cursor[sizeof(icons8_cursor_32) / sizeof(uint32_t)];

    void record_commands()
    {
        raster_canvas.clear(wgfx::SLATE_DARK);

        for (size_t i = 0; i < windows.len(); i++)
        {
            auto window = windows[i];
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
            (wgfx::Rgba8 *)cursor,
            wgfx::GRect{{0, 0}, {ICONS8_CURSOR_32_WIDTH, ICONS8_CURSOR_32_HEIGHT}},
            wgfx::GRect{{mouse_rect.start.x, mouse_rect.start.y}, {mouse_rect.start.x + ICONS8_CURSOR_32_WIDTH, mouse_rect.start.y + ICONS8_CURSOR_32_HEIGHT}},
            true,
            ICONS8_CURSOR_32_WIDTH);
    }

    void swapped_raster(wgfx::GRect const &rendered)
    {

        raster_canvas.render_part(rendered);

        for (size_t i = 0; i < rendered.height() && i + rendered.start.y < fb.framebuffer_height; i++)
        {
            size_t origin_y = ((size_t)rendered.start.y + i) * fb.framebuffer_width * 4;

            memcpy((void *)((uintptr_t)mapped_back_buffer + origin_y + ((size_t)rendered.start.x * 4)),
                   (void *)((uintptr_t)front_buffer + origin_y + ((size_t)rendered.start.x * 4)),
                   (size_t)(rendered.width() * 4)); // copy scaneline
        }
    }

    void swapped_window(Window *wnd)
    {
        swapped_raster(wnd->rect);
        dirty_buffer = true;
    }

    void handle_input_event(prot::HIEvent &ev)
    {
        if (ev.type == prot::EventType::HI_EVENT_TYPE_MOUSE)
        {
            wgfx::GRect mouse_rect_prev = mouse_rect;
            mouse_rect.start.x += ev.mouse.dx;
            mouse_rect.start.y -= ev.mouse.dy;
            mouse_rect.start.x = fc::clamp(mouse_rect.start.x, 0l, (long)fb.framebuffer_width - 1);
            mouse_rect.start.y = fc::clamp(mouse_rect.start.y, 0l, (long)fb.framebuffer_height - 1);
            mouse_rect.end.x = mouse_rect.start.x + ICONS8_CURSOR_32_WIDTH;
            mouse_rect.end.y = mouse_rect.start.y + ICONS8_CURSOR_32_HEIGHT;
            wgfx::GRect refreshed_rect = mouse_rect.merge(mouse_rect_prev);
            record_commands();
            swapped_raster(refreshed_rect);
        }
    }

    virtual fc::Result<prot::ManagedServerConnectionHandler *> on_connect(IpcMessage &initiator) final
    {
        switch (initiator.arg(0))
        {

        case prot::COMPOSITOR_CREATE_WINDOW:
        {
            prot::CompositorWindowCreationFlags flags = (prot::CompositorWindowCreationFlags)initiator.arg(1);

            auto wnd = new Window();

            if (flags & prot::COMPOSITOR_WINDOW_FLAG_IS_DESKTOP)
            {
                wnd->rect.start.x = 0;
                wnd->rect.start.y = 0;
                wnd->rect.end.x = fb.framebuffer_width;
                wnd->rect.end.y = fb.framebuffer_height;
            }
            else
            {
                wnd->rect.start.x = (float)fb.framebuffer_width / 4;
                wnd->rect.start.y = (float)fb.framebuffer_height / 4;
                wnd->rect.end.x = 3.0 * fb.framebuffer_width / 4;
                wnd->rect.end.y = 3.0 * fb.framebuffer_height / 4;
            }

            auto window_mem = Wingos::Space::self().allocate_physical_memory((long)(wnd->rect.width() * wnd->rect.height() * 4));
            auto window_map = Wingos::Space::self().map_memory(window_mem, ASSET_MAPPING_FLAG_READ | ASSET_MAPPING_FLAG_WRITE);

            wnd->framebuffer_asset = window_mem;
            wnd->depth = flags & prot::COMPOSITOR_WINDOW_FLAG_IS_DESKTOP ? 0 : (cdepth++ + 1);
            wnd->framebuffer_mapped = window_map;
            wnd->parent = this;

            windows.add_sorted([](auto left, auto right)
                               { return left->depth - right->depth; }, wnd);

            record_commands();
            return wnd;

            // case prot::VFS_ACCESS_PWD:
            // unimplemented
        }

        default:
            fmt::log$("invalid connect access for compositor: {}", initiator.arg(0));
            return "invalid connect access for compositor";
        }

        return "invalid connect access for compositor";
    }

    virtual fc::Result<void> after_receive() final
    {
        return {};
    }

    virtual ~CompositorServer() = default;
};

inline void Window::after_swap(wgfx::GRect const &rendered)
{
    (void)rendered;
    parent->swapped_window(this);
}
