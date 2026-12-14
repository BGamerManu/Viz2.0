// Port of LowerThirdClock.lua
#include "viz.hpp"

LowerThirdClockT LowerThirdClock;

bool LowerThirdClockShowing = false;

void initLowerThirdClock() {
    LowerThirdClock.c = ThemeColor;
    LowerThirdClock.font = gfx::font("fonts/ReithSansMd.ttf", 35);
}

void DrawLowerThirdClock() {
    gfx::setScissor(1525, 988, 120, 50);
    gfx::setColor(LowerThirdClock.c);
    gfx::rectangle(LowerThirdClock.x, LowerThirdClock.y, LowerThirdClock.w, LowerThirdClock.h);
    gfx::setColor(1, 1, 1, 1);
    gfx::setFont(LowerThirdClock.font);
    gfx::print(LowerThirdClock.text, LowerThirdClock.x + 13, LowerThirdClock.y + 1);
    gfx::setScissor();
}

void UpdateLowerThirdClock() { LowerThirdClock.text = bb::dateHM(); }

void HideLowerThirdClock() {
    if (!LowerThirdClock.ShowClock) return;

    if (LowerThirdClockShowing) {
        LowerThirdClockShowing = false;
        Anim.to(0.5, {{&LowerThirdClock.y, 988.0 - 100, nullptr}}).ease("quartin");
    }
}

void ShowLowerThirdClock() {
    if (!LowerThirdClock.ShowClock) return;

    if (!LowerThirdClockShowing) {
        LowerThirdClockShowing = true;
        LowerThirdClock.y = 988 + 50;
        Anim.to(0.5, {{&LowerThirdClock.y, 988.0, nullptr}}).ease("quartout");
    }
}

void HideLowerThirdClockInstant() { LowerThirdClock.y = 988 - 100; }
