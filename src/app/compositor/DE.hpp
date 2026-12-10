#pragma once

#include <cstdint>
#include <stddef.h>

#include "protocols/hi/human_interface.hpp"

#include "gfx/canvas/raster/rasterCanvas.hpp"
#include "gfx/geometry/rect.hpp"
#include "iol/wingos/asset.hpp"
#include "libcore/ds/vec.hpp"
#include "libcore/shared.hpp"
#include "protocols/compositor/window.hpp"

class DesktopWindow
{
public:
    uintptr_t uid = 0;
    int depth = 0;
    wgfx::GRect rect = {};
    bool dirty = false;

    Wingos::MemoryAsset framebuffer_asset = {};
    Wingos::VirtualMemoryAsset framebuffer_mapped = {};

    void mark_dirty();
};

class DesktopEnvironnement
{
    fc::Vec<fc::SharedPtr<DesktopWindow>> windows;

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
