// Headlines.lua
// Headline straps are always one line
#include "viz.hpp"

#include <algorithm>

bool HeadlineShowing = false;

Col HeadlineFadeColor;

// The red BBC NEWS box in front of the headline. Set this to false to leave it out (only the COMING UP box is drawn then).
bool HeadlineBBCBox = true;

// Widest a headline gets before its font shrinks to fit (leaves a right margin of about 250px)
static const double HeadlineMaxWidth = 1400;

HeadlineT Headline;

static bb::TweenRef LeftBarPurpleAnim, LeftBarWhiteAnim;

void initHeadlines() {
    HeadlineShowing = false;
    HeadlineFadeColor = rgba(1, 1, 1, 0.4);
    HeadlineBBCBox = true;

    Headline = HeadlineT();
    Headline.LeftBarPurple = {240, 780, 5, 205, ThemeColor, ""};
    Headline.LeftBarWhite = {240, 780, 5, 205, nullptr, ""};
    Headline.BBCBox = {270, 780, 215, 44, ThemeColor, ""};

    Headline.comingUp = false;

    Headline.comingUpBox = {485, 780, 190, 44, rgba(0.95, 0.95, 0.95, 1), ""};
    Headline.comingUpText = {493, 780, 0, 0, rgba(73 / 255.0, 73 / 255.0, 73 / 255.0, 1), "COMING UP"};

    // Without the BBC NEWS box only the COMING UP box is drawn, flush with the text
    Headline.comingUpOnly = !HeadlineBBCBox;

    Headline.BBCText = {390, 780, 250, 42, rgba(1, 1, 1, 1), "NEWS"};
    Headline.BBCLogo = {280, 787, 0, 0, nullptr, ""};

    Headline.TextXLo = 270;
    Headline.TextYLo = 820;
    Headline.TextLo = "Test";

    // Font the text fits in (null: the full size ReithSerif) and how far it moves down to keep the same baseline
    Headline.font = nullptr;
    Headline.FontYAdj = 0;

    // A headline too wide even at the smallest size is squashed sideways to fit (1 = not squashed)
    Headline.ScaleX = 1;

    // How far the BBC NEWS box, COMING UP box and the top / bottom of the vertical bar move in to follow a smaller text
    Headline.TopAdj = 0;
    Headline.BottomAdj = 0;
}

void HideHeadlineSingle() {
    Anim.to(1.8, bb::colorTo(HeadlineFadeColor, 1, 1, 1, 0));
    HeadlineShowing = false;
    // Move whole logo box up
    Anim.to(.5, {{&Headline.BBCBox.y, 780 - 50, {}}}).ease("quartout");
    Anim.to(.5, {{&Headline.BBCText.y, 780 - 50, {}}}).ease("quartout");
    Anim.to(.5, {{&Headline.BBCLogo.y, 787 - 50, {}}}).ease("quartout");
    Anim.to(.5, {{&Headline.comingUpBox.y, 780 - 50, {}}}).ease("quartout");
    Anim.to(.5, {{&Headline.comingUpText.y, 780 - 50, {}}}).ease("quartout");

    // Make Left Bar Purple and White shrink downwards
    LeftBarPurpleAnim = Anim.to(0.8, {{&Headline.LeftBarPurple.y, 780 + 205, {}}}).ease("quartout");
    LeftBarWhiteAnim = Anim.to(0.8, {{&Headline.LeftBarWhite.y, 780 + 205, {}}}).ease("quartout");

    // Move Text up
    Anim.to(0.8, {{&Headline.TextYLo, 820 - 215, {}}}).ease("quartout").delay(0.05);
}

void ShowHeadlineSingle() {
    // if logo is showing, hide it
    if (TitleLogo.Showing) {
        HideTitleLogo();
        Timer.after(1, [] { ShowHeadlineSingle(); });
        return;
    }

    Anim.to(1.5, bb::colorTo(HeadlineFadeColor, 1, 1, 1, 1));
    HeadlineShowing = true;
    // Clear left bar anim
    if (LeftBarPurpleAnim) {
        LeftBarPurpleAnim.stop();
        LeftBarWhiteAnim.stop();
    }

    // Set Double height for left bars
    Headline.LeftBarWhite.h = 205;
    Headline.LeftBarPurple.h = 205;

    // Move whole logo box up
    Headline.BBCBox.y = 780 + 50;
    Headline.BBCText.y = 780 + 50;
    Headline.BBCLogo.y = 787 + 50;
    Headline.comingUpBox.y = 780 + 50;
    Headline.comingUpText.y = 780 + 50;
    Anim.to(1, {{&Headline.BBCBox.y, 780, {}}}).ease("quartout").delay(0.2);
    Anim.to(1, {{&Headline.BBCText.y, 780, {}}}).ease("quartout").delay(0.2);
    Anim.to(1, {{&Headline.BBCLogo.y, 787, {}}}).ease("quartout").delay(0.2);
    Anim.to(1, {{&Headline.comingUpBox.y, 780, {}}}).ease("quartout").delay(0.2);
    Anim.to(1, {{&Headline.comingUpText.y, 780, {}}}).ease("quartout").delay(0.2);

    // Make Left bar white grow downwards
    Headline.LeftBarWhite.y = 780 - 205;
    Anim.to(1, {{&Headline.LeftBarWhite.y, 780, {}}}).ease("quartout");

    // Make Left Bar Purple grow downwards
    Headline.LeftBarPurple.y = 780 - 205;
    Anim.to(1, {{&Headline.LeftBarPurple.y, 780, {}}}).ease("quartout").delay(0.2);

    // Move Text up
    Headline.TextYLo = 820 + 215;
    Anim.to(1, {{&Headline.TextYLo, 820, {}}}).ease("quartout").delay(0.05);
}

