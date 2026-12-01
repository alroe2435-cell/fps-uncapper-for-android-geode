#pragma once
#include <Geode/Geode.hpp>
#include <atomic>
#include <cstdint>

// Cached settings, read by the render thread every frame without touching the
// Geode settings map. refreshConfig() re-reads them (called ~1x/second and
// whenever our own UI changes something).
struct FPSConfig {
    std::atomic<bool>    override_{true};
    std::atomic<bool>    unlimited{true};
    std::atomic<int>     cap{240};
    std::atomic<bool>    smooth{true};
    std::atomic<bool>    vsyncOff{true};
    std::atomic<bool>    hideParticles{false};
    std::atomic<bool>    dirty{true}; // interval / vsync must be re-applied on the GL thread
};

FPSConfig& cfg();
void refreshConfig();

// Floating button (persists across scenes, draggable)
void ensureFloatingButton();
void updateFloatingButtonVisibility();

// Settings UI
void openFPSSettings();