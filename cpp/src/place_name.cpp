// PlaceName.lua
#include "viz.hpp"

PlaceNameT PlaceName;

bool PlaceNameShowing = false;

void initPlaceName() {
    PlaceName = PlaceNameT();
    PlaceName.LIVE = false;

    PlaceName.Box = {280, 50, 100, 40, rgba(0, 0, 0, 0.7), ""};
    PlaceName.BottomBar = {280, 90, 100, 5, ThemeColor, ""};
    PlaceName.liveBox = {280, 50, 85, 40, ThemeColor, ""};

    PlaceName.Name = "LIVE   Newsroom";
    // Text of the right hand bug when Side is "both" (unset: same as Name)
    PlaceName.Name2 = std::nullopt;

    // "left" or "right" screen edge, or "both" for a bug on each; the right hand bug is the mirror image of the left one
    PlaceName.Side = "left";

    PlaceName.TimeOffset = 0;

    PlaceName.timeBox = {300, -90, 85, 40, ThemeColor, "00:00"};

    PlaceNameShowing = false;
}

static void drawPlaceNameSide(bool right) {
    // The right hand bug has its own text when one was given (Name2), else it repeats Name
    const std::string full = (right && PlaceName.Name2) ? *PlaceName.Name2 : PlaceName.Name;
    bool live = full.compare(0, 4, "LIVE") == 0;
    std::string place = full;
    if (live) {
        size_t first = full.find_first_not_of(" \t\n\v\f\r", 4);  // gsub "^%s+"
        place = first == std::string::npos ? "" : full.substr(first);
    }
    PlaceName.LIVE = live;
    if (!live && place == "") return;

    gfx::setScissor(right ? 0 : 280, 50, 1920, PlaceName.Box.h + PlaceName.BottomBar.h);
    // Lua errors on an offset os.date cannot take (from the network): keep the last time then
    if (std::fabs(PlaceName.TimeOffset) < 1e9) PlaceName.timeBox.text = bb::dateHM(PlaceName.TimeOffset);

    // Left: the whole name (including "LIVE") is printed in one box and the red box covers its first word.
    // Right (or LIVE without a place): the red box sits at the outer edge, so "LIVE" and the place are printed separately.
    std::string name = full;
    double liveW = 0;
    if (live && (right || place == "")) {
        name = place;
        liveW = PlaceName.liveBox.w;
    }

    double textW = name == "" ? 0 : ReithSansRegular->getWidth(name) + 20;
    PlaceName.Box.w = PlaceName.BottomBar.w = textW + liveW;
    PlaceName.timeBox.w = ReithSansRegular->getWidth(PlaceName.timeBox.text) + 20;

    double boxX = PlaceName.Box.x, liveX = PlaceName.liveBox.x;
    if (right) {
        boxX = 1920 - PlaceName.Box.x - PlaceName.Box.w;
        liveX = boxX + PlaceName.Box.w - PlaceName.liveBox.w;
        PlaceName.timeBox.x = boxX - 10 - PlaceName.timeBox.w;
    } else {
        PlaceName.timeBox.x = PlaceName.Box.w + PlaceName.Box.x + 10;
    }

    // Place Name Box
    gfx::setColor(PlaceName.Box.c);
    gfx::rectangle(boxX, PlaceName.Box.y, PlaceName.Box.w, PlaceName.Box.h);

    // Place Name liveBox
    if (live) {
        gfx::setColor(ThemeColor);
        gfx::rectangle(liveX, PlaceName.liveBox.y, PlaceName.liveBox.w, PlaceName.liveBox.h);
    }

    // Place Name Bottom Bar
    gfx::setColor(ThemeColor);
    gfx::rectangle(boxX, PlaceName.BottomBar.y, PlaceName.BottomBar.w, PlaceName.BottomBar.h);

    // Place Name Text
    gfx::setFont(ReithSansRegular);
    gfx::setColor(1, 1, 1, 1);
    gfx::print(name, boxX + 10, PlaceName.Box.y);
    if (liveW > 0) gfx::print("LIVE", liveX + 10, PlaceName.Box.y);

    // Time box
    gfx::setColor(PlaceName.Box.c);
    gfx::rectangle(PlaceName.timeBox.x, PlaceName.timeBox.y, PlaceName.timeBox.w, PlaceName.timeBox.h);

    // Place Name Bottom Bar
    gfx::setColor(ThemeColor);
    gfx::rectangle(PlaceName.timeBox.x, PlaceName.timeBox.y + PlaceName.timeBox.h, PlaceName.timeBox.w,
                   PlaceName.BottomBar.h);

    // Time Text
    gfx::setFont(ReithSansRegular);
    gfx::setColor(1, 1, 1, 1);
    gfx::print(PlaceName.timeBox.text, PlaceName.timeBox.x + 10, PlaceName.timeBox.y);

    gfx::setScissor();
}

