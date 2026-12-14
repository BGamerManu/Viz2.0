// Port of LowerThirdFull.lua: the lower third bar, ticker backdrop, text / breaking straps, presenter name and badges.
#include <cctype>
#include <cstdlib>

#include "viz.hpp"

LowerThirdFullT LowerThirdFull;
bool LowerThirdFullShowing = false;

static LowerThirdFullT& F = LowerThirdFull;

static Font* BBCTextReithSansBold = nullptr;
static Font* BBCTextReithSansMedium = nullptr;

// The Lua table LowerThirdFull.ClearPartScissor. It is replaced by a new table in two places, and tweens still running
// on the old one must not move the new one, so it lives here; LowerThirdFull.ClearPartScissor is not used.
static std::shared_ptr<PartT> ClearPartScissor;

static double yAdjusted = 820;

static TimerHandle OnSub1Timer = 0, OnSub2Timer = 0, OnSub1EndTimer = 0, OnSub2TimerEnd = 0;

static void rollInDouble(const std::string& text, const std::vector<std::string>& subtitles);
static void ShowPresenterNameSolo();
static void HidePresenterNameSolo();
static void ShowLowerThirdTextSolo(const std::string& Title, const std::vector<std::string>& Subtitles,
                                   const std::optional<std::string>& boxText, const Col& boxTcolor, const Col& boxBcolor);
static void HideLowerThirdTextSolo();
static void ShowLowerThirdTextSingle(const std::string& Title, const std::optional<std::string>& boxText,
                                     const Col& boxTcolor, const Col& boxBcolor);
static void HideLowerThirdTextSingle();
static void UpdateSingleText(const std::string& text);
static void UpdateLowerThirdText(const std::string& text, const std::vector<std::string>& subtitles);
static void LoopBetweenSubtitles();
static void ShowLowerThirdBox(const std::string& text, const Col& textColor, const Col& bgColor);
static void HideLowerThirdBox();

// A field of a tween
static bb::Target v(double& field, double to) { return {&field, to, nullptr}; }
static bb::Target scissorTo(double PartT::* field, double to) {
    return {&((*ClearPartScissor).*field), to, ClearPartScissor};
}

// subtitles[i] (1-based), "" when nil
static std::string at(const std::vector<std::string>& t, size_t i) { return i <= t.size() ? t[i - 1] : std::string(); }

static void cancelSubtitleTimers() {
    Timer.cancel(OnSub1Timer);
    Timer.cancel(OnSub2Timer);
    Timer.cancel(OnSub1EndTimer);
    Timer.cancel(OnSub2TimerEnd);
}

static void newClearPartScissor() {
    ClearPartScissor = std::make_shared<PartT>(PartT{0, 1036, 1920, 48, nullptr, ""});
}

void initLowerThirdFull() {
    BBCTextReithSansBold = gfx::font("fonts/ReithSansBd.ttf", 35);
    BBCTextReithSansMedium = gfx::font("fonts/ReithSansMd.ttf", 35);

    F = LowerThirdFullT();

    F.WhitePart = {0, 988, 1920, 98, rgba(254 / 255.0, 251 / 255.0, 254 / 255.0, 0.85), ""};
    F.ClearPart = {0, 940, 1920, 48, rgba(0, 0, 0, 0.8), ""};
    ClearPartScissor = std::make_shared<PartT>(PartT{0, 940, 1920, 48, nullptr, ""});
    F.PresenterNameScissor = {270, 860, 1920, 48 + 32, nullptr, ""};
    F.BBCBox = {277, 940, 255, 48, ThemeColor, ""};
    F.BBCText = {413, 934, 255, 48, rgba(1, 1, 1, 1), "NEWS"};
    F.LowerThirdShowing = true;

    //Breaking box should span the width of the screen and should always be on top of clear part
    F.BreakingBox.col = rgba(184 / 255.0, 0, 0, 1);
    F.BreakingBox.Font1 = gfx::font("fonts/ReithSansBd.ttf", 95);
    F.BreakingBox.Font2 = gfx::font("fonts/ReithSerifMd.ttf", 90);

    F.SingleText.col = rgba(184 / 255.0, 0, 0, 1);
    F.SingleText.Font2 = gfx::font("fonts/ReithSerifMd.ttf", 90);

    //Presenter Name text
    F.PresenterName.col = rgba(1, 1, 1, 1);

    F.PresenterSubtitle.col = rgba(1, 1, 1, 1);
    F.PresenterSubtitle.font = gfx::font("fonts/ReithSansMd.ttf", 40);

    //Ticker
    F.TickerText = {310, 986, rgba(0.2, 0.2, 0.2, 0), " "};
    F.TickerBlock.col = rgba((*ThemeColor)[0], (*ThemeColor)[1], (*ThemeColor)[2], 0);

    F.LowerThirdTitle.col = rgba(1, 1, 1, 1);
    F.LowerThirdSubtitle1 = {290, 1060, rgba(1, 1, 1, 1), " "};
    F.LowerThirdSubtitle2 = {290, 1110, rgba(1, 1, 1, 1), " "};
    F.LowerThirdSubtitleFont = gfx::font("fonts/ReithSansMd.ttf", 40);

    F.ProgramBadge.bcol = rgba(0, 0, 0, 0);
    F.ProgramBadge.tcol = rgba(1, 1, 1, 1);
    F.ProgramBadge.font = gfx::font("fonts/ReithSansMd.ttf", 30);
    F.ProgramBadge.ClearPartCol = rgba(0, 0, 0, 0.8);

    //This one is next to the BBC News Box on the lower third
    F.LowerThirdBox.bCol = rgba(1, 1, 1, 1);
    F.LowerThirdBox.tCol = rgba(60 / 255.0, 60 / 255.0, 60 / 255.0, 1);
    F.LowerThirdBox.font = gfx::font("fonts/ReithSansMd.ttf", 33);

    yAdjusted = 820;
}

//Shrink the 90px strap headline font until the text fits in 1400px.
//Returns the font and baseY moved down by 0.7px per size step, which keeps the smaller text vertically centred.
static std::pair<Font*, double> fitSerif(const std::string& text, double baseY) {
    int size = 90;
    double y = baseY;
    Font* font = gfx::font("fonts/ReithSerifMd.ttf", size);

    while (font->getWidth(text) > 1400 && size > 24) {
        size = size - 1;
        y = y + 0.7;
        font = gfx::font("fonts/ReithSerifMd.ttf", size);
    }

    return {font, y};
}

//Bring a one line headline up from below the strap (text of the single line text strap and of the single line breaking strap)
static void rollInSingle(const std::string& text) {
    auto& single = F.SingleText;
    auto [font, y] = fitSerif(text, 820);

    single.Text2 = text;
    single.Font2 = font;
    single.Text2Y = 0;
    single.yRest = y;
    single.y = y + 120;
    Anim.to(1, {v(single.y, y)}).ease("cubicinout");
}

//Roll the one line headline that is on screen out of the top of the strap
static void rollOutSingle() {
    auto& single = F.SingleText;
    std::string gone = single.Text2;

    single.OldText = gone;
    single.OldFont = single.Font2;
    single.OldY = single.y;
    single.Text2 = "";
    Anim.to(0.8, {v(single.OldY, single.y - 120)}).ease("cubicinout").oncomplete([gone] {
        //A newer update may already have put another headline in this slot
        if (F.SingleText.OldText == gone) F.SingleText.OldText = "";
    });
}

//Roll the title and subtitles out of the top of the strap and park them below it again, ready for the next text
static void rollOutDouble() {
    cancelSubtitleTimers();

    F.OnSubtitle = 1;

    //The title is clipped just below the BBC NEWS / BREAKING boxes while it rolls out
    F.LowerThirdTitleChanging = true;

    auto& title = F.LowerThirdTitle;
    auto& sub1 = F.LowerThirdSubtitle1;
    auto& sub2 = F.LowerThirdSubtitle2;
    Anim.to(0.8, {v(title.y, title.y - 120)}).ease("cubicinout");
    Anim.to(0.8, {v(sub1.y, sub1.y - 120)}).ease("cubicinout");
    Anim.to(0.8, {v(sub2.y, sub2.y - 120)}).ease("cubicinout");

    //Park them once all three are out of sight. A tween of its own does it: the order the three above complete in is not defined,
    //and a late one would put its text back where it ends
    Anim.to(0.85, {}).oncomplete([] {
        F.LowerThirdTitle.y = 980;
        F.LowerThirdSubtitle1.y = 1060;
        F.LowerThirdSubtitle2.y = 1110;
        F.LowerThirdTitleChanging = false;
    });
}

//A strap line is single (no subtitle) or double (title and subtitles)
static bool isSingle(const std::vector<std::string>& subtitles) {
    return subtitles.empty() || subtitles[0] == "" || subtitles[0] == "NOP";
}

//What a strap says, to tell whether the text of the text strap and of the breaking strap is the same
static std::string strapKey(const std::string& text, const std::vector<std::string>& subtitles) {
    if (isSingle(subtitles)) return text;
    return text + "\n" + at(subtitles, 1) + "\n" + at(subtitles, 2);
}

//What the strap that is up is showing: "single" or "double" (text strap or breaking strap), "title" (BREAKING / headline) or nil
static std::string currentLayout() {
    if (F.LowerThirdTitleShowing) return F.SingleText.Showing ? "single" : "double";

    return F.BreakingMode;
}

