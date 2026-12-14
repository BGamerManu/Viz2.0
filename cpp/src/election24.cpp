//"Election 24 Viz - Experimental": a second look for the News Bar, straps, LIVE bug and headline, after the BBC Election 2024
//graphics, with the name and the colours of the branding (BBC News, not BBC Election).
//It is switched on by Set-Branding with Style = "election24". While it is on, the requests of the classic graphics are answered
//here (E24::request) and the classic News Bar, straps, bug and headline are not drawn. No badges, no vote panels.
//
//Sizes, colours and timings come from the frames of the video https://youtu.be/30-SS2-rtIk:
//  * the News Bar is a header (logo and channel name) on top of a white bar; a strap is the BODY that opens between them,
//    the header rides up with it
//  * a strap that changes: the text fades out in 0.2 s, the colour fades in 0.25 s, the new text fades in 0.2 s (and drifts up 5 px)
//  * BREAKING / headline: BREAKING rolls up behind the header in 0.2 s, the white BREAKING tag is wiped in 0.35 s, the headline fades in
//  * LIVE bug: it closes (and opens) in 0.25 s as a mask rising from its bottom edge
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <functional>

#include "viz.hpp"

namespace E24 {
bool Active = false;
}

namespace {

//------------------------------------------------------------------------------------------------- layout and colours

//(1920x1080: strap and bar between x 69 and 1851, header 54 high, body 167 high, white bar from y 988 to 1038)
const double L = 69, R = 1851;
const double HEADER_H = 54, BODY_H = 167;
const double BAR_TOP = 988, BAR_H = 50;
const double CLOCK_W = 144;
const double BAR_HIDDEN = 120;

//The header is the strap colour at 59%, the body fades to 94.5% of it towards its bottom, the BREAKING strap is one flat colour
const double HEADER_DARK = 0.59, BODY_FADE = 0.055;
const double BAR_WHITE[3] = {250 / 255.0, 251 / 255.0, 248 / 255.0};
const std::array<double, 3> DEFAULT_BREAKING = {177 / 255.0, 0, 0};

Font* font(const char* file, int size) {  // cached by gfx
    return gfx::font(std::string("fonts/") + file + ".ttf", size);
}

//The biggest font (down to minSize) in which text fits maxW
Font* fit(const std::string& text, const char* file, int size, int minSize, double maxW) {
    while (size > minSize && font(file, size)->getWidth(text) > maxW) size = size - 2;
    return font(file, size);
}

//(the Lua would stop with an error if the branding had left no colour: the theme colour is used instead)
Col theme() { return Headline.BBCBox.col ? Headline.BBCBox.col : ThemeColor; }

std::array<double, 3> breakingColour() { return BreakingColor ? *BreakingColor : DEFAULT_BREAKING; }

double mix(double a, double b, double p) { return a + (b - a) * p; }

Rgba rgb(const Rgba& c, double k, double a = 1) { return {c[0] * k, c[1] * k, c[2] * k, a}; }

//------------------------------------------------------------------------------------------------- state

struct Content {  //{mode = "lines", lines = {...}} or {mode = "title", t1, t2, hasHeadline}
    std::string mode;
    std::vector<std::string> lines;
    std::string t1, t2;
    bool hasHeadline = false;
};
using ContentPtr = std::shared_ptr<Content>;
using Tag = std::optional<std::string>;

struct {
    double off = BAR_HIDDEN;
    bool barUp = false;  //off: 0 on screen, BAR_HIDDEN out of sight (header, body and bar move together)
    double bodyH = 0;    //how far the strap is open
    struct {
        std::string kind;  //"" (nil), "text", "name" or "breaking"
        ContentPtr c;
        Tag tag;
        double tagP = 0;              //white tag in the header and how much of it is wiped in
        double alpha = 1, drift = 0;  //text fade and its small drift up
        double mix = 0;               //0 strap colour, 1 BREAKING colour
        double word = 0, headline = 0;  //title mode: BREAKING rolled out (1 up, -1 down) and how visible the headline is
        int gen = 0;
    } strap;
    struct {
        double p = 0;
        bool live = false;
        std::string place;
        bool time = false;
        double timeOffset = 0;
        std::string side = "left";
    } bug;
    struct {
        std::string text;
        double textY = 0, tagP = 0, shade = 0, alpha = 0;
        int gen = 0;
    } headline;
} S;

//------------------------------------------------------------------------------------------------- tweens (their own, not the
//timers of the ticker: StopTicker clears every timer of the program)

using Ease = double (*)(double);
double linear(double t) { return t; }
double quadout(double t) { return 1 - (1 - t) * (1 - t); }
double cubicout(double t) { return 1 - std::pow(1 - t, 3); }
double cubicin(double t) { return std::pow(t, 3); }

struct Tween {
    double* value;
    double to, dur;
    Ease ease;
    double t0;
    std::optional<double> from;
};
struct After {
    double at;
    std::function<void()> fn;
};
std::vector<Tween> tweens;
std::vector<After> timers;

//the value goes to `to` in dur seconds (after delay); another tween of the same value is dropped
void tween(double& value, double to, double dur, Ease ease = cubicout, double delay = 0) {
    for (size_t i = tweens.size(); i-- > 0;)
        if (tweens[i].value == &value) tweens.erase(tweens.begin() + i);
    tweens.push_back({&value, to, dur, ease, bb::getTime() + delay, std::nullopt});
}

void after(double delay, std::function<void()> fn) { timers.push_back({bb::getTime() + delay, std::move(fn)}); }

void update() {
    double now = bb::getTime();
    for (size_t i = tweens.size(); i-- > 0;) {
        Tween& tw = tweens[i];
        if (now >= tw.t0) {
            if (!tw.from) tw.from = *tw.value;
            double p = std::min(1.0, (now - tw.t0) / tw.dur);
            *tw.value = *tw.from + (tw.to - *tw.from) * tw.ease(p);
            if (p >= 1) tweens.erase(tweens.begin() + i);
        }
    }
    for (size_t i = timers.size(); i-- > 0;) {
        if (i < timers.size() && now >= timers[i].at) {
            auto fn = std::move(timers[i].fn);
            timers.erase(timers.begin() + i);
            fn();
        }
    }
}

//------------------------------------------------------------------------------------------------- drawing

void drawLogo(double x, double y, double w, double h, const Col& boxCol) {
    if (CustomLogo) {
        DrawCustomLogo(x, y, w, h, boxCol);
    } else {
        ImagePtr image = gillMode ? BBCSmallGill : BBCSmall;
        double scale = w / image->width();
        gfx::setColor(1, 1, 1, 1);
        gfx::draw(image, x, y + (h - image->height() * scale) / 2, 0, scale, scale);
    }
}

//Colours of the strap right now
struct StrapColours {
    Rgba body;
    double dark, fade;
};
StrapColours strapColours() {
    Col t = theme();
    auto b = breakingColour();
    double m = S.strap.mix;
    Rgba body = {mix((*t)[0], b[0], m), mix((*t)[1], b[1], m), mix((*t)[2], b[2], m), 1};
    return {body, mix(HEADER_DARK, 1, m), mix(BODY_FADE, 0, m)};
}

//The clock box: the strap colour a little brighter, the strap colour itself on the BREAKING strap
Rgba clockColour() {
    Col t = theme();
    auto b = breakingColour();
    double m = S.strap.mix;
    return {mix(std::min(1.0, (*t)[0] * 1.15), b[0], m), mix(std::min(1.0, (*t)[1] * 1.15), b[1], m),
            mix(std::min(1.0, (*t)[2] * 1.15), b[2], m), 1};
}

//Baselines measured on the video, from the top of the body; the text is drawn where the body is fully open
void put(const std::string& text, Font* f, double baseline, double bodyTop, double dy = 0) {
    gfx::setFont(f);
    gfx::print(text, L + 30, bodyTop + baseline - f->getBaseline() + dy);
}

void drawHeader(double y0, const Rgba& col, double dark) {
    auto& s = S.strap;
    gfx::setColor(rgb(col, dark));
    gfx::rectangle(L, y0, R - L, HEADER_H);

    drawLogo(L + 20, y0 + 12, 111, 32, rgba(col[0], col[1], col[2]));
    const std::string& channel = Headline.BBCText.Text;
    Font* f = font("ReithSansMd", 34);
    gfx::setColor(1, 1, 1, 1);
    gfx::setFont(f);
    double cx = L + 20 + 111 + 15;
    gfx::print(channel, cx, y0 + (HEADER_H - f->getHeight()) / 2);

    //The white tag (box text, BREAKING) is wiped in from its right end
    if (s.tag && !s.tag->empty() && s.tagP > 0.001) {
        Font* tf = font("ReithSansMd", 30);
        double w = tf->getWidth(*s.tag) + 24;
        double tx = cx + f->getWidth(channel) + 14;
        gfx::setScissor(tx + w * (1 - s.tagP), y0, w * s.tagP + 1, HEADER_H);
        gfx::setColor(1, 1, 1, 1);
        gfx::rectangle(tx, y0 + 5, w, HEADER_H - 10);
        gfx::setColor(rgb(col, 1));
        gfx::setFont(tf);
        gfx::print(*s.tag, tx + 12, y0 + (HEADER_H - tf->getHeight()) / 2);
        gfx::setScissor();
    }
}

void drawBody(double bodyTop, const Rgba& col, double fade) {
    auto& s = S.strap;
    const Content* c = s.c.get();
    //The body is a window on a strap that is fully open: its gradient and its text stay where they are
    gfx::setScissor(L, bodyTop + BODY_H - S.bodyH, R - L, S.bodyH);
    gfx::setColor(1, 1, 1, 1);
    gfx::gradient(L, bodyTop, R - L, BODY_H, rgb(col, 1), rgb(col, 1 - fade));
    if (c) {
        double maxW = R - L - 60;
        double drift = s.drift;
        gfx::setColor(1, 1, 1, s.alpha);
        if (c->mode == "title") {
            //BREAKING rolls out behind the header, the headline fades in
            put(c->t1, font("ReithSansBd", 92), 106, bodyTop, -s.word * BODY_H);
            gfx::setColor(1, 1, 1, s.alpha * s.headline);
            put(c->t2, fit(c->t2, "ReithSerifMd", 58, 36, maxW), 100, bodyTop, drift);
        } else {
            size_t n = c->lines.size();
            if (n == 1) {
                put(c->lines[0], fit(c->lines[0], "ReithSansMd", 56, 36, maxW), 77, bodyTop, drift);
            } else if (n == 2) {
                //Name and job, or title and the line under it
                put(c->lines[0], fit(c->lines[0], "ReithSansMd", 68, 36, maxW), 77, bodyTop, drift);
                put(c->lines[1], font("ReithSansRg", 37), 128, bodyTop, drift);
            } else if (n >= 3) {
                put(c->lines[0], fit(c->lines[0], "ReithSansMd", 56, 36, maxW), 64, bodyTop, drift);
                put(c->lines[1], font("ReithSansRg", 34), 106, bodyTop, drift);
                put(c->lines[2], font("ReithSansRg", 34), 146, bodyTop, drift);
            }
        }
    }
    gfx::setScissor();
}

void drawBar(double y) {
    bool clock = LowerThirdClock.ShowClock;
    double textRight = clock ? R - CLOCK_W - 10 : R - 20;

    gfx::setColor(BAR_WHITE[0], BAR_WHITE[1], BAR_WHITE[2], (*LowerThirdFull.WhitePart.col)[3]);
    gfx::rectangle(L, y, R - L, BAR_H);

    gfx::setScissor(L, y, textRight - L, BAR_H);
    //The small square and the text of the ticker move as the ticker engine says (Ticker.lua)
    const TickerBlockT& block = LowerThirdFull.TickerBlock;
    const LineT& text = LowerThirdFull.TickerText;
    gfx::setColor(rgb(*theme(), 0.5, (*block.col)[3]));
    gfx::rectangle(L + 18, y + 20 + (block.y - 1005), 9, 9);

    gfx::setColor(text.col);
    bool bold = text.Text == "HEADLINES" || text.Text == "INTERACTIVE";
    gfx::setFont(bold ? TickerFontBold : TickerFont);
    gfx::print(text.Text, L + 40, y + 3 + (text.y - 986));
    gfx::setScissor();

    if (clock) {
        gfx::setColor(clockColour());
        gfx::rectangle(R - CLOCK_W, y, CLOCK_W, BAR_H);
        gfx::setColor(1, 1, 1, 1);
        Font* cf = font("ReithSansMd", 32);
        gfx::setFont(cf);
        gfx::printf(LowerThirdClock.text, R - CLOCK_W, y + (BAR_H - cf->getHeight()) / 2, CLOCK_W, "center");
    }
}

void drawNewsBar() {
    if (S.off >= BAR_HIDDEN) return;
    StrapColours c = strapColours();
    double barY = BAR_TOP + S.off;
    drawBar(barY);
    if (S.bodyH > 0.5) drawBody(barY - BODY_H, c.body, c.fade);
    drawHeader(barY - S.bodyH - HEADER_H, c.body, c.dark);
}

void drawBug(bool right) {
    auto& bug = S.bug;
    if (bug.p <= 0.005) return;
    Font* f = font("ReithSansMd", 30);
    double gap = 14;
    double w = 28 + (bug.live ? f->getWidth("LIVE") + gap : 0) + f->getWidth(bug.place);
    std::optional<std::string> time;
    if (bug.time) time = bb::dateHM(bug.timeOffset);
    if (time) w = w + gap + f->getWidth(*time);
    double x = right ? R - w : L;
    double y = 80, h = 44;

    //The box is a window that opens from (and closes to) its bottom edge
    gfx::setScissor(x, y + h * (1 - bug.p), w, h * bug.p);
    gfx::setColor(rgb(*theme(), HEADER_DARK));
    gfx::rectangle(x, y, w, h);
    gfx::setFont(f);
    double tx = x + 14;
    double ty = y + (h - f->getHeight()) / 2;
    if (bug.live) {
        gfx::setColor(0.36, 0.74, 0.96, 1);
        gfx::print("LIVE", tx, ty);
        tx = tx + f->getWidth("LIVE") + gap;
    }
    gfx::setColor(1, 1, 1, 1);
    gfx::print(bug.place, tx, ty);
    if (time) gfx::print(*time, tx + f->getWidth(bug.place) + gap, ty);
    gfx::setScissor();
}

void drawHeadline() {
    auto& h = S.headline;
    if (h.shade > 0.005) {
        //A darker bottom to read the headline
        gfx::setColor(0, 0, 0, h.shade * 0.6);
        gfx::draw(Fader, 0, 0, 0, 1.5, 1.5);
    }
    if (h.text.empty()) return;

    Font* tag = font("ReithSansMd", 34);
    const std::string& channel = Headline.BBCText.Text;
    double w = 18 + 111 + 15 + tag->getWidth(channel) + 18;
    double y = 789;

    if (h.tagP > 0.005) {
        gfx::setScissor(240, y, w * h.tagP, 48);
        gfx::setColor(rgb(*theme(), HEADER_DARK));
        gfx::rectangle(240, y, w, 48);
        drawLogo(240 + 18, y + 8, 111, 32, theme());
        gfx::setColor(1, 1, 1, 1);
        gfx::setFont(tag);
        gfx::print(channel, 240 + 18 + 111 + 15, y + (48 - tag->getHeight()) / 2);
        gfx::setScissor();
    }

    //The headline rolls up from below its box (and out of it)
    Font* f = fit(h.text, "ReithSansMd", 92, 48, R - 240 - 40);
    gfx::setScissor(0, y + 54, 1920, 150);
    gfx::setColor(1, 1, 1, 1);
    gfx::setFont(f);
    gfx::print(h.text, 240, y + 60 + h.textY);
    gfx::setScissor();
}

//------------------------------------------------------------------------------------------------- the News Bar and the strap

void hideHeadline();

void showBar() {
    if (S.barUp) return;
    if (S.headline.alpha > 0.5) {
        //The headline goes first, as in the classic graphics
        hideHeadline();
        after(0.6, showBar);
        return;
    }
    S.barUp = true;
    LowerThirdFull.LowerThirdShowing = true;
    tween(S.off, 0, 0.5, cubicout);
    after(0.5, [] {
        if (!S.barUp) return;
        TickerI = 0;
        StartTicker();
    });
}

void hideBar() {
    if (!S.barUp) return;
    S.barUp = false;
    StopTicker();
    LowerThirdFull.LowerThirdShowing = false;
    //A strap that is up closes first
    tween(S.off, BAR_HIDDEN, 0.45, cubicin, !S.strap.kind.empty() ? 0.45 : 0);
}

void hideStrap() {
    auto& s = S.strap;
    if (s.kind.empty()) return;
    s.kind.clear();
    s.gen = s.gen + 1;
    int gen = s.gen;
    tween(s.alpha, 0, 0.15, quadout);
    tween(s.tagP, 0, 0.2, quadout);
    tween(S.bodyH, 0, 0.4, cubicin, 0.1);
    tween(s.mix, 0, 0.3, linear, 0.3);
    after(0.55, [gen] {
        if (S.strap.gen == gen) {
            S.strap.c.reset();
            S.strap.tag.reset();
        }
    });
}

//What the strap says, and what it is: "text", "name" or "breaking" (content mode "lines" or "title")
void setStrap(const std::string& kind, const ContentPtr& content, const Tag& tag) {
    auto& s = S.strap;
    if (S.headline.alpha > 0.5) {
        hideHeadline();
        after(0.6, [kind, content, tag] { setStrap(kind, content, tag); });
        return;
    }
    s.gen = s.gen + 1;
    int gen = s.gen;
    double mixTo = kind == "breaking" ? 1 : 0;

    if (s.kind.empty()) {
        //Opens: the body opens between header and bar, then the text fades in
        s.kind = kind;
        s.c = content;
        s.tag = tag;
        s.tagP = 0;
        s.mix = mixTo;
        s.alpha = 0;
        s.drift = 5;
        s.word = 0;
        s.headline = content->mode == "title" ? 0 : 1;
        tween(S.bodyH, BODY_H, 0.5, cubicout);
        tween(s.alpha, 1, 0.2, cubicout, 0.3);
        tween(s.drift, 0, 0.25, cubicout, 0.3);
        if (tag) tween(s.tagP, 1, 0.35, cubicout, 0.45);
        return;
    }

    //Changes: the text fades out, the colour changes, the new text fades in
    bool colourChange = std::abs(s.mix - mixTo) > 0.01;
    s.kind = kind;
    tween(s.alpha, 0, 0.18, quadout);
    tween(s.tagP, 0, 0.2, quadout);
    if (colourChange) tween(s.mix, mixTo, 0.25, linear, 0.06);
    after(0.22, [gen, content, tag] {
        auto& s = S.strap;
        if (s.gen != gen) return;
        s.c = content;
        s.tag = tag;
        s.word = 0;
        s.headline = content->mode == "title" ? 0 : 1;
        s.drift = 5;
    });
    //(a later tween of the same value would replace the fade out, so the way in is started when its time comes)
    double back = colourChange ? 0.42 : 0.3;
    after(back, [gen] {
        auto& s = S.strap;
        if (s.gen != gen) return;
        tween(s.alpha, 1, 0.18, cubicout);
        tween(s.drift, 0, 0.25, cubicout);
    });
    if (tag) {
        after(back + 0.1, [gen] {
            auto& s = S.strap;
            if (s.gen == gen) tween(s.tagP, 1, 0.35, cubicout);
        });
    }
}

//BREAKING / headline: the word BREAKING rolls out and the headline comes in (and back)
void advanceTitle() {
    auto& s = S.strap;
    const Content* c = s.c.get();
    if (s.kind != "breaking" || !c || c->mode != "title" || !c->hasHeadline) return;
    if (s.headline < 0.5) {
        s.drift = 5;
        tween(s.word, 1, 0.22, cubicin);
        s.tag = "BREAKING";
        tween(s.tagP, 1, 0.35, cubicout, 0.38);
        tween(s.headline, 1, 0.22, cubicout, 0.52);
        tween(s.drift, 0, 0.25, cubicout, 0.52);
    } else {
        tween(s.headline, 0, 0.18, quadout);
        tween(s.tagP, 0, 0.25, quadout, 0.05);
        s.word = -1;
        tween(s.word, 0, 0.3, cubicout, 0.3);
    }
}

//------------------------------------------------------------------------------------------------- bug and headline

const char* const SPACE = " \t\n\v\f\r";  // Lua %s

std::string ltrim(const std::string& s) {
    size_t i = s.find_first_not_of(SPACE);
    return i == std::string::npos ? std::string() : s.substr(i);
}
std::string rtrim(const std::string& s) {
    size_t i = s.find_last_not_of(SPACE);
    return i == std::string::npos ? std::string() : s.substr(0, i + 1);
}

//A value the Lua would have failed on as a text (number, table, true): the request is ignored
bool notText(const Value& v) { return v.truthy() && !v.isString(); }

void setBug(const Value& data, bool withTime) {
    auto& bug = S.bug;
    if (notText(data["Text"])) return;
    double offset = 0;
    if (withTime) {
        const Value& o = data["Offset"];
        if (o.isNumber()) {
            offset = o.num();
        } else if (o.isString()) {  // Lua turns a numeric string into a number
            char* end = nullptr;
            offset = std::strtod(o.str().c_str(), &end);
            if (end == o.str().c_str() || !ltrim(end).empty()) return;
        } else if (o.truthy()) {
            return;
        }
        offset = offset * 3600;
        if (!(std::abs(offset) < 1e10)) return;  // NaN, inf or out of the range of a date
    }
    std::string text = data["Text"].str();
    bug.live = text.compare(0, 4, "LIVE") == 0;
    bug.place = ltrim(bug.live ? text.substr(4) : text);
    bug.time = withTime;
    bug.timeOffset = offset;
    const Value& side = data["Side"];
    bug.side = side.truthy() ? side.str() : "left";
    tween(bug.p, 1, 0.25, cubicout);
}

void showHeadline(const std::string& text) {
    std::string line = text;
    std::replace(line.begin(), line.end(), '|', ' ');
    line = rtrim(ltrim(line));
    if (line.empty()) return;
    auto& h = S.headline;
    h.gen = h.gen + 1;
    int gen = h.gen;

    double delay = 0;
    if (S.barUp || !S.strap.kind.empty()) {
        //The News Bar goes first, as in the classic graphics
        Value request = Value::table();
        request.set("Type", "HideLowerThird");
        E24::request(request);
        delay = 1.0;
    } else if (h.alpha > 0.5) {
        //Another headline is up: it rolls out first
        tween(h.textY, -36, 0.12, cubicin);
        tween(h.tagP, 0, 0.15, quadout);
        delay = 0.3;
    }
    h.alpha = 1;
    after(delay, [gen, line] {
        auto& h = S.headline;
        if (h.gen != gen) return;
        h.text = line;
        h.textY = 36;
        tween(h.textY, 0, 0.3, cubicout);
        tween(h.tagP, 1, 0.3, cubicout, 0.12);
        tween(h.shade, 1, 0.3, cubicout);
    });
}

void hideHeadline() {
    auto& h = S.headline;
    h.gen = h.gen + 1;
    h.alpha = 0;
    tween(h.textY, -36, 0.12, cubicin);
    tween(h.tagP, 0, 0.15, quadout);
    tween(h.shade, 0, 0.3, quadout);
}

//------------------------------------------------------------------------------------------------- requests

//The non blank lines of the text
std::vector<std::string> lines(const std::string& text) {
    std::vector<std::string> list;
    for (size_t i = 0; i < text.size();) {
        size_t j = std::min(text.find_first_of("\r\n", i), text.size());
        std::string line = text.substr(i, j - i);
        if (line.find_first_not_of(SPACE) != std::string::npos) list.push_back(line);
        i = j + 1;
    }
    return list;
}

ContentPtr linesContent(std::vector<std::string> list) {
    auto c = std::make_shared<Content>();
    c->mode = "lines";
    c->lines = std::move(list);
    return c;
}

}  // namespace

