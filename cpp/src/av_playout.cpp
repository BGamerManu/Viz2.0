// Port of AVplayout.lua
#include "viz.hpp"

static std::shared_ptr<bb::Video> VideoChannel;
static std::shared_ptr<bb::Sound> AudioChannel;
static std::shared_ptr<bb::Sound> HeadlineBed;
static struct {
    double vol = 1, HeadlineVol = 1;
} AudioVol;
static std::string clipName;
static double alphaA = 0;  // alpha.a
// A Lua value: PlayAV tests "== false", which is not the same as "not true" when the request has no freeze field
static Value FreezeFrame = false;
bool AVPlayoutEnabled = false;

static bb::TimerGroup AVTimer;

// love.filesystem refuses these, so a path from the network cannot leave the game folders
static bool safePath(const std::string& path) {
    const std::string p = "/" + path + "/";
    return path.find_first_of(std::string("\\:\0", 3)) == std::string::npos && p.find("/../") == std::string::npos &&
           p.find("/./") == std::string::npos;
}

static std::shared_ptr<bb::Sound> loadSound(const std::string& name) {
    if (!safePath(name)) return nullptr;
    return bb::Sound::load("GenericPack_Viz2.0/Audio/" + name);
}

static void releaseAudio() {
    if (AudioChannel) AudioChannel->stop();
    AudioChannel.reset();
}

void initAVplayout() {
    if (bb::fs::exists("GenericPack_Viz2.0")) {
        AVPlayoutEnabled = true;
        HeadlineBed = loadSound("Headlines.wav");
    }
}

void UpdateAVplayout(double dt) {
    if (!AVPlayoutEnabled) return;
    AVTimer.update(dt);
    if (AudioChannel) AudioChannel->setVolume(AudioVol.vol);

    if (HeadlineBed) HeadlineBed->setVolume(AudioVol.HeadlineVol);
}

void DrawAVplayout() {
    if (!AVPlayoutEnabled) return;
    if (VideoChannel) {
        gfx::setColor(1, 1, 1, alphaA);
        VideoChannel->draw(0, 0);
    }
}

// freeze as it came from the network (requests.cpp calls this one)
void LoadAVPlayoutValue(const std::string& vidpath, const std::string& audpath, const Value& freeze) {
    if (!AVPlayoutEnabled) return;
    FreezeFrame = freeze;
    AudioVol.vol = 0;

    AVTimer.clear();
    VideoChannel.reset();
    releaseAudio();

    if (safePath(vidpath)) VideoChannel = bb::Video::open("GenericPack_Viz2.0/" + vidpath);
    AudioChannel = loadSound(audpath);
    if (!VideoChannel || !AudioChannel) {  // a missing file stopped the Lua with an error
        VideoChannel.reset();
        releaseAudio();
        return;
    }
    clipName = vidpath;
    if (freeze.truthy()) {
        alphaA = 1;
        VideoChannel->play();

        if (clipName == "WN_Close.ogv") ShowTitleLogoInstant();

        AVTimer.after(0.1, [] {
            if (VideoChannel) VideoChannel->pause();
        });
    } else {
        alphaA = 0;
    }
}

void LoadAVPlayout(const std::string& vidpath, const std::string& audpath, bool freeze) {
    LoadAVPlayoutValue(vidpath, audpath, Value(freeze));
}

static void fadeAlpha(double seconds, double to) { AVTimer.tween(seconds, {{&alphaA, to, nullptr}}); }

static void fadeOutAudio() {
    AVTimer.tween(7, {{&AudioVol.vol, 0.0, nullptr}}, "linear", [] { releaseAudio(); });
}

void PlayAV() {
    if (!AVPlayoutEnabled) return;
    if (VideoChannel) {
        VideoChannel->play();
        if (FreezeFrame.isBool() && !FreezeFrame.isTrue()) {
            //Fade up audio
            AVTimer.tween(1, {{&AudioVol.vol, 1.0, nullptr}}, "linear");
        } else {
            //Cut audio in
            AudioVol.vol = 1;
        }

        if (clipName == "WN_Close.ogv") {
            ShowTitleLogoInstant();
        } else if (clipName == "WN_Titles.ogv") {
            fadeAlpha(0.5, 1);
            AVTimer.after(10.3, [] { ShowTitleLogo(); });
            AVTimer.after(12.5, [] {
                fadeAlpha(0.4, 0);
                fadeOutAudio();
            });
        } else if (clipName == "NC_Titles.ogv" || clipName == "ONE_Titles1E.ogv" || clipName == "ONE_Titles6E.ogv" ||
                   clipName == "ONE_Titles10E.ogv") {
            fadeAlpha(0.5, 1);
            AVTimer.after(6, [] { ShowTitleLogo(); });
            AVTimer.after(7.5, [] {
                fadeAlpha(0.3, 0);
                AVTimer.after(8, [] { fadeOutAudio(); });
            });
        }
    }
    if (AudioChannel) AudioChannel->play();
}

void SetHeadlineBong(const std::string& audiopath) {
    if (!AVPlayoutEnabled) return;
    auto bed = loadSound(audiopath);
    if (!bed) return;  // keep the current one
    if (HeadlineBed) HeadlineBed->stop();
    HeadlineBed = bed;
}

void PlayHeadlineBong() {
    if (!AVPlayoutEnabled) return;
    AudioVol.HeadlineVol = 1;
    if (!HeadlineBed) return;
    HeadlineBed->rewind();
    HeadlineBed->play();
}

void StopHeadlineBong() {
    if (!AVPlayoutEnabled) return;
    if (HeadlineBed) HeadlineBed->stop();
}

void FadeOutHeadlineBong() {
    if (!AVPlayoutEnabled) return;
    AVTimer.tween(1, {{&AudioVol.HeadlineVol, 0.0, nullptr}}, "linear", [] {
        if (HeadlineBed) HeadlineBed->stop();
    });
}
