#include "Config.hpp"

using namespace geode::prelude;

// Redesigned settings window: dark card, toggle rows, FPS preset chips.
// "Unlimited FPS" is kept (toggle row + the infinity chip).
class FPSSettingsLayer : public CCLayerColor {
    struct Row { const char* key; const char* title; };
    static constexpr Row ROWS[] = {
        {"fps-override",   "Override FPS"},
        {"fps-unlimited",  "Unlimited FPS"},
        {"smooth-pacing",  "Smooth Pacing"},
        {"vsync-off",      "VSync Off"},
        {"hide-particles", "Hide Particles"},
    };
    static constexpr int PRESETS[] = {30, 60, 120, 144, 150, 240, 250, 360, 480};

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
        const float W = 330.f, H = 250.f;

        m_menu = CCMenu::create();
        m_menu->setPosition({0, 0});
        this->addChild(m_menu, 10);

        // card
        auto bg = CCScale9Sprite::create("GJ_square02.png", {0, 0, 80, 80});
        bg->setContentSize({W, H});
        bg->setPosition(win / 2);
        this->addChild(bg);
        CCPoint origin = {win.width / 2 - W / 2, win.height / 2 - H / 2};

        // title
        auto title = CCLabelBMFont::create("FPS Boost", "goldFont.fnt");
        title->setScale(0.8f);
        title->setPosition({win.width / 2, origin.y + H - 20});
        this->addChild(title, 5);

        // close
        auto closeSpr = CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png");
        closeSpr->setScale(0.7f);
        auto closeBtn = CCMenuItemSpriteExtra::create(closeSpr, this, menu_selector(FPSSettingsLayer::onClose));
        closeBtn->setPosition({origin.x + 6, origin.y + H - 6});
        m_menu->addChild(closeBtn);

        // toggle rows (two columns)
        for (size_t i = 0; i < std::size(ROWS); ++i) {
            int col = i % 2, row = i / 2;
            float x = origin.x + 28 + col * (W / 2 - 4);
            float y = origin.y + H - 58 - row * 34;

            auto t = CCMenuItemToggler::createWithStandardSprites(this, menu_selector(FPSSettingsLayer::onToggle), 0.6f);
            t->setTag(static_cast<int>(i));
            t->toggle(Mod::get()->getSettingValue<bool>(ROWS[i].key));
            t->setPosition({x, y});
            m_menu->addChild(t);
            m_togglers[i] = t;

            auto label = CCLabelBMFont::create(ROWS[i].title, "bigFont.fnt");
            label->setScale(0.42f);
            label->setAnchorPoint({0, 0.5f});
            label->setPosition({x + 16, y});
            this->addChild(label, 5);
        }

        // presets