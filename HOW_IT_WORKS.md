# How 2.1 Ship Physics works

This explains the code for someone who is new to C++. The code itself was written by an AI (Claude).

## The idea in one paragraph

Levels made in 2.2 have a setting that the editor calls "Fix Gravity Bug". With it on, the ship accelerates the same way upright and upside down. With it off, the ship behaves like in 2.1. The game copies the setting into the player as `m_fixGravityBug`. This mod turns that one value off for the moment in which the game calculates the ship's movement, and turns it on again right after. No physics are rewritten: the game still has its 2.1 code and the mod only makes it use it.

## Words you need

- **Function**: a piece of code with a name, like `levelComplete`.
- **Hook**: Geode lets a mod put its own function in front of one of the game's functions. The game calls ours, and ours calls the original. In the code, a hook looks like `class $modify(PlayLayer) { void levelComplete() { ... } }`.
- **Calling the original**: `PlayLayer::levelComplete();` inside the hook. Without it, the game's code (and every other mod's hook) would be skipped.
- **Layer**: a screen of the game. `PlayLayer` is a level being played, `LevelInfoLayer` the page with the big play button, `EndLevelLayer` the "Level Complete" window.
- **Fields**: extra variables that a mod attaches to an object of the game.
- **Setting / saved value**: a setting is in the mod's settings page (`mod.json`). A saved value is only stored, here one per level.

## The files

| File | What it does |
|---|---|
| `src/main.cpp` | Every hook, the option and Safe Mode |
| `src/CheatIndicator.hpp` | The red "2.1 Ship" tag |
| `src/FreePlace.hpp` | Calculates where the tag doesn't cover other text. Only numbers |
| `src/LevelHeader.hpp` | Finds one setting in the text a level is saved as |
| `mod.json` | Name, version, settings, and which other mods this one uses |
| `CMakeLists.txt` | Tells the compiler what to build |
| `.github/workflows/build.yml` | Builds the mod on GitHub |
| `.github/workflows/platforms.yml` | Started by hand: tries to build the mod for Mac, iOS and Android |

## One value decides everything

`LegacyShipLayer::Fields::m_active` says whether this level is being played with the 2.1 ship. It is set once, when the level has loaded, and only if all of these are true:

1. The player wants it (the option for this level, or Always Enabled).
2. It is not a platformer level.
3. The level really has the 2.2 ship.

The physics, the red tag, Safe Mode and the reports to Eclipse and Cheat API all ask this value and nothing else. That is why the tag can't be wrong: nothing another mod does changes `m_active`.

## Every hook

| Hook | Why it is needed |
|---|---|
| `PlayLayer::setupHasCompleted` | The first moment at which the level's settings are loaded. Decides `m_active`, adds the red tag, tells Cheat API |
| `PlayerObject::updateJump` | The function in which the game calculates the ship's movement. Turns `m_fixGravityBug` off before it and on after it |
| `PlayLayer::levelComplete` (twice) | One of the two functions in which the game saves progress. Safe Mode works here |
| `PlayLayer::destroyPlayer` | The other one: percentages are saved when the player dies |
| `EndLevelLayer::customSetup` | The window after winning. With Safe Mode it leaves out coins that weren't saved |
| `LevelInfoLayer::onPlay` | Shows the reminder the first time a level is played because of Always Enabled |
| `GJOptionsLayer::addToggleInternal` | The function in which the game adds one checkbox to an options menu. Leaves out this mod's own option on levels without the 2.2 ship |

Every hook calls the original, with two exceptions. `onPlay` doesn't while the reminder is open, and "Play" in the reminder then calls it. `addToggleInternal` doesn't when it leaves out this mod's own option. All other checkboxes are added as always.

## The tag

`CheatIndicator` is one text in the bottom right corner.

- **Font:** it uses the font file in the game's own `Resources` folder. Texture packs can replace `bigFont.fnt` with any other font, and the tag should look the same in every recording. If that file can't be used, the tag has the font of the texture pack.
- **Place:** four times per second it looks for texts of the game and of other mods, such as Globed's ping. If one is in the way, the tag goes above it. It only reads where they are and never changes them. It doesn't go back down until the level is opened again, so it doesn't jump around. If the whole lower half is full, it stays where it is.
- Texts that a mod doesn't draw with the game's own text classes can't be found this way.

## How Safe Mode works