void DrawHeadlineSingle() {
    Headline.comingUpBox.w = ReithSansBold->getWidth(Headline.comingUpText.Text) + 16;
    if (Headline.comingUpOnly != true) {
        Headline.BBCBox.w = 118 + ReithSansBold->getWidth(Headline.BBCText.Text) + 10;
        Headline.comingUpBox.x = Headline.BBCBox.x + Headline.BBCBox.w;
        Headline.comingUpText.x = Headline.comingUpBox.x + 8;
    } else {
        Headline.BBCBox.w = 0;
        Headline.comingUpBox.x = Headline.BBCBox.x + Headline.BBCBox.w;
        Headline.comingUpText.x = Headline.comingUpBox.x + 8;
    }

    // Fader
    gfx::setColor(HeadlineFadeColor);
    gfx::draw(Fader, 0, 0, 0, 1.5, 1.5);
    // A second, lighter pass makes the background behind the headline a little darker
    gfx::setColor(1, 1, 1, (*HeadlineFadeColor)[3] * 0.3);
    gfx::draw(Fader, 0, 0, 0, 1.5, 1.5);

    gfx::setScissor(0, 845, 1920, ReithSerif->getHeight() - 30);
    // Headline Text (1 line, lower)
    gfx::setColor(1, 1, 1, 1);
    gfx::setFont(Headline.font ? Headline.font : ReithSerif);
    gfx::print(Headline.TextLo, Headline.TextXLo, Headline.TextYLo + Headline.FontYAdj, Headline.ScaleX, 1);
    gfx::setScissor();

    double top = Headline.TopAdj, bottom = Headline.BottomAdj;
    // The BBC NEWS / COMING UP boxes and the top of the vertical bar sit 10px higher
    double boxTop = top - 10;

    gfx::setScissor(270, 780 + boxTop, 900, 44);

    if (Headline.comingUpOnly != true) {
        // BBC Box
        gfx::setColor(Headline.BBCBox.col);
        gfx::rectangle(Headline.BBCBox.x, Headline.BBCBox.y + boxTop, Headline.BBCBox.w, Headline.BBCBox.h);

        // BBC Box Text
        gfx::setColor(1, 1, 1, 1);
        if (gillMode == true) {
            gfx::setFont(ReithSansMediumHeadline);
        } else {
            gfx::setFont(ReithSansBold);
        }
        gfx::print(Headline.BBCText.Text, Headline.BBCText.x, Headline.BBCText.y + boxTop);

        // BBC Logo
        gfx::setColor(1, 1, 1, 1);
        if (CustomLogo != nullptr) {
            DrawCustomLogo(Headline.BBCLogo.x, Headline.BBCLogo.y + boxTop, 102.4, 29.3, Headline.BBCBox.col);
        } else if (gillMode == true) {
            gfx::draw(BBCSmallGill, Headline.BBCLogo.x, Headline.BBCLogo.y + boxTop, 0, 0.04, 0.04);
        } else {
            gfx::draw(BBCSmall, Headline.BBCLogo.x, Headline.BBCLogo.y + boxTop, 0, 0.04, 0.04);
        }
    }

    // Coming Up Box
    if (Headline.comingUp) {
        gfx::setColor(Headline.comingUpBox.col);
        gfx::rectangle(Headline.comingUpBox.x, Headline.comingUpBox.y + boxTop, Headline.comingUpBox.w,
                       Headline.comingUpBox.h);
        gfx::setColor(Headline.comingUpText.col);
        gfx::setFont(ReithSansBold);
        gfx::print(Headline.comingUpText.Text, Headline.comingUpText.x, Headline.comingUpText.y + boxTop);
    }
    gfx::setScissor();

    gfx::setScissor(240, 780 + boxTop, 5, 205 - boxTop - bottom);
    // Left Bar White
    gfx::setColor(1, 1, 1, 1);
    gfx::rectangle(Headline.LeftBarWhite.x, Headline.LeftBarWhite.y + boxTop, Headline.LeftBarWhite.w,
                   Headline.LeftBarWhite.h - boxTop - bottom);

    // Left Bar Purple
    gfx::setColor(Headline.LeftBarPurple.col);
    gfx::rectangle(Headline.LeftBarPurple.x, Headline.LeftBarPurple.y + boxTop, Headline.LeftBarPurple.w,
                   Headline.LeftBarPurple.h - boxTop - bottom);
    gfx::setScissor();
}

