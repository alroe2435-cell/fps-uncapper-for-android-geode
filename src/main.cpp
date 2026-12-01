#include <Geode/Geode.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <Geode/utils/cocos.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/CCDirector.hpp>

#ifdef GEODE_IS_ANDROID
#include <EGL/egl.h>
#endif

using namespace geode::prelude;

static void applyFps() {
    auto mod = Mod::get();
    if (!mod->getSettingValue<bool>("fps-override")) return;

    auto fps = mod->getSettingValue<int64_t>("fps-cap");
    if (fps < 30) fps = 30;

    CCDirector::get()->setAnimationInterval(1.0 / static_cast<double>(fps));
}

static void addFloatingButton(CCScene* scene) {
    if (!scene) return;
    if (scene->getChildByID("fps-boost-menu"_spr)) return;

    // לא מוסיפים כפתור בתוך שלב
    if (scene->getChildByType<PlayLayer>(0)) return;

    auto sprite = ButtonSprite::create("FPS");
    sprite->setScale(0.6f);

    auto btn = CCMenuItemExt::createSpriteExtra(
        sprite,
        [](CCMenuItemSpriteExtra*) {
            openSettingsPopup(Mod::get(), false);
        }
    );

    auto menu = CCMenu::create();
    menu->setID("fps-boost-menu"_spr);
    menu->addChild(btn);

    auto win = CCDirector::get()->getWinSize();
    menu->setPosition({ 40.f, win.height - 60.f });

    scene->addChild(menu, 10000);
}

class $modify(FpsDirector, CCDirector) {
    void drawScene() {
#ifdef GEODE_IS_ANDROID
        static int frame = 0;
        if (frame++ % 120 == 0 && Mod::get()->getSettingValue<bool>("vsync-off")) {
            auto display = eglGetCurrentDisplay();
            if (display != EGL_NO_DISPLAY) {
                eglSwapInterval(display, 0);
            }
        }
#endif
        CCDirector::drawScene();
    }

    void willSwitchToScene(CCScene* scene) {
        CCDirector::willSwitchToScene(scene);
        addFloatingButton(scene);
    }
};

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
