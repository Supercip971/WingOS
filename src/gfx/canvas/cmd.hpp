#pragma once

#include "gfx/color.hpp"
#include "gfx/geometry/rect.hpp"
#include "gfx/geometry/shape.hpp"
#include "gfx/geometry/vec2.hpp"
#include "gfx/image/texture.hpp"
#include "gfx/text/font.hpp"
#include "gfx/text/utf-text.hpp"
#include "libcore/shared.hpp"

namespace wgfx
{

enum PaintType
{
    PAINT_MODE_FILLED,
    PAINT_MODE_STROKE
};

struct Painter
{
    // Complete Color, is raw encoded color (with HDR and everything), then converted to rawColor (rgba 255bit)
    CompositeColor color;
    PaintType type;

    float blur = 0.0f;
    float noise = 0.0f;

    bool needBackdrop() const
    {
        return blur > 0.01f;
    }

    union
    {
        struct
        {
            float width;
        } stroke = {0.0f};
    };

    constexpr Painter() : color{}, type(PAINT_MODE_FILLED) {}

    constexpr Painter(CompositeColor comp_color)
        : color(comp_color), type(PAINT_MODE_FILLED) {
          };

    constexpr static Painter filled(CompositeColor col) { return Painter(col); };

    constexpr static Painter stroked(CompositeColor col, float w)
    {
        Painter a;
        a.color = col;
        a.type = PAINT_MODE_STROKE;
        a.stroke.width = w;
        return a;
    };

    constexpr static Painter blurred(CompositeColor col, float blur)
    {
        Painter a;
        a.color = col;
        a.type = PAINT_MODE_FILLED;
        a.blur = blur;
        return a;
    };

    constexpr static Painter noised(CompositeColor col, float noise)
    {
        Painter a;
        a.color = col;
        a.type = PAINT_MODE_FILLED;
        a.noise = noise;
        return a;
    };
};
enum class RenderCommandKind
{
    RENDER_KIND_FILL,
    RENDER_KIND_RECT,
    RENDER_KIND_USE_COLOR,
    RENDER_KIND_TEXT,
    RENDER_KIND_CONTOUR,
    RENDER_KIND_SHAPE,
    RENDER_KIND_SCISSOR,
    RENDER_KIND_TEXTURE,
    RENDER_KIND_RASTER,
};

struct FillCommand
{
    static constexpr auto KIND = RenderCommandKind::RENDER_KIND_FILL;

    Painter paint;
};

struct RectCommand
{
    static constexpr auto KIND = RenderCommandKind::RENDER_KIND_RECT;

    Painter paint{};
    GRect rect{};
    float radius;
};

struct ContourCommand
{
    static constexpr auto KIND = RenderCommandKind::RENDER_KIND_CONTOUR;

    Painter paint = {};
    fc::SharedPtr<wgfx::Contour> contour = {};

    Vec2 pos = {};
};

struct TextCommand
{
    static constexpr auto KIND = RenderCommandKind::RENDER_KIND_TEXT;

    Painter paint;
    Utf8Str str;
    fc::SharedPtr<wgfx::Font> font;
    Vec2 pos;
};

struct ScissorCommand
{
    static constexpr auto KIND = RenderCommandKind::RENDER_KIND_SCISSOR;

    GRect rect;
};

struct TextureCommand
{
    static constexpr auto KIND = RenderCommandKind::RENDER_KIND_TEXTURE;

    fc::SharedPtr<wgfx::Texture> tex;
    GRect rect;
};

struct RasterCommand
{
    static constexpr auto KIND = RenderCommandKind::RENDER_KIND_RASTER;

    wgfx::GRect destination;
    wgfx::GRect source;

    bool blend;
    size_t stride;
    Rgba8 *data;
};

struct RenderCommand
{
public:
    RenderCommandKind kind{RenderCommandKind::RENDER_KIND_FILL};

    union
    {
        TextCommand text;
        FillCommand fill;
        ContourCommand contour;
        RectCommand rect;
        ScissorCommand scissor;
        TextureCommand tex;
        RasterCommand raster;
    };

    // Default constructor
    RenderCommand() {}

