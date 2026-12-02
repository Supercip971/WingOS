#include <libcore/fmt/log.hpp>

#include "libcore/str_writer.hpp"

#include "gfx/canvas/canvas.hpp"
#include "gfx/color.hpp"
#include "gfx/event/event.hpp"
#include "gfx/platform/app.hpp"
#include "gfx/platform/window.hpp"
#include "libcore/result.hpp"
#include "libcore/shared.hpp"
#include "ui/context.hpp"
#include "ui/font-manager.hpp"
#include "ui/image-manager.hpp"
#include "ui/widgets/image.hpp"
#include "ui/widgets/root.hpp"
#include "ui/widgets/widget.hpp"

class CustomWidget : public fc::Widget
{

public:
    fc::SharedPtr<fc::Widget> build(const fc::UiContext &ctx) override
    {
        (void)ctx;

        return $<fc::_Root>(wgfx::BLUE,

                            $<fc::ImageWidget>(
                                fc::TextureRepo::the().find("liquid-blue")));
    }
};

int main(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    fmt::log$("Hello, World!");

    wgfx::initialize_platform();

    auto window = wgfx::PlatformWindow::create_native(
                      wgfx::WindowCreationFlags().wallpaper(true).resizable(false))
                      .take();

    window->attach();

    fc::TextureRepo::the().load(fc::WStr::copy("liquid-blue"), "/meta/assets/pawel-czerwinski-blue-liquid-halfres.png");
    fc::TextureRepo::the().load(fc::WStr::copy("logo-dark-low"), "/meta/assets/logo-dark-low.png");

    fc::FontsRepo::the().load(fc::WStr::copy("oswald@96"), "/meta/assets/oswald.ttf", 96 * window->dpi());

    fc::FontsRepo::the().load(fc::WStr::copy("oswald@32"), "/meta/assets/oswald.ttf", 32 * window->dpi());

    auto vwidgt = fc::SharedPtr<CustomWidget>::make().static_pointer_cast<fc::Widget>();

    fc::UiContext ctx = {};
    ctx.theme = fc::Theme::wingos();

    ctx.dpi = window->dpi();
    vwidgt->mount(ctx);

    vwidgt->relayout(ctx, wgfx::GRect(0, 0, window->width(), window->height()));
    vwidgt->update_dirty(ctx);
    vwidgt->update_layout(ctx, wgfx::GRect(0, 0, window->width(), window->height()));

    while (true)
    {
        wgfx::UEvent ev = {};
        do
        {
            ev = window->query_event();

            if (ev.kind != wgfx::UEvent::Kind::NONE)
            {
                vwidgt->distributeEvent(ev);
            }
        } while (ev.kind != wgfx::UEvent::Kind::NONE);

        wgfx::Canvas *frame = window->create_frame();

        vwidgt->update_dirty(ctx);
        vwidgt->update_layout(ctx, wgfx::GRect(0, 0, window->width(), window->height()));
        vwidgt->render_dirty(ctx, *frame);
        window->end_frame(frame);
    }
}
