#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

static void applyFps() {
    auto mod = Mod::get();
    if (!mod->getSettingValue<bool>("fps-override")) return;

    auto fps = mod->getSettingValue<int64_t>("fps-cap");
    if (fps < 30) fps = 30;

    CCDirector::get()->setAnimationInterval(1.0 / static_cast<double>(fps));
}

class $modify(FpsMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        applyFps();
        return true;
    }
};

class $modify(FpsPlayLayer, PlayLayer) {
    void setupHasCompleted() {
        PlayLayer::setupHasCompleted();
        applyFps();
    }
};
