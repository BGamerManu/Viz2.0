// Shared state and functions of Viz2.0 (C++). One .cpp per Lua file, names kept as in the Lua source so the two can
// be read side by side. Lua globals are globals here; each module's top-level code is its initX() function.
#pragma once
#include <array>
#include <cmath>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "bb/gfx.hpp"
#include "bb/net.hpp"
#include "bb/platform.hpp"
#include "bb/tween.hpp"
#include "bb/value.hpp"

using bb::Col;
using bb::Font;
using bb::ImagePtr;
using bb::Rgba;
using bb::rgba;
using bb::TimerHandle;
using bb::Value;
namespace gfx = bb::gfx;

// ---------------------------------------------------------------------------------------------- main.lua (main.cpp)
extern bb::Flux Anim;          // lib.flux
extern bb::TimerGroup Timer;   // lib.timer default instance (Ticker.lua's TTimer is the same instance)
extern bb::Server server;
extern Col ThemeColor;
extern std::string KeepBottomText;
extern bool gillMode, shouldUsePush, waterMark;
extern double waterMarkFadeA;  // waterMarkFade.a
extern ImagePtr newsTitle, worldTitle, newsTitleGill, worldTitleGill, bg, Fader, BBCSmall, BBCSmallGill, Splash;
extern Font *ReithSerif, *ReithSansBold, *ReithSansRegular, *ReithSansMedium, *ReithSansMediumHeadline, *TickerFont,
    *TickerFontBold, *PresenterNameFont;  // PresenterNameFont = the Lua global "PresenterName"
void ToggleBackdrop();
void ToggleWindowMode();

// ---------------------------------------------------------------------------------------------- Logo.lua (logo.cpp)
struct CustomLogoT {
    std::string png;
    ImagePtr color, mask;
    std::string mode;  // "original", "colour", "auto"
    std::array<double, 3> col;
};
extern std::shared_ptr<CustomLogoT> CustomLogo;                   // null = BBC logo
extern std::optional<std::array<double, 3>> BreakingColor;        // unset = the red of the branding
Col BreakingCol(double a);                                        // new colour table
Col BreakingCol(double a, const std::array<double, 3>& fallback);
void SetBrandLogo(const Value& png, const Value& mode, const Value& col);
void DrawCustomLogo(double x, double y, double w, double h, const Col& boxCol);

// ---------------------------------------------------------------------------------------------- Transition.lua
struct Box {  // a table with x, y, w, h
    double x = 0, y = 0, w = 0, h = 0;
};
struct TransitionT {
    Box RedPart{0, 1080 + 500, 1920, 500};
    Box WhitePart{0, 1080 + 1100, 1920, 1100};
    Col col;
};
extern TransitionT Transition;
void initTransition();
void DrawTransition();
void ShowTransition();

// ---------------------------------------------------------------------------------------------- Flash.lua (flash.cpp)
void DrawFlash();
void Flash();

// ---------------------------------------------------------------------------------------------- LowerThirdClock.lua
struct LowerThirdClockT {
    bool ShowClock = true;
    std::string text = "17:01";
    double x = 1525, y = 988, w = 120, h = 50;
    Col c;
    Font* font = nullptr;
};
extern LowerThirdClockT LowerThirdClock;
extern bool LowerThirdClockShowing;
void initLowerThirdClock();
void DrawLowerThirdClock();
void UpdateLowerThirdClock();
void HideLowerThirdClock();
void ShowLowerThirdClock();
void HideLowerThirdClockInstant();

// ---------------------------------------------------------------------------------------------- Headlines.lua
struct HeadlineBoxT {  // LeftBar*, BBCBox, comingUpBox, comingUpText, BBCText, BBCLogo
    double x = 0, y = 0, w = 0, h = 0;
    Col col;
    std::string Text;  // "text" / "Text" where the Lua table has one
};
struct HeadlineT {
    HeadlineBoxT LeftBarPurple, LeftBarWhite, BBCBox, comingUpBox, comingUpText, BBCText, BBCLogo;
    bool comingUp = false, comingUpOnly = false;
    double TextXLo = 270, TextYLo = 820;
    std::string TextLo = "Test";
    Font* font = nullptr;  // Headline.Font; null = ReithSerif
    double FontYAdj = 0, ScaleX = 1, TopAdj = 0, BottomAdj = 0;
};
extern HeadlineT Headline;
extern bool HeadlineShowing, HeadlineBBCBox;
extern Col HeadlineFadeColor;
void initHeadlines();
void DrawHeadlineSingle();
void HideHeadlineSingle();
void ShowHeadlineSingle();
void HideHeadline();
void PlayoutShowHeadline(const std::string& text, const std::optional<std::string>& style = std::nullopt);
void PlayoutNextHeadline(const std::string& text, const std::optional<std::string>& style = std::nullopt);
void HeadlineShow(const std::string& text, const std::optional<std::string>& style = std::nullopt);
void ConfigureHeadlineStyle(const std::string& text);
void HideHeadlineInstant();

