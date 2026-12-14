// Port of Ticker.lua (its TTimer is the default timer instance, so TTimer.clear() clears every Timer of the program)
#include "viz.hpp"

bool DontRunTicker = false;

std::vector<TickerItem> TickerSequence;
int TickerI = 0;
bool TickerRunning = false;

static void RollTickerTextOut();
static void RollTickerTextOutBreaking();
static void FlashTickerBlock();
static void FlashTickerText();

// TickerSequence[TickerI].duration
static double currentDuration() {
    return TickerI >= 1 && TickerI <= (int)TickerSequence.size() ? TickerSequence[TickerI - 1].duration : 0;
}

static void anim(double seconds, double& field, double to, const char* ease) {
    Anim.to(seconds, {{&field, to, nullptr}}).ease(ease);
}

static void fadeTo(double seconds, const Col& col, const Col& to) { Timer.tween(seconds, bb::colorTo(col, to)); }

static Col themeCol(double a) { return rgba((*ThemeColor)[0], (*ThemeColor)[1], (*ThemeColor)[2], a); }

// The common part of ShowTickerText, ShowTickerTextBreaking and ShowTickerTextBlue
static void rollUpTicker(const std::string& text, const Col& blockCol, const Col& textTo, const Col& blockTo) {
    //Set the text
    LowerThirdFull.TickerText.Text = text;

    LowerThirdFull.TickerBlock.y = 1005 + 40;
    LowerThirdFull.TickerText.y = 986 + 40;

    LowerThirdFull.TickerBlock.col = blockCol;
    LowerThirdFull.TickerText.col = rgba(0.2, 0.2, 0.2, 0);

    //Move the ticker block up
    anim(0.8, LowerThirdFull.TickerBlock.y, 1005, "cubicout");

    //Move the ticker text up
    anim(0.8, LowerThirdFull.TickerText.y, 986, "cubicout");

    //Fade in the ticker text
    fadeTo(0.5, LowerThirdFull.TickerText.col, textTo);

    //Fade in the ticker block
    fadeTo(0.5, LowerThirdFull.TickerBlock.col, blockTo);
}

void ShowTickerText(const std::string& text) {
    rollUpTicker(text, themeCol(0), rgba(0.2, 0.2, 0.2, 1), themeCol(1));
}

static void ShowTickerTextBreaking(const std::string& text) {
    rollUpTicker(text, themeCol(0), BreakingCol(1, {0.7, 0, 0}), BreakingCol(1, {0.7, 0, 0}));
}

static void ShowTickerTextBlue(const std::string& text) {
    rollUpTicker(text, rgba(27.0 / 255, 78.0 / 255, 94.0 / 255, 0), rgba(0.2, 0.2, 0.2, 1),
                 rgba(27.0 / 255, 78.0 / 255, 94.0 / 255, 1));
}

static void RollTickerTextOut() {
    LowerThirdFull.TickerScissor = true;

    //Move the ticker block up
    anim(0.5, LowerThirdFull.TickerBlock.y, 970, "cubicin");

    //Move the ticker text up
    anim(0.5, LowerThirdFull.TickerText.y, 940, "cubicin");

    Timer.after(0.7, [] { StartTicker(); });
}

static void RollTickerTextIn(const std::string& text) {
    LowerThirdFull.TickerScissor = true;

    LowerThirdFull.TickerText.Text = text;

    LowerThirdFull.TickerBlock.y = 1005 + 40;
    LowerThirdFull.TickerText.y = 986 + 40;

    //Move the ticker block up
    anim(0.5, LowerThirdFull.TickerBlock.y, 1005, "cubicout");

    //Move the ticker text up
    anim(0.5, LowerThirdFull.TickerText.y, 986, "cubicout");

    Timer.after(currentDuration(), [] { RollTickerTextOut(); });
}

static void RollTickerTextInBreaking(const std::string& text, bool atTheEnd) {
    LowerThirdFull.TickerScissor = true;

    LowerThirdFull.TickerText.Text = text;

    LowerThirdFull.TickerText.y = 986 + 40;

    //Move the ticker text up
    anim(0.5, LowerThirdFull.TickerText.y, 986, "cubicout");

    Timer.after(currentDuration(), [atTheEnd] {
        if (atTheEnd)
            RollTickerTextOut();
        else
            RollTickerTextOutBreaking();
    });
}

