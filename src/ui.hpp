#pragma once
#include <Geode/Geode.hpp>
#include <atomic>
#include <cstdint>

using namespace geode::prelude;

struct FPSConfig {
    std::atomic<bool> override_{true};
    std::atomic<bool> unlimited{false};
    std::atomic<int>  cap{470};
    std::atomic<bool> smooth{true};
    std::atomic<bool> vsyncOff{true};
    std::atomic<bool> threadBoost{true};
    std::atomic<bool> hideParticles{true};
    std::atomic<bool> removeGlow{true};
    std::atomic<bool> noShake{true};
    std::atomic<bool> freeMemory{true};
    std::atomic<bool> dirty{true};
};

inline FPSConfig& cfg() {
    static FPSConfig c;
    return c;
}

inline void refreshConfig() {
    auto m = Mod::get();
    auto& c = cfg();
    bool nOver = m->getSettingValue<bool>("fps-override");
    bool nUnl  = m->getSettingValue<bool>("fps-unlimited");
    int  nCap  = static_cast<int>(m->getSettingValue<int64_t>("fps-cap"));
    bool nVsy  = m->getSettingValue<bool>("vsync-off");
    bool nBst  = m->getSettingValue<bool>("thread-boost");

    if (nOver != c.override_ || nUnl != c.unlimited || nCap != c.cap || nVsy != c.vsyncOff || nBst != c.threadBoost)
        c.dirty = true;

    c.override_     = nOver;
    c.unlimited     = nUnl;
    c.cap           = std::clamp(nCap, 60, 1000);
    c.smooth        = m->getSettingValue<bool>("smooth-pacing");
    c.vsyncOff      = nVsy;
    c.threadBoost   = nBst;
    c.hideParticles = m->getSettingValue<bool>("hide-particles");
    c.removeGlow    = m->getSettingValue<bool>("remove-glow");
    c.noShake       = m->getSettingValue<bool>("no-shake");
    c.freeMemory    = m->getSettingValue<bool>("free-memory");
}