// ---------------------------------------------------------------------------------------------- PlaceName.lua
struct PlaceBoxT {
    double x = 0, y = 0, w = 0, h = 0;
    Col c;
    std::string text;
};
struct PlaceNameT {
    bool LIVE = false;
    PlaceBoxT Box, BottomBar, liveBox, timeBox;
    std::string Name = "LIVE   Newsroom";
    std::optional<std::string> Name2;
    std::string Side = "left";
    double TimeOffset = 0;
};
extern PlaceNameT PlaceName;
extern bool PlaceNameShowing;
void initPlaceName();
void DrawPlaceName();
void ShowPlaceName(const std::string& text, const std::string& side, const std::optional<std::string>& text2);
void ShowPlaceNameWithTime(const std::string& text, double timeOffsetHours, const std::string& side,
                           const std::optional<std::string>& text2);
void HidePlaceName();
void HidePlaceNameInstant();

// ---------------------------------------------------------------------------------------------- TitleLogo.lua
struct TitleLogoT {
    ImagePtr image;
    Col c;
    bool Showing = false;
    std::string Style = "legacy";
};
struct ChameleonT {
    ImagePtr bimg, cimg;
    Col c;
    bool Showing = false;
    double vy = 74, by = 74, ny = 74, newsy = 895;
    Col newscol;
    Font* newsfont = nullptr;
};
extern TitleLogoT TitleLogo;
extern ChameleonT Chameleon;
void initTitleLogo();
void DrawTitleLogo();
void ShowTitleLogo(const std::string& style = "");
void HideTitleLogo();
void ShowTitleLogoInstant();
void HideTitleLogoInstant();
void ShowChameleon();
void HideChameleon();
void HideChameleonInstant();

// ---------------------------------------------------------------------------------------------- ShitHeadlines.lua
void initShitHeadlines();
void DrawShitHeadlines();
void ShowShitHeadlines(const std::string& text);
void HideShitHeadlines();
void RemoveShitHeadline();

// ---------------------------------------------------------------------------------------------- Ticker.lua
struct TickerItem {
    std::string mode, text;
    double duration = 0;
};
extern bool DontRunTicker, TickerRunning;
extern std::vector<TickerItem> TickerSequence;
extern int TickerI;  // 1-based as in Lua
void ShowTickerText(const std::string& text);
void StartTicker();
void KillTicker(const std::string& text);
void ResumeTicker();
void StopTicker();

// ---------------------------------------------------------------------------------------------- requests.lua
void initRequests();  // server:on(...)

// ---------------------------------------------------------------------------------------------- AVplayout.lua
extern bool AVPlayoutEnabled;
void initAVplayout();
void UpdateAVplayout(double dt);
void DrawAVplayout();
void LoadAVPlayout(const std::string& vidpath, const std::string& audpath, bool freeze);
void PlayAV();
void SetHeadlineBong(const std::string& audiopath);
void PlayHeadlineBong();
void StopHeadlineBong();
void FadeOutHeadlineBong();

// ---------------------------------------------------------------------------------------------- Election24.lua
namespace E24 {
extern bool Active;
bool request(const Value& data);  // true when answered here
void setActive(bool active);
}  // namespace E24
void DrawElection24();