void HideHeadline() {
    HideHeadlineSingle();
}

void PlayoutShowHeadline(const std::string& text, const std::optional<std::string>& style) {
    HeadlineShow(text, style);
}

void PlayoutNextHeadline(const std::string& text, const std::optional<std::string>& style) {
    ShowTransition();
    HeadlineShow(text, style);
}

// Shrink the headline font until the text fits in HeadlineMaxWidth, and squash what still does not fit at the smallest
// size. Sets the font, how far down it has to be drawn to keep the baseline of the full size font, the sideways scale,
// and how far the top and the bottom of the strap (BBC NEWS box, vertical bar) move in to follow the smaller text.
static void fitHeadline(const std::string& text) {
    Font* font = ReithSerif;
    double width = font->getWidth(text);

    if (width > HeadlineMaxWidth) {
        // The width does not scale exactly with the size: start from the ratio and step down
        int size = std::max(56, static_cast<int>(std::floor(130 * HeadlineMaxWidth / width)));
        font = gfx::font("fonts/ReithSerifRg.ttf", size);
        while (font->getWidth(text) > HeadlineMaxWidth && size > 56) {
            size = size - 1;
            font = gfx::font("fonts/ReithSerifRg.ttf", size);
        }
    }

    double scale = std::min(1.0, HeadlineMaxWidth / font->getWidth(text));
    double top = ReithSerif->getBaseline() - font->getBaseline();
    double bottom = std::max(0.0, (ReithSerif->getHeight() - ReithSerif->getBaseline()) -
                                      (font->getHeight() - font->getBaseline()));

    Headline.font = font;
    Headline.FontYAdj = top;
    Headline.ScaleX = scale;
    Headline.TopAdj = top;
    Headline.BottomAdj = bottom;
}

void HeadlineShow(const std::string& text, const std::optional<std::string>& style) {
    if (HeadlineShowing == true) {
        HideHeadline();
        Timer.after(1, [text, style] { PlayoutShowHeadline(text, style); });
    } else if (LowerThirdFull.LowerThirdShowing == true) {
        HideLowerThirdFull();
        Timer.after(1, [text, style] { PlayoutShowHeadline(text, style); });
    } else if (TitleLogo.Showing == true) {
        HideTitleLogo();
        Timer.after(1, [text, style] { PlayoutShowHeadline(text, style); });
    } else {
        ConfigureHeadlineStyle("clear");

        // Headlines are one line: the "|" that used to split two lines is a space now
        std::string line = text;
        std::replace(line.begin(), line.end(), '|', ' ');
        const char* space = " \t\n\v\f\r";  // Lua %s
        size_t first = line.find_first_not_of(space);
        if (first == std::string::npos) return;
        line = line.substr(first, line.find_last_not_of(space) - first + 1);

        Headline.TextLo = line;
        fitHeadline(line);
        if (style) {
            ConfigureHeadlineStyle(*style);
        } else {
            ConfigureHeadlineStyle("clear");
        }
        ShowHeadlineSingle();
    }
}

void ConfigureHeadlineStyle(const std::string& text) {
    Headline.comingUpOnly = !HeadlineBBCBox;

    Headline.comingUpText.Text = "COMING UP";

    if (text == "clear" || text == "") {
        Headline.comingUp = false;
        return;
    }

    // for w in text:gmatch("%S+")
    const char* space = " \t\n\v\f\r";
    for (size_t i = text.find_first_not_of(space); i != std::string::npos;) {
        size_t end = text.find_first_of(space, i);
        std::string v = text.substr(i, end == std::string::npos ? end : end - i);
        if (v == "ComingUp") Headline.comingUp = true;
        if (v == "InBrief") {
            Headline.comingUp = true;
            Headline.comingUpText.Text = "IN BRIEF";
        }
        if (v == "ComingUpOnly" || v == "NoBBC") Headline.comingUpOnly = true;
        i = text.find_first_not_of(space, end);
    }
}

void HideHeadlineInstant() {
    HeadlineShowing = false;
    HeadlineFadeColor = rgba(0, 0, 0, 0);
    Headline.TextYLo = 820 + 215;
    Headline.BBCBox.y = 650 - 350;
    Headline.BBCText.y = 650 - 350;
    Headline.BBCLogo.y = 657 - 350;
    Headline.comingUpBox.y = 650 - 350;
    Headline.comingUpText.y = 650 - 350;
    Headline.LeftBarWhite.y = 650 - 350;
    Headline.LeftBarPurple.y = 650 - 350;
}
