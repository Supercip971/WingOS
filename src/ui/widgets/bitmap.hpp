#pragma once

#include "gfx/canvas/canvas.hpp"
#include "gfx/color.hpp"
#include "gfx/geometry/rect.hpp"
#include "gfx/geometry/vec2.hpp"
#include "image.hpp"
#include "ui/context.hpp"
#include "widget.hpp"

namespace fc
{

class BitmapWidget : public Widget
{
    void *img;
    wgfx::GRect img_bound;

    bool blend = true;
    size_t stride;
    ImageWidgetLayout _layout = ImageWidgetLayout();

public:
    ~BitmapWidget() override = default;

    BitmapWidget(void *_img, wgfx::GRect _img_bound,
                 size_t _stride, bool _blend = false,
                 ImageWidgetLayout layout = ImageWidgetLayout()) : img(_img), img_bound(_img_bound),
                                                                   blend(_blend), stride(_stride), _layout(layout)
    {
    }

    wgfx::Vec2 preferred_size(wgfx::Vec2 constraint) const override
    {
        return constraint;
    }

    void render(UiContext const &ctx, wgfx::Canvas &canvas) const override
    {
        (void)ctx;

        if (_layout._keep_ratio)
        {

            if (_layout._filled)
            {
                float ratio = (float)img_bound.width() / (float)img_bound.height();

                auto vbounds = bounds();

                // height > width

                if (ratio > 1.0f)
                {
                    vbounds.width(vbounds.height() * ratio);
                }
                else
                {
                    vbounds.height(vbounds.width() / ratio);
                }

                if (ratio > 1.0f)
                {
                    vbounds = vbounds.with_size(vbounds.size() * bounds().width() / vbounds.width());
                }
                else
                {
                    vbounds = vbounds.with_size(vbounds.size() * bounds().height() / vbounds.height());
                }

                canvas.drawRaster((wgfx::Rgba8 *)img, img_bound, vbounds, blend, stride);
            }
            else
            {

                float ratio = (float)img_bound.width() / (float)img_bound.height();

                auto vbounds = bounds();
                if (ratio > 1.0f)
                {

                    vbounds.width(vbounds.height() * ratio);
                }
                else
                {
                    vbounds.height(vbounds.width() / ratio);
                }

                canvas.drawRaster((wgfx::Rgba8 *)img, img_bound, vbounds, blend, stride);
            }
        }
        else
            canvas.drawRaster((wgfx::Rgba8 *)img, img_bound, bounds(), blend, stride);
    }
};
} // namespace fc
