#include <Geode/Geode.hpp>
#include <Geode/loader/GameEvent.hpp>
#include <Geode/modify/EndLevelLayer.hpp>
#include <Geode/modify/GameLevelOptionsLayer.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/PopupManager.hpp>

#include "CheatIndicator.hpp"
#include "LevelHeader.hpp"

using namespace geode::prelude;

// The 2.2 ship physics are the level setting the editor calls "Fix Gravity Bug" (kA32). Without it,
// PlayerObject::playerIsFallingBugged compares against the wrong gravity direction while upside
// down, which is what makes the 2.1 ship accelerate differently when flipped.
constexpr auto FIX_GRAVITY_BUG_KEY = "kA32";

// Has to be negative: the game uses 1-5 in this menu, and the Options API mod crashes on any higher
// ID that isn't one of its own.
constexpr int LEGACY_SHIP_TOGGLE = -2100032;

// Saved per level.
constexpr auto TURNED_ON = "legacy-ship";      // Turned on by hand in the level's options
constexpr auto TURNED_OFF = "legacy-ship-off"; // Turned off by hand while Always Enabled was on
constexpr auto WARNED = "legacy-ship-warned";  // Played after seeing the Always Enabled warning

// Whether the level being played right now uses the 2.1 ship.
static bool s_legacyShip = false;

static bool getForLevel(char const* what, GJGameLevel* level) {
    return Mod::get()->getSavedValue<bool>(fmt::format("{}-{}", what, level->m_levelID.value()), false);
}

static void setForLevel(char const* what, GJGameLevel* level, bool value) {
    Mod::get()->setSavedValue(fmt::format("{}-{}", what, level->m_levelID.value()), value);
}

static bool isAlwaysEnabled() {
    return Mod::get()->getSettingValue<bool>("always-enabled");
}

static bool isSafeModeOn() {
    return Mod::get()->getSettingValue<bool>("safe-mode");
}

// Added to the texts that explain what the 2.1 ship does.
static char const* getSafeModeNote() {
    return isSafeModeOn() ? " <cg>Safe Mode</c> is on, so your progress <cr>won't be saved</c>." : "";
}

// Levels made in the editor have no online ID to save under, and have the real setting anyway.
static bool isOnlineLevel(GJGameLevel* level) {
    return level->m_levelType == GJLevelType::Saved && level->m_levelID.value() > 0;
}

static bool isLegacyShipOn(GJGameLevel* level) {
    if (!isOnlineLevel(level)) return false;
    return isAlwaysEnabled() ? !getForLevel(TURNED_OFF, level) : getForLevel(TURNED_ON, level);
}

static void setLegacyShip(GJGameLevel* level, bool on) {
    setForLevel(TURNED_ON, level, on);
    setForLevel(TURNED_OFF, level, !on && isAlwaysEnabled());
}

static bool hasNewShipPhysics(GJGameLevel* level) {
    // Platformer levels always use the 2.2 physics, no matter what the setting says.
    if (level->isPlatformer()) return false;

    std::string data = level->m_levelString;
    // Uncompressed levels start with a settings key, such as kS38 or kA13.
    if (!data.starts_with('k')) data = ZipUtils::decompressString(data, false, 0);
    return isHeaderFlagOn(data, FIX_GRAVITY_BUG_KEY);
}

// Whether the 2.1 ship is only on because of Always Enabled, and the player hasn't been told yet.
static bool needsWarning(GJGameLevel* level) {
    return isAlwaysEnabled() && isLegacyShipOn(level) && !getForLevel(TURNED_ON, level) &&
        !getForLevel(WARNED, level) && hasNewShipPhysics(level);
}

// Always Enabled covers every level, but only the ones with the checkbox actually change.
static bool usesLegacyShip(PlayLayer* layer) {
    return layer && s_legacyShip && !layer->m_isPlatformer && layer->m_levelSettings->m_fixGravityBug;
}

// The game itself saves no progress for runs from a start position, and keeps runs with a changed
// speed out of the death tracker, which gets uploaded. Safe Mode claims both while this exists.
class SafeMode {
public:
    explicit SafeMode(PlayLayer* layer) {
        if (!usesLegacyShip(layer) || !isSafeModeOn()) return;
        m_layer = layer;
        m_testMode = std::exchange(layer->m_isTestMode, true);
        m_speedhack = std::exchange(layer->m_speedhackInAttempt, true);
    }

    ~SafeMode() {
        if (!m_layer) return;
        m_layer->m_isTestMode = m_testMode;
        m_layer->m_speedhackInAttempt = m_speedhack;
    }

    SafeMode(SafeMode const&) = delete;
    SafeMode& operator=(SafeMode const&) = delete;

private:
    PlayLayer* m_layer = nullptr;
    bool m_testMode = false;
    bool m_speedhack = false;
};

