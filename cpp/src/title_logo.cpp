// TitleLogo.lua
#include "viz.hpp"

TitleLogoT TitleLogo;

ChameleonT Chameleon;

void initTitleLogo() {
    TitleLogo = TitleLogoT();
    TitleLogo.image = newsTitle;
    TitleLogo.c = rgba(1, 1, 1, 0);
    TitleLogo.Showing = false;

    //"legacy": the red boxed BBC NEWS logo, "chameleon": the BBC blocks with the channel name under them
    TitleLogo.Style = "legacy";

    Chameleon = ChameleonT();
    Chameleon.bimg = gfx::image("images/b.png");
    Chameleon.cimg = gfx::image("images/c.png");
    Chameleon.c = rgba(1, 1, 1, 1);
    Chameleon.Showing = false;
    Chameleon.vy = 74;
    Chameleon.by = 74;
    Chameleon.ny = 74;
    Chameleon.newsy = 895;
    Chameleon.newscol = rgba(1, 1, 1, 1);
    Chameleon.newsfont = gfx::font("fonts/ReithSansBd.ttf", 93);

    if (Chameleon.bimg) Chameleon.bimg->setNearest();
    if (Chameleon.cimg) Chameleon.cimg->setNearest();
}

void DrawTitleLogo() {
    gfx::setColor(TitleLogo.c);
    gfx::draw(TitleLogo.image, 287, 780, 0, 0.77, 0.77);

    gfx::setColor(Chameleon.c);
    gfx::draw(Chameleon.bimg, 794, Chameleon.vy, 0, 0.13);
    gfx::draw(Chameleon.bimg, 913, Chameleon.by, 0, 0.13);
    gfx::draw(Chameleon.cimg, 1032, Chameleon.ny, 0, 0.13);

    // The text under the blocks is always "NEWS", or "WORLD NEWS" for a world channel branding,
    // centred where "NEWS" has always been
    std::string lower = Headline.BBCText.Text;
    for (char& ch : lower)
        if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');
    const char* channel = lower.find("world") != std::string::npos ? "WORLD NEWS" : "NEWS";
    gfx::setColor(Chameleon.newscol);
    gfx::setFont(Chameleon.newsfont);
    gfx::print(channel, 832 + (Chameleon.newsfont->getWidth("NEWS") - Chameleon.newsfont->getWidth(channel)) / 2,
               Chameleon.newsy);
}

// style is "chameleon" or anything else for the legacy red boxed logo
void ShowTitleLogo(const std::string& styleArg) {
    // The titles are BBC graphics: not with a custom logo
    if (CustomLogo != nullptr) return;

    const std::string style = styleArg == "chameleon" ? "chameleon" : "legacy";

    if (TitleLogo.Showing && TitleLogo.Style != style) {
        HideTitleLogo();
        Timer.after(1, [style] { ShowTitleLogo(style); });
    } else if (HeadlineShowing) {
        HideHeadline();
        Timer.after(1, [style] { ShowTitleLogo(style); });
    } else if (LowerThirdFull.LowerThirdShowing) {
        HideLowerThirdFull();
        Timer.after(1, [style] { ShowTitleLogo(style); });
    } else {
        TitleLogo.Style = style;
        if (style == "chameleon") {
            ShowChameleon();
        } else {
            Anim.to(0.3, bb::colorTo(TitleLogo.c, 1, 1, 1, 1));
        }
        TitleLogo.Showing = true;
    }
}

void HideTitleLogo() {
    if (TitleLogo.Style == "chameleon") {
        HideChameleon();
    } else {
        Anim.to(0.8, bb::colorTo(TitleLogo.c, 1, 1, 1, 0));
    }
    TitleLogo.Showing = false;
}

void ShowTitleLogoInstant() {
    if (CustomLogo != nullptr) return;

    HideLowerThirdFull();

    TitleLogo.Style = "legacy";
    TitleLogo.c = rgba(1, 1, 1, 1);
    TitleLogo.Showing = true;
}

void HideTitleLogoInstant() {
    TitleLogo.c = rgba(1, 1, 1, 0);
    TitleLogo.Showing = false;
    HideChameleonInstant();
}

void ShowChameleon() {
    Anim.to(0.7, {{&Chameleon.vy, 74, {}}}).ease("cubicout");
    Anim.to(0.7, {{&Chameleon.by, 74, {}}}).delay(0.05).ease("cubicout");
    Anim.to(0.7, {{&Chameleon.ny, 74, {}}}).delay(0.1).ease("cubicout");

    Anim.to(0.7, {{&Chameleon.newsy, 895, {}}}).ease("cubicout");
    Anim.to(0.7, bb::colorTo(Chameleon.newscol, 1, 1, 1, 1));

    Chameleon.Showing = true;
}

void HideChameleon() {
    Anim.to(0.7, {{&Chameleon.vy, -95, {}}}).ease("cubicin");
    Anim.to(0.7, {{&Chameleon.by, -95, {}}}).delay(0.05).ease("cubicin");
    Anim.to(0.7, {{&Chameleon.ny, -95, {}}}).delay(0.1).ease("cubicin");

    Anim.to(0.7, {{&Chameleon.newsy, 920, {}}}).ease("cubicin");
    Anim.to(0.7, bb::colorTo(Chameleon.newscol, 1, 1, 1, 0));

    Chameleon.Showing = false;
}

void HideChameleonInstant() {
    Chameleon.vy = -95;
    Chameleon.by = -95;
    Chameleon.ny = -95;
    Chameleon.newsy = 920;
    Chameleon.newscol = rgba(1, 1, 1, 0);

    Chameleon.Showing = false;
}
