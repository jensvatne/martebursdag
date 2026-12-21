# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project goal

A custom, Pokemon Fire Red–style game in C++/SFML: a hand-built overworld map (assembled in Tiled from Fire Red tile images), a custom story told through NPCs and dialogue, walkable interiors (houses), running shoes and a bike, and RPG progression (EVs/IVs/natures/EXP) on top of a working battle engine. Custom Pokemon and moves should be easy to add via the data files. Bag/items and a PC box system are intentionally deferred but the codebase should stay easy to extend into them later.

This is the user's own project to build — Claude's role here is design help, planning, debugging, and review, not driving the implementation end-to-end unless explicitly asked to write code.

**Most important rule for this repo:** never write or edit code — not even a fenced code snippet in chat — unless the user gives a specific, explicit instruction to write it. Guide with plain-English descriptions of what a method/class should do (e.g. "guard: if empty, return." / "switch on the action: case A do B") instead of showing C++. This applies to trivial one-liner methods too — a method being simple is not a reason to show its code instead of describing it. Collaborative phrasing ("let's write X", "help me finish this file") and approving a plan are not authorization to write code. A direct, deliberate statement that Claude may write/show code right now (e.g. "you can write it", "I'm specifically telling you to show me") IS sufficient authorization — but only for that instance; it doesn't change the default back to writing code going forward without being told again each time.

**Marking Claude-written code:** *dropped (2026-12-20).* Claude no longer adds `//claude:` marks to lines it writes. Use ordinary comments only where a comment is actually useful. Existing `//claude:` comments in the code can stay as they are.

## Project status

