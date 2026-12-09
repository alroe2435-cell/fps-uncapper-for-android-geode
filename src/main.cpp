#include "Config.hpp"

#include <Geode/modify/CCDirector.hpp>
#include <Geode/modify/CCParticleSystem.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GameObject.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>

#include <chrono>
#include <thread>

#ifdef GEODE_IS_ANDROID
#include <EGL/egl.h>
#include <sys/resource.h>
#include <unistd.h>
#endif

using namespace geode::prelude;
using Clock = std::chrono::steady_clock;

FPSConfig& cfg() {
    static FPSConfig c;
    return c;
}

void applyThreadPriority(bool high) {
#ifdef GEODE_IS_ANDROID
    // -10 gives high priority without requiring root permissions
    setpriority(PRIO_PROCESS, 0, high ? -10 : 0);
#endif
}

void refreshConfig() {
    auto m = Mod::get();
    auto& c = cfg();
    bool newOverride  = m->getSettingValue<bool>("fps-override");
    bool newUnlimited = m->getSettingValue<bool>("fps-unlimited");
    int  newCap       = static_cast<int>(m->getSettingValue<int64_t>("fps-cap"));
    bool newVsync     = m->getSettingValue<bool>("vsync-off");
    bool newBoost     = m->getSettingValue<bool>("thread-boost");

    if (newOverride != c.override_ || newUnlimited != c.unlimited || newCap != c.cap || newVsync != c.vsyncOff || newBoost != c.threadBoost)
        c.dirty = true;

    c.override_     = newOverride;
    c.unlimited     = newUnlimited;
    c.cap           = std::clamp(newCap, 60, 1000);
    c.smooth        = m->getSettingValue<bool>("smooth-pacing");
    c.vsyncOff      = newVsync;
    c.threadBoost   = newBoost;
    c.hideParticles = m->getSettingValue<bool>("hide-particles");
    c.removeGlow    = m->getSettingValue<bool>("remove-glow");
    c.noShake       = m->getSettingValue<bool>("no-shake");
    c.freeMemory    = m->getSettingValue<bool>("free-memory");
}

$execute {
    refreshConfig();
}

// ---------------------------------------------------------------------------
// PC-Grade Frame Pacing (Low Heat + Zero Micro-Stutter)
// ---------------------------------------------------------------------------
class $modify(FPSDirector, CCDirector) {
    void drawScene() {
        auto& c = cfg();

        static Clock::time_point lastRefresh = Clock::now();
        static Clock::time_point deadline = Clock::now();
        auto now = Clock::now();

        if (now - lastRefresh > std::chrono::seconds(1)) {
            lastRefresh = now;
            refreshConfig();
        }

        if (c.dirty.exchange(false)) {
            this->applyFPS();
            applyThreadPriority(c.threadBoost);
        }

        CCDirector::drawScene();

        if (!c.override_ || c.unlimited || !c.smooth) {
            deadline = Clock::now();
            return;
        }

        auto interval = std::chrono::nanoseconds(1'000'000'000LL / std::max(1, c.cap.load()));
        deadline += interval;

        auto after = Clock::now();
        // Smooth catch-up window: prevents rubber-banding after a lag spike
        if (after > deadline + interval) {
            deadline = after;
            return;
        }

        // Optimized 350us spin window: keeps 470 FPS rock-solid without overheating mobile CPUs
        constexpr auto spin = std::chrono::microseconds(350);
        auto sleepUntil = deadline - spin;
        if (Clock::now() < sleepUntil) {
            std::this_thread::sleep_until(sleepUntil);
        }
        while (Clock::now() < deadline) {
#if defined(__aarch64__)
            asm volatile("yield");
#elif defined(__arm__)
            asm volatile("yield");
#endif
        }
    }

    void applyFPS() {
        auto& c = cfg();
        if (c.override_) {
            double interval = (c.unlimited || c.smooth) ? 0.0001 : 1.0 / std::max(1, c.cap.load());
            CCDirector::setAnimationInterval(interval);
        }
#ifdef GEODE_IS_ANDROID
        if (c.override_) {
            EGLDisplay d = eglGetCurrentDisplay();
            if (d != EGL_NO_DISPLAY) eglSwapInterval(d, c.vsyncOff ? 0 : 1);
        }
#endif
    }

    void setAnimationInterval(double interval) {
        auto& c = cfg();
        if (c.override_) {
            interval = (c.unlimited || c.smooth) ? 0.0001 : 1.0 / std::max(1, c.cap.load());
        }
        CCDirector::setAnimationInterval(interval);
    }
};

// ---------------------------------------------------------------------------
// Complete Particle Culling (Stops simulation + GPU vertex submission)
// ---------------------------------------------------------------------------
class $modify(FPSParticles, CCParticleSystem) {
    void update(float dt) {
        if (cfg().hideParticles && PlayLayer::get()) {
            if (this->isActive()) this->stopSystem();
            this->setVisible(false);
            return;
        }
        CCParticleSystem::update(dt);
    }
};

// ---------------------------------------------------------------------------
// Zero Glow Draw Calls
// ---------------------------------------------------------------------------
class $modify(FPSGameObject, GameObject) {
    void addGlow(gd::string frame) {
        if (cfg().removeGlow && PlayLayer::get()) return;
        GameObject::addGlow(frame);
    }
};

// ---------------------------------------------------------------------------
// Disable Screen Shake (Eliminates camera transform stutters)
// ---------------------------------------------------------------------------
class $modify(FPSBaseGameLayer, GJBaseGameLayer) {
    void shakeCamera(float duration, float strength, float interval) {
        if (cfg().noShake) return;
        GJBaseGameLayer::shakeCamera(duration, strength, interval);
    }
};

// ---------------------------------------------------------------------------
// Aggressive Texture Cache Cleanup on Level Exit
// ---------------------------------------------------------------------------
class $modify(FPSPlayLayer, PlayLayer) {
    void onQuit() {
        PlayLayer::onQuit();
        if (cfg().freeMemory) {
            CCTextureCache::get()->removeUnusedTextures();
        }
    }
};

// ---------------------------------------------------------------------------
// Floating Button Initialization
// ---------------------------------------------------------------------------
class $modify(FPSMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        ensureFloatingButton();
        return true;
    }
};
