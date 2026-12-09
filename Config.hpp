#pragma once
#include <Geode/Geode.hpp>
#include <atomic>
#include <cstdint>

struct FPSConfig {
    std::atomic<bool>    override_{true};
    std::atomic<bool>    unlimited{false};
    std::atomic<int>     cap{470};
    std::atomic<bool>    smooth{true};
    std::atomic<bool>    vsyncOff{true};
    std::atomic<bool>    threadBoost{true};
    std::atomic<bool>    hideParticles{true};
    std::atomic<bool>    removeGlow{true};
    std::atomic<bool>    noShake{true};
    std::atomic<bool>    freeMemory{true};
    std::atomic<bool>    dirty{true};
};

FPSConfig& cfg();
void refreshConfig();
void ensureFloatingButton();
void openFPSSettings();