static void RollTickerTextOutBreaking() {
    LowerThirdFull.TickerScissor = true;

    //Move the ticker text up
    anim(0.5, LowerThirdFull.TickerText.y, 940, "cubicin");

    Timer.after(0.7, [] { StartTicker(); });
}

void StartTicker() {
    TickerRunning = true;
    TickerI = TickerI + 1;
    if (TickerI > (int)TickerSequence.size() || TickerI < 1) {
        //StopTicker()
        TickerI = 1;
        Timer.after(0.5, [] { StartTicker(); });
        return;
    }

    // a copy: the sequence can be replaced by a request at any time
    const TickerItem item = TickerSequence[TickerI - 1];

    if (item.mode == "Head") {
        //Set tickerblock to normal color
        LowerThirdFull.TickerBlock.col = themeCol(1);

        LowerThirdFull.TickerScissor = false;
        //Show the ticker text
        ShowTickerText(item.text);

        //Wait the duration
        if (DontRunTicker) {
            TickerRunning = false;
            return;
        }
        Timer.after(item.duration, [] { RollTickerTextOut(); });
    } else if (item.mode == "BlueHead") {
        LowerThirdFull.TickerScissor = false;
        //Show the ticker text
        ShowTickerTextBlue(item.text);

        //Wait the duration
        Timer.after(item.duration, [] { RollTickerTextOut(); });
    } else if (item.mode == "Normal") {
        RollTickerTextIn(item.text);
    } else if (item.mode == "BreakingHead") {
        LowerThirdFull.TickerScissor = false;
        Timer.clear();
        ShowTickerTextBreaking("BREAKING");
        FlashTickerText();
        Timer.after(item.duration, [] { RollTickerTextOutBreaking(); });
    } else if (item.mode == "Breaking") {
        LowerThirdFull.TickerScissor = true;
        const bool rollOutFull = (int)TickerSequence.size() == TickerI;
        RollTickerTextInBreaking(item.text, rollOutFull);
        FlashTickerBlock();
    }
}

void KillTicker(const std::string& text) {
    DontRunTicker = true;

    if (!TickerRunning) return;

    StopTicker();
    Timer.after(0.5, [text] {
        //Set tickerblock to normal color
        LowerThirdFull.TickerBlock.col = themeCol(1);

        LowerThirdFull.TickerScissor = false;
        //Show the ticker text
        ShowTickerText(text);
    });
}

void ResumeTicker() {
    if (TickerRunning) return;
    if (!LowerThirdFull.LowerThirdShowing) return;

    DontRunTicker = false;

    TickerI = 1;

    Timer.after(1, [] { StartTicker(); });
}

void StopTicker() {
    LowerThirdFull.TickerScissor = true;
    Timer.clear();
    TickerRunning = false;

    //Fade out the ticker text
    fadeTo(0.3, LowerThirdFull.TickerText.col, rgba(0.2, 0.2, 0.2, 0));
    //Fade out the ticker block
    fadeTo(0.3, LowerThirdFull.TickerBlock.col, themeCol(0));
}

// The colour table and the BREAKING colour are the ones of the moment the timer fires, as in the Lua closures
static void flashAt(double delay, bool block, double alpha) {
    Timer.after(delay, [block, alpha] {
        fadeTo(0.1, block ? LowerThirdFull.TickerBlock.col : LowerThirdFull.TickerText.col,
               BreakingCol(alpha, {0.7, 0, 0}));
    });
}

static void FlashTickerBlock() {
    flashAt(0.4, true, 0);
    flashAt(0.6, true, 1);
    flashAt(0.8, true, 0);
    flashAt(1.0, true, 1);
    flashAt(1.2, true, 0);
    flashAt(1.4, true, 1);
}

static void FlashTickerText() {
    flashAt(0.6, false, 0);
    flashAt(0.8, false, 1);
    flashAt(1.0, false, 0);
    flashAt(1.2, false, 1);
    flashAt(1.4, false, 0);
    flashAt(1.6, false, 1);
}
