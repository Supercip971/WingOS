
#pragma once
#include "gfx/backend.hpp"
#include "gfx/canvas/canvas.hpp"
#include "gfx/event/event.hpp"
#include "libcore/fmt/log.hpp"
#include "libcore/result.hpp"
#include "libcore/shared.hpp"
#include "libcore/type-utils.hpp"

namespace wgfx
{

class WindowCreationFlags
{
    bool _resizable = true;
    bool _decorated = true;
    bool _transparent = false;
    bool _wallpaper = false;
    BackendsKinds _preferred_backend = BackendsKinds::BACKEND_KIND_RASTER;

public:
    WindowCreationFlags() = default;

    WindowCreationFlags &resizable(bool value)
    {
        _resizable = value;
        return *this;
    }

    auto is_resizable() const
    {
        return _resizable;
    }

    WindowCreationFlags &decorated(bool value)
    {
        _decorated = value;
        return *this;
    }

    auto is_decorated() const
    {
        return _decorated;
    }

    WindowCreationFlags &transparent(bool value)
    {
        _transparent = value;
        return *this;
    }

    auto is_transparent() const
    {
        return _transparent;
    }

    WindowCreationFlags &wallpaper(bool value)
    {
        _wallpaper = value;
        return *this;
    }

    auto is_wallpaper() const
    {
        return _wallpaper;
    }

    WindowCreationFlags &prefer_backend(BackendsKinds value)
    {
        _preferred_backend = value;
        return *this;
    }

    auto preferred_backend() const
    {
        return _preferred_backend;
    }
};

class PlatformWindow : public fc::NoCopy
{
public:
    uint64_t id;
    bool attached = false;

    BackendsKinds backend_kind;

    virtual fc::Result<void> attach() { return {}; };

    virtual float dpi() { return 1.f; }

    virtual ~PlatformWindow() = default;

    virtual void destroy()
    {
        fmt::warn$("Window::destroy backend not implemented");
    }

    virtual size_t width()
    {
        fmt::warn$("Window::width backend not implemented");
        return 0;
    }

    virtual size_t height()
    {
        fmt::warn$("Window::height backend not implemented");
        return 0;
    }

    virtual Canvas *create_frame()
    {
        fmt::warn$("Canvas unable to be acquired");
        return nullptr;
    }

    virtual void end_frame(Canvas *frame)
    {
        (void)frame;
        fmt::warn$("Canvas was unable to be swapped");
    }

    virtual void set_width(size_t width [[maybe_unused]])
    {
        fmt::warn$("Window::set_width not implemented");
    }

    virtual void set_height(size_t height [[maybe_unused]])
    {
        fmt::warn$("Window::set_height not implemented");
    }

    virtual wgfx::UEvent query_event()
    {
        fmt::warn$("Window::query_event not implemented");
        return {};
    }

    static fc::Result<fc::SharedPtr<PlatformWindow>> create_native(WindowCreationFlags const &flags = WindowCreationFlags());
};

} // namespace wgfx