class FPSSettingsLayer : public CCLayerColor {
    struct Row { const char* key; const char* title; };
    static constexpr Row ROWS[] = {
        {"fps-override", "Override FPS"}, {"fps-unlimited", "Unlimited FPS"},
        {"smooth-pacing", "PC Pacing"},   {"vsync-off", "VSync Off"},
        {"thread-boost", "CPU Boost"},    {"hide-particles", "No Particles"},
        {"remove-glow", "No Glow"},       {"no-shake", "No Shake"},
        {"free-memory", "Free RAM"}
    };
    static constexpr int PRESETS[] = {60, 120, 144, 240, 360, 470, 480, 500, 1000};
    CCMenuItemToggler* m_togglers[9] = {};
    CCLabelBMFont* m_status = nullptr;
    CCMenu* m_menu = nullptr;

public:
    static FPSSettingsLayer* create() {
        auto ret = new FPSSettingsLayer();
        if (ret && ret->init()) { ret->autorelease(); return ret; }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    bool init() override {
        if (!CCLayerColor::initWithColor({0, 0, 0, 140})) return false;
        this->setID("fps-boost-settings"_spr);
        auto win = CCDirector::get()->getWinSize();
        const float W = 340.f, H = 310.f;
        m_menu = CCMenu::create();
        m_menu->setPosition({0, 0});
        this->addChild(m_menu, 10);

        auto bg = CCScale9Sprite::create("GJ_square02.png", {0, 0, 80, 80});
        bg->setContentSize({W, H});
        bg->setPosition(win / 2);
        this->addChild(bg);
        CCPoint orig = {win.width / 2 - W / 2, win.height / 2 - H / 2};

        auto title = CCLabelBMFont::create("FPS Boost Pro", "goldFont.fnt");
        title->setScale(0.75f);
        title->setPosition({win.width / 2, orig.y + H - 18});
        this->addChild(title, 5);

        auto closeSpr = CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png");
        closeSpr->setScale(0.7f);
        auto closeBtn = CCMenuItemSpriteExtra::create(closeSpr, this, menu_selector(FPSSettingsLayer::onClose));
        closeBtn->setPosition({orig.x + 6, orig.y + H - 6});
        m_menu->addChild(closeBtn);

        for (size_t i = 0; i < 9; ++i) {
            int col = i % 2, row = i / 2;
            float x = orig.x + 26 + col * (W / 2 - 2);
            float y = orig.y + H - 52 - row * 30;
            auto t = CCMenuItemToggler::createWithStandardSprites(this, menu_selector(FPSSettingsLayer::onToggle), 0.55f);
            t->setTag(i);
            t->toggle(Mod::get()->getSettingValue<bool>(ROWS[i].key));
            t->setPosition({x, y});
            m_menu->addChild(t);
            m_togglers[i] = t;

            auto lbl = CCLabelBMFont::create(ROWS[i].title, "bigFont.fnt");
            lbl->setScale(0.4f);
            lbl->setAnchorPoint({0, 0.5f});
            lbl->setPosition({x + 15, y});
            this->addChild(lbl, 5);
        }

        float step = (W - 36) / 5.f;
        for (size_t i = 0; i < 9; ++i) {
            int r = i / 5, c = i % 5;
            const char* tex = (PRESETS[i] == 470) ? "GJ_button_01.png" : "GJ_button_04.png";
            auto spr = ButtonSprite::create(std::to_string(PRESETS[i]).c_str(), 42, true, "bigFont.fnt", tex, 24.f, 0.48f);
            auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(FPSSettingsLayer::onPreset));
            btn->setTag(PRESETS[i]);
            btn->setPosition({orig.x + 18 + step / 2 + c * step, orig.y + 72 - r * 28});
            m_menu->addChild(btn);
        }

        auto uSpr = ButtonSprite::create("Unlim.", 42, true, "bigFont.fnt", "GJ_button_02.png", 24.f, 0.45f);
        auto uBtn = CCMenuItemSpriteExtra::create(uSpr, this, menu_selector(FPSSettingsLayer::onPreset));
        uBtn->setTag(-1);
        uBtn->setPosition({orig.x + 18 + step / 2 + 4 * step, orig.y + 44});
        m_menu->addChild(uBtn);

        m_status = CCLabelBMFont::create("", "chatFont.fnt");
        m_status->setScale(0.68f);
        m_status->setPosition({win.width / 2, orig.y + 14});
        this->addChild(m_status, 5);
        this->updateStatus();

        this->setTouchMode(kCCTouchesOneByOne);
        this->setTouchPriority(-1100);
        this->setTouchEnabled(true);
        this->setKeypadEnabled(true);
        m_menu->setTouchPriority(-1101);
        return true;
    }

    bool ccTouchBegan(CCTouch*, CCEvent*) override { return true; }
    void keyBackClicked() override { this->onClose(nullptr); }
    void onClose(CCObject*) { this->removeFromParentAndCleanup(true); }

    void onToggle(CCObject* sender) {
        auto t = static_cast<CCMenuItemToggler*>(sender);
        Mod::get()->setSettingValue<bool>(ROWS[t->getTag()].key, !t->isToggled());
        refreshConfig();
        this->updateStatus();
    }

    void onPreset(CCObject* sender) {
        int tag = static_cast<CCNode*>(sender)->getTag();
        if (tag < 0) Mod::get()->setSettingValue<bool>("fps-unlimited", true);
        else {
            Mod::get()->setSettingValue<int64_t>("fps-cap", tag);
            Mod::get()->setSettingValue<bool>("fps-unlimited", false);
            Mod::get()->setSettingValue<bool>("fps-override", true);
        }
        for (size_t i = 0; i < 9; ++i) m_togglers[i]->toggle(Mod::get()->getSettingValue<bool>(ROWS[i].key));
        refreshConfig();
        this->updateStatus();
    }

    void updateStatus() {
        auto m = Mod::get();
        std::string s = !m->getSettingValue<bool>("fps-override") ? "FPS override is off" :
                        m->getSettingValue<bool>("fps-unlimited") ? "Running unlimited" :
                        fmt::format("Locked at {} FPS (PC Mode)", m->getSettingValue<int64_t>("fps-cap"));
        m_status->setString(s.c_str());
    }
};