A run from a start position never saves progress. The game remembers that with `m_isTestMode`. Safe Mode sets this value to true, lets the game's function run, and puts the old value back. It does the same with `m_speedhackInAttempt`, with which the game keeps runs out of its death tracker.

`SafeMode` is a small class for that: creating it changes the values, and C++ destroys it at the end of the function, which puts them back. So the values can't stay changed by accident.

Hooks lie around the game's function like the layers of an onion. `Priority::First` is an outer layer, `Priority::VeryLate` one close to the game's own code. `levelComplete` needs both:

- **The outer one** turns Safe Mode on before other mods run and off after them. GDDP Integration looks at `m_isTestMode` after the game is done, to decide if it counts the level as beaten. So it has to be on for that long.
- **The inner one** turns `m_isTestMode` on again right before the game reads it. QOLMod sets the same value in between, and turns it off if none of its own cheats are on.

## Other mods it uses

| Mod | Needed? | Why |
|---|---|---|
| Options API | Yes | Adds the option to the level's options menu. An older version of this mod added it by hand, and that crashed together with Options API because both used the same ID for a button. With one mod in charge of the menu, options from different mods can't get in each other's way |
| Eclipse | No | `registerCheat` gives Eclipse a function to ask "is it on right now?". Eclipse then shows its indicator in red |
| Cheat API | No | A shared list of active cheats. `setCheatingOne` says a cheat started and `endCheatingOne` that it ended |

If Eclipse or Cheat API isn't installed, those calls do nothing.

Cheat API counts, so every "started" needs exactly one "ended". "Started" is sent when `m_active` becomes true. "Ended" is sent when the level's `Fields` are destroyed, which always happens when the level closes, no matter how. Restarting doesn't create a new level, so it sends nothing.

## What could break it

- **A Geometry Dash update.** If RobTop changes how the ship works or where progress is saved, the hooks have to be checked again.
- **Another mod that changes `m_fixGravityBug`.** Eclipse's "Legacy Reverse Physics" turns it off for the whole level. This mod then sees a level without the 2.2 ship and stays off, and Eclipse reports its own cheat.
- **Mods with their own records.** Safe Mode covers what the game itself saves, and mods that leave out runs in Testmode. A mod that doesn't check that still counts everything.
- **Changes in the APIs** of Options API, Eclipse or Cheat API.

## Questions a reviewer could ask

**Why is `m_fixGravityBug` only changed inside `updateJump` and not once for the whole level?**
Other gamemodes use it too, and practice checkpoints save it. Changing it only for the ship's own update leaves both the way the level was made.

**Why is `m_active` set in `setupHasCompleted` and not in `init`?**
In `init` the level's objects and settings aren't loaded yet, so `m_levelSettings->m_fixGravityBug` can't be read.

**What happens to the red tag if I turn off noclip in another menu?**
Nothing. The tag never looks at other cheats. It exists for as long as the level does, and only if `m_active` is true.

**Why do Mega Hack, QOLMod and GDH not turn red?**
They have no public way for another mod to report a cheat. Changing their labels from the outside would break as soon as they change, so this mod doesn't do that, and says so in its description.

**What if the game crashes or I leave in the middle of a level? Does Safe Mode stay on?**
It is only on while one function runs, so there is nothing to clean up. Cheat API is told in the destructor of `Fields`, which runs when the level closes. After a crash its list starts empty again.

**Why does the mod hook the options menu if Options API adds the option?**
Options API can't leave out an option for single levels. So the mod checks the level's settings and skips its own checkbox when the level doesn't have the 2.2 ship. The other options move up, so there is no gap.

**Why is a place sometimes left empty in `addToggleInternal`?**
Options API can also add number and text options. It calculates their page from their ID, as if no option was missing. In the one case where that would be the wrong page, one empty place makes it right again.

**Doesn't unpacking the level take long?**
It only happens when the options menu opens, and before the reminder. The game does the same every time you press play.

**Why does the mod need no mutex or thread?**
Everything happens in functions that the game calls on its main thread, and nothing takes long.

**What is `Ref(this)` in `onPlay` for?**
The reminder stays open for a while. `Ref` keeps the page alive until the reminder is closed, so its button can't use a page that was already deleted.

**Is it allowed to beat a level with this and submit it?**
No. That is why there is a tag that can't be turned off, Safe Mode is on by default and the mod has the `cheat` tag.
