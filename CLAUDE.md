# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project goal

A custom, Pokemon Fire Red–style game in C++/SFML: a hand-built overworld map (assembled in Tiled from Fire Red tile images), a custom story told through NPCs and dialogue, walkable interiors (houses), running shoes and a bike, and RPG progression (EVs/IVs/natures/EXP) on top of a working battle engine. Custom Pokemon and moves should be easy to add via the data files. Bag/items and a PC box system are intentionally deferred but the codebase should stay easy to extend into them later.

This is the user's own project to build — Claude's role here is design help, planning, debugging, and review, not driving the implementation end-to-end unless explicitly asked to write code.

**Most important rule for this repo:** never write or edit code — not even a fenced code snippet in chat — unless the user gives a specific, explicit instruction to write it. Guide with plain-English descriptions of what a method/class should do (e.g. "guard: if empty, return." / "switch on the action: case A do B") instead of showing C++. This applies to trivial one-liner methods too — a method being simple is not a reason to show its code instead of describing it. Collaborative phrasing ("let's write X", "help me finish this file") and approving a plan are not authorization to write code. A direct, deliberate statement that Claude may write/show code right now (e.g. "you can write it", "I'm specifically telling you to show me") IS sufficient authorization — but only for that instance; it doesn't change the default back to writing code going forward without being told again each time.

## Project status

- **Battle engine**: implemented and working (`include/`+`src/` under `pokemon/`, `move/`, `misc/`, `typechart/`, `battle/`), ported from an earlier project. Handles damage calc (STAB, type effectiveness, crits, burn), status effects + immunities, stat stages, confusion, protect, recoil/drain/healing, flinch, priority/speed turn order, PP/Struggle. `Simulator` still writes straight to `std::cout`/reads `std::cin` (I/O refactor not started), but the old text-mode 1v1 battle harness that called it from `main.cpp` has been deleted (see Scene stack bullet below) — nothing currently calls `Simulator` at all.
- **Overworld / game**: in progress. `include/world/TileMap.h` + `src/world/TileMap.cpp` exist and `TileMap` is now fully implemented: `loadFromFile` parses a `.tmx` via tmxlite, builds one `sf::VertexArray` per tile layer, and populates a flat `m_collision` grid (currently via a hardcoded GID allow-list as a stand-in for a real per-tile Tiled property, added later); `draw()` binds the tileset texture and draws each layer's `VertexArray`; `isSolid()` bounds-checks then reads `m_collision`; the size getters return the stored dimensions. `include/scene/Overworld.h` + `src/scene/Overworld.cpp` are now both implemented — a first-pass `Overworld : public IScene` with a `TileMap m_tilemap` member; constructor calls `m_tilemap.loadFromFile(filepath)` (return value currently ignored, no error-handling design yet); `handleEvent` is an empty no-op (nothing to react to until a `GridActor` exists); `update` just returns `SceneTransition{SceneAction::None, nullptr}` every frame (no movement/collision/warp/encounter logic yet); `draw` forwards to `target.draw(m_tilemap)`. These three will keep growing in place (not via subclassing) as `GridActor`/`Camera`/warps/NPCs land in later phases. `Camera`/`GridActor`/`Collision` (rest of phase-2) haven't been started. No IVs, EVs, natures, EXP/leveling, NPCs, dialogue, warps, movement modes, or menus exist yet.
- **Scene stack**: `include/scene/IScene.h` and `include/scene/SceneStack.h`/`src/scene/SceneStack.cpp` are all fully implemented (see git history for details — `seedStack`/`forwardEvent`/`frameTick`/`draw`/`shouldQuit` all done; `draw()` walks the stack top-down via `for (int i = m_scenes.size() - 1; i >= 0; i--)`, drawing and breaking on the first `blocksDrawBelow() == true` scene). `blocksDrawBelow()` is not marked `const` but this isn't a real compile conflict — `unique_ptr` doesn't propagate `const` to its pointee. **`main.cpp`** still keeps the `loadPokemon()`/`loadMoves()` calls (kept for later) and now has the full main loop: it creates an 800×600 `sf::RenderWindow` and an `sf::Clock`, seeds a `SceneStack` with `Overworld` on `maps/demo_map.tmx`, then loops while the window is open and `shouldQuit()` is false — polling events (`Closed` closes the window, everything else goes to `forwardEvent`), calling `frameTick`, then clear/draw/display. This builds (last checked 2026-11-02), but hasn't been confirmed at runtime to show the map. Next step: the rest of phase 2, starting with `GridActor`.
- **Data**: `data/test_pokemonv1.txt` (10 species, base stats only) and `data/test_movesv2.txt` (18 moves) are hand-authored CSV-style fixtures, loaded by `Pokemon_loader`/`Move_loader`. Extend these additively (new columns/rows) rather than replacing the format — this is also how custom Pokemon/moves get added later.
- **Assets**: `assets/tilesets/placeholder_tileset.png` (128×16, 8 tiles of 16×16) is the first tileset in use, referenced by `maps/tiles_demo.tsx`. `maps/demo_map.tmx` + `maps/tiles_demo.tsx` (20×15, one tile layer) is the current placeholder test map, used to exercise `TileMap`. Plan is placeholder shapes first, then real Fire Red–sourced tiles/sprites assembled by the user in Tiled.

## Roadmap

Build in this order, each phase playable/testable before the next:

