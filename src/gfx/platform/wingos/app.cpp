#include "protocols/hi/human_interface.hpp"

#include "gfx/canvas/canvas.hpp"
#include "gfx/event/event.hpp"
#include "gfx/geometry/rect.hpp"
#include "libcore/fmt/log.hpp"
#include "libcore/result.hpp"
#include "libcore/shared.hpp"
#include "protocols/clock/clock.hpp"
#include "protocols/compositor/window.hpp"
#define EXTERNAL_INCLUDED
#include <gfx/platform/window.hpp>
#include <string.h>

#include "gfx/backend.hpp"
#include "gfx/canvas/raster/rasterCanvas.hpp"
#include "gfx/color.hpp"

namespace wgfx
{
struct WingosWindowImpl : public wgfx::PlatformWindow
{
    RasterCanvas *raster_canvas;
    void *back_buffer;
    prot::WindowGetAttributeSize size;
    prot::WindowConnection *g_window;
    prot::HIConnection *g_inputs;
    prot::ClockConnection *g_clock;
    void *raster_buffer;
    size_t raster_width;
    size_t raster_height;

    virtual void destroy() override
    {

        switch (backend_kind)
        {
        case wgfx::BACKEND_KIND_RASTER:
        {
            delete raster_canvas;
            break;
        }
        default:
        {
            fmt::err$("Invalid backend kind used for destroy");
            break;
        }
        }
        g_window->raw_client().disconnect();
        g_inputs->raw_client().disconnect();

        attached = false;
    }

    virtual Canvas *create_frame() override
    {

        switch (backend_kind)
        {
        case wgfx::BACKEND_KIND_RASTER:
        {
            raster_canvas->bpp = 32;
            raster_canvas->width = width();
            raster_canvas->height = height();
            raster_canvas->buffer = (Rgba8 *)raster_buffer;
            raster_canvas->size.start = {0, 0};
            raster_canvas->size.end.x = raster_canvas->width;
            raster_canvas->size.end.y = raster_canvas->height;
            return (Canvas *)raster_canvas;
        }
        default:
        {
            fmt::warn$("Canvas can't create frame for backend kind: {}", (int)backend_kind);
        }
        }
        return nullptr;
    }

    virtual float dpi() override
    {
        return 1.f;
    }

    virtual void end_frame(Canvas *frame) override
    {
        auto rect = frame->flush();

        if (!rect.has_value())
        {
            return;
        }

        switch (backend_kind)
        {
        case wgfx::BACKEND_KIND_RASTER:
        {
            auto *cnvas = (RasterCanvas *)frame;

            // only copy the dirty rect
            GRect clipped_rect = rect.value().intersect(cnvas->size);

            for (long y = clipped_rect.start.y; y < clipped_rect.end.y; y++)
            {
                memcpy(
                    (uint8_t *)back_buffer + static_cast<size_t>(y * cnvas->width + clipped_rect.start.x) * sizeof(uint32_t),
                    (uint8_t *)cnvas->buffer + static_cast<size_t>(y * cnvas->width + clipped_rect.start.x) * sizeof(uint32_t),
                    (clipped_rect.end.x - clipped_rect.start.x) * sizeof(uint32_t));
            }

            // add white pixel to the dirty rect for testing
            //  for (long x = clipped_rect.start.x; x < clipped_rect.end.x; x++)
            //  {
            //      ((uint32_t *)back_buffer)[(size_t)(x + clipped_rect.start.y * cnvas->width)] = 0xFFFFFFFF;
            //  }

            g_window->swap_buffers();

            // print fps
            static uint64_t oldtime = 0;
            static uint64_t newtime = 0;
            static uint64_t fps = 0;
            newtime = g_clock->get_system_time().unwrap().milliseconds;
            fps = newtime - oldtime;
            oldtime = newtime;
            // can't print float

            printf("%li (%li ms) \n", (long)((1000.f) / (float)fps), fps);
            break;
        }
        default:
        {
            fmt::warn$("Canvas can't end frame for backend kind: {}", (int)backend_kind);
        }
        }
    }

    virtual size_t width() override
    {
        return raster_width;
    }

    virtual size_t height() override
    {
        return raster_height;
    }

