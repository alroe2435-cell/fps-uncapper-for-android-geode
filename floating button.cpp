#include "Config.hpp"

using namespace geode::prelude;

class FloatingButton : public CCLayer {
    CCNode* m_icon = nullptr;
    CCPoint m_grabOffset;
    CCPoint m_startTouch;
    bool m_dragging = false;
    bool m_held = false;

public:
    static FloatingButton* create() {
        auto ret = new FloatingButton();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    bool init() override {
        if (!CCLayer::init()) return false;
        this->setID("fps-boost-button"_spr);

        m_icon = CCNode::create();
        m_icon->setContentSize({44, 44});
        m_icon->setAnchorPoint({0.5f, 0.5f});
        auto draw = CCDrawNode::create();
        draw->drawDot({22, 20}, 22.f, {0.f, 0.f, 0.f, 0.35f});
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

        this->applySavedPosition();
        return true;
    }

    void applySavedPosition() {
        auto win = CCDirector::get()->getWinSize();
        float px = static_cast<float>(Mod::get()->getSettingValue<int64_t>("button-x")) / 100.f;
        float py = static_cast<float>(Mod::get()->getSettingValue<int64_t>("button-y")) / 100.f;
        m_icon->setPosition({win.width * px, win.height * py});
    }

    void savePosition() {
        auto win = CCDirector::get()->getWinSize();
        auto p = m_icon->getPosition();
        Mod::get()->setSettingValue<int64_t>("button-x", std::clamp<int64_t>(std::lround(p.x / win.width * 100.f), 0, 100));
        Mod::get()->setSettingValue<int64_t>("button-y", std::clamp<int64_t>(std::lround(p.y / win.height * 100.f), 0, 100));
    }

    bool hits(CCTouch* touch) {
        auto local = this->convertToNodeSpace(touch->getLocation());
        auto box = m_icon->boundingBox();
        box.origin -= CCPoint{8, 8};
        box.size += CCSize{16, 16};
        return box.containsPoint(local);
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent*) override {
        if (!hits(touch)) return false;
        m_held = true;
        m_dragging = false;
        m_startTouch = touch->getLocation();
        m_grabOffset = m_icon->getPosition() - this->convertToNodeSpace(touch->getLocation());
        m_icon->setScale(0.8f);
        return true;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent*) override {
        if (!m_held) return;
        auto loc = touch->getLocation();
        if (!m_dragging && ccpDistance(loc, m_startTouch) > 10.f) m_dragging = true;
        if (!m_dragging) return;

        auto win = CCDirector::get()->getWinSize();
        auto target = this->convertToNodeSpace(loc) + m_grabOffset;
        target.x = std::clamp(target.x, 12.f, win.width - 12.f);
        target.y = std::clamp(target.y, 12.f, win.height - 12.f);
        m_icon->setPosition(target);
    }

    void ccTouchEnded(CCTouch*, CCEvent*) override {
        if (!m_held) return;
        m_held = false;
        m_icon->setScale(0.9f);
        if (m_dragging) {
            this->savePosition();
        } else {
            openFPSSettings();
        }
        m_dragging = false;
    }

    void ccTouchCancelled(CCTouch* t, CCEvent* e) override {
        m_held = false;
        m_dragging = false;
        m_icon->setScale(0.9f);
    }
};

static FloatingButton* g_button = nullptr;

void ensureFloatingButton() {
    if (g_button) return;
    g_button = FloatingButton::create();
    if (!g_button) return;
    g_button->retain();
    SceneManager::get()->keepAcrossScenes(g_button);
}