void DrawPlaceName() {
    if (PlaceName.Side == "both") {
        drawPlaceNameSide(false);
        drawPlaceNameSide(true);
    } else {
        drawPlaceNameSide(PlaceName.Side == "right");
    }
}

static std::string sideOf(const std::string& side) {
    return (side == "right" || side == "both") ? side : "left";
}

void ShowPlaceName(const std::string& text, const std::string& side, const std::optional<std::string>& text2) {
    if (PlaceNameShowing) {
        HidePlaceName();
        Timer.after(0.5, [text, side, text2] { ShowPlaceName(text, side, text2); });
        return;
    }

    PlaceNameShowing = true;
    PlaceName.Side = sideOf(side);
    PlaceName.Name = text;
    PlaceName.Name2 = text2;
    PlaceName.Box.y = 50 + 50;
    PlaceName.BottomBar.y = 90 + 50;
    PlaceName.liveBox.y = 50 + 50;

    // Move Place Name Box up
    Anim.to(0.5, {{&PlaceName.Box.y, 50, {}}}).ease("quartout");
    Anim.to(0.5, {{&PlaceName.BottomBar.y, 90, {}}}).ease("quartout");
    Anim.to(0.5, {{&PlaceName.liveBox.y, 50, {}}}).ease("quartout");
}

void ShowPlaceNameWithTime(const std::string& text, double timeOffsetHours, const std::string& side,
                           const std::optional<std::string>& text2) {
    if (PlaceNameShowing) {
        HidePlaceName();
        Timer.after(0.5, [text, timeOffsetHours, side, text2] {
            ShowPlaceNameWithTime(text, timeOffsetHours, side, text2);
        });
        return;
    }

    PlaceName.TimeOffset = timeOffsetHours * 3600;

    PlaceNameShowing = true;
    PlaceName.Side = sideOf(side);
    PlaceName.Name = text;
    PlaceName.Name2 = text2;
    PlaceName.Box.y = 50 + 50;
    PlaceName.BottomBar.y = 90 + 50;
    PlaceName.timeBox.y = 90 + 50;
    PlaceName.liveBox.y = 50 + 50;

    // Move Place Name Box up
    Anim.to(0.5, {{&PlaceName.Box.y, 50, {}}}).ease("quartout");
    Anim.to(0.5, {{&PlaceName.BottomBar.y, 90, {}}}).ease("quartout");
    Anim.to(0.5, {{&PlaceName.liveBox.y, 50, {}}}).ease("quartout");

    Anim.to(0.5, {{&PlaceName.timeBox.y, 50, {}}}).ease("quartout");
    Anim.to(0.5, {{&PlaceName.BottomBar.y, 90, {}}}).ease("quartout");
}

void HidePlaceName() {
    PlaceNameShowing = false;
    // Move Place Name Box up
    Anim.to(0.5, {{&PlaceName.Box.y, -90, {}}}).ease("quartin");

    // Move Place Name Bottom Bar up
    Anim.to(0.5, {{&PlaceName.BottomBar.y, -90, {}}}).ease("quartin");

    // Move Place Name liveBox up
    Anim.to(0.5, {{&PlaceName.liveBox.y, -90, {}}}).ease("quartin");

    Anim.to(0.5, {{&PlaceName.timeBox.y, -90, {}}}).ease("quartin");
}

void HidePlaceNameInstant() {
    PlaceName.Box.y = -90;
    PlaceName.BottomBar.y = -90;
    PlaceName.liveBox.y = -90;
}
