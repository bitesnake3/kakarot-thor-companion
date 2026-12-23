# Kakarot Thor Companion

A second-screen companion for **DRAGON BALL Z: KAKAROT** for [Peanuts Native](https://github.com/igawa6/peanuts-native) and [Eden Duo](https://github.com/igawa6/eden-duo), made for dual-screen Android handhelds such as the AYN Thor. The bottom screen becomes a live, touchable map, menu and battle panel for the game on the top screen.

This is an unofficial fan project. It is not affiliated with or endorsed by Bandai Namco, CyberConnect2, Bird Studio, Shueisha or Toei Animation. DRAGON BALL Z: KAKAROT is a trademark of its owners.

## What it shows

- **Map**: a live map of the area with your position, quests, collectibles, shops, fishing and training spots. Tap a pin to track it with a direction arrow and a live distance, place your own marker, filter the pins, or open the World Map and travel.
- **Items**: recovery items, meals, ingredients, materials and gifts. Use a recovery item, or change your four battle shortcuts.
- **Party**: the leader's HP, Ki, moves and transformations. Drag or tap to change moves, change the team, and keep two loadouts.
- **Character**: stats, Know-How and the whole Skill Tree. Hold to learn a skill, then equip it from the same panel.
- **Story**: the current quest, substories with their rewards, and completed stories. Pin a quest to the map.
- **Community**: all seven boards. Drag emblems, see the best placement for each, undo, and compare layouts.
- **Battle**: opens by itself when a fight starts. The locked enemy's exact HP, and super attacks, support attacks, transformations and items as touch buttons. A Victory page shows what you earned.

Signs tell you when something is waiting: a blue dot for side quests here or in another area, and a red number for skills you can afford.

Moves and transformations appear only once your fighter has them, and Gotenks shows his own while he is fused. The stories sold separately have their own maps, fighters, moves, items, Z Orbs and Skill Trees here too. Their loadouts, forms, Know-How and healing outside a fight stay in the game’s menus, and so do the trees of a few guest fighters (Gohan in Trunks' story, Prince Vegeta, Bardock's crew). Until a save has loaded, one waiting screen is shown.

## Screenshots

Top: the game. Bottom: the companion on the second screen.

<table><tr><td align="center"><img src="screenshots/map.jpg" width="330" alt="Map"><br>Map</td><td align="center"><img src="screenshots/battle.jpg" width="330" alt="Battle"><br>Battle</td></tr></table>

The companion alone:

<table>
<tr><td align="center"><img src="screenshots/world-map.jpg" width="260" alt="World Map"><br>World Map</td><td align="center"><img src="screenshots/area-info.jpg" width="260" alt="Area details"><br>Area details</td><td align="center"><img src="screenshots/tracking.jpg" width="260" alt="Tracking a pin"><br>Tracking a pin</td></tr>
<tr><td align="center"><img src="screenshots/items.jpg" width="260" alt="Items"><br>Items</td><td align="center"><img src="screenshots/party.jpg" width="260" alt="Party"><br>Party</td><td align="center"><img src="screenshots/loadouts.jpg" width="260" alt="Loadouts"><br>Loadouts</td></tr>
<tr><td align="center"><img src="screenshots/skill-tree.jpg" width="260" alt="Skill Tree"><br>Skill Tree</td><td align="center"><img src="screenshots/skill-learn.jpg" width="260" alt="Learning a skill"><br>Hold to learn</td><td align="center"><img src="screenshots/story.jpg" width="260" alt="Story"><br>Story</td></tr>
<tr><td align="center"><img src="screenshots/community.jpg" width="260" alt="Community"><br>Community</td><td align="center"><img src="screenshots/filters.jpg" width="260" alt="Map filters"><br>Map filters</td><td align="center"><img src="screenshots/victory.jpg" width="260" alt="Victory"><br>Victory</td></tr>
<tr><td align="center"><img src="screenshots/dlc-map.jpg" width="260" alt="Map in DAIMA"><br>DAIMA: map</td><td align="center"><img src="screenshots/dlc-items.jpg" width="260" alt="Items in DAIMA"><br>DAIMA: items</td><td align="center"><img src="screenshots/dlc-skill-tree.jpg" width="260" alt="Skill Tree in DAIMA"><br>DAIMA: Skill Tree</td></tr>
</table>

## Requirements

- [Peanuts Native](https://github.com/igawa6/peanuts-native) or [Eden Duo](https://github.com/igawa6/eden-duo), current builds (companion package runtime 17 or newer; button animations need runtime 25).
- An AYN Thor or another dual-screen Android handheld (Android arm64 module).
- Your own copy of DRAGON BALL Z: KAKAROT (title `010051C0134F8000`) with update **1.70** (executable build ID `E99DFFA39354B6068F8E7C984C77BC84`). Other game versions are not supported.
- Tested with the game in English only.

Version 1.32.8 was tested on the Eden Duo desktop build. The last version tried on an AYN Thor was 1.32.6.

## Install

1. Download `010051C0134F8000-Kakarot-<version>.dsmod.zip` from the [Releases page](https://github.com/bitesnake3/kakarot-thor-companion/releases) and copy it to the device.
2. Install it:
   - **Peanuts Native:** Settings → Screens → Dual-screen companions → **Install from file**, then pick the `.dsmod.zip`.
   - **Eden Duo:** open the game's **Add-ons** menu and install the package.
3. Start the game and load a save. The companion appears on the second screen.

## How it works

- The package contains a layout, plain shapes drawn by the scripts in `companion/`, and a native module with the memory map for the supported game build. **It contains no game artwork, text, fonts or keys.**
- Portraits, icons, maps, the font and all game text are read on your device from your own installed game, while it runs.
- **This companion changes your game.** When you ask it to, it does what the game's own menus do: it spends Z Orbs to learn a skill, uses a recovery item, and changes equipped moves, loadouts, battle shortcuts and Community emblems. It writes these to the game's memory, so the game keeps them the next time it saves. Travel and changing the team go through the game's own menus.
- While the Map tab is open, the game's small radar on the first screen is hidden. It comes back on the other tabs.
- The battle buttons send the same controller inputs you would press.
- Keep a backup of your save if it matters to you. Use the companion offline.

## Building from source

The native module is in `native/kk/`.

```sh
NDK=/path/to/android-ndk-r27c EDEN_SRC=/path/to/eden-duo sh native/kk/build-android.sh
EDEN_COMPANIONS=/path/to/eden-duo-companions python3 companion/gen.py
```

`EDEN_SRC` is an [Eden Duo](https://github.com/igawa6/eden-duo) source checkout (headers only). `EDEN_COMPANIONS` is a checkout of [eden-duo-companions](https://github.com/igawa6/eden-duo-companions), whose package builder is used. `gen.py` needs Python 3 with Pillow and writes the finished package to `out/`. The layout it produces is also in `package/`.

After changing a button, run `python3 companion/gen.py --press` first, then build the module and the package again.

[`tools/GENERATORS.md`](tools/GENERATORS.md) covers the generated tables and the tests.

## License

GPL-3.0-or-later (see `LICENSE`). Third-party code and its licenses are listed in `THIRD_PARTY_NOTICES.md`.
