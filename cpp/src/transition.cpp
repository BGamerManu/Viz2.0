// Port of Transition.lua
#include "viz.hpp"

TransitionT Transition;

static bb::TweenRef RedAnim, WhiteAnim;

void initTransition() { Transition.col = ThemeColor; }

void DrawTransition() {
    const Rgba& c = *Transition.col;
    gfx::setColor(c[0], c[1], c[2], 0.95);
    gfx::rectangle(Transition.RedPart.x, Transition.RedPart.y, Transition.RedPart.w, Transition.RedPart.h);

    gfx::setColor(0.8, 0.8, 0.8, 1);
    gfx::rectangle(Transition.WhitePart.x, Transition.WhitePart.y, Transition.WhitePart.w, Transition.WhitePart.h);
}

void ShowTransition() {
    if (RedAnim) RedAnim.stop();
    if (WhiteAnim) WhiteAnim.stop();

    Transition.RedPart.y = 1080 + 500;
    Transition.WhitePart.y = 1080 + 1100;

    RedAnim = Anim.to(1.3, {{&Transition.RedPart.y, -500.0, nullptr}});
    WhiteAnim = Anim.to(1.3, {{&Transition.WhitePart.y, -1100.0, nullptr}}).delay(0.1);
}
