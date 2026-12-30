<img src="logo.png" width="120" alt="2.1 Ship Physics logo">

# 2.1 Ship Physics

A [Geode](https://geode-sdk.org) mod for Geometry Dash. It adds a **2.1 Ship Physics** option to a level's options menu, the same menu that has Low Detail Mode.

In 2.1, the ship handled differently while upside down. Levels made in 2.2 fix that by default. Turn this on to get the old ship back on such a level. Every other gamemode plays the way the level was made.

## Fair play

This counts as cheating. Beating a level with it is **not legitimate**, so please don't submit it to any lists or leaderboards.

- A red **2.1 Ship** tag is shown for as long as you play with the 2.1 ship, and on the end screen. It can't be turned off, and other mods' cheats don't change it.
- **Safe Mode** is on by default. Levels you play with the 2.1 ship don't save percentages, completions, stars, orbs or coins. If you turn it off, the game counts them like any other completion.
- The mod reports itself to Eclipse and to Cheat API if you have them.
- Mega Hack, QOLMod and GDH have no known way for another mod to report a cheat, so **their own indicators can be green** while the 2.1 ship is on. Go by the red tag.

## Settings

| Setting | What it does |
|---|---|
| Safe Mode | Doesn't save progress on levels played with the 2.1 ship. On by default |
| Always Enabled | Uses the 2.1 ship on every level that has the 2.2 one. You can still turn it off for single levels. Off by default |

The option is only there on levels with the 2.2 ship. Platformer levels and your own levels don't have it.

## Install

You need Windows, Geometry Dash 2.2091, Geode 6.2.0 or newer, and the mod [Options API](https://geode-sdk.org/mods/ninxout.options_api) 1.1.4 or newer.

1. Get Options API from Geode's mod list in the game.
2. Download the `.geode` file of this mod from [Releases](../../releases).
3. Put it in the `geode/mods` folder inside your Geometry Dash folder.
4. Restart the game.

## Code

[HOW_IT_WORKS.md](HOW_IT_WORKS.md) explains every file and every hook.

## Made with AI

The idea is from KSol72, but the code was written by an AI (Claude by Anthropic).

## Contact

Found a bug? Open an [issue](../../issues) or message **KSol** on Discord. Please don't report it to the Geode team.
