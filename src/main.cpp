#include <Geode/Geode.hpp>
#include <Geode/loader/GameEvent.hpp>
#include <Geode/modify/EndLevelLayer.hpp>
#include <Geode/modify/GJOptionsLayer.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/ui/PopupManager.hpp>

#include <eclipse.eclipse-menu/modules.hpp>
#include <legowiifun.cheat_api/cheatAPI.hpp>
#include <ninxout.options_api/API.hpp>

#include "CheatIndicator.hpp"
#include "LevelHeader.hpp"

using namespace geode::prelude;

// The 2.2 ship is a setting of the level, which the editor calls "Fix Gravity Bug". Without it,
// PlayerObject::playerIsFallingBugged compares against the wrong gravity direction while upside
// down, which is what makes the 2.1 ship accelerate differently when flipped.
constexpr auto FIX_GRAVITY_BUG = "kA32";

// The name of the option in the level's options menu.
constexpr auto OPTION_NAME = "2.1 Ship Physics";

// Saved per level.
constexpr auto TURNED_ON = "legacy-ship";      // Turned on by hand in the level's options
constexpr auto TURNED_OFF = "legacy-ship-off"; // Turned off by hand while Always Enabled was on
constexpr auto WARNED = "legacy-ship-warned";  // Played after seeing the Always Enabled warning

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

// Levels made in the editor have no online ID to save under, and have the real setting anyway.
static bool isOnlineLevel(GJGameLevel* level) {
    return level->m_levelType == GJLevelType::Saved && level->m_levelID.value() > 0;
}

// Whether the level has the 2.2 ship, so that there is something to change. This has to unpack the
// level, so it is only for menus. While playing, the game already knows it.
static bool hasNewShip(GJGameLevel* level) {
    // Platformer levels always use the 2.2 ship, no matter what the setting says.
    if (!isOnlineLevel(level) || level->isPlatformer()) return false;

    std::string data = level->m_levelString;
    // Not downloaded yet.
    if (data.empty()) return false;
    // Levels that aren't packed start with the name of a setting, such as kS38 or kA13.
    if (!data.starts_with('k')) data = ZipUtils::decompressString(data, false, 0);
    return isHeaderFlagOn(data, FIX_GRAVITY_BUG);
}

// What the player wants. Whether it changes anything also depends on the level.
static bool isWanted(GJGameLevel* level) {
    if (!isOnlineLevel(level)) return false;
    return isAlwaysEnabled() ? !getForLevel(TURNED_OFF, level) : getForLevel(TURNED_ON, level);
}

static void setWanted(GJGameLevel* level, bool on) {
    if (!isOnlineLevel(level)) return;
    setForLevel(TURNED_ON, level, on);
    setForLevel(TURNED_OFF, level, !on && isAlwaysEnabled());
}


// Cheat API counts the active cheats separately for every list, so each report has to be taken back
// exactly once. Its functions for all lists at once have no effect (they change a copy), so this
// goes through them one by one. Does nothing if the player doesn't have Cheat API.
static void reportToCheatAPI(bool cheating) {
    for (auto list : { "ROBTOP", "DEMONLIST", "GDDL", "AREDL", "PEMONLIST", "MODMAKEROPINION" }) {
        if (cheating) cheatAPIEvents::setCheatingOne(list);
        else cheatAPIEvents::endCheatingOne(list);
    }
}

class $modify(LegacyShipLayer, PlayLayer) {
    struct Fields {
        // Whether this level is being played with the 2.1 ship. Decided once, when the level has
        // loaded. The physics, the red tag, Safe Mode and the reports to other mods all go by this
        // and nothing else, so they can't disagree with each other.
        bool m_active = false;

        ~Fields() {
            if (m_active) reportToCheatAPI(false);
        }
    };

    void setupHasCompleted() {
        // Not in init, because the level's settings are only there once it has loaded.
        if (
            !m_fields->m_active && isWanted(m_level) && !m_isPlatformer &&
            m_levelSettings && m_levelSettings->m_fixGravityBug
        ) {
            m_fields->m_active = true;
            reportToCheatAPI(true);

            if (auto indicator = CheatIndicator::create(this)) {
                indicator->setID("cheat-indicator"_spr);
                this->addChild(indicator, CheatIndicator::Z_ORDER);
            }
        }
        PlayLayer::setupHasCompleted();
    }
};

static bool isActive(PlayLayer* layer) {
    return layer && static_cast<LegacyShipLayer*>(layer)->m_fields->m_active;
}

class $modify(PlayerObject) {
    void updateJump(float dt) {
        // PlayLayer::get() is null in the editor and the main menu, which have ships too.
        if (!m_isShip || !m_fixGravityBug || !isActive(PlayLayer::get())) {
            return PlayerObject::updateJump(dt);
        }

        // Only switched off for the ship's own update, so the other gamemodes and the state saved
        // in practice checkpoints keep the level's real setting.
        m_fixGravityBug = false;
        PlayerObject::updateJump(dt);
        m_fixGravityBug = true;
    }
};