//Bring the title and subtitles of a two line strap up from below it
static void rollInDouble(const std::string& text, const std::vector<std::string>& subtitles) {
    auto& title = F.LowerThirdTitle;
    auto& sub1 = F.LowerThirdSubtitle1;
    auto& sub2 = F.LowerThirdSubtitle2;

    title.Text = text;
    sub1.Text = at(subtitles, 1);
    sub2.Text = at(subtitles, 2);

    if (subtitles.size() >= 2 && subtitles[1] != "NOP") LoopBetweenSubtitles();

    Anim.to(1, {v(title.y, 980 - 120)}).ease("cubicinout");
    Anim.to(1, {v(sub1.y, 980 - 50)}).ease("cubicinout");
    Anim.to(1, {v(sub2.y, 980)}).ease("cubicinout");
}

//Roll whatever the strap is showing (see currentLayout) out of the top, its replacement comes in from below
static void rollOutContent(const std::string& layout) {
    if (layout == "title") {
        auto& box = F.BreakingBox;
        if (box.Text1Showing) {
            Anim.to(0.8, {v(box.Text1Y, -110)}).ease("cubicinout");
            box.Text1Showing = false;
        } else {
            Anim.to(0.8, {v(box.Text2Y, -110)}).ease("cubicinout");
            box.Text2Showing = false;
        }
    } else if (layout == "single") {
        rollOutSingle();
    } else if (layout == "double") {
        rollOutDouble();
    }
}

static void setScissorTo(const PartT& r) { gfx::setScissor(r.x, r.y, r.w, r.h); }

static void drawName(const std::string& text, double y, double subY) {
    auto& P = F.PresenterName;
    auto& sub = F.PresenterSubtitle;

    //Put text into array by lines
    std::vector<std::string> lines;
    for (size_t pos = 0; pos < text.size();) {
        size_t end = text.find('\n', pos);
        if (end == std::string::npos) end = text.size();
        if (end > pos) lines.push_back(text.substr(pos, end - pos));
        pos = end + 1;
    }
    gfx::setColor(P.col);
    gfx::setFont(PresenterNameFont);
    if (!lines.empty()) gfx::printf(lines[0], P.x, y, P.w, "left");

    //Presenter subtitle
    gfx::setColor(sub.col);
    gfx::setFont(sub.font);
    if (lines.size() >= 2) gfx::printf(lines[1], sub.x, subY, sub.w, "left");
}

static void drawSubtitles() {
    gfx::setColor(F.LowerThirdSubtitle1.col);
    gfx::setFont(F.LowerThirdSubtitleFont);
    gfx::printf(F.LowerThirdSubtitle1.Text, F.LowerThirdSubtitle1.x, F.LowerThirdSubtitle1.y, 1920, "left");

    //Subtitle 2
    gfx::setColor(F.LowerThirdSubtitle2.col);
    gfx::setFont(F.LowerThirdSubtitleFont);
    gfx::printf(F.LowerThirdSubtitle2.Text, F.LowerThirdSubtitle2.x, F.LowerThirdSubtitle2.y, 1920, "left");
}

void DrawLowerThirdFull() {
    F.BBCBox.w = 137 + BBCTextReithSansBold->getWidth(F.BBCText.Text) + 10;

    setScissorTo(*ClearPartScissor);
        gfx::setColor(F.ClearPart.col);
        gfx::rectangle(F.ClearPart.x, F.ClearPart.y, F.ClearPart.w, F.ClearPart.h);

        //Presenter name

        setScissorTo(F.PresenterNameScissor);
            auto& P = F.PresenterName;
            auto& sub = F.PresenterSubtitle;
            drawName(P.Text, P.y, sub.y);
            //The name that is rolling out
            if (P.OldText) drawName(*P.OldText, P.OldY, P.OldSubY);

        //Set scissor for subtitles
        //TO DO
        //Subtitle 1
        gfx::setScissor(290, 940, 1920, 48);
            drawSubtitles();


        //Reset to big scissor
        setScissorTo(*ClearPartScissor);


        gfx::setColor(F.BBCBox.col);
        gfx::rectangle(F.BBCBox.x, F.BBCBox.y, F.BBCBox.w, F.BBCBox.h);

        //Breaking News stuff first
        gfx::setColor(F.BreakingBox.col);
        gfx::rectangle(F.BreakingBox.x, F.BreakingBox.y, F.BreakingBox.w, F.BreakingBox.h);
        gfx::setScissor(0, 736 + 130, 1920, 122);
            gfx::setColor(1, 1, 1, 1);
            gfx::setFont(F.BreakingBox.Font1);
            gfx::print(F.BreakingBox.Text1, F.BreakingBox.x + 286, F.BreakingBox.y + 39 + F.BreakingBox.Text1Y);
            gfx::setFont(F.BreakingBox.Font2);
            gfx::print(F.BreakingBox.Text2, F.BreakingBox.x + 286, F.BreakingBox.y + 39 + F.BreakingBox.Text2Y);
            if (F.BreakingBox.OldText != "") {
                gfx::setFont(F.BreakingBox.OldFont);
                gfx::print(F.BreakingBox.OldText, F.BreakingBox.x + 286, F.BreakingBox.y + 39 + F.BreakingBox.OldY);
            }

            //Draw our own copy of the subtitles
            gfx::setScissor(290, 940, 1920, 48);
                drawSubtitles();
        setScissorTo(*ClearPartScissor);

        gfx::setColor(1, 1, 1, 1);
        if (CustomLogo) {
            DrawCustomLogo(F.BBCBox.x + 13, F.BBCBox.y + 7, 115.2, 33, F.BBCBox.col);
        } else if (gillMode) {
            gfx::draw(BBCSmallGill, F.BBCBox.x + 13, F.BBCBox.y + 7, 0, 0.045, 0.045);
        } else {
            gfx::draw(BBCSmall, F.BBCBox.x + 13, F.BBCBox.y + 7, 0, 0.045, 0.045);
        }

        gfx::setColor(F.BBCText.col);
        if (gillMode) {
            gfx::setFont(BBCTextReithSansMedium);
            gfx::print(F.BBCText.Text, F.BBCText.x, F.BBCText.y + 5);
        } else {
            gfx::setFont(BBCTextReithSansBold);
            gfx::print(F.BBCText.Text, F.BBCText.x, F.BBCText.y + 5);
        }


        //Lower Third Title
        if (F.LowerThirdTitleChanging) {
            gfx::setScissor(0, 50 + F.ClearPart.y, 1920, 70);
        } else if (F.SingleText.OldText != "") {
            //A one line headline is rolling out, keep it from running over the BBC NEWS / BREAKING boxes
            gfx::setScissor(0, 870, 1920, 120);
        } else {
            gfx::setScissor(0, 850, 1920, 140);
        }
            gfx::setColor(F.LowerThirdTitle.col);
            gfx::setFont(PresenterNameFont);
            gfx::printf(F.LowerThirdTitle.Text, F.LowerThirdTitle.x, F.LowerThirdTitle.y + F.LowerThirdTitle.Text1Y, 1920, "left");
            gfx::printf(F.LowerThirdTitle.Text2, F.LowerThirdTitle.x, F.LowerThirdTitle.y + F.LowerThirdTitle.Text2Y, 1920, "left");

            //The one line text is not clipped to the title window, it can come in while a two line text rolls out
            if (F.SingleText.OldText != "") {
                gfx::setScissor(0, 870, 1920, 120);
            } else {
                gfx::setScissor(0, 850, 1920, 140);
            }
            gfx::setFont(F.SingleText.Font2);
            gfx::print(F.SingleText.Text2, F.SingleText.x + 286, F.SingleText.y + 39 + F.SingleText.Text2Y);
            if (F.SingleText.OldText != "") {
                gfx::setFont(F.SingleText.OldFont);
                gfx::print(F.SingleText.OldText, F.SingleText.x + 286, F.SingleText.OldY + 39);
            }
        gfx::setScissor();

    //Lower Third Box
    gfx::setScissor(F.LowerThirdBox.scissorX, F.LowerThirdBox.scissorY + F.BBCBox.y, F.LowerThirdBox.scissorW, F.LowerThirdBox.scissorH);
        gfx::setColor(F.LowerThirdBox.bCol);
        gfx::rectangle(F.BBCBox.x + F.BBCBox.w, F.LowerThirdBox.y + F.BBCBox.y, F.LowerThirdBox.w, F.LowerThirdBox.h);
        gfx::setFont(F.LowerThirdBox.font);
        gfx::setColor(F.LowerThirdBox.tCol);
        gfx::printf(F.LowerThirdBox.Text, F.BBCBox.x + F.BBCBox.w, F.LowerThirdBox.y + 1 + F.BBCBox.y, F.LowerThirdBox.w, "center");
    gfx::setScissor();



    gfx::setColor(F.WhitePart.col);
    gfx::rectangle(F.WhitePart.x, F.WhitePart.y, F.WhitePart.w, F.WhitePart.h);

    //Ticker
    if (F.TickerScissor) {
        gfx::setScissor(280, 995, 1260, 40);
    }
        gfx::setColor(F.TickerText.col);
        if (F.TickerText.Text == "HEADLINES" || F.TickerText.Text == "INTERACTIVE") gfx::setFont(TickerFontBold);
        else gfx::setFont(TickerFont);
        gfx::printf(F.TickerText.Text, F.TickerText.x, F.TickerText.y + 5, 1700 - F.TickerText.x, "left");


        gfx::setColor(F.TickerBlock.col);
        gfx::rectangle(F.TickerBlock.x, F.TickerBlock.y, F.TickerBlock.w, F.TickerBlock.h);

    if (F.TickerScissor) {
        gfx::setScissor();
    }

    gfx::setScissor();

    //Program Badge and Info Badge
    gfx::setScissor(F.ProgramBadge.scissorX, F.ProgramBadge.scissorY, F.ProgramBadge.scissorW, F.ProgramBadge.scissorH);
        gfx::setColor(F.ProgramBadge.ClearPartCol);
        gfx::rectangle(F.ProgramBadge.x, F.ProgramBadge.y + F.ProgramBadge.ClearPartOffset, F.ProgramBadge.w, 48);
        gfx::setColor(F.ProgramBadge.bcol);
        gfx::rectangle(F.ProgramBadge.x, F.ProgramBadge.y + F.ProgramBadge.BoxYOffset, F.ProgramBadge.w, F.ProgramBadge.h);
        gfx::setColor(F.ProgramBadge.tcol);
        gfx::setFont(F.ProgramBadge.font);
        gfx::printf(F.ProgramBadge.Text, F.ProgramBadge.x, F.ProgramBadge.y + 3 + F.ProgramBadge.TextYOffset, F.ProgramBadge.w, "center");
    gfx::setScissor();
}