    virtual fc::Result<void> attach() override
    {

        switch (backend_kind)
        {
        case wgfx::BACKEND_KIND_RASTER:
        {

            auto nsize = g_window->get_attribute_size().take();

            raster_width = nsize.width;
            raster_height = nsize.height;
            raster_buffer = new uint32_t[raster_height * raster_width];

            back_buffer = g_window->get_framebuffer().take().ptr();
            raster_canvas = new RasterCanvas();
            break;
        }
        default:
        {
            fmt::warn$("Backend currently not supported: {}", (int)backend_kind);
            return "Backend not supported";
        }
        }
        return {};
    }

    wgfx::UEvent query_event() override
    {

        return {};
        /*
        SDL_Event ev = {};

        while (SDL_PollEvent(&ev))
        {
            if (ev.type == SDL_EVENT_QUIT)
            {
                exit(0);
            }

            else if (ev.type == SDL_EVENT_MOUSE_MOTION)
            {
                wgfx::UEvent mouse = {};

                mouse.mouse.offx = ev.motion.xrel * this->dpi();
                mouse.mouse.offy = ev.motion.yrel * this->dpi();
                mouse.at.x = ev.motion.x * this->dpi();
                mouse.at.y = ev.motion.y * this->dpi();

                mouse.kind = wgfx::UEvent::Kind::MOUSE_MOVE;

                return mouse;
            }
            else if (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN || ev.type == SDL_EVENT_MOUSE_BUTTON_UP)
            {
                wgfx::UEvent mouse = {};

                mouse.mouse.left = ev.button.button == SDL_BUTTON_LEFT;
                mouse.mouse.right = ev.button.button == SDL_BUTTON_RIGHT;
                mouse.mouse.middle = ev.button.button == SDL_BUTTON_MIDDLE;

                mouse.at.x = ev.button.x * this->dpi();
                mouse.at.y = ev.motion.y * this->dpi();

                if(ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN)
                {
                    mouse.kind = wgfx::UEvent::Kind::MOUSE_CLICK;
                }
                else
                {
                    mouse.kind = wgfx::UEvent::Kind::MOUSE_RELEASE;
                }
                return mouse;

            }
            }*/

        return {};
    }
};

fc::Result<fc::SharedPtr<wgfx::PlatformWindow>>

wgfx::PlatformWindow::create_native(WindowCreationFlags const &flags)
{
    fc::SharedPtr<WingosWindowImpl> window = fc::SharedPtr<WingosWindowImpl>::make();

    window->backend_kind = flags.preferred_backend();

    /*
    SDL_PropertiesID props = SDL_CreateProperties();
    SDL_SetStringProperty(props, SDL_PROP_WINDOW_CREATE_TITLE_STRING, "WingOS SDL Window");
    SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_WIDTH_NUMBER, 1920);
    SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_HEIGHT_NUMBER, 1080);
    SDL_SetBooleanProperty(props, SDL_PROP_WINDOW_CREATE_WAYLAND_SURFACE_ROLE_CUSTOM_BOOLEAN, true);
    //  SDL_SetWindowProperty(props, SDL_PROP_WINDOW_CREATE_FLAGS_NUMBER, (preferred_backend == BackendsKinds::BACKEND_KIND_OPENGL ? SDL_WINDOW_OPENGL : 0) | SDL_WINDOW_HIGH_PIXEL_DENSITY);
*/

    long comp_flags = prot::COMPOSITOR_WINDOW_FLAG_NONE;
    if (flags.is_decorated())
        comp_flags |= prot::COMPOSITOR_WINDOW_FLAG_HAS_DECORATION;
    if (flags.is_wallpaper())
        comp_flags |= prot::COMPOSITOR_WINDOW_FLAG_IS_DESKTOP;

    comp_flags |= prot::COMPOSITOR_WINDOW_FLAG_TAKE_FRAMEBUFFER;

    window->g_window = new prot::WindowConnection(prot::WindowConnection::create(
                                                      (prot::CompositorWindowCreationFlags)comp_flags)
                                                      .take());
    window->g_inputs = new prot::HIConnection(prot::HIConnection::connect().take());
    window->g_clock = new prot::ClockConnection(prot::ClockConnection::connect().take());

    return window.static_pointer_cast<wgfx::PlatformWindow>();
}

}; // namespace wgfx
