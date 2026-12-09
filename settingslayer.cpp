#include "Config.hpp"

using namespace geode::prelude;

class FPSSettingsLayer : public CCLayerColor {
    struct Row { const char* key; const char* title; };
    static constexpr Row ROWS[] = {
        {"fps-override",   "Override FPS"},
        {"fps-unlimited",  "Unlimited FPS"},
        {"smooth-pacing",  "PC Pacing"},
        {"vsync-off",      "VSync Off"},
        {"thread-boost",   "CPU Boost"},
        {"hide-particles", "No Particles"},
        {"remove-glow",    "No Glow"},
        {"no-shake",       "No Shake"},
        {"free-memory",    "Free RAM"},
    };
    static constexpr int PRESETS[] = {60, 120, 144, 240, 360, 470, 480, 500, 1000};

    CCMenuItemToggler* m_togglers[std::size(ROWS)] = {};
    CCLabelBMFont* m_status = nullptr;
    CCMenu* m_menu = nullptr;

public:
    static FPSSettingsLayer* create() {
        auto ret = new FPSSettingsLayer();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    bool init() override {
        if (!CCLayerColor::initWithColor({0, 0, 0, 0})) return false;
        this->setID("fps-boost-settings"_spr);
        this->runAction(CCFadeTo::create(0.15f, 140));

        auto win = CCDirector::get()->getWinSize();
        const float W = 340.f, H = 310.f;

        m_menu = CCMenu::create();
        m_menu->setPosition({0, 0});
        this->addChild(m_menu, 10);

        auto bg = CCScale9Sprite::create("GJ_square02.png", {0, 0, 80, 80});
        bg->setContentSize({W, H});
        bg->setPosition(win / 2);
        this->addChild(bg);
        CCPoint origin = {win.width / 2 - W / 2, win.height / 2 - H / 2};

        auto title = CCLabelBMFont::create("FPS Boost Pro", "goldFont.fnt");
        title->setScale(0.75f);
        title->setPosition({win.width / 2, origin.y + H - 18});
        this->addChild(title, 5);

        auto closeSpr = CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png");
        closeSpr->setScale(0.7f);
        auto closeBtn = CCMenuItemSpriteExtra::create(closeSpr, this, menu_selector(FPSSettingsLayer::onClose));
        closeBtn->setPosition({origin.x + 6, origin.y + H - 6});
        m_menu->addChild(closeBtn);

        for (size_t i = 0; i < std::size(ROWS); ++i) {
            int col = i % 2, row = i / 2;
            float x = origin.x + 26 + col * (W / 2 - 2);
            float y = origin.y + H - 52 - row * 30;

            auto t = CCMenuItemToggler::createWithStandardSprites(this, menu_selector(FPSSettingsLayer::onToggle), 0.55f);
            t->setTag(static_cast<int>(i));
            t->toggle(Mod::get()->getSettingValue<bool>(ROWS[i].key));
            t->setPosition({x, y});
            m_menu->addChild(t);
            m_togglers[i] = t;

            auto label = CCLabelBMFont::create(ROWS[i].title, "bigFont.fnt");
            label->setScale(0.4f);
            label->setAnchorPoint({0, 0.5f});
            label->setPosition({x + 15, y});
            this->addChild(label, 5);
        }

        auto presetTitle = CCLabelBMFont::create("FPS Cap Presets", "goldFont.fnt");
        presetTitle->setScale(0.48f);
        presetTitle->setPosition({win.width / 2, origin.y + 96});
        this->addChild(presetTitle, 5);

        const size_t n = std::size(PRESETS);
        float step = (W - 36) / 5.f;
        for (size_t i = 0; i < n; ++i) {
            int rowI = i / 5, colI = i % 5;
            const char* btnTex = (PRESETS[i] == 470) ? "GJ_button_01.png" : "GJ_button_04.png";
            auto spr = ButtonSprite::create(std::to_string(PRESETS[i]).c_str(), 42, true, "bigFont.fnt", btnTex, 24.f, 0.48f);
            auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(FPSSettingsLayer::onPreset));
            btn->setTag(PRESETS[i]);
            btn->setPosition({origin.x + 18 + step / 2 + colI * step, origin.y + 72 - rowI * 28});
            m_menu->addChild(btn);
        }

        {
            auto spr = ButtonSprite::create("Unlim.", 42, true, "bigFont.fnt", "GJ_button_02.png", 24.f, 0.45f);
            auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(FPSSettingsLayer::onPreset));
            btn->setTag(-1);
            btn->setPosition({origin.x + 18 + step / 2 + 4 * step, origin.y + 44});
            m_menu->addChild(btn);
        }

        m_status = CCLabelBMFont::create("", "chatFont.fnt");
        m_status->setScale(0.68f);
        m_status->setPosition({win.width / 2, origin.y + 14});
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

    void onClose(CCObject*) {
        this->setKeypadEnabled(false);
        this->setTouchEnabled(false);
        this->removeFromParentAndCleanup(true);
    }

    void onToggle(CCObject* sender) {
        auto t = static_cast<CCMenuItemToggler*>(sender);
        bool newValue = !t->isToggled();
        Mod::get()->setSettingValue<bool>(ROWS[t->getTag()].key, newValue);
        refreshConfig();
        this->updateStatus();
    }

    void onPreset(CCObject* sender) {
        int tag = static_cast<CCNode*>(sender)->getTag();
        if (tag < 0) {
            Mod::get()->setSettingValue<bool>("fps-unlimited", true);
        } else {
            Mod::get()->setSettingValue<int64_t>("fps-cap", tag);
            Mod::get()->setSettingValue<bool>("fps-unlimited", false);
            Mod::get()->setSettingValue<bool>("fps-override", true);
        }
        this->syncTogglers();
        refreshConfig();
        this->updateStatus();
    }

    void syncTogglers() {
        for (size_t i = 0; i < std::size(ROWS); ++i)
            m_togglers[i]->toggle(Mod::get()->getSettingValue<bool>(ROWS[i].key));
    }

    void updateStatus() {
        auto m = Mod::get();
        std::string s;
        if (!m->getSettingValue<bool>("fps-override")) s = "FPS override is off";
        else if (m->getSettingValue<bool>("fps-unlimited")) s = "Running unlimited";
        else s = fmt::format("Locked at {} FPS (PC Mode)", m->getSettingValue<int64_t>("fps-cap"));
        m_status->setString(s.c_str());
    }
};

void openFPSSettings() {
    auto scene = CCDirector::get()->getRunningScene();
    if (!scene || scene->getChildByID("fps-boost-settings"_spr)) return;
    scene->addChild(FPSSettingsLayer::create(), 99999);
}