// The game itself saves no progress for runs from a start position, and keeps runs with a changed
// speed out of the death tracker, which gets uploaded. Safe Mode claims both while this exists.
class SafeMode {
public:
    explicit SafeMode(PlayLayer* layer) {
        if (!isActive(layer) || !isSafeModeOn()) return;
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

// These three run first, which means around the hooks of other mods. Some of those keep records too:
// GDDP Integration, for example, counts a level as beaten if m_isTestMode is off after levelComplete.
class $modify(PlayLayer) {
    static void onModify(auto& self) {
        (void)self.setHookPriorityPre("PlayLayer::levelComplete", Priority::First);
        (void)self.setHookPriorityPre("PlayLayer::destroyPlayer", Priority::First);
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

// QOLMod sets m_isTestMode in levelComplete as well, and turns it off if none of its own cheats are
// on. So it is turned on again right before the game's code. The hook above restores it afterwards.
class $modify(PlayLayer) {
    static void onModify(auto& self) {
        (void)self.setHookPriorityPre("PlayLayer::levelComplete", Priority::VeryLate);
    }

    void levelComplete() {
        if (isActive(this) && isSafeModeOn()) m_isTestMode = true;
        PlayLayer::levelComplete();
    }
};

class $modify(EndLevelLayer) {
    static void onModify(auto& self) {
        (void)self.setHookPriorityPre("EndLevelLayer::customSetup", Priority::First);
    }

    // Leaves out the coins, which aren't saved either.
    void customSetup() {
        SafeMode safeMode(m_playLayer);
        EndLevelLayer::customSetup();
    }
};

class $modify(LevelInfoLayer) {
    void onPlay(CCObject* sender) {
        bool const onlyBecauseOfAlwaysEnabled =
            isAlwaysEnabled() && isWanted(m_level) && !getForLevel(TURNED_ON, m_level);
        // In the three cases in the middle the game ignores the click or downloads the level instead.
        if (
            !onlyBecauseOfAlwaysEnabled || getForLevel(WARNED, m_level) ||
            m_isBusy || !m_enterTransitionFinished || this->shouldDownloadLevel() || !hasNewShip(m_level)
        ) {
            return LevelInfoLayer::onPlay(sender);
        }

        createQuickPopup(
            "Not Legitimate",
            fmt::format(
                "<cy>Always Enabled</c> is on, so this level will use the <cl>2.1 ship</c> instead of "
                "the 2.2 one it was made for.\n\n"
                "Beating it like that is <cr>not legitimate</c>, so please don't submit it to any "
                "lists or leaderboards.{}\n\n"
                "You can turn it off for this level in the <cg>level's options</c>.",
                isSafeModeOn() ? " <cg>Safe Mode</c> is on, so your progress <cr>won't be saved</c>." : ""
            ),
            "Cancel", "Play",
            [self = Ref(this), sender = Ref(sender)](FLAlertLayer*, bool play) {
                if (!play) return;
                setForLevel(WARNED, self->m_level, true);
                self->LevelInfoLayer::onPlay(sender);
            }
        );
    }
};

// Options API adds this to the options menu of every level.
$on_mod(Loaded) {
    OptionsAPI::addPreLevelSetting<bool>(
        OPTION_NAME,
        "2.1-ship"_spr,
        [](GJGameLevel* level) { setWanted(level, !isWanted(level)); },
        [](GJGameLevel* level) { return isWanted(level); },
        "Makes the <cg>ship</c> fly like it did in <cy>2.1</c> on this level, where it handles "
        "differently while <cr>upside down</c>. Shows a red <cr>2.1 Ship</c> tag while you play.\n\n"
        "With <cg>Safe Mode</c> on in this mod's settings, your progress <cr>won't be saved</c>."
    );
}

// Options API has no way to leave an option out for some levels. So this leaves it out when it is
// about to be added to the menu of a level without the 2.2 ship. Only this mod's own option is ever
// left out.
class $modify(GJOptionsLayer) {
    struct Fields {
        bool m_leftOut = false;
    };

    void addToggleInternal(char const* title, int id, bool initial, char const* description) {
        auto const menu = typeinfo_cast<GameLevelOptionsLayer*>(this);
        if (menu && std::string_view(title) == OPTION_NAME && !hasNewShip(menu->m_level)) {
            m_fields->m_leftOut = true;
            return;
        }

        // For number and text options, Options API adds a checkbox called " " and puts the option in
        // its place. It works out the page from the ID, as if no option was missing. If the checkbox
        // would now end up on the page before that, one place is left empty.
        int const page = m_toggleCount / m_togglesPerPage;
        if (m_fields->m_leftOut && std::string_view(title) == " " && page < (id - 1) / m_togglesPerPage) {
            this->incrementCountForPage(page);
            m_toggleCount++;
        }
        GJOptionsLayer::addToggleInternal(title, id, initial, description);
    }
};

// Eclipse asks this again on every frame, so its indicator stays red when the player turns off
// another cheat. Does nothing if the player doesn't have Eclipse.
$on_game(Loaded) {
    eclipse::modules::registerCheat("2.1 Ship Physics", [] { return isActive(PlayLayer::get()); });
}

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