$on_game(Loaded) {
    if (Mod::get()->getSavedValue<bool>("seen-ai-notice", false)) return;

    PopupManager::get().quickPopup(
        "Made With AI",
        "Thanks for installing <cy>2.1 Ship Physics</c>!\n\n"
        "The idea is from <cg>KSol72</c>, but the <cl>code was written by an AI</c> (Claude). "
        "It may have <cr>bugs</c>, especially alongside other mods.\n\n"
        "If something breaks, try turning this mod off first, and report it to <cg>KSol</c> on Discord "
        "instead of the Geode team.",
        "Got It", nullptr,
        [](FLAlertLayer*, bool) { Mod::get()->setSavedValue("seen-ai-notice", true); }
    ).showQueue();
}

class $modify(LegacyShipOptions, GameLevelOptionsLayer) {
    void setupOptions() {
        GameLevelOptionsLayer::setupOptions();
        if (!m_level || !isOnlineLevel(m_level) || !hasNewShipPhysics(m_level)) return;

        auto info = fmt::format(
            "Makes the <cg>ship</c> fly like it did in <cy>2.1</c> on this level, "
            "where it handles differently while <cr>upside down</c>.\n\n"
            "Shows a <cr>red cheat indicator</c> while you play.{}",
            getSafeModeNote()
        );
        this->addToggleInternal(
            "2.1 Ship Physics", LEGACY_SHIP_TOGGLE, isLegacyShipOn(m_level), info.c_str()
        );

        // Clicks go straight to this mod instead of through didToggle, which other mods hook too.
        if (auto toggle = this->getToggleButton(LEGACY_SHIP_TOGGLE)) {
            toggle->setTarget(this, menu_selector(LegacyShipOptions::onLegacyShip));
        }
    }

    void onLegacyShip(CCObject*) {
        setLegacyShip(m_level, !isLegacyShipOn(m_level));
    }
};

class $modify(LevelInfoLayer) {
    void onPlay(CCObject* sender) {
        // In the first three cases the game ignores the click or downloads the level instead.
        if (
            m_isBusy || !m_enterTransitionFinished || this->shouldDownloadLevel() ||
            !needsWarning(m_level)
        ) {
            return LevelInfoLayer::onPlay(sender);
        }

        createQuickPopup(
            "Not Legitimate",
            fmt::format(
                "<cy>Always Enabled</c> is on, so this level will use the <cl>2.1 ship physics</c> "
                "instead of the ones it was made for.\n\n"
                "Beating it like this is <cr>not legitimate</c>, so please don't submit it to any "
                "lists or leaderboards.{}\n\n"
                "You can turn it off for this level in the <cg>level's options</c>.",
                getSafeModeNote()
            ),
            "Cancel", "Play",
            [this, sender](FLAlertLayer*, bool play) {
                if (!play) return;
                setForLevel(WARNED, m_level, true);
                LevelInfoLayer::onPlay(sender);
            }
        );
    }
};

class $modify(PlayLayer) {
    // Safe Mode goes around the other mods' hooks, so the ones that keep their own records see it.
    static void onModify(auto& self) {
        (void)self.setHookPriorityPre("PlayLayer::levelComplete", Priority::VeryEarly);
        (void)self.setHookPriorityPre("PlayLayer::destroyPlayer", Priority::VeryEarly);
    }

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        s_legacyShip = isLegacyShipOn(level);
        return PlayLayer::init(level, dontCreateObjects);
    }

    void setupHasCompleted() {
        PlayLayer::setupHasCompleted();
        if (!usesLegacyShip(this)) return;

        auto indicator = CheatIndicator::create();
        indicator->setID("cheat-indicator"_spr);
        this->addChild(indicator, CheatIndicator::Z_ORDER);
    }

    // These two are the only places where the game saves progress.
    void levelComplete() {
        SafeMode safeMode(this);
        PlayLayer::levelComplete();
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        SafeMode safeMode(this);
        PlayLayer::destroyPlayer(player, object);
    }
};

class $modify(EndLevelLayer) {
    static void onModify(auto& self) {
        (void)self.setHookPriorityPre("EndLevelLayer::customSetup", Priority::VeryEarly);
    }

    // Leaves out the coins, which aren't saved either.
    void customSetup() {
        SafeMode safeMode(m_playLayer);
        EndLevelLayer::customSetup();
    }

    // By now every mod has added its own things to the end screen.
    void showLayer(bool instant) {
        EndLevelLayer::showLayer(instant);
        if (usesLegacyShip(m_playLayer)) showRedDotOnEndScreen(m_mainLayer, m_listLayer);
    }
};

class $modify(PlayerObject) {
    void updateJump(float dt) {
        // PlayLayer::get() is null in the editor and the main menu, which have ships too.
        if (!s_legacyShip || !m_isShip || !m_fixGravityBug || !PlayLayer::get()) {
            return PlayerObject::updateJump(dt);
        }

        // Only switched off for the ship's own update, so the other gamemodes and the state saved
        // in practice checkpoints keep the level's real setting.
        m_fixGravityBug = false;
        PlayerObject::updateJump(dt);
        m_fixGravityBug = true;
    }
};
