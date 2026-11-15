#pragma once

#include <cstdint>
#include <stddef.h>
#include <string.h>

#include "protocols/hi/human_interface.hpp"
#include "protocols/server_helper.hpp"

#include "cursor.hpp"
#include "gfx/color.hpp"
#include "gfx/geometry/rect.hpp"
#include "iol/wingos/asset.hpp"
#include "iol/wingos/ipc.hpp"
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
    bool is_framebuffer_taken;
    CompositorServer *parent;

    Wingos::MemoryAsset framebuffer_asset;
    int depth;

    Wingos::VirtualMemoryAsset framebuffer_mapped;
    void *screen_buffer;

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
            after_swap({});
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
    Window *main_window = nullptr;
    bool dirty_buffer = false;

    CompositorServer() = default;

    void swapped_raster(wgfx::GRect const &rendered) const
    {

        if (rendered.does_intersect(mouse_rect))
        {

            size_t mx_start = fc::max(rendered.start.x, mouse_rect.start.x);
            size_t mx_end = fc::min(rendered.end.x, mouse_rect.end.x);
            size_t my_start = fc::max(rendered.start.y, mouse_rect.start.y);
            size_t my_end = fc::min(rendered.end.y, mouse_rect.end.y);
            for (long fb_x = mx_start; fb_x < (long)mx_end; fb_x++)
            {
                for (long fb_y = my_start; fb_y < (long)my_end; fb_y++)
                {
                    long cx = fb_x - mouse_rect.start.x;
                    long cy = fb_y - mouse_rect.start.y;
                    if (cx < 0 || cx >= ICONS8_CURSOR_32_WIDTH || cy < 0 || cy >= ICONS8_CURSOR_32_HEIGHT)
                        continue;
                    if (fb_x < 0 || fb_x >= (long)fb.framebuffer_width || fb_y < 0 || fb_y >= (long)fb.framebuffer_height)
                        continue;

                    wgfx::Rgba8 *pixel = &((wgfx::Rgba8 *)front_buffer)[fb_x + fb_y * fb.framebuffer_width];
                    wgfx::Rgba8 cursor_pixel = wgfx::Rgba8::from_u32rgba(icons8_cursor_32[cy * ICONS8_CURSOR_32_WIDTH + cx]);
                    cursor_pixel.r = 0xff;
                    cursor_pixel.g = 0xff;
                    cursor_pixel.b = 0xff;
                    pixel->blend(cursor_pixel);
                }
            }
        }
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
        for (size_t i = 0; i < wnd->rect.height(); i++)
        {
            memcpy((void *)((uintptr_t)front_buffer + i * fb.framebuffer_width * 4),
                   (void *)((uintptr_t)wnd->framebuffer_mapped.ptr() + i * (size_t)wnd->rect.width() * 4),
                   (size_t)(wnd->rect.width() * 4)); // copy scaneline
        }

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
            swapped_raster(refreshed_rect);
        }
        else if (ev.type == prot::EventType::HI_EVENT_TYPE_KEYBOARD)
        {
        }
    }

    virtual fc::Result<prot::ManagedServerConnectionHandler *> on_connect(IpcMessage &initiator) final
    {
        switch (initiator.arg(0))
        {

        case prot::COMPOSITOR_CREATE_WINDOW:
        {
            bool take_fb = initiator.arg(1) != 0;

            auto wnd = new Window();
            main_window = wnd;

            auto window_mem = Wingos::Space::self().allocate_physical_memory(fb.framebuffer_width * fb.framebuffer_height * 4);
            auto window_map = Wingos::Space::self().map_memory(window_mem, ASSET_MAPPING_FLAG_READ | ASSET_MAPPING_FLAG_WRITE);

            wnd->rect.start.x = 0;
            wnd->rect.start.y = 0;
            wnd->rect.end.x = fb.framebuffer_width;
            wnd->rect.end.y = fb.framebuffer_height;
            wnd->is_framebuffer_taken = take_fb;
            wnd->framebuffer_asset = window_mem;
            wnd->depth = cdepth++;
            wnd->framebuffer_mapped = window_map;
            wnd->screen_buffer = (void *)front_buffer;
            wnd->parent = this;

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
