// ShitHeadlines.lua
#include "viz.hpp"

// The ShitHeadlines table: only this file reads it
namespace {
struct HeadBoxT {
    std::string text;
    Col color;
    double x, y, w, h;
    ImagePtr logo;
    Font* font;
};
struct TextT {
    std::string text;
    double x, y;
    Font* font;
};
struct BarT {
    Col color;
    double x, y, w, h;
};
struct ShitHeadlinesT {
    Col FadeColor;
    struct {
        bool showing;
        HeadBoxT HeadBox;
        TextT Text;
        BarT LeftBarRed, LeftBarWhite;
        Box scissor;
    } lookN;
} ShitHeadlines;
}  // namespace

void initShitHeadlines() {
    auto& lookN = ShitHeadlines.lookN;
    lookN.showing = false;
    lookN.HeadBox = {"LOOK NORTH", rgba(185 / 255.0, 0, 0, 1), 268, 781, 390, 50,
                     gfx::image("images/WhiteLogoTransparent.png"), gfx::font("fonts/ReithSansBd.ttf", 35)};
    lookN.Text = {"Tortured and skinned alive!", 268, 840, gfx::font("fonts/ReithSerifRg.ttf", 110)};
    lookN.LeftBarRed = {rgba(185 / 255.0, 0, 0, 1), 220, 781, 10, 200};
    lookN.LeftBarWhite = {rgba(1, 1, 1, 1), 220, 781, 10, 200};
    lookN.scissor = {258, 840, 1920, 160};

    // the reset at the end of the Lua file
    RemoveShitHeadline();
}

void DrawShitHeadlines() {
    auto& lookN = ShitHeadlines.lookN;
    gfx::setColor(ShitHeadlines.FadeColor);
    gfx::draw(Fader, 0, 0, 0, 1.5, 1.5);

    gfx::setScissor(268, 781, 1920, 50);
    gfx::setColor(lookN.HeadBox.color);
    gfx::rectangle(lookN.HeadBox.x, lookN.HeadBox.y, lookN.HeadBox.font->getWidth(Headline.BBCText.Text) + 150,
                   lookN.HeadBox.h);

    gfx::setColor(1, 1, 1, 1);
    gfx::draw(lookN.HeadBox.logo, lookN.HeadBox.x + 11, lookN.HeadBox.y + 7, 0, 0.048, 0.048);
    gfx::setFont(lookN.HeadBox.font);
    gfx::print(Headline.BBCText.Text, lookN.HeadBox.x + 144, lookN.HeadBox.y);
    gfx::setScissor();

    gfx::setScissor(lookN.scissor.x, lookN.scissor.y, lookN.scissor.w, lookN.scissor.h);
    gfx::setFont(lookN.Text.font);
    gfx::print(lookN.Text.text, lookN.Text.x, lookN.Text.y);
    gfx::setScissor();

    gfx::setColor(lookN.LeftBarWhite.color);
    gfx::rectangle(lookN.LeftBarWhite.x, lookN.LeftBarWhite.y, lookN.LeftBarWhite.w, lookN.LeftBarWhite.h);

    gfx::setColor(lookN.LeftBarRed.color);
    gfx::rectangle(lookN.LeftBarRed.x, lookN.LeftBarRed.y, lookN.LeftBarRed.w, lookN.LeftBarRed.h);
}

void ShowShitHeadlines(const std::string& text) {
    auto& lookN = ShitHeadlines.lookN;
    if (lookN.showing == true) {
        HideShitHeadlines();
        Timer.after(0.7, [text] { ShowShitHeadlines(text); });
        return;
    }
    lookN.Text.text = text;

    lookN.showing = true;
    lookN.HeadBox.y = 831;
    Anim.to(0.7, {{&lookN.HeadBox.y, 781, {}}}).ease("linear");

    lookN.LeftBarRed.h = 0;
    lookN.LeftBarWhite.h = 0;
    Anim.to(0.5, {{&lookN.LeftBarRed.h, 200, {}}}).ease("linear").delay(0.2);
    Anim.to(0.7, {{&lookN.LeftBarWhite.h, 200, {}}}).ease("linear");

    lookN.scissor.h = 0;
    lookN.scissor.y = 890;
    lookN.Text.y = 910;

    Anim.to(0.7, {{&lookN.scissor.h, 200, {}}, {&lookN.scissor.y, 840, {}}}).ease("linear");
    Anim.to(0.7, {{&lookN.Text.y, 840, {}}}).ease("linear");

    Anim.to(1, bb::colorTo(ShitHeadlines.FadeColor, 1, 1, 1, 1));
}

void HideShitHeadlines() {
    ShowTransition();
    Timer.after(0.65, [] { RemoveShitHeadline(); });  // same statements as the Lua closure
}

void RemoveShitHeadline() {
    auto& lookN = ShitHeadlines.lookN;
    lookN.showing = false;
    ShitHeadlines.FadeColor = rgba(1, 1, 1, 0);
    lookN.scissor.h = 0;
    lookN.scissor.y = 890;
    lookN.Text.y = 910;
    lookN.LeftBarRed.h = 0;
    lookN.LeftBarWhite.h = 0;
    lookN.HeadBox.y = 831;
}