    // Copy constructor
    constexpr RenderCommand(const RenderCommand &other) : kind(other.kind)
    {
        switch (kind)
        {
        case RenderCommandKind::RENDER_KIND_FILL:
            fill = other.fill;
            break;
        case RenderCommandKind::RENDER_KIND_TEXT:
            new (&text) TextCommand(other.text);
            break;
        case RenderCommandKind::RENDER_KIND_RECT:
            rect = other.rect;
            break;
        case RenderCommandKind::RENDER_KIND_USE_COLOR:
            break;
        case RenderCommandKind::RENDER_KIND_CONTOUR:
            new (&contour) ContourCommand(other.contour);
            break;
        case RenderCommandKind::RENDER_KIND_SCISSOR:
            new (&scissor) ScissorCommand(other.scissor);
            break;
        case RenderCommandKind::RENDER_KIND_TEXTURE:
            new (&tex) TextureCommand(other.tex);
            break;
        case RenderCommandKind::RENDER_KIND_RASTER:
            new (&raster) RasterCommand(other.raster);
            break;
        default:
            break;
        }
    }

    // Copy assignment operator
    constexpr RenderCommand &operator=(const RenderCommand &other)
    {
        if (this != &other)
        {
            this->~RenderCommand();
            kind = other.kind;
            switch (kind)
            {
            case RenderCommandKind::RENDER_KIND_FILL:
                fill = other.fill;
                break;
            case RenderCommandKind::RENDER_KIND_TEXT:
                new (&text) TextCommand(other.text);
                break;
            case RenderCommandKind::RENDER_KIND_RECT:
                rect = other.rect;
                break;
            case RenderCommandKind::RENDER_KIND_USE_COLOR:
                break;
            case RenderCommandKind::RENDER_KIND_CONTOUR:
                new (&contour) ContourCommand(other.contour);
                break;
            case RenderCommandKind::RENDER_KIND_SCISSOR:
                new (&scissor) ScissorCommand(other.scissor);
                break;
            case RenderCommandKind::RENDER_KIND_TEXTURE:
                new (&tex) TextureCommand(other.tex);
                break;
            case RenderCommandKind::RENDER_KIND_RASTER:
                new (&raster) RasterCommand(other.raster);
                break;
            default:
                break;
            }
        }
        return *this;
    }

    // Destructor
    constexpr ~RenderCommand()
    {
        switch (kind)
        {
        case RenderCommandKind::RENDER_KIND_TEXT:
            text.~TextCommand();
            break;
        case RenderCommandKind::RENDER_KIND_CONTOUR:
            contour.~ContourCommand();
            break;
        case RenderCommandKind::RENDER_KIND_TEXTURE:
            tex.~TextureCommand();
            break;
        case RenderCommandKind::RENDER_KIND_RASTER:
            raster.~RasterCommand();
            break;
        default:
            break;
        }
    }

    template <typename T>
    constexpr static RenderCommand from(const T &r)
    {
        RenderCommand cmd = {};
        cmd.kind = T::KIND;
        if constexpr (T::KIND == RenderCommandKind::RENDER_KIND_TEXT)
        {
            new (&cmd.text) TextCommand(r);
        }
        else if constexpr (T::KIND == RenderCommandKind::RENDER_KIND_RECT)
        {
            new (&cmd.rect) RectCommand(r);
        }
        else if constexpr (T::KIND == RenderCommandKind::RENDER_KIND_FILL)
        {
            new (&cmd.fill) FillCommand(r);
        }
        else if constexpr (T::KIND == RenderCommandKind::RENDER_KIND_CONTOUR)
        {
            new (&cmd.contour) ContourCommand(r);
        }
        else if constexpr (T::KIND == RenderCommandKind::RENDER_KIND_SCISSOR)
        {
            new (&cmd.scissor) ScissorCommand(r);
        }
        else if constexpr (T::KIND == RenderCommandKind::RENDER_KIND_TEXTURE)
        {
            new (&cmd.tex) TextureCommand(r);
        }
        else if constexpr (T::KIND == RenderCommandKind::RENDER_KIND_RASTER)
        {
            new (&cmd.raster) RasterCommand(r);
        }

        return cmd;
    }
};

} // namespace wgfx
