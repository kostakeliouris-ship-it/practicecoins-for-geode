#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include "globed_compat.hpp"
#include <set>

using namespace geode::prelude;

// 1. Track coins safely during Practice Mode (Globed-friendly, zero lag!)
class $modify(PracticeCoinPlayLayer, PlayLayer) {
    struct Fields {
        std::set<int> m_collectedCoinIDs;
    };

    void pickupItem(EffectGameObject* item) {
        PlayLayer::pickupItem(item);

        // Uses your new globed_compat.hpp safety check!
        if (!globed_compat::isSafePracticeCoin(this, item)) return;

        // Prevent duplicate triggers / notification spam in Globed rooms
        if (m_fields->m_collectedCoinIDs.insert(item->m_uniqueID).second) {
            Notification::create(
                fmt::format("Practice Coin #{} collected!", m_fields->m_collectedCoinIDs.size()),
                NotificationIcon::Success
            )->show();
        }
    }

    void levelComplete() {
        PlayLayer::levelComplete();

        if (!m_level || !m_isPracticeMode || m_fields->m_collectedCoinIDs.empty()) return;

        int id = m_level->m_levelID.value();
        if (id <= 0) return;

        auto key = fmt::format("level_{}", id);
        int count = static_cast<int>(m_fields->m_collectedCoinIDs.size());
        int best = Mod::get()->getSavedValue<int>(key, 0);

        if (count > best) {
            Mod::get()->setSavedValue(key, count);
        }
    }
};

// 2. Show your Practice Coins on the online level page
class $modify(PracticeCoinInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;
        if (!level) return true;

        auto key = fmt::format("level_{}", level->m_levelID.value());
        int savedCoins = Mod::get()->getSavedValue<int>(key, 0);

        if (savedCoins > 0) {
            auto label = CCLabelBMFont::create(
                fmt::format("Practice Coins: {}", savedCoins).c_str(),
                "goldFont.fnt"
            );
            label->setScale(0.45f);
            label->setColor({100, 255, 220});

            auto winSize = CCDirector::sharedDirector()->getWinSize();
            label->setPosition({75.f, winSize.height - 65.f});
            this->addChild(label);
        }

        return true;
    }
};
