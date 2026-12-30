# Generated tables and tests

## Tables

The `*_gen.inc` files in `native/kk/` and some JSON files hold identifiers, coordinates, costs and row names from the game's data tables. They hold no artwork and no game text: text is looked up by row name in the player's own game.

They only need to be made again for a new game version. The scripts read data tables extracted from **your own** copy of the game (`.uasset`/`.uexp` pairs in `build/map-art/`, and `build/map-fields.json`). None of those files are included here, and they must never be committed.

| Script | Writes |
| --- | --- |
| `tools/atlas.py` | `kk_atlas_gen.inc`: areas and quest ranges |
| `tools/mapparam.py` | `companion/mapparam.json`: map bounds and landmarks |
| `tools/skilltree.py` | `companion/skilltree.json`: skill positions, links and costs |
| `tools/dlctrees.py` | `companion/dlctrees.json`: the same for the stories sold separately (run before `progression.py`) |
| `tools/skillnames.py` | `kk_names_gen.inc`: skills named by another skill's text row |
| `tools/progression.py` | `kk_progress_gen.inc`, `kk_next.inc`: skills, items and quests |
| `tools/story.py` | `kk_story_gen.inc`: item goals and rewards |
| `tools/searchareas.py` | `kk_areas_gen.inc`: the quest step each search area belongs to |
| `tools/cookbook.py` | `kk_cookbook_gen.inc`: recipes, meal boosts, vehicle parts, gifts and where items are found |
| `tools/dlcquests.py` | `kk_quests_gen.inc`: quests, item goals and rewards of the stories sold separately (from `build/dlc_quests.json` and `build/dlc_loot.json`, read from a running game) |
| `tools/community.py` | `kk_links.inc`, `kk_touchspots.inc`, `companion/sockets.json`, `companion/sockrooms.json`: emblem links, places and touch sizes (uses `tools/community_links.json`) |
| `tools/substories.py` | `kk_substories_gen.inc`: when and where a substory can start (uses `tools/substories.json`) |

`companion/gen.py` itself writes `kk_points_gen.inc`, `kk_maps_gen.inc`, `kk_landmarks_gen.inc` and `kk_tree_layout.inc`, and `kk_press_gen.inc` with `--press`. It needs no game files. The backdrops in `companion/ui/` are drawn for this project.

## Tests

Run from the repository root. None of them needs the game.

```sh
Z=out/010051C0134F8000-Kakarot-<version>.dsmod.zip
python3 tools/check_release.py $Z
python3 tools/check_motion_binds.py $Z
for t in startup battle touch party palette community map; do node tools/check_$t.cjs $Z; done
for t in alerts substories press motion areas; do g++ -std=c++20 -Inative/kk tools/check_$t.cpp -o a.out && ./a.out; done
```

`check_skills.py`, `check_features.py` and `check_radar.py` write a C++ test to `build/`, which you then compile (add `-Inative/kk`) and run.