1. **Scene stack + Simulator I/O refactor** — add an `IScene` scene stack (`Overworld`/`Battle`/`Dialogue`) to `main.cpp`; change `Simulator` to emit a message log instead of printing directly, so both console and graphical battle UIs can consume it. *In progress: `IScene.h`, `SceneStack`, `Overworld` (header + `.cpp`), and the `main.cpp` main loop are all done and building (see Project status above); `Simulator` I/O refactor not started.*
2. **Overworld skeleton** — `TileMap`/`Camera`/`GridActor`/`Collision` under new `include/world/`+`src/world/`, loading Tiled maps via `tmxlite`; player walks a placeholder-tile test map with collision. *Decision (2026-09-02): build `Overworld` as a real `IScene` from the start and wire it into `SceneStack`/`main.cpp` properly, rather than prototyping a raw SFML window directly in `main.cpp` first.*
3. **Warps & multi-map** — door `Warp` objects transition between an outdoor map and an interior map.
4. **NPCs & dialogue** — static `Npc` actors, interact key, `DialogueBox`, `GameFlags` (`unordered_map<string,bool>`) for story state.
5. **Battle integration** — new `include/battlescene/`+`src/battlescene/` (kept separate from the `battle/` engine): `BattleScene` wraps `Simulator` with HP bars/text box/move menu; wild-grass `EncounterZone`s and trainer `Npc`s trigger it.
6. **Party system** — `Party` (`vector<Pokemon>`, max 6); starter selection becomes an in-world scene instead of the console picker.
7. **EVs/IVs/Natures/EXP/Leveling** — extend `Stats.h` with `IVs`/`EVs` (0–31/0–252, 510 cap) + `Nature` enum; real stat formula `HP = floor((2*Base+IV+floor(EV/4))*Level/100)+Level+10`, others `floor((floor((2*Base+IV+floor(EV/4))*Level/100)+5)*NatureMultiplier)`; EXP curve + level-up stat recalculation preserving HP lost; extend Pokemon data file with EXP-yield/EV-yield columns.
8. **Running Shoes & Bike** — a `MovementMode` (Walk/Run/Bike) gated by `GameFlags`.
9. **Content pass** — real Tiled maps from Fire Red tiles, real story/dialogue, custom Pokemon/moves as new data rows, real sprites in place of placeholders.

Deferred by design (stub interfaces now, build later): bag/items, PC/box storage, catching, save/load, Pokemon Centers/Mart (needs currency), abilities, evolution, held items, weather, mid-battle switching, Pokedex UI, sound/music, pause menu, rival/gym structure.

Known rough edges in the ported battle engine, worth revisiting: `Recover`-style healing uses base HP stat instead of calculated max HP (looks like a bug); crit chance is a simplified two-tier table rather than the real per-stage one; speed ties resolve via coin flip instead of a speed sub-stat; the type chart has no Fairy type.

## Conventions

- Keep the battle **engine** (`include/battle/`, `src/battle/` — `Simulator`, `DamageCalc`, `StatusDamage`) separate from battle **UI**: graphical battle-scene code (`BattleScene`, HP bar widgets, move menu, text box) belongs in its own `include/battlescene/`+`src/battlescene/`, not mixed into `battle/`.
- Data files (`data/*.txt`) are extended additively — new columns/rows — rather than reformatted, so the existing loaders keep working.

## Build & run

Requires `VCPKG_ROOT` to point at a vcpkg checkout (bootstrapped with `./bootstrap-vcpkg.sh`). Local dev machine has vcpkg at `~/vcpkg`.

```sh
export VCPKG_ROOT=~/vcpkg
cmake --preset default      # configures build/, vcpkg fetches & builds SFML on first run
cmake --build build
./build/martebursdag
```

First configure builds SFML and its dependencies (zlib, libpng, vorbis, flac, etc.) from source via vcpkg — takes about a minute, then is cached. Requires `pkg-config` (installed via `brew install pkg-config`) — needed for zlib's build, and directly by `CMakeLists.txt` to locate `tmxlite`/`libzstd`.

## Architecture

- `CMakeLists.txt` — single executable target `martebursdag`, C++20, links `SFML::System`, `SFML::Window`, `SFML::Graphics`, `SFML::Audio` (SFML 3 uses capitalized components and `SFML::`-namespaced targets, not the old `sfml-*` lowercase names), plus `tmxlite`/`libzstd` via `pkg-config` for Tiled map loading.
- `vcpkg.json` — manifest-mode dependency list (`sfml`, `tmxlite`).
- `CMakePresets.json` — `default` preset wires the vcpkg toolchain file via `$VCPKG_ROOT` and builds with Ninja into `build/`.
- `src/main.cpp` — entry point; `loadPokemon()`/`loadMoves()` calls (kept for later) plus the window and main loop, which drive a `SceneStack` seeded with `Overworld` (see Project status above).
- `include/`, `src/` — organized by subsystem: `pokemon/`, `move/`, `misc/` (Type/Status enums), `typechart/`, `battle/` (the battle engine), `world/` (in progress — `TileMap` loads Tiled maps via tmxlite; `Camera`/`GridActor`/`Collision` not yet started), and `scene/` (in progress — `IScene.h`, `SceneStack`, and `Overworld` all implemented; no `Battle`/`Dialogue` scenes yet). New subsystems (`battlescene/`, etc.) should follow the same one-folder-per-subsystem pattern.
- `data/` — hand-authored CSV-style Pokemon/move data (`test_pokemonv1.txt`, `test_movesv2.txt`), loaded at startup.
- `maps/` — Tiled `.tmx`/`.tsx` source files; `demo_map.tmx` + `tiles_demo.tsx` is the current placeholder test map.
- `assets/` — sprites/tilesets/audio go here; `assets/tilesets/placeholder_tileset.png` is the first tileset in use, otherwise still empty.

SFML 3 event handling uses the new `std::optional<sf::Event>` polling API (`window.pollEvent()` returns `std::optional`, check kind via `event->is<sf::Event::Closed>()`), not the SFML 2 style `sf::Event` out-param + switch on `event.type`. Keep new code consistent with this if extending the main loop.
