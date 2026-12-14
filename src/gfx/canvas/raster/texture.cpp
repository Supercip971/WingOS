
#include "gfx/canvas/cmd.hpp"
#include "gfx/canvas/raster/rasterCanvas.hpp"
#include "gfx/geometry/rect.hpp"
#include "libcore/fmt/log.hpp"
#include "libcore/logic.hpp"

void wgfx::RasterCanvas::_rasterAligned(wgfx::RasterCommand const &cmd)
{

    wgfx::GRect clipped_dest = cmd.destination.intersect(size);

    wgfx::GRect clipped_src = cmd.source;

    for (long y = clipped_dest.start.y; y < clipped_dest.end.y; y++)
    {
        long v = (y - cmd.destination.start.y);
        long src_y = clipped_src.start.y + v;

        for (long x = clipped_dest.start.x; x < clipped_dest.end.x; x++)
        {
            long u = (x - cmd.destination.start.x);
            long src_x = clipped_src.start.x + u;

            // in the future, sample it
            auto color = cmd.data[src_x + src_y * cmd.stride];

            buffer[static_cast<long>(y) * width + static_cast<long>(x)] = color;
        }
    }
}

void wgfx::RasterCanvas::_raster(wgfx::RasterCommand const &cmd)
{

    if (fc::abs(cmd.destination.width() - cmd.source.width()) < 0.01 &&
        fc::abs(cmd.destination.height() - cmd.source.height()) < 0.01 &&
        !cmd.blend)
    {
        _rasterAligned(cmd);
        return;
    }

    wgfx::GRect clipped_dest = cmd.destination.intersect(size);
    wgfx::GRect clipped_dest_cmd = cmd.destination;

    wgfx::GRect clipped_src = cmd.source;

    for (long y = clipped_dest.start.y; y < clipped_dest.end.y; y++)
    {

        float v = (y - clipped_dest_cmd.start.y) / clipped_dest_cmd.height();
        float src_y = clipped_src.start.y + v * clipped_src.height();

        for (long x = clipped_dest.start.x; x < clipped_dest.end.x; x++)
        {
            float u = (x - clipped_dest_cmd.start.x) / clipped_dest_cmd.width();
            float src_x = clipped_src.start.x + u * clipped_src.width();

            // in the future, blur it
            long iu = static_cast<long>(src_x);
            long iv = static_cast<long>(src_y);
            auto color = cmd.data[iu + iv * cmd.stride];

            if (!cmd.blend || color.a == 255)
            {
                buffer[static_cast<long>(y) * width + static_cast<long>(x)] = color;
            }
            else
            {
                buffer[static_cast<long>(y) * width + static_cast<long>(x)].blend(color);
            }
        }
    }
}

void wgfx::RasterCanvas::texturePixelAlignedFlat(TextureCommand const &cmd)
{
    auto &image = cmd.tex->query_image_rgba8().value();

    for (long y = fc::max(cmd.rect.start.y, size.start.y); y < fc::min(cmd.rect.end.y, size.end.y); y++)
    {
        float iy = y - cmd.rect.start.y;

        long v = (iy);
        for (long x = fc::max(cmd.rect.start.x, size.start.x); x < fc::min(cmd.rect.end.x, size.end.x); x++)
        {
            float ix = x - cmd.rect.start.x;
            long u = (ix);

            auto color = image.data()[static_cast<long>(v) * image.width() + static_cast<long>(u)];
            buffer[static_cast<long>(y) * width + static_cast<long>(x)].blend(color);
        }
    }
}

void wgfx::RasterCanvas::texture(TextureCommand const &cmd)
{
    if (!cmd.tex->query_image_rgba8().has_value()) [[unlikely]]
    {
        fmt::warn$("Unable to query rgba 8 bit image, please preload it with texture.compute_image_rgba8() before using image widget with rasterizer backend");
        return;
    }

    auto const &image = cmd.tex->query_image_rgba8().value();

    auto y_start = fc::max(cmd.rect.start.y, size.start.y);
    auto y_end = fc::min(cmd.rect.end.y, size.end.y);

    auto x_start = fc::max(cmd.rect.start.x, size.start.x);
    auto x_end = fc::min(cmd.rect.end.x, size.end.x);

    for (long y = y_start; y < y_end; y++)
    {
        float iy = y - cmd.rect.start.y;
        long v = static_cast<long>((iy / cmd.rect.height()) * image.height()) * image.width();
        for (long x = x_start; x < x_end; x++)
        {
            float ix = x - cmd.rect.start.x;
            float u = (ix / cmd.rect.width()) * image.width();

            auto color = image.data()[v + static_cast<long>(u)];
            buffer[static_cast<long>(y) * width + static_cast<long>(x)].blend(color);
        }
    }
}
