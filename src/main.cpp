#include "Config.hpp"

#include <Geode/modify/CCDirector.hpp>
#include <Geode/modify/CCParticleSystem.hpp>
#include <Geode/modify/MenuLayer.hpp>

#include <chrono>
#include <thread>

#ifdef GEODE_IS_ANDROID
#include <EGL/egl.h>
#endif

using namespace geode::prelude;
using Clock = std::chrono::steady_clock;

FPSConfig& cfg() {
    static FPSConfig c;
    return c;
}

void refreshConfig() {
    auto m = Mod::get();
    auto& c = cfg();
    bool newOverride  = m->getSettingValue<bool>("fps-override");
    bool newUnlimited = m->getSettingValue<bool>("fps-unlimited");
    int  newCap       = static_cast<int>(m->getSettingValue<int64_t>("fps-cap"));
    bool newVsync     = m->getSettingValue<bool>("vsync-off");

    if (newOverride != c.override_ || newUnlimited != c.unlimited || newCap != c.cap || newVsync != c.vsyncOff)
        c.dirty = true;

    c.override_     = newOverride;
    c.unlimited     = newUnlimited;
    c.cap           = std::clamp(newCap, 30, 480);
    c.smooth        = m->getSettingValue<bool>("smooth-pacing");
    c.vsyncOff      = newVsync;
    c.hideParticles = m->getSettingValue<bool>("hide-particles");
    updateFloatingButtonVisibility();
}

$execute {
    refreshConfig();
}

// ---------------------------------------------------------------------------
// Frame pacing.
//
// Why 150 / 240 / 250 "feel like 30": std::sleep / the stock cocos loop only
// have ~1-4 ms of granularity, so a 4 ms target (250 FPS) alternates between
// 2 ms and 8 ms frames. The average FPS counter says 250 but the motion
// judders. We sleep for most of the time and busy-wait the last ~1.2 ms, and we
// schedule against an absolute deadline (no drift, no accumulated error).
// ---------------------------------------------------------------------------
class $modify(FPSDirector, CCDirector) {
    void drawScene() {
        auto& c = cfg();

        // Re-read settings about once per second (cheap, avoids per-frame lookups).
        static Clock::time_point lastRefresh = Clock::now();
        static Clock::time_point deadline = Clock::now();
        auto now = Clock::now();
        if (now - lastRefresh > std::chrono::seconds(1)) {
            lastRefresh = now;
            refreshConfig();
        }

        if (c.dirty.exchange(false)) {
            this->applyFPS();
        }

        CCDirector::drawScene();

        if (!c.override_ || c.unlimited || !c.smooth) {
            deadline = Clock::now();
            return;
        }

        auto interval = std::chrono::nanoseconds(1'000'000'000LL / std::max(1, c.cap.load()));
        deadline += interval;

        auto after = Clock::now();
        if (after > deadline + interval * 2) {
            // We fell behind (loading, lag spike): resync instead of rushing to catch up.
            deadline = after;
            return;
        }

        constexpr auto spin = std::chrono::microseconds(1200);
        auto sleepUntil = deadline - spin;
        if (Clock::now() < sleepUntil) {
            std::this_thread::sleep_until(sleepUntil);
        }
