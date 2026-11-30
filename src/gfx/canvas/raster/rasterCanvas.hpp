#pragma once

#include "gfx/canvas/draw_context.hpp"

#include "gfx/canvas/canvas.hpp"
#include "gfx/canvas/cmd.hpp"
#include "gfx/color.hpp"
#include "gfx/geometry/rect.hpp"
#include "gfx/geometry/vec2.hpp"
#include "libcore/ds/vec.hpp"

namespace wgfx
{

class RasterCanvas : public wgfx::Canvas
{

    fc::Vec<Rgba8> _backdrop_workspace1 = {};
    fc::Vec<Rgba8> _backdrop_workspace2 = {};

public:
    Rgba8 *buffer = nullptr;
    size_t width = 0;
    size_t height = 0;
    size_t bpp = 0;

    RasterCanvas() {}

    RasterCanvas(size_t _width, size_t _height, size_t _bpp)
        : width(_width), height(_height), bpp(_bpp)
    {
        buffer = new Rgba8[width * height];

        this->size = GRect{{0, 0}, {(float)width, (float)height}};
    }

    RasterCanvas(Rgba8 *_buffer, size_t _width, size_t _height, size_t _bpp)
        : buffer(_buffer), width(_width), height(_height), bpp(_bpp)
    {
        this->size = GRect{{0, 0}, {(float)width, (float)height}};
    }

    inline constexpr void colorizeChecked(long x, long y, Rgba8 col) const
    {

        if (x >= 0 && x < (long)width && y >= 0 && y < (long)height)
        {
            buffer[x + y * width] = col;
        }
    }

    inline constexpr void colorize(long x, long y, Rgba8 col) const
    {
        buffer[x + y * width] = col;
    }

    inline constexpr void blend(long x, long y, Rgba8 col, float factor) const
    {
        buffer[x + y * width].blend(col, factor);
    }

    inline constexpr void blendGamma(long x, long y, Rgba8 col, float factor) const
    {

        buffer[x + y * width].blendGamma(col, factor);
    }

    inline constexpr void blendGammaChecked(long x, long y, Rgba8 col, float factor)
    {

        if (x >= size.start.x && x < (long)size.end.x && y >= size.start.y && y < (long)size.end.y)
        {
            buffer[x + y * width].blendGamma(col, factor);
        }
    }

    inline constexpr void blendChecked(long x, long y, Rgba8 col, float factor)
    {
        if (x >= size.start.x && x < (long)size.end.x && y >= size.start.y && y < (long)size.end.y)
        {
            buffer[x + y * width].blend(col, factor);
        }
    }

    void blurArea(GRect area, float factor);

    void boxBlur4(Rgba8 *scl, Rgba8 *dst, long w, long h, float factor);

    void boxBlur4_H(Rgba8 *scl, Rgba8 *dst, long w, long h, float factor);

    void boxBlur4_T(Rgba8 *scl, Rgba8 *dst, long w, long h, float factor);

    // important keywords definition:
    // - flat: unique color for the fill (gradient not valid)
    // - flatx: unique color for the x span (fast aligned fill)
    // - aligned: no rotation applied
    // - fast: quick path with implementation specific details
    void _clear(FillCommand const &fill) const;

    void clearFlat(FillCommand const &fill) const;

    void rectRoundedFlatAligned(RectCommand const &cmd);

    void rectFlatAligned(RectCommand const &cmd);

    void rectStrokeRoundedFlatAligned(RectCommand const &cmd);

    void rectStrokeFlatAligned(RectCommand const &cmd) const;

    void rect(RectCommand const &cmd);

    void texture(TextureCommand const &cmd);
    void texturePixelAlignedFlat(TextureCommand const &cmd);

    // https://fr.wikipedia.org/wiki/Algorithme_de_trac%C3%A9_de_segment_de_Xiaolin_Wu

    void pathFillFlat(ContourCommand const &shape, Vec2 off) const;

    void pathLineFlat(Vec2 start, Vec2 end, Rgba8 color);
    void contour(ContourCommand const &cmd);

    void textFlat(TextCommand const &cmd) const;

    void text(TextCommand const &cmd) const
    {
        textFlat(cmd);
    }

    void _rasterAligned(RasterCommand const &cmd);
    void _raster(RasterCommand const &cmd);

    virtual void apply(DrawContext const &ctx, RenderCommand const &cmd) override;
};
} // namespace wgfx
