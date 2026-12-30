# 2.1 Ship Physics

Adds a <cy>2.1 Ship Physics</c> option to a level's options menu, the same menu that has <cy>Low Detail Mode</c>.

In 2.1, the ship handled differently while <cr>upside down</c>. Levels made in 2.2 fix that by default. Turn this on to get the old ship back on such a level.

**This counts as cheating.** Beating a level with it is <cr>not legitimate</c>, so please don't submit it to any lists or leaderboards.

# Cheat indicator

A red <cr>2.1 Ship</c> tag is shown in the bottom right corner for as long as you play a level with this on, and on its end screen, so recordings can be checked. If another mod has text there, the tag goes above it. It can't be turned off.

The tag only depends on whether this mod's physics are on. Turning cheats on or off in another mod doesn't change it.

**Your mod menu's own indicator can still be green:**

- <cy>Mega Hack</c>, <cy>QOLMod</c> and <cy>GDH</c> have no known way for another mod to report a cheat. Their indicators only show their own cheats, so they can be <cg>green</c> while the 2.1 ship is on. Go by the red tag.
- <cy>Eclipse</c> is told about it. Its indicator, if you have it on, is red too, and its <cy>Auto Safe Mode</c> treats this like any other cheat.
- <cy>Cheat API</c> is told about it as well, for mods that use it.

# Settings

- <cy>Safe Mode</c>: on by default. Levels you play with the 2.1 ship don't save any progress: no percentages, completions, stars, orbs or coins, in practice mode too. Your deaths there are also left out of the level's death tracker. Attempts, jumps and playtime are still counted.
- <cy>Always Enabled</c>: off by default. Uses the 2.1 ship on every level that has the 2.2 one. You can still turn it off for single levels in their options. The first time you play a level this way, you get a reminder that it's not legitimate.

# Notes

- The option is only there on levels with the 2.2 ship. Platformer levels and your own levels don't have it.
- It is saved separately for every level, and is used the next time you open the level.
- Only the ship changes. Every other gamemode plays the way the level was made.
- If you turn <cy>Safe Mode</c> off, the game counts the level like any other completion.
- Mods that keep their own records only leave these runs out if they check for the game's <cy>Testmode</c>. Others, like death counters, may still count what you do.

# Made with AI

The idea is from KSol72, but the code was written by an AI (Claude by Anthropic). If something breaks, please report it to KSol on Discord instead of the Geode team.

# Contact

Discord: <cg>KSol</c>