void HideLowerThirdFull() {
    if (!F.LowerThirdShowing) return;
    double timeAfter = 0.5;
    LowerThirdFullShowing = false;
    StopTicker();

    if (F.BreakingBox.h > 0) {
        HideBreakingLowerThird();
        Timer.after(1, [] { HideLowerThirdFull(); });
        return;
    }

    if (F.ProgramBadgeShowing) {
        HideProgramBadge();
        timeAfter = 0.7;
        Timer.after(0.4, [] { HideLowerThirdClock(); });
    } else {
        HideLowerThirdClock();
    }
    Timer.after(timeAfter, [] {
        if (F.PresenterNameShowing) {
            HidePresenterName();
            Timer.after(0.7, [] { HideLowerThirdFull(); });
            return;
        } else if (F.LowerThirdTitleShowing) {
            HideLowerThirdText();
            Timer.after(0.7, [] { HideLowerThirdFull(); });
            return;
        }


        //Move the White part down
        Anim.to(0.8, {v(F.WhitePart.y, 1080)}).ease("cubicinout");

        //Move the clear part down
        Anim.to(0.8, {v(F.ClearPart.y, 1080)}).ease("cubicinout");

        //Move the clearpart scissor down
        Anim.to(0.8, {scissorTo(&PartT::y, 1036)}).ease("cubicinout");

        //Move the BBC box down
        Anim.to(0.8, {v(F.BBCBox.y, 1080)}).ease("cubicinout");

        //Move the BBC text down
        Anim.to(0.8, {v(F.BBCText.y, 1071)}).ease("cubicinout");

        F.LowerThirdShowing = false;
    });
}

void ShowLowerThirdFull() {
    if (F.LowerThirdShowing) return;

    if (TitleLogo.Showing) {
        HideTitleLogo();
        Timer.after(0.6, [] { ShowLowerThirdFull(); });
        return;
    }

    //If the headline is showing, hide it
    if (HeadlineShowing) {
        HideHeadline();
        Timer.after(1, [] { ShowLowerThirdFull(); });
        return;
    }

    if (F.PresenterNameShowing) {
        ShowTickerOnly();
        return;
    }

    if (F.LowerThirdTitleShowing || F.BreakingMode != "") {
        ShowTickerOnly();
        return;
    }



    LowerThirdFullShowing = true;


    if (F.ProgramBadgeShouldShow) {
        //make sure program badge is in the right place
        F.ProgramBadge.y = 940 + 48;
        F.ProgramBadge.scissorY = 940;
        //(it was just dropped out of sight, whichever badge was in the slot)
        F.ProgramBadgeShowing = false;
        Timer.after(0.9, [] {
            if (F.ProgramBadgeDef)
                ShowProgramBadge(F.ProgramBadgeDef->Text, F.ProgramBadgeDef->tcol, F.ProgramBadgeDef->bcol);
        });
    }

    Timer.after(0.3, [] { ShowLowerThirdClock(); });

    //Move the White part up
    Anim.to(0.8, {v(F.WhitePart.y, 988)}).ease("cubicout");

    //Move the clear part up
    Anim.to(0.8, {v(F.ClearPart.y, 940)}).ease("cubicout");

    //Move the clearpart scissor up
    Anim.to(0.8, {scissorTo(&PartT::y, 940)}).ease("cubicout");

    //Move the BBC box up
    Anim.to(0.8, {v(F.BBCBox.y, 940)}).ease("cubicout");

    //Move the BBC text up
    Anim.to(0.8, {v(F.BBCText.y, 934)}).ease("cubicout");

    Timer.after(0.5, [] {
        TickerI = 0;
        StartTicker();
    });

    F.LowerThirdShowing = true;
}

void ShowTickerOnly() {
    if (F.LowerThirdShowing) return;

    if (TitleLogo.Showing) {
        HideTitleLogo();
        Timer.after(1, [] { ShowLowerThirdFull(); });
        return;
    }

    LowerThirdFullShowing = true;

    Timer.after(0.3, [] { ShowLowerThirdClock(); });

    //Move the White part up
    Anim.to(0.8, {v(F.WhitePart.y, 988)}).ease("cubicout");

    Timer.after(0.5, [] {
        TickerI = 0;
        StartTicker();
    });

    F.LowerThirdShowing = true;
}


void HideTickerOnly() {
    if (!F.LowerThirdShowing) return;

    LowerThirdFullShowing = false;
    StopTicker();
    HideLowerThirdClock();

    Timer.after(0.5, [] {
        if (F.PresenterNameShowing) {
            HidePresenterName();
            Timer.after(0.7, [] { HideLowerThirdFull(); });
            return;
        } else if (F.LowerThirdTitleShowing) {
            HideLowerThirdText();
            Timer.after(0.7, [] { HideLowerThirdFull(); });
            return;
        }

        //Move the White part down
        Anim.to(0.8, {v(F.WhitePart.y, 1080)}).ease("cubicinout");

        F.LowerThirdShowing = false;
    });
}


void HideLowerThirdFullInstant() {
    //Move the White part down
    F.WhitePart.y = 1080;

    //Move the clear part down
    F.ClearPart.y = 1080;

    //Move the clearpart scissor down
    ClearPartScissor->y = 1036;

    //Move the BBC box down
    F.BBCBox.y = 1080;

    //Move the BBC text down
    F.BBCText.y = 1071;

    F.LowerThirdShowing = false;
}


void ShowPresenterName() {
    if (F.PresenterNameShowing) return;

    //If lowerthird is not showing, show presenter name only
    if (!F.LowerThirdShowing) {
        ShowPresenterNameSolo();
        return;
    }

    //If badge is showing fade output its clear part
    if (F.ProgramBadgeShowing) {
        Timer.tween(0.5, bb::colorTo(F.ProgramBadge.ClearPartCol, 0, 0, 0, 0.0));
    }

    //If breaking text is showing, hide it
    if (F.BreakingBox.h > 0) {
        HideBreakingLowerThird();
        Timer.after(0.9, [] { ShowPresenterName(); });
        return;
    }

    //If lower third text is showing, hide it
    if (F.LowerThirdTitleShowing) {
        HideLowerThirdText();
        Timer.after(1.3, [] { ShowPresenterName(); });
        return;
    }



    //If text has one line then
    if (F.PresenterName.Text.find('\n') == std::string::npos) {
        //Set scissor height and y
        F.PresenterNameScissor.y = 860;
        F.PresenterNameScissor.h = 80;

        F.PresenterNameShowing = true;

        F.PresenterName.y = 940;

        //Expand clear part up
        Anim.to(0.8, {v(F.ClearPart.y, 940 - 75), v(F.ClearPart.h, 125)}).ease("cubicout");

        //Expand clear part scissor up
        Anim.to(0.8, {scissorTo(&PartT::y, 940 - 140), scissorTo(&PartT::h, 190)}).ease("cubicout");

        //Move presenter name up
        Anim.to(0.8, {v(F.PresenterName.y, 860)}).ease("cubicout").delay(0.1);
    } else {
        //Set scissor height and y
        F.PresenterNameScissor.y = 760;
        F.PresenterNameScissor.h = 180;

        F.PresenterNameShowing = true;

        F.PresenterName.y = 940;

        //Expand clear part up
        Anim.to(0.8, {v(F.ClearPart.y, 940 - 120), v(F.ClearPart.h, 170)}).ease("cubicout");

        //Expand clear part scissor up
        Anim.to(0.8, {scissorTo(&PartT::y, 940 - 180), scissorTo(&PartT::h, 230)}).ease("cubicout");

        //Move presenter name up
        Anim.to(0.8, {v(F.PresenterName.y, 813)}).ease("cubicout").delay(0.1);

        //Move subtitle up
        Anim.to(1, {v(F.PresenterSubtitle.y, 880)}).ease("cubicout");
    }
}

