#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>

using namespace geode::prelude;

// 1. Track coins during Practice Mode gameplay
class $modify(PracticeCoinPlayLayer, PlayLayer) {
    struct Fields {
        int m_practiceCoinsThisRun = 0;
    };

    void pickupItem(EffectGameObject* item) {
        PlayLayer::pickupItem(item);

        // Check if we are in Practice Mode AND the item is a Secret Coin (1329) or User Coin (142)
        if (m_isPracticeMode && (item->m_objectID == 1329 || item->m_objectID == 142)) {
            m_fields->m_practiceCoinsThisRun++;
            
            // Show a quick floating notification so you feel the coin pickup!
            Notification::create(
                fmt::format("Practice Coin #{} collected!", m_fields->m_practiceCoinsThisRun),
                NotificationIcon::Success
            )->show();
        }
    }

    void levelComplete() {
        PlayLayer::levelComplete();

        if (m_isPracticeMode && m_fields->m_practiceCoinsThisRun > 0) {
            auto key = fmt::format("level_{}", m_level->m_levelID.value());
            int best = Mod::get()->getSavedValue<int>(key, 0);

            if (m_fields->m_practiceCoinsThisRun > best) {
                Mod::get()->setSavedValue(key, m_fields->m_practiceCoinsThisRun);
            }
        }
    }
};

// 2. Show your Practice Coins on the online level page
class $modify(PracticeCoinInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;

        auto key = fmt::format("level_{}", level->m_levelID.value());
        int savedCoins = Mod::get()->getSavedValue<int>(key, 0);

        if (savedCoins > 0) {
            auto label = CCLabelBMFont::create(
                fmt::format("Practice Coins: {}", savedCoins).c_str(),
                "goldFont.fnt"
            );
            label->setScale(0.45f);
            label->setColor({100, 255, 220}); // Mint-cyan color so it feels like Practice Mode!
            
            // Place it near the top-left under the back button
            auto winSize = CCDirector::sharedDirector()->getWinSize();
            label->setPosition({75.f, winSize.height - 65.f});
            this->addChild(label);
        }

        return true;
    }
};
