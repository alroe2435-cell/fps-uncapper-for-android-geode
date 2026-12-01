#include <Geode/Geode.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <Geode/utils/cocos.hpp>
#include <Geode/binding/PauseLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/CCDirector.hpp>
#include <chrono>
#include <thread>
#include <algorithm>
#include <cmath>

#ifdef GEODE_IS_ANDROID
#include <EGL/egl.h>
#endif

using namespace geode::prelude;

// מנקים את מגבלת המשחק; המגביל שלנו עושה את כל העבודה
static void applyFps() {
    if (!Mod::get()->getSettingValue<bool>("fps-override")) return;
    CCDirector::get()->setAnimationInterval(1.0 / 10000.0);
}

// מגביל יציב: שינה גסה + המתנה מדויקת בסוף
static void limitFrameRate() {
    auto mod = Mod::get();
    if (!mod->getSettingValue<bool>("fps-override")) return;
    if (mod->getSettingValue<bool>("fps-unlimited")) return;

    auto fps = mod->getSettingValue<int64_t>("fps-cap");
    if (fps < 30) fps = 30;

    using clock = std::chrono::steady_clock;
    static auto next = clock::now();

    auto target = std::chrono::duration_cast<clock::duration>(
        std::chrono::duration<double>(1.0 / static_cast<double>(fps))
    );

    auto now = clock::now();
    if (now < next) {
        auto remaining = next - now;
        if (remaining > std::chrono::microseconds(1500)) {
            std::this_thread::sleep_for(remaining - std::chrono::microseconds(1000));
        }
        while (clock::now() < next) {}
    }

    now = clock::now();
    next += target;
    if (next < now) next = now;
}

static CCPoint buttonWorldPos() {
    auto win = CCDirector::get()->getWinSize();
    float x = static_cast<float>(Mod::get()->getSettingValue<int64_t>("button-x"));
    float y = static_cast<float>(Mod::get()->getSettingValue<int64_t>("button-y"));
    return CCPoint(win.width * x / 100.f, win.height * y / 100.f);
}

// כפתור שאפשר לגרור (כמו GDH). לחיצה = הגדרות, גרירה = הזזה
class DragButton : public CCLayer {
public:
    CCNode* m_sprite = nullptr;
    bool m_touching = false;
    bool m_dragged = false;
    CCPoint m_startPos;

    static DragButton* create() {
        auto ret = new DragButton();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    bool init() override {
        if (!CCLayer::init()) return false;

        auto sprite = ButtonSprite::create("FPS");
        sprite->setScale(0.55f);
        this->addChild(sprite);
        m_sprite = sprite;

        this->setID("fps-boost-btn"_spr);
        this->setTouchEnabled(true);
        return true;
    }

    void registerWithTouchDispatcher() override {
        CCDirector::get()->getTouchDispatcher()->addTargetedDelegate(this, -5000, true);
    }

    bool hits(CCTouch* touch) {
        auto local = m_sprite->convertToNodeSpace(touch->getLocation());
        auto size = m_sprite->getContentSize();
        float pad = 10.f;
        return local.x >= -pad && local.y >= -pad &&
               local.x <= size.width + pad && local.y <= size.height + pad;
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent*) override {
        if (!this->isVisible() || !hits(touch)) return false;
        m_touching = true;
        m_dragged = false;
        m_startPos = touch->getLocation();
        return true;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent*) override {
        auto loc = touch->getLocation();
        if (!m_dragged && ccpDistance(loc, m_startPos) > 12.f) m_dragged = true;
        if (m_dragged) this->setPosition(loc);
    }

    void ccTouchEnded(CCTouch*, CCEvent*) override {
        m_touching = false;
        if (m_dragged) {
            savePosition();
        } else {
            openSettingsPopup(Mod::get(), false);
        }
    }

    void ccTouchCancelled(CCTouch*, CCEvent*) override {
        m_touching = false;
    }

    void savePosition() {
        auto win = CCDirector::get()->getWinSize();
        auto pos = this->getPosition();
        int64_t x = static_cast<int64_t>(std::lround(pos.x / win.width * 100.f));
        int64_t y = static_cast<int64_t>(std::lround(pos.y / win.height * 100.f));
        x = std::clamp<int64_t>(x, 0, 100);
        y = std::clamp<int64_t>(y, 0, 100);
        Mod::get()->setSettingValue<int64_t>("button-x", x);
        Mod::get()->setSettingValue<int64_t>("button-y", y);
    }
};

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

// כפתור מוצג בתפריטים ובעצירה, ונעלם בתוך שלב
static void updateScene() {
    auto scene = CCDirector::get()->getRunningScene();
    if (!scene) return;

    auto playLayer = scene->getChildByType<PlayLayer>(0);
    bool inLevel = playLayer != nullptr;
    bool paused = scene->getChildByType<PauseLayer>(0) != nullptr;
    bool shouldShow = !inLevel || paused;

    auto existing = typeinfo_cast<DragButton*>(scene->getChildByID("fps-boost-btn"_spr));

    if (inLevel && Mod::get()->getSettingValue<bool>("hide-particles")) {
        hideParticles(playLayer, 0);
    }

    if (shouldShow) {
        if (!existing) {
            auto button = DragButton::create();
            if (button) {
                button->setPosition(buttonWorldPos());
                scene->addChild(button, 10000);
            }
        } else if (!existing->m_touching) {
            existing->setPosition(buttonWorldPos());
        }
    } else if (existing) {
        existing->removeFromParent();
    }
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

        limitFrameRate();
        CCDirector::drawScene();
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