//Change the name strap that is up, like the text strap does: the old name rolls out of the top, the new one rolls in from below.
//One line to two lines (or back) changes the strap height, so the strap is taken down and put up again.
static TimerHandle presenterSwapTimer = 0;
static int presenterRollId = 0;
void UpdatePresenterName(const std::string& text) {
    auto& P = F.PresenterName;
    auto& sub = F.PresenterSubtitle;
    Timer.cancel(presenterSwapTimer);

    bool two = text.find('\n') != std::string::npos;
    if (two != (P.Text.find('\n') != std::string::npos)) {
        HidePresenterName();
        presenterSwapTimer = Timer.after(1.1, [text] {
            F.PresenterName.Text = text;
            ShowPresenterName();
        });
        return;
    }

    presenterRollId = presenterRollId + 1;
    int id = presenterRollId;
    P.OldText = P.Text;
    P.OldY = P.y;
    P.OldSubY = sub.y;
    Anim.to(0.8, {v(P.OldY, P.y - 120), v(P.OldSubY, sub.y - 120)}).ease("cubicinout").oncomplete([id] {
        if (id == presenterRollId) F.PresenterName.OldText.reset();
    });

    double rest = two ? 813 : 860, subRest = 880;
    P.Text = text;
    P.y = rest + 120;
    sub.y = subRest + 120;
    Anim.to(1, {v(P.y, rest)}).ease("cubicinout");
    if (two) Anim.to(1, {v(sub.y, subRest)}).ease("cubicinout");
}

static void ShowPresenterNameSolo() {
    if (F.PresenterNameShowing) return;

    //Show lowerthird BBC News box
    //Move the BBC box up
    Anim.to(0.8, {v(F.BBCBox.y, 940)}).ease("cubicout");

    //Move the BBC text up
    Anim.to(0.8, {v(F.BBCText.y, 934)}).ease("cubicout");


    //If text has one line then
    if (F.PresenterName.Text.find('\n') == std::string::npos) {
        //Set clearpart scissor height and y
        ClearPartScissor->y = 790;
        ClearPartScissor->h = 198;

        //Set scissor height and y
        F.PresenterNameScissor.y = 860;
        F.PresenterNameScissor.h = 80;

        F.PresenterNameShowing = true;

        F.PresenterName.y = 940;

        //Expand clear part up
        Anim.to(1.1, {v(F.ClearPart.y, 940 - 75), v(F.ClearPart.h, 123)}).ease("cubicout");

        //Move presenter name up
        Anim.to(0.9, {v(F.PresenterName.y, 860)}).ease("cubicout").delay(0.45);
    } else {
        //Set clearpart scissor height and y
        ClearPartScissor->y = 790;
        ClearPartScissor->h = 200;

        Anim.to(0.8, {v(F.PresenterNameScissor.y, 820), v(F.PresenterNameScissor.h, 120)}).ease("cubicout").delay(0.23);


        F.PresenterNameShowing = true;

        F.PresenterName.y = 1080;

        //Expand clear part up
        Anim.to(0.8, {v(F.ClearPart.y, 940 - 120), v(F.ClearPart.h, 168)}).ease("cubicout");



        //Move presenter name up
        Anim.to(0.8, {v(F.PresenterName.y, 813)}).ease("cubicout").delay(0.23);

        //Move subtitle up
        Anim.to(1, {v(F.PresenterSubtitle.y, 880)}).ease("cubicout").delay(0.23);
    }
}

void HidePresenterName() {
    if (!F.PresenterNameShowing) {
        return;
    }

    //If lowerthird is not showing, hide presenter name only
    if (!F.LowerThirdShowing) {
        HidePresenterNameSolo();
        return;
    }



    F.PresenterNameShowing = false;
    //Shrink clear part down
    Anim.to(0.8, {v(F.ClearPart.y, 940), v(F.ClearPart.h, 50)}).ease("cubicinout");

    //Shrink clear part scissor down
    Anim.to(0.8, {scissorTo(&PartT::y, 940), scissorTo(&PartT::h, 50)}).ease("cubicinout");

    //Move presenter name down
    Anim.to(0.8, {v(F.PresenterName.y, 932)}).ease("cubicinout");

    //Move subtitle down
    Anim.to(1, {v(F.PresenterSubtitle.y, 1100)}).ease("cubicinout");
}

static void HidePresenterNameSolo() {
    if (!F.PresenterNameShowing) {
        return;
    }


    //If badge is showing fade in its clear part
    if (F.ProgramBadgeShowing) {
        Timer.tween(0.5, bb::colorTo(F.ProgramBadge.ClearPartCol, 0, 0, 0, 0.8));
    }


    Anim.to(0.6, {v(F.PresenterNameScissor.y, 1000 - 48), v(F.PresenterNameScissor.h, 50)}).ease("cubicinout");

    F.PresenterNameShowing = false;
    //Shrink clear part down
    Anim.to(0.8, {v(F.ClearPart.y, 1080), v(F.ClearPart.h, 50)}).ease("cubicinout").delay(0.03);

    //Move presenter name down
    Anim.to(0.8, {v(F.PresenterName.y, 1059)}).ease("cubicinout");

    //Move subtitle down
    Anim.to(0.7, {v(F.PresenterSubtitle.y, 1100)}).ease("cubicinout");

    //Move the BBC box down
    Anim.to(0.8, {v(F.BBCBox.y, 1080)}).ease("cubicinout");

    //Move the BBC text down
    Anim.to(0.8, {v(F.BBCText.y, 1071)}).ease("cubicinout");

    Timer.after(0.8, [] { newClearPartScissor(); });
}

//The breaking strap turns into the text strap without going down: the red box and the BREAKING tag leave,
//and the text only rolls if it is not the same text (or the same number of lines) as on the breaking strap
static void breakingToText(const std::string& Title, const std::vector<std::string>& Subtitles,
                           const std::optional<std::string>& boxText, const Col& boxTcolor, const Col& boxBcolor) {
    std::string old = F.BreakingMode;
    auto& box = F.BreakingBox;
    bool single = isSingle(Subtitles);
    std::string layout = single ? "single" : "double";
    bool sameText = F.StrapKey == strapKey(Title, Subtitles);

    F.StrapKey = strapKey(Title, Subtitles);
    F.BreakingMode = "";
    F.LowerThirdTitleShowing = true;
    F.SingleText.Showing = single;

    Anim.to(0.8, {v(box.y, 988), v(box.h, 0)}).ease("cubicinout");
    HideLowerThirdBox();
    if (boxText) {
        std::string t = *boxText;
        Timer.after(0.6, [t, boxTcolor, boxBcolor] { ShowLowerThirdBox(t, boxTcolor, boxBcolor); });
    }

    if (old == layout) {
        if (!sameText) {
            if (single) UpdateSingleText(Title);
            else UpdateLowerThirdText(Title, Subtitles);
        }
    } else {
        rollOutContent(old);
        if (single) rollInSingle(Title);
        else rollInDouble(Title, Subtitles);
    }

    //The BREAKING / headline texts are out of sight by now, do not leave them behind
    Timer.after(0.8, [] {
        if (F.BreakingMode != "") return;
        F.BreakingBox.Text1 = "";
        F.BreakingBox.Text2 = "";
        F.BreakingBox.OldText = "";
    });
}

//Show the box next to BBC NEWS 0.8s from now, unless LowerThirdBox.Showing says it is there
static void showBoxLater(const std::optional<std::string>& boxText, const Col& boxTcolor, const Col& boxBcolor) {
    if (boxText) {
        if (!F.LowerThirdBox.Showing) {
            std::string t = *boxText;
            Timer.after(0.8, [t, boxTcolor, boxBcolor] { ShowLowerThirdBox(t, boxTcolor, boxBcolor); });
        }
    }
}

void ShowLowerThirdText(const std::string& Title, const std::vector<std::string>& Subtitles,
                        const std::optional<std::string>& boxText, const Col& boxTcolor, const Col& boxBcolor) {
    //If the breaking strap is showing, it becomes the text strap
    if (F.BreakingMode != "") {
        breakingToText(Title, Subtitles, boxText, boxTcolor, boxBcolor);
        return;
    }

    F.StrapKey = strapKey(Title, Subtitles);

    if (isSingle(Subtitles)) {
        F.SingleText.Showing = true;
        ShowLowerThirdTextSingle(Title, boxText, boxTcolor, boxBcolor);
        return;
    }

    if (!F.LowerThirdShowing) {
        ShowLowerThirdTextSolo(Title, Subtitles, boxText, boxTcolor, boxBcolor);
        return;
    } else if (F.PresenterNameShowing) {
        HidePresenterName();
        Timer.after(0.8, [Title, Subtitles, boxText, boxTcolor, boxBcolor] {
            ShowLowerThirdText(Title, Subtitles, boxText, boxTcolor, boxBcolor);
        });
        return;
    }

    showBoxLater(boxText, boxTcolor, boxBcolor);

    F.LowerThirdTitleShowing = true;

    F.LowerThirdTitle.Text = Title;

    F.LowerThirdSubtitle1.Text = at(Subtitles, 1);
    F.LowerThirdSubtitle2.Text = at(Subtitles, 2);

    F.LowerThirdTitle.y = 980;

    if (Subtitles.size() >= 2 && Subtitles[1] != "") LoopBetweenSubtitles();


    //Move clear part up and heighen it
    Anim.to(1, {v(F.ClearPart.y, 940 - 120), v(F.ClearPart.h, 170)}).ease("cubicinout");
    //And its scissor
    Anim.to(1, {scissorTo(&PartT::y, 940 - 185), scissorTo(&PartT::h, 235)}).ease("cubicinout");

    //Move BBC box up
    Anim.to(1, {v(F.BBCBox.y, 940 - 120)}).ease("cubicinout");

    //Move BBC text up
    Anim.to(1, {v(F.BBCText.y, 934 - 120)}).ease("cubicinout");


    //Move the title up
    Anim.to(1, {v(F.LowerThirdTitle.y, 940 - 80)}).ease("cubicinout").delay(0.02);

    //Move the subtitle 1 up
    Anim.to(1, {v(F.LowerThirdSubtitle1.y, 980 - 50)}).ease("cubicinout").delay(0.04);

    //Move the subtitle 2 up
    Anim.to(1, {v(F.LowerThirdSubtitle2.y, 980)}).ease("cubicinout").delay(0.06);

    if (F.ProgramBadgeShowing) {
        //Move the program badge up
        Anim.to(1, {v(F.ProgramBadge.y, 940 - 120)}).ease("cubicinout");

        //Move program badge scissors up
        Anim.to(1, {v(F.ProgramBadge.scissorY, 940 - 120)}).ease("cubicinout");
    }
}

