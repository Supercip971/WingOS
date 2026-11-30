#include "gfx/canvas/raster/rasterCanvas.hpp"

#include "gfx/canvas/draw_context.hpp"

#include "gfx/canvas/cmd.hpp"
#include "libcore/fmt/log.hpp"

void wgfx::RasterCanvas::apply(DrawContext const &ctx, RenderCommand const &cmd)
{
    (void)ctx;
    switch (cmd.kind)
    {
    case wgfx::RenderCommandKind::RENDER_KIND_FILL:
    {

        _clear(cmd.fill);
        break;
    }
    case wgfx::RenderCommandKind::RENDER_KIND_RECT:
    {

        rect(cmd.rect);
        break;
    }
    case wgfx::RenderCommandKind::RENDER_KIND_CONTOUR:
    {
        pathFillFlat(cmd.contour, cmd.contour.pos);
        break;
    }
    case wgfx::RenderCommandKind::RENDER_KIND_TEXT:
    {
        text(cmd.text);
        break;
    }
    case wgfx::RenderCommandKind::RENDER_KIND_TEXTURE:
    {
        texture(cmd.tex);
        break;
    }
    case wgfx::RenderCommandKind::RENDER_KIND_RASTER:
    {
        _raster(cmd.raster);
        break;
    }

    default:
    {
        fmt::warn$("Unsupported render command kind: {} for raster backend", (int)cmd.kind);
    }
    }
}
