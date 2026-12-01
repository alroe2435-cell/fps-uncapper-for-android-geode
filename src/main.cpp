#include <Geode/Geode.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <Geode/utils/cocos.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/CCDirector.hpp>

#ifdef GEODE_IS_ANDROID
#include <EGL/egl.h>
#endif

using namespace geode::prelude;

static void applyFps() {
    auto mod = Mod::get();
    if (!mod->getSettingValue<bool>("fps-override")) return;

    double interval;
    if (mod->getSettingValue<bool>("fps-unlimited")) {
        interval = 1.0 / 10000.0;
    } else {
        auto fps = mod->getSettingValue<int64_t>("fps-cap");
        if (fps < 30) fps = 30;
        interval = 1.0 / static_cast<double>(fps);
    }
    CCDirector::get()->setAnimationInterval(interval);
}

static CCPoint buttonWorldPos() {
    auto win = CCDirector::get()->getWinSize();
    float x = static_cast<float>(Mod::get()->getSettingValue<int64_t>("button-x"));
    float y = static_cast<float>(Mod::get()->getSettingValue<int64_t>("button-y"));
    return CCPoint(win.width * x / 100.f, win.height * y / 100.f);
}

static CCMenuItemSpriteExtra* makeButton() {
    auto sprite = ButtonSprite::create("FPS");
    sprite->setScale(0.6f);

    auto btn = CCMenuItemExt::createSpriteExtra(
        sprite,
        [](CCMenuItemSpriteExtra*) {
            openSettingsPopup(Mod::get(), false);
        }
    );
    btn->setID("fps-boost-button"_spr);
    return btn;
}

static void addMenuButton(CCScene* scene) {
    auto menu = CCMenu::create();
    menu->setID("fps-boost-menu"_spr);
    menu->setPosition({ 0.f, 0.f });

    auto btn = makeButton();
    btn->setPosition(buttonWorldPos());
    menu->addChild(btn);

    scene->addChild(menu, 10000);
}

// מציג את הכפתור בתפריטים, ומעלים אותו בתוך שלב
static void updateButton() {
    auto scene = CCDirector::get()->getRunningScene();
    if (!scene) return;

    bool inLevel = scene->getChildByType<PlayLayer>(0) != nullptr;
    auto existing = scene->getChildByID("fps-boost-menu"_spr);

    if (inLevel) {
        if (existing) existing->removeFromParent();
        return;
    }
    if (!existing) addMenuButton(scene);
}

class $modify(FpsDirector, CCDirector) {
    void drawScene() {
        static int frame = 0;
        frame++;

#ifdef GEODE_IS_ANDROID
        if (frame % 120 == 0 && Mod::get()->getSettingValue<bool>("vsync-off")) {
            auto display = eglGetCurrentDisplay();
            if (display != EGL_NO_DISPLAY) {
                eglSwapInterval(display, 0);
            }
        }
#endif
        if (frame % 10 == 0) {
            updateButton();
        }

        CCDirector::drawScene();
    }
};

// כפתור בתוך תפריט העצירה
class $modify(FpsPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        if (this->getChildByIDRecursive("fps-boost-button"_spr)) return;

        auto menu = this->getChildByType<CCMenu>(0);
        if (!menu) {
            menu = CCMenu::create();
            menu->setPosition({ 0.f, 0.f });
            this->addChild(menu, 100);
        }

        auto btn = makeButton();
        btn->setPosition(menu->convertToNodeSpace(buttonWorldPos()));
        menu->addChild(btn);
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