static void ShowLowerThirdTextSolo(const std::string& Title, const std::vector<std::string>& Subtitles,
                                   const std::optional<std::string>& boxText, const Col& boxTcolor, const Col& boxBcolor) {
    if (Subtitles.empty() || Subtitles[0] == "") {
        F.SingleText.Showing = true;
        ShowLowerThirdTextSingle(Title, boxText, boxTcolor, boxBcolor);
        return;
    }

    if (F.PresenterNameShowing) {
        HidePresenterName();
        Timer.after(0.8, [Title, Subtitles, boxText, boxTcolor, boxBcolor] {
            ShowLowerThirdText(Title, Subtitles, boxText, boxTcolor, boxBcolor);
        });
        return;
    }

    showBoxLater(boxText, boxTcolor, boxBcolor);


    ClearPartScissor->y = 790;
    ClearPartScissor->h = 200;

    //Move BBC box down
    F.BBCBox.y = 990;
    //Move BBC text down
    F.BBCText.y = 984;

    //Move clear part down and shrink it
    F.ClearPart.y = 990;
    F.ClearPart.h = 50;

    F.LowerThirdTitle.y = 1010;


    F.LowerThirdTitleShowing = true;

    F.LowerThirdTitle.Text = Title;

    F.LowerThirdSubtitle1.Text = at(Subtitles, 1);
    F.LowerThirdSubtitle2.Text = at(Subtitles, 2);

    if (Subtitles.size() >= 2 && Subtitles[1] != "") LoopBetweenSubtitles();


    //Move clear part up and heighen it
    Anim.to(1, {v(F.ClearPart.y, 940 - 120), v(F.ClearPart.h, 170)}).ease("cubicinout");

    //Move BBC box up
    Anim.to(1, {v(F.BBCBox.y, 940 - 120)}).ease("cubicinout");

    //Move BBC text up
    Anim.to(1, {v(F.BBCText.y, 934 - 120)}).ease("cubicinout");


    //Move the title up
    Anim.to(1, {v(F.LowerThirdTitle.y, 940 - 80)}).ease("cubicinout").delay(0.02);

    //Move the subtitle 1 up
    Anim.to(1, {v(F.LowerThirdSubtitle1.y, 980 - 50)}).ease("cubicinout").delay(0.04);

    //Move the subtitle 2 up
    Anim.to(1, {v(F.LowerThirdSubtitle2.y, 980)}).ease("cubicinout").delay(0.06);

    if (F.ProgramBadgeShowing) {
        //Move the program badge up
        Anim.to(1, {v(F.ProgramBadge.y, 940 - 120)}).ease("cubicinout");

        //Move program badge scissors up
        Anim.to(1, {v(F.ProgramBadge.scissorY, 940 - 120)}).ease("cubicinout");
    }
}


// (defined twice in the Lua file, identically apart from nothing that runs)
static void HideLowerThirdTextSolo() {
    if (F.SingleText.Showing) {
        F.SingleText.Showing = false;
        HideLowerThirdTextSingle();
        return;
    }


    F.LowerThirdTitleShowing = false;

    cancelSubtitleTimers();

    F.OnSubtitle = 1;


    if (F.LowerThirdBoxShowing) {
        HideLowerThirdBox();
        Timer.after(0.5, [] { HideLowerThirdText(); });
        return;
    }

    //Move clear part down and shrink it
    Anim.to(0.8, {v(F.ClearPart.y, 990), v(F.ClearPart.h, 50)}).ease("cubicinout");
    //And its scissor
    Anim.to(0.8, {scissorTo(&PartT::y, 940), scissorTo(&PartT::h, 50)}).ease("cubicinout");

    //Move BBC box down
    Anim.to(0.8, {v(F.BBCBox.y, 990)}).ease("cubicinout");

    //Move BBC text down
    Anim.to(0.8, {v(F.BBCText.y, 984)}).ease("cubicinout");

    //Move the title down
    Anim.to(0.8, {v(F.LowerThirdTitle.y, 1010)}).ease("cubicinout");

    //Move the subtitle 1 down
    Anim.to(0.8, {v(F.LowerThirdSubtitle1.y, 1060)}).ease("cubicinout");

    //Move the subtitle 2 down
    Anim.to(0.8, {v(F.LowerThirdSubtitle2.y, 1110)}).ease("cubicinout");

    Timer.after(0.8, [] {
        F.LowerThirdTitle.Text = "";

        newClearPartScissor();

        //Move the White part down
        F.WhitePart.y = 1080;

        //Move the clear part down
        F.ClearPart.y = 1080;

        //Move the clearpart scissor down
        ClearPartScissor->y = 1036;

        //Move the BBC box down
        F.BBCBox.y = 1080;

        //Move the BBC text down
        F.BBCText.y = 1071;
    });

    if (F.ProgramBadgeShowing) {
        //Move the program badge down
        Anim.to(0.8, {v(F.ProgramBadge.y, 940)}).ease("cubicinout");

        //Move program badge scissors down
        Anim.to(0.8, {v(F.ProgramBadge.scissorY, 940)}).ease("cubicinout");
    }
}


static void ShowLowerThirdTextSingle(const std::string& Title, const std::optional<std::string>& boxText,
                                     const Col& boxTcolor, const Col& boxBcolor) {
    if (F.PresenterNameShowing) {
        HidePresenterName();
        Timer.after(0.85, [Title, boxText, boxTcolor, boxBcolor] {
            ShowLowerThirdTextSingle(Title, boxText, boxTcolor, boxBcolor);
        });
        return;
    }

    showBoxLater(boxText, boxTcolor, boxBcolor);

    F.LowerThirdTitleShowing = true;

    //Without the white ticker the strap comes up on its own, the same way the two line text strap does
    if (!F.LowerThirdShowing) {
        ClearPartScissor->y = 790;
        ClearPartScissor->h = 200;

        F.BBCBox.y = 990;
        F.BBCText.y = 984;
        F.ClearPart.y = 990;
        F.ClearPart.h = 50;
    }

    //Move clear part up and heighen it
    Anim.to(1, {v(F.ClearPart.y, 940 - 120), v(F.ClearPart.h, 170)}).ease("cubicinout");
    //And its scissor
    Anim.to(1, {scissorTo(&PartT::y, 940 - 185), scissorTo(&PartT::h, 235)}).ease("cubicinout");

    //Move BBC box up
    Anim.to(1, {v(F.BBCBox.y, 940 - 120)}).ease("cubicinout");

    //Move BBC text up
    Anim.to(1, {v(F.BBCText.y, 934 - 120)}).ease("cubicinout");


    //Move the title up
    rollInSingle(Title);

    if (F.ProgramBadgeShowing) {
        //Move the program badge up
        Anim.to(1, {v(F.ProgramBadge.y, 940 - 120)}).ease("cubicinout");

        //Move program badge scissors up
        Anim.to(1, {v(F.ProgramBadge.scissorY, 940 - 120)}).ease("cubicinout");
    }
}


static void HideLowerThirdTextSingle() {
    F.LowerThirdTitleShowing = false;

    cancelSubtitleTimers();

    F.OnSubtitle = 1;


    if (F.LowerThirdBoxShowing) {
        HideLowerThirdBox();
        Timer.after(0.5, [] { HideLowerThirdTextSingle(); });
        return;
    }

    //With the white ticker down the strap sinks out of sight (the scissor hides it below 990), otherwise it settles above the ticker
    double restY = !F.LowerThirdShowing ? 990 : 940;

    //Move clear part down and shrink it
    Anim.to(0.8, {v(F.ClearPart.y, restY), v(F.ClearPart.h, 50)}).ease("cubicinout");
    //And its scissor
    Anim.to(0.8, {scissorTo(&PartT::y, 940), scissorTo(&PartT::h, 50)}).ease("cubicinout");

    //Move BBC box down
    Anim.to(0.8, {v(F.BBCBox.y, restY)}).ease("cubicinout");

    //Move BBC text down
    Anim.to(0.8, {v(F.BBCText.y, restY - 6)}).ease("cubicinout");

    //Move the title down
    Anim.to(0.8, {v(F.SingleText.y, F.SingleText.yRest + 120)}).ease("cubicinout");

    Timer.after(0.8, [] { F.SingleText.Text2 = ""; });

    if (F.ProgramBadgeShowing) {
        //Move the program badge down
        Anim.to(0.8, {v(F.ProgramBadge.y, 940)}).ease("cubicinout");

        //Move program badge scissors down
        Anim.to(0.8, {v(F.ProgramBadge.scissorY, 940)}).ease("cubicinout");
    }
}

//Change the headline of a one line strap while it stays up: the old one rolls out of the top as the new one rolls in
static void UpdateSingleText(const std::string& text) {
    rollOutSingle();
    rollInSingle(text);
}

