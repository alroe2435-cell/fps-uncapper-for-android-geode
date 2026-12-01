#include "Config.hpp"

using namespace geode::prelude;

// Draggable button that survives scene changes (same idea as GDH's menu button):
//  - drag it anywhere, position is saved as % of the screen
//  - tap it to open the settings window
class FloatingButton : public CCLayer {
    CCSprite* m_icon = nullptr;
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

        m_icon = CCSprite::createWithSpriteFrameName("GJ_optionsBtn02_001.png");
        if (!m_icon) m_icon = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
        m_icon->setScale(0.65f);
        m_icon->setOpacity(190);
        this->addChild(m_icon);

        this->setTouchMode(kCCTouchesOneByOne);
        this->setTouchPriority(-1000); // above everything, but we only swallow touches that hit the button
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
        if (!this->isVisible()) return false;
        auto local = this->convertToNodeSpace(touch->getLocation());
        auto box = m_icon->boundingBox();
        box.origin -= CCPoint{8, 8}; // a bit of finger-friendly padding
        box.size += CCSize{16, 16};
        return box.containsPoint(local);
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent*) override {
        if (!hits(touch)) return false;
        m_held = true;
        m_dragging = false;
        m_startTouch = touch->getLocation();
        m_grabOffset = m_icon->getPosition() - this->convertToNodeSpace(touch->getLocation());
        m_icon->setScale(0.6f);
        m_icon->setOpacity(255);
        return true;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent*) override {
        if (!m_held) return;
        auto loc = touch->getLocation();
        if (!m_dragging && ccpDistance(loc, m_startTouch) > 10.f) m_dragging = true;
        if (!m_dragging) return;

        auto win = CCDirector::get()->getWinSize();
        auto target = this->convertToNodeSpace(loc) + m_grabOffset;