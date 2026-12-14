/*
    Viz2.0

    MADE BY playsamay4
*/
// Port of main.lua + conf.lua (and the part of lib/push.lua they use)
#include <SDL.h>

#include <cstdlib>

#include "viz.hpp"

bb::Flux Anim;
bb::TimerGroup Timer;
bb::Server server;
Col ThemeColor;
std::string KeepBottomText;
bool gillMode = false, shouldUsePush = false, waterMark = true;
double waterMarkFadeA = 1;
ImagePtr newsTitle, worldTitle, newsTitleGill, worldTitleGill, bg, Fader, BBCSmall, BBCSmallGill, Splash;
Font *ReithSerif, *ReithSansBold, *ReithSansRegular, *ReithSansMedium, *ReithSansMediumHeadline, *TickerFont,
    *TickerFontBold, *PresenterNameFont;

static bool ShowBG = false;
static Font *waterMarkFont, *waterMarkFontSmall;

static void load() {
    bb::setWindowIcon("images/icon.png");

    bg = gfx::image("images/studio.jpg");

    Fader = gfx::image("images/HeadlineFade.png");

    BBCSmall = gfx::image("images/WhiteLogoTransparent.png");
    BBCSmallGill = gfx::image("images/GillSansLogoWhite.png");

    ReithSerif = gfx::font("fonts/ReithSerifRg.ttf", 130);
    ReithSansBold = gfx::font("fonts/ReithSansBd.ttf", 30);
    ReithSansRegular = gfx::font("fonts/ReithSansRg.ttf", 30);
    ReithSansMedium = gfx::font("fonts/ReithSansMd.ttf", 30);
    ReithSansMediumHeadline = gfx::font("fonts/ReithSansMd.ttf", 31);

    TickerFont = gfx::font("fonts/ReithSansMd.ttf", 32);
    TickerFontBold = gfx::font("fonts/ReithSansBd.ttf", 32);
    PresenterNameFont = gfx::font("fonts/ReithSerifMd.ttf", 56);

    Splash = gfx::image("images/splash.png");
}

static void update(double dt) {
    // The Lua also polled the "tcpThreadData" channel here: nothing ever pushed to it, so it is not ported.
    Anim.update(dt);
    Timer.update(dt);
    server.update();

    UpdateLowerThirdClock();
    UpdateAVplayout(dt);
}

static void draw() {
    // lib/push: in windowed mode the 1920x1080 picture is drawn off screen and then put into the window
    const bool pushed = shouldUsePush && gfx::beginCanvas(1920, 1080);

    if (ShowBG) {
        gfx::setColor(1, 1, 1, 1);
        gfx::draw(bg, 0, 0);
    }

    DrawAVplayout();

    DrawShitHeadlines();

    DrawTransition();

    DrawFlash();

    if (!E24::Active) DrawLowerThirdFull();

    if (!E24::Active) DrawPlaceName();

    DrawTitleLogo();

    if (!E24::Active) DrawLowerThirdClock();

    if (!E24::Active) DrawHeadlineSingle();

    if (E24::Active) DrawElection24();

    if (waterMark) {
        gfx::setColor(1, 1, 1, waterMarkFadeA);
        gfx::draw(Splash);
        gfx::setColor(1, 1, 1, waterMarkFadeA);
        gfx::setFont(waterMarkFont);
        gfx::print("Made by Manuel_Ottani\n\nForked from PlaySamay4 Viz2.0\n\nI'm trying to keep this app\nupdated as far as i can",
                   100, 700);
        gfx::print("Viz2.0", 1750, 1000);

        gfx::setColor(1, 1, 1, waterMarkFadeA - 0.7);
        gfx::setFont(waterMarkFontSmall);
        gfx::print("1.4.0", 1850, 10);
    }

    if (pushed) {
        // reading the size every frame covers resizes
        int w = 0, h = 0;
        SDL_GL_GetDrawableSize(bb::window(), &w, &h);
        gfx::endCanvas(w, h);
    }
}

//Called from VizHelper's Testing area
void ToggleBackdrop() { ShowBG = !ShowBG; }

void ToggleWindowMode() {
    shouldUsePush = !shouldUsePush;
    if (shouldUsePush)
        bb::setWindowSize(1280, 720, true);
    else
        bb::setWindowSize(1920, 1080, false);
}

int main() {
    bb::AppConfig config;
    config.title = "Viz2.0";
    config.identity = "Viz2.0";
    config.width = 1920;
    config.height = 1080;
    config.resizable = false;
    config.appId = L"beebViz.Viz2";  // own taskbar identity, apart from VizHelper
    if (!bb::init(config)) {
        bb::errorBox("Viz2.0", "Could not open the window");
        return 1;
    }

    newsTitle = gfx::image("images/bbcbox.png");
    worldTitle = gfx::image("images/worldbox.png");

    newsTitleGill = gfx::image("images/bbcboxgill.png");
    worldTitleGill = gfx::image("images/worldboxgill.png");

    if (!server.listen(10655)) {
        bb::errorBox("Viz2.0", "Failed to create the host. Is there another server running on :10655?");
        return 1;  // the Lua stops here too, on its error screen
    }

    ThemeColor = rgba(185.0 / 255, 0, 0);

    initHeadlines();
    initPlaceName();
    initTitleLogo();
    initTransition();
    initRequests();
    initLowerThirdFull();
    initLowerThirdClock();
    initAVplayout();
    initShitHeadlines();

    waterMarkFont = gfx::font("fonts/ReithSansMd.ttf", 40);
    waterMarkFontSmall = gfx::font("fonts/ReithSansMd.ttf", 20);

    load();

    HideHeadlineInstant();
    HidePlaceNameInstant();
    HideLowerThirdFullInstant();
    HideLowerThirdClockInstant();
    HideBadgesInstant();
    HideChameleonInstant();

    bb::Loop loop;
    loop.update = update;
    loop.draw = draw;
    bb::run(loop);

    // Nothing to save: leave without running the destructors of textures and sounds after SDL has gone
    std::_Exit(0);
}
