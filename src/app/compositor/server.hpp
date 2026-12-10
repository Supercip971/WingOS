#pragma once

#include "protocols/hi/human_interface.hpp"
#include "protocols/server_helper.hpp"

#include "app/compositor/DE.hpp"
#include "iol/wingos/ipc.hpp"
#include "libcore/fmt/log.hpp"
#include "libcore/optional.hpp"
#include "libcore/result.hpp"
#include "libcore/shared.hpp"
#include "protocols/compositor/window.hpp"
#include "protocols/init/init.hpp"
#include "wingos-headers/ipc.h"

struct Window : public prot::ManagedServerConnectionHandler
{
    fc::SharedPtr<DesktopWindow> rendered_window;

    virtual bool init() { return true; }

    virtual void signal_disconnect(IpcMessage &msg)
    {
        (void)msg;
    };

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
            resp.width = rendered_window->rect.width();
            resp.height = rendered_window->rect.height();

            IpcMessage reply = {};
            reply.arg(0, resp.width);
            reply.arg(1, resp.height);
            ret(reply);

            break;
        }
        case prot::WINDOW_GET_FRAMEBUFFER:
        {
            IpcMessage reply = {};
            reply.copy_handle(0, rendered_window->framebuffer_asset.handle);
            ret(reply);
            break;
        }
        case prot::WINDOW_SWAP_BUFFERS:
        {
            IpcMessage reply = {}; // ack message
            rendered_window->mark_dirty();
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
    DesktopEnvironnement de;

    CompositorServer(prot::InitQueryFbResponse const &_fb, void *framebuffer_mapped, void *front_buffer)
        : prot::ManagedServer(), de(_fb.framebuffer_width, _fb.framebuffer_height, framebuffer_mapped, front_buffer)
    {
    }

    void handle_input_event(prot::HIEvent &ev)
    {
        if (ev.type == prot::EventType::HI_EVENT_TYPE_MOUSE)
        {
            de.handle_input_event(ev);
            // now resend to window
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
            wnd->rendered_window = de.create_window(flags);
            return wnd;
        }

        default:
            fmt::log$("invalid connect access for compositor: {}", initiator.arg(0));
            return "invalid connect access for compositor";
        }

        return "invalid connect access for compositor";
    }

    virtual fc::Result<void> after_receive() final
    {
        de.render_dirty();
        return {};
    }

    virtual ~CompositorServer() = default;
};