// ---------------------------------------------------------------------------------------------- LowerThirdFull.lua
struct PartT {  // WhitePart, ClearPart, scissors, BBCBox, BBCText
    double x = 0, y = 0, w = 0, h = 0;
    Col col;
    std::string Text;
};
struct BreakingBoxT {
    double x = 0, y = 988, w = 1920, h = 0;
    Col col;
    std::string Text1 = "BREAKING";
    bool Text1Showing = false;
    double Text1Y = 0;
    std::string Text2 = " ";
    bool Text2Showing = false;
    double Text2Y = 0;
    Font *Font1 = nullptr, *Font2 = nullptr;
    std::string OldText;
    Font* OldFont = nullptr;
    double OldY = 0;
    bool HasHeadline = false;
};
struct SingleTextT {
    double x = 0, y = 988, w = 1920, h = 0;
    Col col;
    std::string Text2 = "U.S. Journalist arrested in Russia";
    bool Showing = false;
    double Text2Y = 0;
    Font* Font2 = nullptr;
    double yRest = 820;
    std::string OldText;
    Font* OldFont = nullptr;
    double OldY = 0;
};
struct PresenterNameT {
    double x = 295, y = 940, w = 1920, h = 48;
    Col col;
    std::string Text = " ";
    std::optional<std::string> OldText;
    double OldY = 0, OldSubY = 0;
};
struct PresenterSubtitleT {
    double x = 295, y = 1100, w = 1920, h = 48;
    Col col;
    Font* font = nullptr;  // .Font
};
struct LineT {  // TickerText, LowerThirdSubtitle1/2
    double x = 0, y = 0;
    Col col;
    std::string Text = " ";
};
struct TickerBlockT {
    double x = 288, y = 1005, w = 10, h = 12;
    Col col;
};
struct LowerThirdTitleT {
    double x = 290, y = 980;
    Col col;
    std::string Text, Text2;
    double Text1Y = 0, Text2Y = 100, TextShowing = 1;
};
struct ProgramBadgeT {
    double scissorX = 0, scissorY = 940, scissorW = 1920, scissorH = 48;
    double x = 1430, y = 940, w = 150, h = 48;
    Col bcol, tcol;
    double alpha = 1;
    std::string Text;
    Font* font = nullptr;
    double BoxYOffset = 0, TextYOffset = 0, ClearPartOffset = 0;
    Col ClearPartCol;
};
struct BadgeDefT {
    std::string Text;
    Col tcol, bcol;
};
struct LowerThirdBoxT {
    double x = 530, y = -49, w = 210, h = 48;
    Col bCol, tCol;
    Font* font = nullptr;
    double scissorX = 0, scissorY = 0, scissorW = 1920, scissorH = 48;
    std::string Text = "COMING UP";
    bool Showing = false;
};
struct LowerThirdFullT {
    PartT WhitePart, ClearPart, ClearPartScissor, PresenterNameScissor, BBCBox, BBCText;
    bool LowerThirdShowing = true;
    BreakingBoxT BreakingBox;
    std::string BreakingMode;  // "" (nil), "title", "single", "double"
    SingleTextT SingleText;
    PresenterNameT PresenterName;
    PresenterSubtitleT PresenterSubtitle;
    bool PresenterNameShowing = false;
    LineT TickerText;
    TickerBlockT TickerBlock;
    bool TickerScissor = false;
    LowerThirdTitleT LowerThirdTitle;
    bool LowerThirdTitleChanging = false;
    LineT LowerThirdSubtitle1, LowerThirdSubtitle2;
    int OnSubtitle = 1;
    bool LowerThirdTitleShowing = false;
    Font* LowerThirdSubtitleFont = nullptr;
    ProgramBadgeT ProgramBadge;
    bool ProgramBadgeShowing = false, ProgramBadgeShouldShow = false;
    std::optional<BadgeDefT> ProgramBadgeDef;
    LowerThirdBoxT LowerThirdBox;
    bool LowerThirdBoxShowing = false;  // set dynamically in Lua
    std::string StrapKey;               // set dynamically in Lua
};
extern LowerThirdFullT LowerThirdFull;
extern bool LowerThirdFullShowing;  // Lua global, distinct from LowerThirdFull.LowerThirdShowing

// boxText unset = nil. An empty boxText is a box with no text, as in Lua.
void initLowerThirdFull();
void DrawLowerThirdFull();
void HideLowerThirdFull();
void ShowLowerThirdFull();
void ShowTickerOnly();
void HideTickerOnly();
void HideLowerThirdFullInstant();
void ShowPresenterName();
void UpdatePresenterName(const std::string& text);
void HidePresenterName();
void UpdateTextStrap(const std::string& text, const std::vector<std::string>& subtitles);
void ShowLowerThirdText(const std::string& title, const std::vector<std::string>& subtitles,
                        const std::optional<std::string>& boxText, const Col& boxTcolor, const Col& boxBcolor);
void HideLowerThirdText();
void ShowBreakingTitle(const std::string& text);
void AdvanceBreakingTitle();
void ShowBreakingLowerThird(const std::string& text, const std::vector<std::string>& subtitles);
void HideBreakingLowerThird();
void SetProgramBadge(const std::string& text, const std::string& tcolor, const std::string& bcolor);
void ShowProgramBadge(const std::string& text, const Col& tcolor, const Col& bcolor);
void HideProgramBadge();
void RemoveProgramBadge();
void ShowInfoBadge(const std::string& text);
void ShowCreditBadge(const std::string& text);
void HideInfoBadge();
void HideBadgesInstant();
Col stringToTable(const std::string& str);  // "r/g/b" -> colour (missing alpha = 1)
