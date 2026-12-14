// Port of Flash.lua
#include "viz.hpp"

static const Col& FlashCol() {
    static const Col col = rgba(1, 1, 1, 0);
    return col;
}

void DrawFlash() {
    gfx::setColor(FlashCol());
    gfx::rectangle(0, 0, 1920, 1080);
}

void Flash() {
    Anim.to(0.2, bb::colorTo(FlashCol(), 1, 1, 1, 1)).oncomplete([] {
        Anim.to(0.2, bb::colorTo(FlashCol(), 1, 1, 1, 0));
    });
}
