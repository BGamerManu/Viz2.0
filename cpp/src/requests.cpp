// Port of requests.lua. A request the Lua would have stopped on (missing or wrong typed field) is ignored.
#include <cctype>
#include <cstdio>
#include <cstdlib>

#include "viz.hpp"

// av_playout.cpp: LoadAVPlayout with freeze as it arrived (nil is not the same as false there)
void LoadAVPlayoutValue(const std::string& vidpath, const std::string& audpath, const Value& freeze);

using Text = std::optional<std::string>;

// What Lua accepts where it wants a string: a string or a number
static Text text(const Value& v) {
    if (v.isString()) return v.str();
    if (v.isNumber()) {
        char buf[32];
        std::snprintf(buf, sizeof buf, "%.14g", v.num());
        return std::string(buf);
    }
    return std::nullopt;
}

// ... and where it does arithmetic
static std::optional<double> number(const Value& v) {
    if (v.isNumber()) return v.num();
    if (v.isString()) {
        const char* s = v.str().c_str();
        char* end = nullptr;
        const double n = std::strtod(s, &end);
        if (end == s) return std::nullopt;
        while (std::isspace((unsigned char)*end)) ++end;
        if (*end == '\0') return n;
    }
    return std::nullopt;
}

// A new colour table from {r, g, b [, a]}; null when it is not one
static Col color(const Value& v) {
    if (!v.at(1).isNumber() || !v.at(2).isNumber() || !v.at(3).isNumber()) return nullptr;
    return rgba(v.at(1).num(), v.at(2).num(), v.at(3).num(), v.at(4).num(1));
}