//Change the text of the text strap that is up. From one line to two lines (or back) the strap stays where it is.
void UpdateTextStrap(const std::string& text, const std::vector<std::string>& subtitles) {
    bool single = isSingle(subtitles);
    bool wasSingle = F.SingleText.Showing;

    F.StrapKey = strapKey(text, subtitles);
    F.SingleText.Showing = single;

    if (single && wasSingle) {
        UpdateSingleText(text);
    } else if (!single && !wasSingle) {
        UpdateLowerThirdText(text, subtitles);
    } else if (single) {
        rollOutDouble();
        rollInSingle(text);
    } else {
        rollOutSingle();
        rollInDouble(text, subtitles);
    }
}

static void UpdateLowerThirdText(const std::string& text, const std::vector<std::string>& subtitles) {
    cancelSubtitleTimers();

    auto& sub1 = F.LowerThirdSubtitle1;
    auto& sub2 = F.LowerThirdSubtitle2;

    if (subtitles.size() < 2 || subtitles[1] == "NOP") {
        if (F.OnSubtitle == 1) {
            sub2.y = 980 + 20;
            F.OnSubtitle = 2;
            sub2.Text = at(subtitles, 1);
            Anim.to(1, {v(sub1.y, 930 - 55)}).ease("cubicinout");
            Anim.to(1, {v(sub2.y, 960 - 30)}).ease("cubicinout").oncomplete([] { F.LowerThirdSubtitle1.Text = ""; });
        } else if (F.OnSubtitle == 2) {
            sub1.y = 980 + 20;
            F.OnSubtitle = 1;
            sub1.Text = at(subtitles, 1);
            Anim.to(1, {v(sub1.y, 980 - 50)}).ease("cubicinout");
            Anim.to(1, {v(sub2.y, 980 - 105)}).ease("cubicinout").oncomplete([] { F.LowerThirdSubtitle2.Text = ""; });
        }
    } else {
        std::string second = subtitles[1];
        if (F.OnSubtitle == 1) {
            //If we're currently showing Subtitle 1, then update subtitle 2 and move it up
            F.OnSubtitle = 2;
            sub2.Text = at(subtitles, 1);
            Anim.to(1, {v(sub1.y, 930 - 55)}).ease("cubicinout");
            Anim.to(1, {v(sub2.y, 960 - 30)}).ease("cubicinout");

            F.OnSubtitle = 2;
            OnSub1EndTimer = Timer.after(1, [second] {
                //Move subtitle 1 to the bottom
                F.LowerThirdSubtitle1.Text = second;
                F.LowerThirdSubtitle1.y = 980 + 20;
                LoopBetweenSubtitles();
            });
        } else if (F.OnSubtitle == 2) {
            F.OnSubtitle = 1;
            sub1.Text = at(subtitles, 1);
            Anim.to(1, {v(sub1.y, 980 - 50)}).ease("cubicinout");
            Anim.to(1, {v(sub2.y, 980 - 105)}).ease("cubicinout");

            F.OnSubtitle = 1;
            OnSub2TimerEnd = Timer.after(1, [second] {
                //Move subtitle 2 to the bottom
                F.LowerThirdSubtitle2.Text = second;
                F.LowerThirdSubtitle2.y = 980 + 20;
                LoopBetweenSubtitles();
            });
        }
    }


    //Update the text
    F.LowerThirdTitle.Text2Y = 60;
    F.LowerThirdTitle.Text2 = text;
    F.LowerThirdTitleChanging = true;
    Anim.to(0.6, {v(F.LowerThirdTitle.Text1Y, -80)});
    Anim.to(0.8, {v(F.LowerThirdTitle.Text2Y, 0)});
    Timer.after(0.8, [text] {
        F.LowerThirdTitleChanging = false;
        F.LowerThirdTitle.Text = text;
        F.LowerThirdTitle.Text2 = "";
        F.LowerThirdTitle.Text1Y = 0;
        F.LowerThirdTitle.Text2Y = -90;
    });
}


static void LoopBetweenSubtitles() {
    if (F.OnSubtitle == 1) {
        OnSub1Timer = Timer.after(7, [] {
            //Move subtitle 1 up
            Anim.to(1, {v(F.LowerThirdSubtitle1.y, 930 - 55)}).ease("cubicinout");

            //Move subtitle 2 up
            Anim.to(1, {v(F.LowerThirdSubtitle2.y, 960 - 30)}).ease("cubicinout");

            F.OnSubtitle = 2;
            OnSub1EndTimer = Timer.after(1, [] {
                //Move subtitle 1 to the bottom
                F.LowerThirdSubtitle1.y = 980 + 20;
                LoopBetweenSubtitles();
            });
        });
    }

    if (F.OnSubtitle == 2) {
        OnSub2Timer = Timer.after(7, [] {
            //Move subtitle 1 down
            Anim.to(1, {v(F.LowerThirdSubtitle1.y, 980 - 50)}).ease("cubicinout");

            //Move subtitle 2 up
            Anim.to(1, {v(F.LowerThirdSubtitle2.y, 980 - 105)}).ease("cubicinout");

            F.OnSubtitle = 1;
            OnSub2TimerEnd = Timer.after(1, [] {
                //Move subtitle 2 to the bottom
                F.LowerThirdSubtitle2.y = 980 + 20;
                LoopBetweenSubtitles();
            });
        });
    }
}

void HideLowerThirdText() {
    if (!F.LowerThirdShowing) {
        HideLowerThirdTextSolo();
        return;
    }

    if (F.SingleText.Showing) {
        F.SingleText.Showing = false;
        HideLowerThirdTextSingle();
        return;
    }



    F.LowerThirdTitleShowing = false;

    cancelSubtitleTimers();

    F.OnSubtitle = 1;


    if (F.LowerThirdBoxShowing) {
        HideLowerThirdBox();
        Timer.after(0.5, [] { HideLowerThirdText(); });
        return;
    }

    //Move clear part down and shrink it
    Anim.to(0.8, {v(F.ClearPart.y, 940), v(F.ClearPart.h, 50)}).ease("cubicinout");
    //And its scissor
    Anim.to(0.8, {scissorTo(&PartT::y, 940), scissorTo(&PartT::h, 50)}).ease("cubicinout");

    //Move BBC box down
    Anim.to(0.8, {v(F.BBCBox.y, 940)}).ease("cubicinout");

    //Move BBC text down
    Anim.to(0.8, {v(F.BBCText.y, 934)}).ease("cubicinout");

    //Move the title down
    Anim.to(0.8, {v(F.LowerThirdTitle.y, 980)}).ease("cubicinout");

    //Move the subtitle 1 down
    Anim.to(0.8, {v(F.LowerThirdSubtitle1.y, 1060)}).ease("cubicinout");

    //Move the subtitle 2 down
    Anim.to(0.8, {v(F.LowerThirdSubtitle2.y, 1110)}).ease("cubicinout");

    Timer.after(0.8, [] { F.LowerThirdTitle.Text = ""; });

    if (F.ProgramBadgeShowing) {
        //Move the program badge down
        Anim.to(0.8, {v(F.ProgramBadge.y, 940)}).ease("cubicinout");

        //Move program badge scissors down
        Anim.to(0.8, {v(F.ProgramBadge.scissorY, 940)}).ease("cubicinout");
    }
}

//Change the headline of the BREAKING strap while it stays up, whichever layout it is showing
static void UpdateBreakingTitle(const std::string& text) {
    auto& box = F.BreakingBox;
    Font* font;
    std::tie(font, yAdjusted) = fitSerif(text, 0);

    if (F.BreakingMode == "title") {
        if (box.Text1Showing) {
            //BREAKING is on screen, the new headline just waits below it for the next scroll
            box.Text2 = text;
            box.Font2 = font;
            box.Text2Y = 110 + yAdjusted;
            box.HasHeadline = text != "";
        } else if (text == "") {
            //No headline any more: it rolls out and BREAKING comes back
            box.HasHeadline = false;
            AdvanceBreakingTitle();
        } else {
            //The headline is on screen: it rolls out of the top as the new one rolls in from below
            box.HasHeadline = true;
            std::string gone = box.Text2;
            box.OldText = gone;
            box.OldFont = box.Font2;
            box.OldY = box.Text2Y;
            Anim.to(0.8, {v(box.OldY, -110)}).ease("cubicout").oncomplete([gone] {
                //A newer update may already have put another headline in this slot
                if (F.BreakingBox.OldText == gone) F.BreakingBox.OldText = "";
            });

            box.Text2 = text;
            box.Font2 = font;
            box.Text2Y = 110 + yAdjusted;
            Anim.to(0.8, {v(box.Text2Y, yAdjusted)}).ease("cubicout");
        }
        return;
    }

    //A text layout is on the strap: roll it out, take the box (BREAKING or the text strap's) down and bring the big BREAKING in
    rollOutContent(currentLayout());
    HideLowerThirdBox();

    //The text strap turns into the breaking strap: the red box comes up over it
    if (F.LowerThirdTitleShowing) {
        F.LowerThirdTitleShowing = false;
        F.SingleText.Showing = false;
        Anim.to(1, {v(box.y, 940 - 120), v(box.h, 170)}).ease("cubicout");
    }

    F.BreakingMode = "title";
    box.Text1 = "BREAKING";
    box.Text1Y = 110;
    box.Text1Showing = true;
    box.Text2 = text;
    box.Font2 = font;
    box.Text2Y = 110 + yAdjusted;
    box.Text2Showing = false;
    box.HasHeadline = text != "";
    Anim.to(0.8, {v(box.Text1Y, 0)}).ease("cubicout");
}