- **Battle engine**: implemented and working (`include/`+`src/` under `pokemon/`, `move/`, `misc/`, `typechart/`, `battle/`), ported from an earlier project. Handles damage calc (STAB, type effectiveness, crits, burn), status effects + immunities, stat stages, confusion, protect, recoil/drain/healing, flinch, priority/speed turn order, PP/Struggle. `Simulator` still writes straight to `std::cout`/reads `std::cin` (I/O refactor not started), but the old text-mode 1v1 battle harness that called it from `main.cpp` has been deleted (see Scene stack bullet below) — nothing currently calls `Simulator` at all.
- **Overworld / game**: in progress. Walking with a sprite and walk animation, and tile collision, all work. No IVs, EVs, natures, EXP/leveling, NPCs, dialogue, warps, movement modes, or menus exist yet.
  - **`TileMap`** (`include/world/TileMap.h`/`src/world/TileMap.cpp`) — fully implemented: `loadFromFile` parses a `.tmx` via tmxlite, builds one `sf::VertexArray` per tile layer, and populates a flat `m_collision` grid from a per-tile bool `solid` Tiled property: inside the per-tile loop it calls `tileset.getTile(globalId)` (tmxlite subtracts the first GID itself), and if the tile data isn't `nullptr` and has a property named `solid` of type `Boolean` that's true, marks that cell solid (only ever sets true, so a solid tile on any below layer blocks the cell). Below/above split: `TileMap` is no longer `sf::Drawable`; before each layer's tile loop it checks the layer's custom properties for a bool `above` = true (lowercase, case-sensitive) and pushes the layer's `VertexArray` into `m_aboveLayers` or `m_belowLayers`; above layers skip the `solid` check entirely (walkability comes only from below layers). Public const `drawBelow(target)`/`drawAbove(target)` each make default `sf::RenderStates`, bind the tileset texture and draw their own vector; `isSolid()` bounds-checks then reads `m_collision`; the size getters return the stored dimensions.
  - **`Overworld`** (`include/scene/Overworld.h`/`src/scene/Overworld.cpp`) — `Overworld : public IScene` owns a `TileMap m_tilemap`, two textures `m_player_texture` (`assets/sprites/players/marte/walk.png`) and `m_player_winter_texture` (`marte/walk_winter.png`), and a `GridActor m_player` (starts at tile (12,10), facing `DOWN`, tile size 16, drawn from `m_player_texture`). Both textures are declared *before* `m_player`, so they are constructed first, in the initializer list; SFML 3's path constructor throws if the file is missing, so run the game from the project root. Later NPCs should borrow shared textures the same way. Constructor calls `m_tilemap.loadFromFile(filepath)` (return value ignored, no error-handling design yet). **Outfit toggle (done 2026-12-20, Claude-written, lines marked `//claude to toggle outfits`):** `handleEvent` starts an outfit change on a Tab `KeyPressed` (ignored while moving or already changing), saving the current facing; while `m_changing_outfit` is set, `update` calls `updateOutfitChange(dt)` instead of reading arrows — it spins the player DOWN→LEFT→UP→RIGHT (`outfit_spin_step` 0.06 s per facing, `outfit_spin_steps` 12 = three spins), swaps the texture once at the halfway step via `GridActor::setTexture`, and at the end restores the saved facing and resets the turn-delay state. Otherwise `update` polls the arrow keys with `sf::Keyboard::isKeyPressed` while the player isn't moving, Fire Red–style: pressing a direction the player isn't facing only turns them (`setFacing`) and sets `m_turned_this_press`; walking (`tryMoveActor`) starts immediately if already facing that way, or after holding for `m_turn_delay` (currently 0.05s, tracked by `m_turn_timer`) if the press began with a turn; holding keeps walking tile-to-tile without pauses. Then it calls `m_player.update(dt)`, and returns `{SceneAction::None, nullptr}`; `draw` sets the camera view, then `m_tilemap.drawBelow` → player → `m_tilemap.drawAbove`. `tryMoveActor(actor, dir)` is the only place actors should start moving from (so collision is never skipped): it returns if the actor is already moving, sets facing, computes the target tile, returns if `isBlocked(target)`, otherwise calls `actor.startMove(dir)`. `isBlocked` currently just forwards to `m_tilemap.isSolid` (later: also check NPC positions/target tiles). `Overworld` keeps growing in place (not via subclassing) as `Camera`/warps/NPCs land.
  - **`GridActor`** (`include/world/GridActor.h`/`src/world/GridActor.cpp`) — fully implemented, sprite-based with a walk animation (done 2026-12-20). It has:
    - a `direction` enum (`UP/DOWN/LEFT/RIGHT`) and a free function `directionToOffset(direction)` → `sf::Vector2i`;
    - a file-local `static int directionToRow(direction)` in the `.cpp`. It maps to the sheet's row order DOWN=0, UP=1, LEFT=2, RIGHT=3, which is not the enum order;
    - `class GridActor : public sf::Drawable` with constructor `(tile_position, facing, tilesize, const sf::Texture& texture)`. The texture is borrowed, not owned. `m_sprite` is built from it in the initializer list, since SFML 3 sprites can't be default-constructed;
    - `setTexture(texture)`, which swaps the sprite's texture and calls `refreshSprite()` (used by the outfit toggle);
    - `setFacing` and `startMove(dir)`. `startMove` does no collision check (call it through `Overworld::tryMoveActor`) and flips `m_step_left_foot` every step;
    - `update(sf::Time)`, which lerps the pixel position from the current to the target tile at `m_move_speed` = 4 tiles/sec and snaps on arrival;
    - getters `isMoving`/`getPosition`/`getPixelPosition`/`getFacing`/`getTargetTile`.

    A private `refreshSprite()` does all the visual work and is called from the constructor, `setFacing`, `startMove`, and both the arrival and mid-move paths of `update`:
    - **Column:** 1 (the standing frame) by default. While moving and `m_move_progression < 0.5`, it uses 0 or 2 depending on `m_step_left_foot`.
    - **Row:** from `directionToRow`.
    - It sets the texture rect using `frame_width`/`frame_height` (static constexpr 16/32).
    - It positions the sprite at pixel position + offset: x = (tilesize − frame_width)/2, y = tilesize − frame_height (−16), rounded to whole pixels.

    `draw` only draws `m_sprite` with the given states. Don't also translate by the pixel position there, because that doubles the offset. The red/green placeholder is gone. Minor nit: the constructor's initializer-list order doesn't match member declaration order (harmless `-Wreorder` warning).
  - **`Camera`** (`include/world/Camera.h`/`src/world/Camera.cpp`) — fully implemented and hooked in. Plain class (not `sf::Drawable`) holding `sf::View m_view` and a private `static constexpr sf::Vector2f view_size = {240.f, 160.f}` (Fire Red screen, 15×10 tiles; the view size never changes, so the player is the same size on every map). Constructor builds the view sized `view_size`, centered at half of it (120,80). `update(player_pixel_position, tile_size, map_pixel_size)` (all floats): target = player pixel pos + half a tile; per axis, if the map is smaller than the view it centers on the map (leaving clear-color "black bars"), else `std::clamp`s between half view and map size − half view; then `std::round`s both axes to whole pixels; then `setCenter`. Order matters: offset → guard/clamp → round → setCenter. `getView() const` returns the view by value. `Overworld` owns `Camera m_camera` (declared after `m_player`) and has a private `updateCamera()` helper that converts `TileMap`'s `unsigned int` tile size and width/height-in-tiles to `float` *before* multiplying (avoids unsigned wraparound on small maps) and calls `m_camera.update` with `m_player.getPixelPosition()`; it's called once in the constructor after `loadFromFile` and every frame in `update` after `m_player.update(dt)`. `Overworld::draw` calls `target.setView(m_camera.getView())` first. Step-by-step instructions live in the "Camera class – step-by-step instructions" Claude Doc (https://claude.ai/artifact/6dq1iAxzB7aTHCtQAdaCta). Future UI scenes (dialogue, menus, battle) should each set their own fixed 240×160 view at the start of `draw`, since the window keeps the last view set.
- **Next steps (agreed order)**: (1) ~~Collision~~ — done (see above). Rule for marking tiles `solid` in Tiled: a tile is solid iff the player's feet can't stand on it — whether it's drawn over the player is a separate question. *Decision (2026-12-01):* collision reads properties per placed tile via `getTile(gid)` (option A) for now; when a second per-tile property is actually used in code (e.g. `grass` for encounters, ledges, water), refactor to a one-pass GID→flags lookup built before the layer loop (option B — remember to add `getFirstGID()` to the local `Tile::ID` there). Tall-grass tiles can already be tagged with a bool `grass` property in Tiled; code ignores it until encounters exist. A separate painted collision layer is only worth adding if a tile must be solid in one place and walkable in another. (2) ~~Camera~~ — done (see above); window is 720×480 (3× the view; keep the same whole factor on both axes). (3) ~~Below/above layers~~ — done (2026-12-20, see `TileMap` above and Assets / maps below). Even the 1-tile placeholder shows the effect: Fire Red tiles have roof edges/mailbox tops/treetops poking up into the lower half of walkable cells, so the player is drawn over them without an above layer. Later with NPCs: y-sort actors. (4) Warps. See Task order below for the full list.
- **Scene stack**: `include/scene/IScene.h` and `include/scene/SceneStack.h`/`src/scene/SceneStack.cpp` are all fully implemented (see git history for details — `seedStack`/`forwardEvent`/`frameTick`/`draw`/`shouldQuit` all done; `draw()` walks the stack top-down via `for (int i = m_scenes.size() - 1; i >= 0; i--)`, drawing and breaking on the first `blocksDrawBelow() == true` scene). `blocksDrawBelow()` is not marked `const` but this isn't a real compile conflict — `unique_ptr` doesn't propagate `const` to its pointee. **`main.cpp`** still keeps the `loadPokemon()`/`loadMoves()` calls (kept for later) and now has the full main loop: it creates a 720×480 `sf::RenderWindow` (3× the 240×160 camera view; the old placeholder `sf::View` lines are commented out, the view now comes from `Overworld`'s `Camera`), creates an `sf::Clock`, seeds a `SceneStack` with `Overworld` on `maps/pallet_town.tmx`, then loops while the window is open and `shouldQuit()` is false — polling events (`Closed` closes the window, everything else goes to `forwardEvent`), calling `frameTick`, then clear/draw/display. Next steps: see the Next steps bullet above.
- **Data**: `data/test_pokemonv1.txt` (10 species, base stats only) and `data/test_movesv2.txt` (18 moves) are hand-authored CSV-style fixtures, loaded by `Pokemon_loader`/`Move_loader`. Extend these additively (new columns/rows) rather than replacing the format — this is also how custom Pokemon/moves get added later.
- **Assets / maps**: the active map is now `maps/pallet_town.tmx` (24×20 tiles of 16×16 = 384×320 px), using `maps/pallet_town_tiles.tsx` → `assets/tilesets/pallet_town_tiles.png` (256×128, 16 columns, tilecount 128: rows 0–6 are the 97 original Fire Red–sourced tiles; row 7 holds 10 "top-only" tiles, transparent except the part that should cover the player — local ids 112–115 lab roof edge (left, middle, chimney-left, chimney-right), 116 mailbox top, 117–119 house roof edge (left, middle, right), 120–121 treetop (left, right)). Two tile layers: `Ground` (all base tiles + collision; `pallet_town_tiles.tsx` has `solid` on 61 tiles) and `Above` (layer property bool `above` = true), which has the top-only tiles placed over their full versions: lab top edge row 9 cols 13–19, mailboxes (4,6) and (13,6), house roof edges row 3 cols 5–9 and 14–18, treetops row 19 cols 2–5 and 18–21. Object layer `Warps` (added 2026-12-20): 16×16 rectangles with class/type `warp` and properties `target_map` (string, path from project root), `target_x`/`target_y` (int tiles), `facing` (string up/down/left/right). Warps: player house door (6,7) → self-test warp to (15,8) on `pallet_town.tmx`; neighbor house door (15,7) → `maps/neighbor_house.tmx` (4,6); lab door (16,13) → `maps/lab.tmx` (6,11). The two interior maps don't exist yet, so those warps exercise the load-failure path; their target tiles are placeholders to fix when the interiors are built. Door tiles (local ids 44 and 77) are no longer `solid`, because the player walks into doors. Arrival tiles must never sit on a warp tile. Map rips for the whole game are in `assets/reference/maps/` (see World layout below). **Tileset rule:** only ever grow the PNG downward (add rows, keep width 256) and update `tilecount`/image `height` in the `.tsx` — changing the width renumbers every tile and scrambles the maps. The older placeholder pair (`maps/demo_map.tmx` + `maps/tiles_demo.tsx` → `assets/tilesets/placeholder_tileset.png`, 128×16, 8 tiles) is still in the repo but no longer loaded. A friend's MIT-licensed project (github.com/MartinSA04/CipherBound, not Tiled-based: baked map PNG + overlay PNG + ASCII collision) is OK to borrow assets from; its `assets/sprites/player/player_sheet.png` (128×128, 4×4 frames of 32×32; rows down/up/left/right, columns stand/step/stand/other-step; HGSS style) was the originally planned sprite for step 2. *Superseded (2026-12-20):* the player is now based on Fire Red's Leaf, cut from the ripped sheet `assets/sprites/players/Game Boy Advance - Pokemon FireRed _ LeafGreen - Playable Characters - Player Sprites.png` (kept as reference) into clean transparent sheets under `assets/sprites/players/leaf/`. *Superseded again for walking (2026-12-20):* the player character (Marte) now uses original hand-drawn sheets in `assets/sprites/players/marte/` — `walk.png` (shag/curtain-bang dark-blonde hair, hoop earrings, olive plaid puffer, flared jeans, dark sneakers) and `walk_winter.png` (same plus orange/purple beanie and cream mittens), both in the exact Leaf `walk.png` layout below (48×128, 16×32 frames, step/stand/step, step frames 1 px lower). They were generated from text pixel grids by a throwaway Python script in the scratchpad (not in the repo); edit the PNGs directly if tweaks are needed. The user called them perfect. Run/bike/surf/fish/battle/trainer sprites are still Leaf's and would need the same treatment. **Layout:** the 4-direction sheets have one row per direction in the order **down, up, left, right**, and columns are animation frames. `walk.png` and `run.png` are 16×32 frames, 3 columns: **step, stand, step**. The *middle* column is the standing frame. Step frames have the legs apart and sit 1 px lower, which gives the Fire Red bob. Verified for `walk.png`; `run.png`/`bike.png` probably follow the same layout but haven't been checked. `bike.png` is 32×32, 3 columns. `fish.png` is 32×32, 4 columns. `surf.png` is 32×32, 2 columns, player shown on the blob. `fly.png` is 2 frames of 64×64 stacked vertically. Single-row strips: `field_move.png` (5 × 16×32), `vs_seeker.png` (6 × 16×32), `vs_seeker_bike.png` (6 × 32×32), `sit.png` (4 × 16×32, one per direction; probably the seated surf pose without the blob, not confirmed). `battle_back.png` has 5 frames of 64×64 (throw animation). Also `trainer_small.png` (64×64), `trainer_front.png` (64×96) and `trainer_front_platform.png` (96×104). Non-character parts are in `assets/sprites/players/shared/`: `surf_blob.png` (6 × 32×32), `fly_bird.png` (64×64), `battle_platform.png` (96×32). The sheet's green "unused" cells were skipped. **Overworld sprites are 16 px wide but 32 px tall** while tiles are 16×16, so drawing a sprite at the tile's pixel position puts it 16 px too low. Offset it up by 16 px; the feet go in the bottom half.
- **Map/asset edits by Claude (welcome — the user liked not doing these by hand):** for mechanical Tiled/tileset work (cutting tiles, placing tiles on layers, fixing layer properties), Claude may do it directly with throwaway Python + Pillow scripts in the scratchpad, never committed to the repo. Recipe used for the above tiles: render the map region with a grid and `solid` overlay to find walkable cells with something poking into them → copy the tile, make every pixel whose colour appears in the grass (taken from the tile's top rows, or from a pure grass tile when the object reaches the top) transparent → paste into a new row at the bottom of the tileset PNG → write the new GIDs (local id + 1) into the `Above` layer CSV at the same cells as the full tiles in `Ground`. Back up the PNG/`.tsx` to the scratchpad first, preview results by viewing an enlarged image on a magenta background, and tell the user to reopen the map in Tiled without saving its stale copy. This is assets/data, not code, so the no-code rule doesn't block it — but game C++ still follows that rule.

## World layout (the user's game world, agreed 2026-12-21)

The complete set of maps the game will use. Source rips (Fire Red map sheets) are in `assets/reference/maps/`. These are reference images, not loaded by the game; Claude cuts them into tilesets + Tiled maps under `maps/`. Each sheet has a 1 px white border and a title bar. **The main map always starts at pixel (8,24)** and is a whole number of 16 px tiles. Some sheets also contain interiors (Pokémon Center, Mart, NPC house, gym…) beside the main map, which can be cut out as separate interior maps. Tile coordinates below are relative to the main map's top-left corner, and "≈" means read off the image, to be confirmed when the map is built. The Fire Red name of each rip is noted only to identify the sheet; in-game names are the user's own.

| Game map | Rip file | Fire Red sheet | Main map size (tiles) | Notes |
|---|---|---|---|---|
| Pallet town | `pallet_town.png` (outdoor map already built: `maps/pallet_town.tmx`) | Pallet Town | 24×20 | Start. Sheet has the interiors: Player House 1F, 2F (use the **(INT)** version, not (JPN)), Rival House (= our neighbour house), Professor Oak's Lab (= our lab). |
| Route 1 | `route_1.png` | Route 1 | 24×40 | |
| By 1 | `by_1.png` | Viridian City | 48×40 | + Pokémon Center, Mart, NPC House, Gym, Academy interiors. |
| Venstre by 1 | `venstre_by_1.png` | Route 25 | 72×20 | **Already mirrored horizontally** (main map only; the Bill's House interior beside it is unmirrored). The unmirrored original is not kept in the repo. |
| Route 2 | `route_2.png` | Route 2 | 24×80 | **Crop out the right-hand path**: everything right of the tree column at ≈ tile column 14, which contains the Diglett's-Cave building, small house and right gate. Keep the left side: the path and both gate houses. + Route 2 Gate and NPC House interiors. |
| Skogen | `skogen.png` | Viridian Forest | 54×69 | Gate house at bottom (≈ cols 24–34) and top-left (≈ cols 0–10, rows 0–10). |
| By 2 | `by_2.png` | Pewter City | 48×40 | + Pokémon Center, Mart, NPC Houses, Gym, Museum 1F/2F interiors. Both small houses (the dark-roofed one and the pink-roofed one next to the museum) use the NPC Houses interior. |
| Route 3 | `route_3.png` | Route 3 | 84×20 | |
| Inngang gruve | `inngang_gruve.png` | Route 4 | 108×20 | **Only the left part is used: cut through the middle of the big mountain** (mountain spans ≈ cols 22–29, so the cut is ≈ col 25–26; pick a column where the mountain edge looks clean). Keeps the Pokémon Center and the cave mouth at ≈ (19,5), which is the entrance to Gruve. The second cave mouth at ≈ (32,5) is cut away. + Pokémon Center interior. |
| Gruve | `gruve.png` | Diglett's Cave | 85×80 | One diagonal tunnel. Ladders at ≈ (3,2) top-left and ≈ (82,71) bottom-right; **ladders act as doors (warps)**. + two small ladder "Entrance" rooms on the side. |
| Utgang gruve | `utgang_gruve.png` | Route 10 | 24×80 → **cropped to ≈ 24×32** | **Crop just below the long horizontal white fence (row 30), on top of the mountain: keep rows 0–31.** Everything below goes, including the flag building ("factory"), the domed tower and the lower cave mouth. After the crop, the grass strip at ≈ cols 17–18 between the mountain and the river reaches the bottom edge, so mark it solid (or close it off) so the player can't walk off the map. The cave mouth at ≈ (8,19) is where you arrive from Gruve. Exit to Route 4 via the left edge near the top (≈ rows 7–11). + Pokémon Center interior. |
| Route 4 | `route_4.png` | Bond Bridge | 96×20 | Entered from the right edge; the forest entrance is top-left at ≈ (13,4). |
| Gullskogen | `gullskogen.png` | Berry Forest | 57×47 | Final map. Entrance is the sand path at the bottom (≈ cols 42–44). |

**Route through the world, in story order:**
1. Pallet town → walk up (top edge) → Route 1.
2. Route 1 → up → By 1.
3. By 1 ↔ Venstre by 1, through By 1's left edge (a side area off the main path).
4. By 1 → up → Route 2 (left side only, see crop).
5. Route 2: enter the lower gate house → Skogen (arrive at its bottom gate).
6. Through Skogen bottom → top, then out through the top-left gate house → arrive above the upper gate house on Route 2.
7. Route 2 → walk on up past the upper gate house → By 2.
8. By 2 → right edge → Route 3 (arrive at its left end). No mirroring needed (confirmed 2026-12-21).
9. Route 3 → exit up at its top-right → Inngang gruve (left part).
10. Inngang gruve → cave mouth at ≈ (19,5) → Gruve, arriving at the top-left ladder.
11. Gruve → walk the diagonal tunnel down-right → bottom-right ladder → Utgang gruve.
12. Utgang gruve → walk up and out the left edge near the top → Route 4 (arrive at its right edge).
13. Route 4 → walk left across the bridge to the forest entrance top-left → Gullskogen.

**All rips needed are in place (2026-12-21).** Every enterable building has an interior on some sheet; ordinary houses reuse an NPC House interior.

**Map edges vs warps:** walking off a map edge into the next map (Pallet→Route 1 etc.) is a different mechanic from door warps. It can still be done with warp objects: a strip of warp tiles along the edge, arriving one tile inside the next map. Fire Red instead shows the neighbouring map seamlessly; that's a possible later upgrade, not needed now.

## Task order

Agreed order of work (2026-12-19), most immediate first. This is the step-by-step version of the Roadmap below; when they disagree on order, this list wins. Done items get struck through.

1. ~~**Below/above layers**~~ — split `TileMap` drawing into two passes; layer property in Tiled. Done 2026-12-20.
2. ~~**Player sprite + walk animation**~~ — 3 frames per direction, alternating feet. Done 2026-12-20; repainted the same day into the original Marte sheets (normal + winter), with Tab toggling outfits via a spin animation.
3. **Warps** — object layer in Tiled, door warps, check that the map loaded.
4. **First interior map** — a house; also tests the camera's small-map centering.
5. **Fade transition** when warping.
6. **NPCs** — placed from the object layer, block movement.
7. **Y-sorting** actors.
8. **Interact key** — face something + press A.
9. **Dialogue box** — own scene, fixed UI view.
10. **`GameFlags`** — story state.
11. **Walking NPCs** (optional).
12. **`Simulator` I/O refactor** — message log instead of `cout`/`cin`.
13. **Battle scene** — HP bars, text box, move menu.
14. **Fix Recover healing** (base HP → max HP) while in the battle code.
15. **Wild encounters** in tall grass.
16. **Trainer NPCs** that start battles.
17. **Party** (up to 6) + starter selection in the world.
18. **IVs, EVs, natures** + real stat formula.
19. **EXP + leveling.**
20. **Running shoes.**
21. **Bike.**
22. **Real maps** — routes and towns.
23. **Story and dialogue.**
24. **Custom Pokemon and moves.**
25. **Real sprites** everywhere.
26. **Polish** — crit table, speed ties, Fairy type if wanted.

Then the deferred-by-design parts (see end of Roadmap): bag, PC, catching, save/load, Pokemon Center/Mart, abilities, evolution, music, pause menu.

## Roadmap

Build in this order, each phase playable/testable before the next:

1. **Scene stack + Simulator I/O refactor** — add an `IScene` scene stack (`Overworld`/`Battle`/`Dialogue`) to `main.cpp`; change `Simulator` to emit a message log instead of printing directly, so both console and graphical battle UIs can consume it. *In progress: `IScene.h`, `SceneStack`, `Overworld` (header + `.cpp`), and the `main.cpp` main loop are all done (see Project status above); `Simulator` I/O refactor not started.*
2. **Overworld skeleton** — `TileMap`/`Camera`/`GridActor`/`Collision` under new `include/world/`+`src/world/`, loading Tiled maps via `tmxlite`; player walks a placeholder-tile test map with collision. *Decision (2026-09-02): build `Overworld` as a real `IScene` from the start and wire it into `SceneStack`/`main.cpp` properly, rather than prototyping a raw SFML window directly in `main.cpp` first.* *In progress: `TileMap`, `GridActor`, tile-property collision, Fire Red–style walking/turning and the following/clamped `Camera`, below/above layers and the player sprite with walk animation are done on `maps/pallet_town.tmx`; warps are next.*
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
- `vcpkg.json` — manifest-mode dependency list (`sfml`, `tmxlite`, `zstd`).
- `CMakePresets.json` — `default` preset wires the vcpkg toolchain file via `$VCPKG_ROOT` and builds with Ninja into `build/`.
- `src/main.cpp` — entry point; `loadPokemon()`/`loadMoves()` calls (kept for later) plus the window and main loop, which drive a `SceneStack` seeded with `Overworld` (see Project status above).
- `include/`, `src/` — organized by subsystem: `pokemon/`, `move/`, `misc/` (Type/Status enums), `typechart/`, `battle/` (the battle engine), `world/` (in progress — `TileMap` loads Tiled maps via tmxlite; `GridActor` done, with sprite and walk animation; tile-property collision done; `Camera` done), and `scene/` (in progress — `IScene.h`, `SceneStack`, and `Overworld` all implemented; no `Battle`/`Dialogue` scenes yet). New subsystems (`battlescene/`, etc.) should follow the same one-folder-per-subsystem pattern.
- `data/` — hand-authored CSV-style Pokemon/move data (`test_pokemonv1.txt`, `test_movesv2.txt`), loaded at startup.
- `maps/` — Tiled `.tmx`/`.tsx` source files; `pallet_town.tmx` + `pallet_town_tiles.tsx` is the active map; `demo_map.tmx` + `tiles_demo.tsx` is the old placeholder test map.
- `assets/` — sprites/tilesets/audio go here. `assets/tilesets/pallet_town_tiles.png` is the tileset in use (`placeholder_tileset.png` is the old one). `assets/sprites/players/leaf/` and `assets/sprites/players/shared/` hold the player sprite sheets (see Assets / maps above). `assets/reference/maps/` holds the Fire Red map-sheet rips for every map in the game (reference only, not loaded; see World layout).

SFML 3 event handling uses the new `std::optional<sf::Event>` polling API (`window.pollEvent()` returns `std::optional`, check kind via `event->is<sf::Event::Closed>()`), not the SFML 2 style `sf::Event` out-param + switch on `event.type`. Keep new code consistent with this if extending the main loop.
