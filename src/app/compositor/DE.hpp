#pragma once

#include <cstdint>
#include <stddef.h>

#include "libcore/str_writer.hpp"
#include "protocols/hi/human_interface.hpp"

#include "gfx/canvas/raster/rasterCanvas.hpp"
#include "gfx/geometry/rect.hpp"
#include "iol/wingos/asset.hpp"
#include "libcore/ds/vec.hpp"
#include "libcore/shared.hpp"
#include "protocols/compositor/window.hpp"
#include "ui/context.hpp"
#include "ui/widgets/statefull.hpp"
#include "ui/widgets/widget.hpp"

class DesktopWindow
{
public:
    uintptr_t uid = 0;
    int depth = 0;
    wgfx::GRect rect = {};
    wgfx::GRect rendered_rect = {};
    prot::CompositorWindowCreationFlags flags = prot::COMPOSITOR_WINDOW_FLAG_NONE;
    fc::WStr key = {};
    bool dirty = false;

    Wingos::MemoryAsset framebuffer_asset = {};
    Wingos::VirtualMemoryAsset framebuffer_mapped = {};

    void mark_dirty();
};

struct DesktopWindowState
{
    fc::SharedPtr<DesktopWindow> window;
    size_t tick;
};

class DesktopWindowWidget : public fc::Statefull<DesktopWindowState>
{
public:
    DesktopWindowWidget(DesktopWindowState state);

    wgfx::GRect layout(const fc::UiContext &ctx, wgfx::GRect constraint) override;
    fc::SharedPtr<fc::Widget> build(const fc::UiContext &ctx) override;
};

struct DeWindows
{
    fc::Vec<fc::SharedPtr<DesktopWindow>> *windows = nullptr;
};

class DesktopEnvironnementWidgets : public fc::Statefull<DeWindows>
{
public:
    fc::SharedPtr<fc::Widget> build(const fc::UiContext &ctx) override;
};

class DesktopEnvironnement
{
    fc::Vec<fc::SharedPtr<DesktopWindow>> windows;

    DesktopEnvironnementWidgets desktop_widgets = {};
    fc::UiContext ctx = {};
    size_t window_uid = 1;

    wgfx::RasterCanvas raster_canvas = {};

    wgfx::GRect mouse_rect = {};
    const size_t display_width = 0;
    const size_t display_height = 0;

    void *mapped_back_buffer;
    void *front_buffer;

    fc::Vec<uint32_t> cursor;

    void record_commands();
    void swapped_raster(wgfx::GRect const &rendered);

public:
    DesktopEnvironnement(size_t width, size_t height, void *_mapped_back_buffer, void *_front_buffer);

    void handle_input_event(prot::HIEvent &ev);
    void render_dirty();
    fc::SharedPtr<DesktopWindow> create_window(prot::CompositorWindowCreationFlags flags);
};