void ShowBreakingTitle(const std::string& text) {
    //The strap is already up (breaking or text strap): change it in place instead of lowering and raising it
    if (F.BreakingMode != "" || F.LowerThirdTitleShowing) {
        UpdateBreakingTitle(text);
        return;
    }

    //Hide program badge if showing
    if (F.ProgramBadgeShowing) {
        HideProgramBadge();
    }

    //Hide presenter name if showing
    if (F.PresenterNameShowing) {
        HidePresenterName();
        Timer.after(0.2, [text] { ShowBreakingTitle(text); });
        return;
    }

    //Adjust font size dynamically
    std::tie(F.BreakingBox.Font2, yAdjusted) = fitSerif(text, 0);

    Timer.after(0.8, [text] {
        //Expand the breaking part up

        F.BreakingMode = "title";
        F.BreakingBox.HasHeadline = text != "";
        F.BreakingBox.OldText = "";
        F.BreakingBox.Text1Y = 0;
        F.LowerThirdTitle.Text = "";
        F.BreakingBox.Text1 = "BREAKING";
        F.BreakingBox.Text1Showing = true;
        F.BreakingBox.Text2 = text;
        F.BreakingBox.Text2Y = 110 + yAdjusted;

        //Move clear part up and heighen it
        Anim.to(1, {v(F.ClearPart.y, 940 - 120), v(F.ClearPart.h, 170)}).ease("cubicout");
        Anim.to(1, {v(F.BreakingBox.y, 940 - 120), v(F.BreakingBox.h, 170)}).ease("cubicout");
        //And its scissor
        Anim.to(1, {scissorTo(&PartT::y, 940 - 185), scissorTo(&PartT::h, 235)}).ease("cubicout");

        //Move BBC box up
        Anim.to(1, {v(F.BBCBox.y, 940 - 120)}).ease("cubicout");

        //Move BBC text up
        Anim.to(1, {v(F.BBCText.y, 934 - 120)}).ease("cubicout");

        if (F.ProgramBadgeShowing) {
            //Move the program badge up
            Anim.to(1, {v(F.ProgramBadge.y, 940 - 120)}).ease("cubicout");

            //Move program badge scissors up
            Anim.to(1, {v(F.ProgramBadge.scissorY, 940 - 120)}).ease("cubicout");
        }
    });
}

void AdvanceBreakingTitle() {
    //Only the BREAKING / headline layout has something to scroll between, and only with a headline
    if (F.BreakingMode != "title") return;
    if (F.BreakingBox.Text1Showing && !F.BreakingBox.HasHeadline) return;

    //Change offsetts
    if (F.BreakingBox.Text1Showing) {
        F.BreakingBox.Text2Y = 110 + yAdjusted;

        Anim.to(0.8, {v(F.BreakingBox.Text1Y, -110)}).ease("cubicout");
        Anim.to(0.8, {v(F.BreakingBox.Text2Y, yAdjusted)}).ease("cubicout");
        F.BreakingBox.Text1Showing = false;
        F.BreakingBox.Text2Showing = true;
    } else {
        F.BreakingBox.Text1Y = 110;

        Anim.to(0.8, {v(F.BreakingBox.Text1Y, 0)}).ease("cubicout");
        Anim.to(0.8, {v(F.BreakingBox.Text2Y, -110)}).ease("cubicout");
        F.BreakingBox.Text1Showing = true;
        F.BreakingBox.Text2Showing = false;
    }
}

static void flashBoxText(double delay, double a) {
    Timer.after(delay, [a] { Anim.to(0.2, bb::colorTo(F.LowerThirdBox.tCol, BreakingCol(a))).ease("cubicinout"); });
}

void ShowBreakingLowerThird(const std::string& text, const std::vector<std::string>& subtitles) {
    //No subtitle means a one line strap
    bool single = isSingle(subtitles);
    std::string layout = single ? "single" : "double";
    std::string mode = F.BreakingMode;

    //The strap is already up with this layout: change its text in place instead of lowering and raising it
    if (mode == layout) {
        F.StrapKey = strapKey(text, subtitles);
        if (single) UpdateSingleText(text);
        else UpdateLowerThirdText(text, subtitles);
        return;
    }

    //if the presenter name is showing, hide it
    if (F.PresenterNameShowing) {
        HidePresenterName();
        Timer.after(0.8, [text, subtitles] { ShowBreakingLowerThird(text, subtitles); });
        return;
    }

    //The text strap is up: it turns into the breaking strap in place. Its text stays if it is the same text.
    bool fromText = F.LowerThirdTitleShowing;
    bool textInPlace = fromText && currentLayout() == layout;
    bool sameText = F.StrapKey == strapKey(text, subtitles);
    F.StrapKey = strapKey(text, subtitles);

    //Whatever the strap is showing now (headline, one line or two line text) rolls out of the top
    if (!textInPlace) rollOutContent(currentLayout());

    //The BREAKING box only comes up (and flashes) if it is not up already, e.g. when going from one line to two lines.
    //The box of a text strap makes way for it.
    bool boxUp = F.LowerThirdBoxShowing && !fromText;
    double boxDelay = 0.3;
    if (fromText && F.LowerThirdBoxShowing) {
        HideLowerThirdBox();
        boxDelay = 0.6;
    }

    //The text waits for the strap and box to come up, with both up already it only waits for the old text to get going
    double textDelay = boxUp ? 0.25 : 0.5;

    //If the breaking part was not showig, show it
    if (F.BreakingBox.h == 0) {

        F.BreakingBox.Text1 = "";
        F.BreakingBox.Text2 = "";

        if (fromText) {
            //The strap is up already, only the red box comes up over it
            Anim.to(1, {v(F.BreakingBox.y, 940 - 120), v(F.BreakingBox.h, 170)}).ease("cubicout");
        } else {
            //Move clear part up and heighen it
            Anim.to(1, {v(F.ClearPart.y, 940 - 120), v(F.ClearPart.h, 170)}).ease("cubicout");
            Anim.to(1, {v(F.BreakingBox.y, 940 - 120), v(F.BreakingBox.h, 170)}).ease("cubicout");
            //And its scissor
            Anim.to(1, {scissorTo(&PartT::y, 940 - 185), scissorTo(&PartT::h, 235)}).ease("cubicout");

            //Move BBC box up
            Anim.to(1, {v(F.BBCBox.y, 940 - 120)}).ease("cubicout");

            //Move BBC text up
            Anim.to(1, {v(F.BBCText.y, 934 - 120)}).ease("cubicout");

            if (F.ProgramBadgeShowing) {
                //Move the program badge up
                Anim.to(1, {v(F.ProgramBadge.y, 940 - 120)}).ease("cubicout");

                //Move program badge scissors up
                Anim.to(1, {v(F.ProgramBadge.scissorY, 940 - 120)}).ease("cubicout");
            }
        }
    }

    F.BreakingMode = layout;
    F.LowerThirdTitleShowing = false;
    F.SingleText.Showing = false;

    if (!boxUp) {
        Timer.after(boxDelay, [] { ShowLowerThirdBox("BREAKING", BreakingCol(1), rgba(1, 1, 1, 1)); });
    }
    Timer.after(textDelay, [boxUp, textInPlace, sameText, single, text, subtitles] {
        if (!boxUp) {
            //Flash LowerThirdBox's text color
            flashBoxText(0, 1);
            flashBoxText(0.2, 0);
            flashBoxText(0.4, 1);
            flashBoxText(0.6, 0);
            flashBoxText(0.8, 1);
            flashBoxText(1, 0);
            flashBoxText(1.2, 1);
        }

        if (textInPlace) {
            //Same number of lines as the text strap had: only a different text has to change
            if (!sameText) {
                if (single) UpdateSingleText(text);
                else UpdateLowerThirdText(text, subtitles);
            }
        } else if (single) {
            rollInSingle(text);
        } else {
            rollInDouble(text, subtitles);
        }
    });
}

void HideBreakingLowerThird() {
    double delay = 0.2;
    std::string mode = F.BreakingMode;
    F.BreakingMode = "";

    if (F.BreakingBox.Text1Showing) {
        Anim.to(0.8, {v(F.BreakingBox.Text1Y, -100)}).ease("cubicinout");
        F.BreakingBox.Text1Showing = false;
        delay = 0.8;
    } else if (F.BreakingBox.Text2Showing) {
        Anim.to(0.8, {v(F.BreakingBox.Text2Y, -100)}).ease("cubicinout");
        F.BreakingBox.Text2Showing = false;
        delay = 0.8;
    }

    F.LowerThirdTitleShowing = false;

    cancelSubtitleTimers();

    F.OnSubtitle = 1;

    HideLowerThirdBox();

    Timer.after(delay, [] {
        F.LowerThirdTitleShowing = false;
        F.BreakingBox.Text1 = "";
        F.BreakingBox.Text2 = "";
        F.BreakingBox.OldText = "";

        //Move the text down
        Anim.to(0.8, {v(F.LowerThirdTitle.y, 980)}).ease("cubicinout");

        //Move the subtitle 1 down
        Anim.to(0.8, {v(F.LowerThirdSubtitle1.y, 980 + 70)}).ease("cubicinout");

        //Move the subtitle 2 down
        Anim.to(0.8, {v(F.LowerThirdSubtitle2.y, 980 + 140)}).ease("cubicinout");
    });

    //Move the one line text down
    if (mode == "single") {
        F.SingleText.OldText = "";
        Anim.to(0.8, {v(F.SingleText.y, F.SingleText.yRest + 120)}).ease("cubicinout").delay(delay).oncomplete([] {
            F.SingleText.Text2 = "";
        });
    }

    //With the white ticker down the strap sinks out of sight (the scissor hides it below 990), otherwise it settles above the ticker
    double restY = !F.LowerThirdShowing ? 990 : 940;

    //Move clear part down and shrink it
    Anim.to(0.8, {v(F.ClearPart.y, restY), v(F.ClearPart.h, 50)}).ease("cubicinout").delay(delay);
    Anim.to(0.8, {v(F.BreakingBox.y, 988), v(F.BreakingBox.h, 0)}).ease("cubicinout").delay(delay);
    //And its scissor
    Anim.to(0.8, {scissorTo(&PartT::y, 940), scissorTo(&PartT::h, 50)}).ease("cubicinout").delay(delay);

    //Move BBC box down
    Anim.to(0.8, {v(F.BBCBox.y, restY)}).ease("cubicinout").delay(delay);

    //Move BBC text down
    Anim.to(0.8, {v(F.BBCText.y, restY - 6)}).ease("cubicinout").delay(delay);

    if (F.ProgramBadgeShowing) {
        //The badge went up with the strap, it comes back down with it
        Anim.to(0.8, {v(F.ProgramBadge.y, 940)}).ease("cubicinout").delay(delay);
        Anim.to(0.8, {v(F.ProgramBadge.scissorY, 940)}).ease("cubicinout").delay(delay);
    } else if (F.ProgramBadgeShouldShow) {
        //The BREAKING headline took the badge off screen, bring it back
        Timer.after(1.5, [] {
            if (F.ProgramBadgeDef)
                ShowProgramBadge(F.ProgramBadgeDef->Text, F.ProgramBadgeDef->tcol, F.ProgramBadgeDef->bcol);
        });
    }
}

