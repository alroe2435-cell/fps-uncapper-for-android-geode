#include "ui.hpp"
#include <Geode/ui/OverlayManager.hpp>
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
#endif

using Clock = std::chrono::steady_clock;

class FloatingButton : public CCLayer {
    CCNode* m_icon = nullptr;
    CCPoint m_offset, m_start;
    bool m_drag = false, m_held = false;

public:
    static FloatingButton* create() {
        auto ret = new FloatingButton();
        if (ret && ret->init()) { ret->autorelease(); return ret; }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    bool init() override {
        if (!CCLayer::init()) return false;
        m_icon = CCNode::create();
        m_icon->setContentSize({44, 44});
        m_icon->setAnchorPoint({0.5f, 0.5f});
        auto draw = CCDrawNode::create();
        draw->drawDot({22, 22}, 21.f, {0.31f, 0.86f, 0.55f, 1.f});
        draw->drawDot({22, 22}, 18.f, {0.09f, 0.10f, 0.14f, 0.96f});
        CCPoint bolt[] = {{25, 36}, {13, 21}, {20.5f, 21}, {17, 8}, {32, 25}, {24, 25}};
        draw->drawPolygon(bolt, 6, {0.31f, 0.86f, 0.55f, 1.f}, 0.f, {0, 0, 0, 0});
        m_icon->addChild(draw);
        m_icon->setScale(0.9f);
        this->addChild(m_icon);

        this->setTouchMode(kCCTouchesOneByOne);
        this->setTouchPriority(-1000);
        this->setTouchEnabled(true);

        auto win = CCDirector::get()->getWinSize();
        float px = Mod::get()->getSettingValue<int64_t>("button-x") / 100.f;
        float py = Mod::get()->getSettingValue<int64_t>("button-y") / 100.f;
        m_icon->setPosition({win.width * px, win.height * py});
        return true;
    }

    bool ccTouchBegan(CCTouch* t, CCEvent*) override {
        auto box = m_icon->boundingBox();
        box.origin -= CCPoint{8, 8}; box.size += CCSize{16, 16};
        if (!box.containsPoint(this->convertToNodeSpace(t->getLocation()))) return false;
        m_held = true; m_drag = false;
        m_start = t->getLocation();
        m_offset = m_icon->getPosition() - this->convertToNodeSpace(m_start);
        m_icon->setScale(0.8f);
        return true;
    }

    void ccTouchMoved(CCTouch* t, CCEvent*) override {
        if (!m_held) return;
        if (!m_drag && ccpDistance(t->getLocation(), m_start) > 10.f) m_drag = true;
        if (!m_drag) return;
        auto win = CCDirector::get()->getWinSize();
        auto p = this->convertToNodeSpace(t->getLocation()) + m_offset;
        m_icon->setPosition({std::clamp(p.x, 12.f, win.width - 12.f), std::clamp(p.y, 12.f, win.height - 12.f)});
    }

    void ccTouchEnded(CCTouch*, CCEvent*) override {
        if (!m_held) return;
        m_held = false; m_icon->setScale(0.9f);
        if (m_drag) {
            auto win = CCDirector::get()->getWinSize();
            auto p = m_icon->getPosition();
            Mod::get()->setSettingValue<int64_t>("button-x", std::clamp<int64_t>(std::lround(p.x / win.width * 100.f), 0, 100));
            Mod::get()->setSettingValue<int64_t>("button-y", std::clamp<int64_t>(std::lround(p.y / win.height * 100.f), 0, 100));
        } else if (auto s = CCDirector::get()->getRunningScene(); s && !s->getChildByID("fps-boost-settings"_spr)) {
            s->addChild(FPSSettingsLayer::create(), 99999);
        }
    }
};

$execute { refreshConfig(); }

class $modify(FPSDirector, CCDirector) {
    void drawScene() {
        auto& c = cfg();
        static Clock::time_point last = Clock::now(), deadline = Clock::now();
        auto now = Clock::now();
        if (now - last > std::chrono::seconds(1)) { last = now; refreshConfig(); }

        if (c.dirty.exchange(false)) {
            double iv = (c.unlimited || c.smooth) ? 0.0001 : 1.0 / std::max(1, c.cap.load());
            if (c.override_) CCDirector::setAnimationInterval(iv);
#ifdef GEODE_IS_ANDROID
            if (c.override_) eglSwapInterval(eglGetCurrentDisplay(), c.vsyncOff ? 0 : 1);
            setpriority(PRIO_PROCESS, 0, c.threadBoost ? -10 : 0);
#endif
        }

        CCDirector::drawScene();
        if (!c.override_ || c.unlimited || !c.smooth) { deadline = Clock::now(); return; }

        auto iv = std::chrono::nanoseconds(1'000'000'000LL / std::max(1, c.cap.load()));
        deadline += iv;
        auto after = Clock::now();
        if (after > deadline + iv) { deadline = after; return; }

        auto sleepUntil = deadline - std::chrono::microseconds(350);
        if (Clock::now() < sleepUntil) std::this_thread::sleep_until(sleepUntil);
        while (Clock::now() < deadline) {
#if defined(__aarch64__) || defined(__arm__)
            asm volatile("yield");
#endif
        }
    }

    void setAnimationInterval(double iv) {
        auto& c = cfg();
        if (c.override_) iv = (c.unlimited || c.smooth) ? 0.0001 : 1.0 / std::max(1, c.cap.load());
        CCDirector::setAnimationInterval(iv);
    }
};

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

class $modify(FPSGameObject, GameObject) {
    void addGlow(gd::string frame) {
        if (cfg().removeGlow && PlayLayer::get()) return;
        GameObject::addGlow(frame);
    }
};

class $modify(FPSBaseGameLayer, GJBaseGameLayer) {
    void shakeCamera(float d, float s, float i) {
        if (!cfg().noShake) GJBaseGameLayer::shakeCamera(d, s, i);
    }
};

class $modify(FPSPlayLayer, PlayLayer) {
    void onQuit() {
        PlayLayer::onQuit();
        if (cfg().freeMemory) CCTextureCache::get()->removeUnusedTextures();
    }
};

class $modify(FPSMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        static FloatingButton* btn = nullptr;
        if (!btn) {
            btn = FloatingButton::create();
            OverlayManager::get()->addChild(btn, 100);
        }
        return true;
    }
};