void DrawElection24() {
    update();
    drawHeadline();
    drawNewsBar();
    const std::string& side = S.bug.side;
    if (side == "right" || side == "both") drawBug(true);
    if (side != "right") drawBug(false);
    gfx::setScissor();
}

namespace E24 {

//Answers the request and returns true, or returns false when the classic graphics must answer it
bool request(const Value& data) {
    const std::string& t = data["Type"].str();

    if (t == "ShowLowerThird" || t == "Show-TickerOnly") {
        showBar();
    } else if (t == "HideLowerThird" || t == "Hide-TickerOnly") {
        hideStrap();
        hideBar();
    } else if (t == "ToggleL3") {
        if (S.barUp) {
            hideStrap();
            hideBar();
        } else {
            showBar();
        }
    } else if (t == "Show-Clock") {
        LowerThirdClock.ShowClock = true;
    } else if (t == "Hide-Clock") {
        LowerThirdClock.ShowClock = false;

    } else if (t == "Show-LowerThirdText") {
        auto list = lines(data["Text"].str());
        if (list.empty()) return true;
        if (list.size() > 3) list.resize(3);
        const Value& box = data["BoxText"];
        Tag tag;
        if (box.isString() && !box.str().empty()) {
            tag = box.str();
        } else if (box.isNumber()) {
            char number[32];
            std::snprintf(number, sizeof number, "%.14g", box.num());
            tag = number;
        }
        setStrap("text", linesContent(list), tag);
    } else if (t == "Hide-LowerThirdText" || t == "Hide-BreakingLowerThird" || t == "Hide-PresenterName") {
        hideStrap();

    } else if (t == "Show-PresenterName") {
        auto list = lines(data["Text"].str());
        if (list.empty()) return true;
        if (list.size() > 2) list.resize(2);
        setStrap("name", linesContent(list), std::nullopt);

    } else if (t == "Show-BreakingTitle") {
        auto& s = S.strap;
        if (notText(data["Text"])) return true;
        std::string headline = rtrim(ltrim(data["Text"].str()));
        if (s.kind == "breaking" && s.c && s.c->mode == "title") {
            //Strap already up: the headline changes (BREAKING stays or comes back)
            s.c->t2 = headline;
            s.c->hasHeadline = !headline.empty();
            if (s.headline > 0.5 && headline.empty()) advanceTitle();
        } else {
            auto c = std::make_shared<Content>();
            c->mode = "title";
            c->t1 = "BREAKING";
            c->t2 = headline;
            c->hasHeadline = !headline.empty();
            setStrap("breaking", c, std::nullopt);
        }
    } else if (t == "Advance-BreakingTitle") {
        advanceTitle();
    } else if (t == "Show-BreakingLowerThird") {
        auto list = lines(data["Text"].str());
        if (list.empty()) return true;
        if (list.size() > 3) list.resize(3);
        setStrap("breaking", linesContent(list), "BREAKING");

    } else if (t == "Show-PlaceName") {
        setBug(data, false);
    } else if (t == "Show-PlaceNameWithTime") {
        setBug(data, true);
    } else if (t == "Hide-PlaceName") {
        tween(S.bug.p, 0, 0.25, cubicin);

    } else if (t == "Show-Headline" || t == "Next-Headline" || t == "Show-Headline-KeepText") {
        if (data["Regional"].isTrue()) return false;
        std::string text;
        if (t == "Show-Headline-KeepText") {
            text = KeepBottomText;
        } else {
            if (notText(data["Text"])) return true;
            text = data["Text"].str();
            KeepBottomText = text;
        }
        showHeadline(text);
    } else if (t == "Hide-Headline") {
        if (data["Regional"].isTrue()) return false;
        hideHeadline();
    } else {
        return false;
    }
    return true;
}

//Called by Set-Branding with Style = "election24" or anything else (the classic graphics)
void setActive(bool active) {
    if (Active == active) return;
    Active = active;

    //Nothing of the other look stays on screen (StopTicker clears every timer, so only when a ticker is running)
    if (TickerRunning) StopTicker();
    HideLowerThirdFullInstant();
    HidePlaceNameInstant();
    HideHeadlineInstant();
    HideLowerThirdClockInstant();
    LowerThirdClockShowing = false;

    tweens.clear();
    timers.clear();
    S.off = BAR_HIDDEN;
    S.barUp = false;
    S.bodyH = 0;
    S.strap.kind.clear();
    S.strap.c.reset();
    S.strap.tag.reset();
    S.strap.mix = 0;
    S.bug.p = 0;
    S.headline.text.clear();
    S.headline.alpha = 0;
    S.headline.shade = 0;
    S.headline.tagP = 0;
    LowerThirdFull.LowerThirdShowing = false;
    LowerThirdFullShowing = false;
}

}  // namespace E24