//Row the badges sit in: the bottom row of the bar, or the top row of the strap while a text or breaking strap is up
static double badgeRestY() {
    if (F.LowerThirdTitleShowing || F.BreakingMode != "") {
        return 940 - 120;
    }

    return 940;
}

//Bring the badge up from below its row. Its clip window has to be on that row too, or it is not drawn.
static void badgeIn() {
    auto& badge = F.ProgramBadge;
    double rest = badgeRestY();

    badge.scissorY = rest;
    badge.y = rest + 48;
    Anim.to(0.5, {v(badge.y, rest), v(badge.scissorY, rest)}).ease("cubicout");
}

//Take the badge out of the top of its clip window
static bb::TweenRef badgeOut() {
    auto& badge = F.ProgramBadge;

    bb::TweenRef t = Anim.to(0.5, {v(badge.y, badge.scissorY - 48)});
    t.ease("cubicin");
    return t;
}

//The black behind a text only badge is not needed when a bar or a strap is already black there
static Col badgeBackdrop() {
    if (F.PresenterNameShowing || LowerThirdFullShowing || F.LowerThirdTitleShowing || F.BreakingMode != "") {
        return rgba(0, 0, 0, 0);
    }

    return rgba(0, 0, 0, 0.8);
}

//Program badge X must be aligned to the right of the screen 100px from the edge
static void alignBadge() {
    double TextWidth = F.ProgramBadge.font->getWidth(F.ProgramBadge.Text);
    F.ProgramBadge.w = TextWidth + 20;
    F.ProgramBadge.x = 1920 - 295 - TextWidth;
}

void ShowProgramBadge(const std::string& textArg, const Col& tcolorArg, const Col& bcolorArg) {
    // the arguments may be the fields overwritten here
    std::string text = textArg;
    Col tcolor = tcolorArg, bcolor = bcolorArg;

    F.ProgramBadgeShouldShow = true;
    F.ProgramBadgeDef = BadgeDefT{text, tcolor, bcolor};

    if (F.ProgramBadgeShowing) {
        HideProgramBadge();
        Timer.after(0.7, [text, tcolor, bcolor] { ShowProgramBadge(text, tcolor, bcolor); });
        return;
    }

    F.ProgramBadgeShowing = true;
    F.ProgramBadge.Text = text;
    F.ProgramBadge.tcol = tcolor;
    F.ProgramBadge.bcol = bcolor;

    //The plain programme badge shape (an info badge before it may have left its own)
    F.ProgramBadge.h = 48;
    F.ProgramBadge.BoxYOffset = 0;
    F.ProgramBadge.TextYOffset = 0;

    alignBadge();

    //Move program badge up from the bottom
    badgeIn();
}

void HideProgramBadge() {
    F.ProgramBadgeShowing = false;

    badgeOut();
}

void SetProgramBadge(const std::string& text, const std::string& tcolor, const std::string& bcolor) {
    F.ProgramBadge.Text = text;

    F.ProgramBadge.tcol = stringToTable(tcolor);
    F.ProgramBadge.bcol = stringToTable(bcolor);
    F.ProgramBadgeDef = BadgeDefT{text, F.ProgramBadge.tcol, F.ProgramBadge.bcol};

    alignBadge();

    F.ProgramBadgeShouldShow = true;
}

void RemoveProgramBadge() {
    HideProgramBadge();
    F.ProgramBadgeShouldShow = false;
}

void ShowInfoBadge(const std::string& text) {
    if (F.ProgramBadgeShowing) {
        HideInfoBadge();
        Timer.after(0.7, [text] { ShowInfoBadge(text); });
        return;
    }

    //If a bar, strap or the presenter name is showing, hide this clear part
    F.ProgramBadge.ClearPartCol = badgeBackdrop();

    F.ProgramBadgeShowing = true;
    F.ProgramBadge.Text = text;
    F.ProgramBadge.tcol = rgba(1, 1, 1, 1);
    F.ProgramBadge.bcol = ThemeColor;

    alignBadge();

    //Move program badge up from the bottom
    F.ProgramBadge.h = 48;
    F.ProgramBadge.BoxYOffset = 0;
    badgeIn();

    F.ProgramBadge.TextYOffset = -5;

    //The box shrinks to a line under the text. Animations, not timers: the ticker clears every timer when it stops.
    Anim.to(0.001, {v(F.ProgramBadge.h, 5)}).delay(0.75);
    Anim.to(0.5, {v(F.ProgramBadge.BoxYOffset, 43)}).ease("cubicinout").delay(0.3);
}


void ShowCreditBadge(const std::string& text) {
    if (F.ProgramBadgeShowing) {
        HideInfoBadge();
        Timer.after(0.7, [text] { ShowCreditBadge(text); });
        return;
    }

    //If a bar, strap or the presenter name is showing, hide this clear part
    F.ProgramBadge.ClearPartCol = badgeBackdrop();

    F.ProgramBadgeShowing = true;
    F.ProgramBadge.Text = text;
    F.ProgramBadge.tcol = rgba(1, 1, 1, 1);
    F.ProgramBadge.bcol = rgba(0, 0, 0, 0);

    alignBadge();

    //Move program badge up from the bottom
    F.ProgramBadge.h = 48;
    F.ProgramBadge.BoxYOffset = 0;
    badgeIn();

    F.ProgramBadge.TextYOffset = -2;

    //The box shrinks to a line under the text (see ShowInfoBadge)
    Anim.to(0.001, {v(F.ProgramBadge.h, 5)}).delay(0.75);
    Anim.to(0.5, {v(F.ProgramBadge.BoxYOffset, 43)}).ease("cubicinout").delay(0.3);
}


void HideInfoBadge() {
    F.ProgramBadgeShowing = false;

    //Once it is out of sight it is the plain programme badge shape again (unless a badge came in meanwhile)
    badgeOut().oncomplete([] {
        if (F.ProgramBadgeShowing) return;

        F.ProgramBadge.TextYOffset = 0;
        F.ProgramBadge.BoxYOffset = 0;

        F.ProgramBadge.h = 48;
    });
}

void HideBadgesInstant() {
    F.ProgramBadgeShowing = false;
    F.ProgramBadge.y = 892;
}

static void ShowLowerThirdBox(const std::string& text, const Col& textColor, const Col& bgColor) {
    F.LowerThirdBoxShowing = true;

    F.LowerThirdBox.Text = text;
    F.LowerThirdBox.tCol = textColor;
    F.LowerThirdBox.bCol = bgColor;

    //Calculate the width of the text
    double TextWidth = F.LowerThirdBox.font->getWidth(F.LowerThirdBox.Text);
    F.LowerThirdBox.w = TextWidth + 20;


    F.LowerThirdBox.y = 49;

    //Move the box up
    Anim.to(0.5, {v(F.LowerThirdBox.y, 0)}).ease("cubicout");
}

static void HideLowerThirdBox() {
    F.LowerThirdBoxShowing = false;

    //Move the box down
    Anim.to(0.5, {v(F.LowerThirdBox.y, -49)}).ease("cubicin");
}


Col stringToTable(const std::string& str) {
    // parts that are not numbers are skipped, as table.insert(tbl, nil) does; missing r, g, b are 0 (LOVE would error)
    Rgba tbl{0, 0, 0, 1};
    size_t n = 0;
    for (size_t pos = 0; pos < str.size() && n < 4;) {
        size_t end = str.find('/', pos);
        if (end == std::string::npos) end = str.size();
        std::string val = str.substr(pos, end - pos);
        char* stop = nullptr;
        double number = std::strtod(val.c_str(), &stop);
        if (stop != val.c_str()) {
            while (std::isspace(static_cast<unsigned char>(*stop))) ++stop;
            if (stop == val.c_str() + val.size()) tbl[n++] = number;
        }
        pos = end + 1;
    }
    return rgba(tbl[0], tbl[1], tbl[2], tbl[3]);
}