static std::string lower(std::string s) {
    for (char& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

// for match in text:gmatch("[^\r\n]+")
static std::vector<std::string> lines(const std::string& s) {
    std::vector<std::string> out;
    size_t from = 0;
    while ((from = s.find_first_not_of("\r\n", from)) != std::string::npos) {
        const size_t to = s.find_first_of("\r\n", from);
        out.push_back(s.substr(from, to - from));
        from = to;
    }
    return out;
}

static void setStrapColor(const Col& c) {
    if (!c) return;
    Headline.LeftBarPurple.col = c;
    Headline.BBCBox.col = c;
    LowerThirdFull.BBCBox.col = c;
}

static void setChannelName(const std::string& name) {
    LowerThirdFull.BBCText.Text = name;
    Headline.BBCText.Text = name;
}

static void fadeWaterMark(double a) {
    const bool shown = a > 0;
    Timer.tween(0.8, {{&waterMarkFadeA, a, nullptr}}, "in-out-cubic", [shown] { waterMark = shown; });
}

static void setBranding(const Value& data) {
    const Text channelName = text(data["channelName"]);
    if (!channelName) return;

    const Col themeColor = color(data["ThemeColor"]);
    setStrapColor(themeColor);  // one table shared by the three, as in Lua

    setChannelName(*channelName);

    if (data["opaque"].isTrue())
        LowerThirdFull.WhitePart.col = rgba(254.0 / 255, 251.0 / 255, 254.0 / 255, 1);
    else
        LowerThirdFull.WhitePart.col = rgba(254.0 / 255, 251.0 / 255, 254.0 / 255, 0.85);

    const Value& breaking = data["BreakingColor"];
    BreakingColor.reset();
    if (const Col c = color(breaking)) BreakingColor = std::array<double, 3>{(*c)[0], (*c)[1], (*c)[2]};
    SetBrandLogo(data["LogoPNG"], data["LogoMode"], data["LogoColor"]);

    if (data["coloredStrap"].isTrue()) {
        if (themeColor) LowerThirdFull.ClearPart.col = themeColor;
        LowerThirdFull.BreakingBox.col = BreakingCol(1, {255.0 / 255, 0, 0});
    } else {
        LowerThirdFull.ClearPart.col = rgba(0, 0, 0, 0.8);
        LowerThirdFull.BreakingBox.col = BreakingCol(1, {0.72, 0, 0});
    }

    //Find any occurence of the word "World" in the channel name
    if (lower(*channelName).find("world") != std::string::npos)
        TitleLogo.image = worldTitle;
    else
        TitleLogo.image = newsTitle;

    if (gillMode) {
        if (TitleLogo.image == newsTitle)
            TitleLogo.image = newsTitleGill;
        else if (TitleLogo.image == worldTitle)
            TitleLogo.image = worldTitleGill;
    } else {
        if (TitleLogo.image == newsTitleGill)
            TitleLogo.image = newsTitle;
        else if (TitleLogo.image == worldTitleGill)
            TitleLogo.image = worldTitle;
    }

    const std::string clockMode = data["clockMode"].str();
    if (clockMode == "default" || clockMode == "breakfast") {
        LowerThirdClock.ShowClock = true;
        if (LowerThirdFullShowing) ShowLowerThirdClock();
    } else if (clockMode == "off") {
        HideLowerThirdClock();
        LowerThirdClock.ShowClock = false;
    }

    E24::setActive(data["Style"].str() == "election24");
}

static void setStyle(const std::string& style) {
    if (style == "Channel") {
        setStrapColor(ThemeColor);

        setChannelName("NEWS");

        TitleLogo.image = newsTitle;

        LowerThirdClock.ShowClock = true;

        RemoveProgramBadge();

        if (LowerThirdFullShowing) ShowLowerThirdClock();
    } else if (style == "World") {
        setStrapColor(ThemeColor);

        setChannelName("WORLD NEWS");

        TitleLogo.image = worldTitle;

        HideLowerThirdClock();
        LowerThirdClock.ShowClock = false;

        RemoveProgramBadge();
    } else if (style == "Breakfast") {
        Headline.LeftBarPurple.col = rgba(0.95, 0.3, 0);
        Headline.BBCBox.col = rgba(0.95, 0.3, 0);
        LowerThirdFull.BBCBox.col = rgba(0.95, 0.3, 0);

        setChannelName("BREAKFAST");

        TitleLogo.image = newsTitle;

        LowerThirdClock.ShowClock = true;

        RemoveProgramBadge();
    }
}

static void bulletinSetup(const Value& data) {
    //Setup the Bulletin

    //TODO: Badge
    std::printf("BulletinSetup\n");

    if (data["StrapColor"].str() == "def")
        setStrapColor(ThemeColor);
    else
        setStrapColor(color(data["StrapColor"]));

    if (const Text l3 = text(data["L3Text"])) setChannelName(*l3 == "def" ? "NEWS" : *l3);

    if (data["TransitionColor"].str() == "def")
        Transition.col = ThemeColor;
    else if (const Col c = color(data["TransitionColor"]))
        Transition.col = c;

    if (const Text logo = text(data["TitleLogo"])) TitleLogo.image = lower(*logo) == "world" ? worldTitle : newsTitle;

    if (const Text clock = text(data["L3ShowClock"])) LowerThirdClock.ShowClock = lower(*clock) != "false";
}

// Lua pattern "%s*([^\n]+)\n?": the lines, without leading blanks
static void getTickerText(const Value& data) {
    //Decode the text
    //Firstly lets split the text into a table by new line
    if (!data["Text"].isString()) return;
    const std::string& s = data["Text"].str();

    std::vector<TickerItem> tickerText = {{"Head", text(data["DefaultText"]).value_or(""), 1}};

    size_t from = 0;
    while (from < s.size()) {
        size_t to = s.find('\n', from);
        if (to == std::string::npos) to = s.size();
        while (from < to && std::isspace((unsigned char)s[from])) ++from;
        const std::string v = s.substr(from, to - from);
        from = to + 1;

        //Take first 3 chars
        const std::string firstThree = v.substr(0, 3);
        if (firstThree == "!h ") {
            //This is a headline
            tickerText.push_back({"Normal", v.substr(3), 5});
        } else if (firstThree == "!i ") {
            tickerText.push_back({"Normal", v.substr(3), 4});
        } else if (firstThree == "!b ") {
            tickerText.push_back({"Breaking", v.substr(3), 5});
        } else if (firstThree == "!bb") {
            //Breaking head
            tickerText.push_back({"BreakingHead", "BREAKING", 3});
        } else if (firstThree == "!hh") {
            //Headline head
            tickerText.push_back({"Head", "HEADLINES", 3});
        } else if (firstThree == "!ii") {
            //Interactive head
            tickerText.push_back({"BlueHead", "INTERACTIVE", 3});
        }
    }
    //Send the ticker text to the ticker
    TickerSequence = tickerText;
}

static void getTickerTextTable(const Value& data) {
    std::vector<TickerItem> tickerText = {{"Head", text(data["DefaultText"]).value_or(""), 1},
                                          {"Head", "HEADLINES", 3}};

    const Value& list = data["Text"];
    if (!list.isTable()) return;
    const Value& limit = data["Limit"];
    if (!limit.isNumber() && !list.arr().empty()) return;

    int i = 0;
    for (const Value& v : list.arr()) {
        if (v.isNil()) break;  // ipairs stops at the first hole
        ++i;
        if (limit.num() != 0 && i > limit.num()) break;
        if (const Text line = text(v)) tickerText.push_back({"Normal", *line, 5});
    }

    TickerSequence = tickerText;
}

static void headline(const Value& data) {
    //The "Election 24 Viz" look answers its own requests (see election24.cpp)
    if (E24::Active && E24::request(data)) return;

    const std::string type = data["Type"].str();
    const Text body = text(data["Text"]);  // data.Text
    const bool regional = data["Regional"].truthy();

    if (type == "Show-Headline") {
        if (body) {
            if (!regional) {
                PlayoutShowHeadline(*body, text(data["Style"]));
                KeepBottomText = *body;
            } else {
                ShowShitHeadlines(*body);
            }
        }
    }

    if (type == "Next-Headline" && body) {
        PlayoutNextHeadline(*body);
        KeepBottomText = *body;
    }

    if (type == "Hide-Headline") {
        if (!regional)
            HideHeadline();
        else
            RemoveShitHeadline();
    }

    if (type == "Show-Headline-KeepText") PlayoutShowHeadline(KeepBottomText);

    if (type == "Show-TitleLogo") ShowTitleLogo(data["Style"].str());

    if (type == "Hide-TitleLogo") HideTitleLogo();

    if (type == "Show-TitleLogoInstant") ShowTitleLogoInstant();

    if (type == "Hide-TitleLogoInstant") HideTitleLogoInstant();

    if (type == "ShowLowerThird") ShowLowerThirdFull();

    if (type == "HideLowerThird") HideLowerThirdFull();

    if (type == "Show-PlaceName" && body) ShowPlaceName(*body, data["Side"].str(), text(data["Text2"]));

    if (type == "Show-PlaceNameWithTime" && body) {
        const std::optional<double> offset = number(data["Offset"]);
        // hours; os.date failed on times it cannot represent
        if (offset && std::fabs(*offset) < 1e7) ShowPlaceNameWithTime(*body, *offset, data["Side"].str(), text(data["Text2"]));
    }

    if (type == "Hide-PlaceName") HidePlaceName();

    if (type == "Show-PresenterName" && body) {
        if (LowerThirdFull.PresenterNameShowing) {
            UpdatePresenterName(*body);
        } else {
            LowerThirdFull.PresenterName.Text = *body;
            ShowPresenterName();
        }
    }

    if (type == "Hide-PresenterName") HidePresenterName();

    if (type == "Flash") Flash();

    if (type == "Wipe") ShowTransition();

    if (type == "Set-ProgramBadge") {
        const Text tcolor = text(data["TextColor"]), bcolor = text(data["BackgroundColor"]);
        if (body && tcolor && bcolor) {
            if (LowerThirdFull.ProgramBadgeShowing) {
                HideProgramBadge();
                Timer.after(0.5, [t = *body, tc = *tcolor, bc = *bcolor] {
                    SetProgramBadge(t, tc, bc);
                    ShowProgramBadge(t, LowerThirdFull.ProgramBadge.tcol, LowerThirdFull.ProgramBadge.bcol);
                });
                return;
            }

            SetProgramBadge(*body, *tcolor, *bcolor);
        }
    }

    if (type == "Show-ProgramBadge") {
        const Text tcolor = text(data["TextColor"]), bcolor = text(data["BackgroundColor"]);
        if (body && tcolor && bcolor) ShowProgramBadge(*body, stringToTable(*tcolor), stringToTable(*bcolor));
    }

    if (type == "Hide-ProgramBadge") HideProgramBadge();

    if (type == "Hide-Clock") HideLowerThirdClock();

    if (type == "Show-Clock") ShowLowerThirdClock();

    if (type == "Show-TickerOnly") ShowTickerOnly();

    if (type == "Hide-TickerOnly") HideTickerOnly();

    if (type == "Toggle-Backdrop") ToggleBackdrop();

    if (type == "Toggle-WindowMode") ToggleWindowMode();

    if (type == "Remove-ProgramBadge") RemoveProgramBadge();

    if (type == "Load-AVPlayout") {
        const Text vid = text(data["vid"]), aud = text(data["aud"]);
        if (vid && aud) LoadAVPlayoutValue(*vid, *aud, data["freeze"]);
    }

    if (type == "Play-AV") PlayAV();

    if (type == "Set-HeadlineBong") {
        if (const Text aud = text(data["aud"])) SetHeadlineBong(*aud);
    }

    if (type == "Play-HeadlineBong") PlayHeadlineBong();

    if (type == "Stop-HeadlineBong") StopHeadlineBong();

    if (type == "FadeOut-HeadlineBong") FadeOutHeadlineBong();

    if (type == "Set-Branding") setBranding(data);

    if (type == "SetStyle") setStyle(data["Style"].str());

    if (type == "Show-BreakingTitle" && body) ShowBreakingTitle(*body);

    if (type == "Advance-BreakingTitle") AdvanceBreakingTitle();

    if (type == "Show-BreakingLowerThird" && data["Text"].isString()) {
        //Split the text into a table by new line
        std::vector<std::string> split = lines(data["Text"].str());

        //Remove first item from table and put it in a var
        if (split.empty()) return;
        const std::string first = split.front();
        split.erase(split.begin());

        //Shows the strap, or changes its text if it is already up (one line or two lines)
        ShowBreakingLowerThird(first, split);
    }

    if (type == "Hide-BreakingLowerThird") HideBreakingLowerThird();

    if (type == "BulletinSetup") bulletinSetup(data);

    if (type == "Show-CreditBadge" && body) ShowCreditBadge(*body);

    if (type == "Hide-CreditBadge") HideInfoBadge();

    if (type == "Show-SocialsBadge" && body) ShowInfoBadge(*body);

    if (type == "Hide-SocialsBadge") HideInfoBadge();

    if (type == "Show-LowerThirdText" && data["Text"].isString()) {
        //Split the text into a table by new line
        std::vector<std::string> split = lines(data["Text"].str());

        //Remove first item from table and put it in a var
        if (split.empty()) return;  // no title: the Lua failed measuring it
        const std::string first = split.front();
        split.erase(split.begin());

        //The text strap is up: change its text in place, from one line to two lines and back too
        if (LowerThirdFull.LowerThirdTitleShowing) {
            UpdateTextStrap(first, split);
            return;
        }

        Text boxText = text(data["BoxText"]);
        if (boxText && boxText->empty()) boxText.reset();

        ShowLowerThirdText(first, split, boxText, rgba(60.0 / 255, 60.0 / 255, 60.0 / 255, 1), rgba(1, 1, 1, 1));
    }

    if (type == "Hide-LowerThirdText") HideLowerThirdText();

    if (type == "ToggleL3") {
        if (LowerThirdFull.LowerThirdShowing)
            HideLowerThirdFull();
        else
            ShowLowerThirdFull();
    }

    if (type == "KillTicker") {
        if (body)
            KillTicker(*body);
        else if (!TickerRunning)
            DontRunTicker = true;  // all the Lua did with no text before the ticker ran
    }

    if (type == "ResumeTicker") ResumeTicker();

    if (type == "GetTickerText") getTickerText(data);

    if (type == "GetTickerTextTable") getTickerTextTable(data);
}

void initRequests() {
    server.on("connect", [](const Value&) {
        std::printf("viz Connected\n");
        fadeWaterMark(0);
    });

    server.on("disconnect", [](const Value&) {
        std::printf("viz Disconnected\n");
        fadeWaterMark(1);
    });

    server.on("headline", headline);
}
