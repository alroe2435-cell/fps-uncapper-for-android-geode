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

// מסתיר חלקיקים. מדלג על צמתים עם הרבה ילדים (כמו batch nodes) כדי לא להאט.
static void hideParticles(CCNode* node, int depth) {
    if (!node || depth > 6) return;

    if (auto particles = typeinfo_cast<CCParticleSystem*>(node)) {
        if (particles->isVisible()) particles->setVisible(false);
        return;
    }

    auto children = node->getChildren();
    if (!children || children->count() > 200) return;

    for (auto child : CCArrayExt<CCNode*>(children)) {
        hideParticles(child, depth + 1);
    }
}

// הכפתור מוצג בתפריטים ונעלם בתוך שלב
static void updateScene() {
    auto scene = CCDirector::get()->getRunningScene();
    if (!scene) return;

    auto playLayer = scene->getChildByType<PlayLayer>(0);
    bool inLevel = playLayer != nullptr;
    auto existing = scene->getChildByID("fps-boost-menu"_spr);

    if (inLevel) {
        if (existing) existing->removeFromParent();
        if (Mod::get()->getSettingValue<bool>("hide-particles")) {
            hideParticles(playLayer, 0);
        }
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
        if (frame % 30 == 0) {
            updateScene();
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
