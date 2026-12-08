# ADR-003: Carry the map plane in `MapPoint.z` and keep `_SMALL_MAPPOINTS` defined

**Status:** Proposed
**Date:** 2026-11-17
**Decision owner:** AI, for the Dual Maps feature
**Governs:** `ctp2-dual-maps.spec.md`, `.specs/reqs/ctp2-dual-maps.rst`

## Context

Two persistent map planes need a plane identity on every map location. `MapPoint.h:46` defines `_SMALL_MAPPOINTS`, so `MapPoint` has no `z` member and `MapPoint::Serialize` writes x and y only. `World::GetCell(const MapPoint&)` indexes one grid and 119 files read the one global `g_theWorld`.

The dormant 3-D branches (`#if !defined(_SMALL_MAPPOINTS)`, 25 blocks) cannot simply be switched on. The same macro adds `DOWN` and `UP` to `WORLD_DIRECTION` (`gs/utility/directions.h:38`), and 83 uses of `NOWHERE` (for example `for (i = 0; i < NOWHERE; i++)` over neighbours in `Goal.cpp`, `ctpai.cpp`, `agent.cpp`) would then visit vertical neighbours and size arrays one larger. `IsValid` would also test `z < g_mp_size.z` while `g_mp_size.z` is never set.

## Decision

1. Keep `_SMALL_MAPPOINTS` defined. Add `sint16 z` to `MapPointData` unconditionally, default 0, meaning a plane index (`GROUND_Z` 0, `SPACE_Z` 1). It is not a spatial axis and no direction changes it.
2. Compare z in position equality. Preserve z in every derived position (neighbour, `OrthogonalPoint`, iterators, `xy2rc`, `rc2xy`, `+=`, `-=`).
3. Serialize z, gated on the save version: write always; read when the file version is below zero or at least 68. Add `CTP0068` as the newest magic value. Do not take 67, which `USE_FORMAT_67` reserves together with a sprite-group format change.
4. Land this as its own change, behaviour-neutral for single-plane games, before any change that gives a plane its own cells.

## Consequences

- Every file that includes `MapPoint.h` recompiles with a larger struct (258 files, 3,594 hits; 4 bytes becomes 6). Several save formats copy structs that embed a `MapPoint` as raw memory, so the size change alters their on-disk layout. A first Debug build loaded a `CTP0066` autosave into a crash in `GameFile::Restore` (`CivArchive::SetSize` with a garbage length) because the 64-entry starting-position table in the save header grew from 8 to 12 bytes per entry. The raw sites found and fixed in this slice: the save header and `World` starting positions (`StartingPosition` now has explicit disk layouts), the SLIC location list (`SimpleDynamicArray<MapPoint>`), and chunk copies that span a `MapPoint` member in `InstallationData`, `TerrainImprovementData`, `Player` (`m_setupCenter`) and `Wormhole`. Each is split around the `MapPoint`, which is written by `MapPoint::Serialize`, so the bytes of an old file are unchanged. The check that no site was missed is that a legacy load consumes exactly the stored stream.
- Two load gates written for the never-shipped format 67 mis-read any file newer than 66, so a first `CTP0068` file loaded into garbage (an assertion in `SpriteGroupList::GetSprite` from `UnitActor`). `UnitActor` read 32-bit sprite and unit-database indices for `g_saveFileVersion >= 67` while the writer only emits them under `USE_FORMAT_67`, which is never defined; it now asks `gamefile_HasWideSpriteIndices()`, true for version 67 or, only when this build writes format 67, for later versions. `HappyTracker` skipped loading its array for versions above 66 (`else if (g_saveFileVersion <= 66)`); it now loads the version-66 array for every version above 64. A trace of every raw archive read against the write sequence (offset, length, caller) matched exactly up to the failure, which is what localised the fault to plain field reads. The remaining version gates in the tree compare with `>=` against numbers at or below 66 and are unaffected.
- Map files have no version number of their own (header `CTPMAP__`, world version 0), so a map written by an older build cannot be told from one with the plane. New maps carry the header `CTPMAP68`; `GameMapFile::Restore` and `ValidateGameMapFile` accept both headers and read the old one as version 66. This path is covered by the build only; no map file was loaded in the tests of this slice.
- After a load, `GameFile::Restore` and `GameMapFile::Restore` set `g_saveFileVersion` to the current version so later in-memory archive reads and saves do not follow the layout of the file that was loaded.
- Saves written by this build are rejected by older engines, and a loaded `CTP0066` save triggers the existing older-version SLIC reload (`civapp.cpp:1740`, `:2082`) because the version is below the current one.
- Later slices (per-plane cells, vision, unit trees, view, movement, Towers) can select a plane from `MapPoint.z`.
- The dormant 3-D blocks stay dormant; deleting them is a separate cleanup.

## Rejected

- Remove `#define _SMALL_MAPPOINTS`. Adds `UP` and `DOWN` neighbours to 83 direction loops. Wins only if the game ever needs a true third axis.
- Keep `MapPoint` 2-D and swap the contents of `g_theWorld` when the viewed plane changes. A unit on the other plane keeps an x, y that would index the wrong grid, and any loop over all units that calls `GetCell` reads the wrong plane. Wins only if no code iterates units while a different plane is viewed; that count was not taken.
- Store the plane on `Unit` and `Army` only. Positions passed to `GetCell`, vision and pathfinding would still lack a plane.

## AI-Context

- **Constraints:** single-plane games unchanged; no `UP` or `DOWN` direction; two-coordinate constructors keep compiling with z = 0; saves versioned, old saves readable.
- **Patterns:** version gate by `g_saveFileVersion` as in `GameFile.cpp` and 20 other files; magic table `s_magicValue[]`.
- **Anti-patterns:** do not undefine `_SMALL_MAPPOINTS`; do not add a second world object yet; do not reuse version 67.
- **Verification commands:** build the Release and Debug pair; load a `CTP0066` save from the main menu and compare logged positions with the baseline build; save, confirm the header reads `CTP0068`, reload; open the new file in an older build and record the refusal.

---

# ADR-004: One `World` with one cell grid per plane, generated by making each plane the working plane

**Status:** Proposed
**Date:** 2026-12-07
**Decision owner:** AI, for the Dual Maps feature
**Governs:** `ctp2-dual-maps.spec.md` (slice 2 section), `.specs/reqs/ctp2-dual-maps.rst` DM-ENG-REQ-009..014, `.specs/design/ctp2-dual-maps-design.md`

## Context

ADR-003 put a plane index in every `MapPoint`. `World` still has one grid: `GetCell(const MapPoint &)` reads `m_map[p.x][p.y]`, and about 300 statements inside `World` (map generation, rivers, goods, continents) read `m_map[x][y]` with plain integers. Wave 1 rejected swapping `g_theWorld` between two `World` objects on a view change: `Player.cpp:1636` resets movement for every unit each turn and `UnitData::CheckForRefuel` reads `g_theWorld->GetCity(m_pos)`, so a unit on the hidden plane would read the shown plane's cells.

## Decision

1. `World` keeps one object and gains `m_numPlanes` and `m_planes[k_MAX_MAP_PLANES]`, each plane owning its column array, cells and tile information. `k_MAX_MAP_PLANES` is 2, the ReMoM `NUM_PLANES`.
2. `GetCell`/`AccessCell` with a `MapPoint` pick the plane by `z`. Two-coordinate access and `m_map` address the working plane, which is plane 0 outside generation; `m_map` is kept as an alias of `m_planes[0].map` so the generation code is untouched.
3. Further planes are generated by swapping plane k into slot 0, running the existing generator and move-cost pass, and swapping back. Inside the swap every access, with or without a `MapPoint`, consistently addresses plane k. Good values are recomputed from plane 0 afterwards.
4. The plane count is a property of the game: `MAP_PLANES` in `Const.txt` (default 1) at creation, the stored count on load, 1 for network games and for saves before format 69.
5. Save format 69 writes the plane count after the world size, then tile information and cells per plane. Map files take `CTPMAP69`.

## Consequences

- With one plane the file differs from format 68 by the magic value and one 32-bit count; nothing else moves.
- Plane 1 cells exist, are generated and persist, but no unit, vision, continent number or zone of control reaches them yet. Continent numbering, choke points, `RecalculateZOC` and `WorldDistance` searches still cover plane 0 only.
- Generating a second plane consumes random numbers after plane 0 is final, so a 2-plane game is a different game from a 1-plane game with the same seed. Single-plane games draw the same numbers as before.
- The good-value table stays derived from plane 0 goods; goods on plane 1 do not change trade values until a later slice decides otherwise.

## Rejected

- Two `World` objects swapped on view change: rejected in Wave 1 (see Context).
- Rewriting every `m_map[x][y]` in generation to take a plane: about 300 edits to behaviour that does not change; the swap gives the same result with one function.
- Taking the plane count from the third value of `MAP_SIZE_*`: that value is 2 in base data already (dormant CTP1 space layer), so every base game would get two planes.

## AI-Context

- **Constraints:** single-plane games unchanged; `k_MAX_MAP_PLANES` = 2; network games one plane; old saves load as one plane.
- **Patterns:** version gate by `g_saveFileVersion >= k_SAVE_VERSION_PLANE_GRIDS`; `Const.cdb` field with a default, as `MAX_CITY_WONDERS`.
- **Anti-patterns:** no second `World` object; no plane count from `MAP_SIZE_*`; no reading plane-1 cells through two-coordinate access outside generation.
- **Verification commands:** build the Debug and Release pair; run the plane-grid probe in the Debug build (storage, generation, round trip); load a `CTP0068` and a `CTP0066` save and check consumed equals length.

---

# ADR-005: Each `Vision` holds one grid and one last-seen tree per plane

**Status:** Proposed
**Date:** 2026-12-07
**Decision owner:** AI, for the Dual Maps feature
**Governs:** `ctp2-dual-maps.spec.md` (slice 3 section), `.specs/reqs/ctp2-dual-maps.rst` DM-ENG-REQ-015..019

## Context

After ADR-004 the world has one cell grid per plane, but each player's `Vision` (`gs/gameobj/Vision.h`) still holds one `uint16` grid (explored bit and visibility count) and one `UnseenCellQuadTree` of last-seen cells, both indexed by x and y only. A unit revealing (x, y) on plane 1 would mark (x, y) explored on plane 0 too. Callers (24 files, 88 hits on `m_vision`) already pass a `MapPoint`, which carries the plane since ADR-003. `NetVision` and `MapFile` are friends that read the grid directly.

## Decision

1. `Vision` keeps one grid and one last-seen tree per plane of the world, sized from `g_theWorld->GetNumPlanes()` at construction. Operations with a position select the plane by `pos.z`; whole-map operations loop over every plane.
2. The save writes the plane count after the existing vision header, then the grids in plane order, then one list of last-seen cells for all planes. Each `UnseenCell` already stores its position with the plane (format 68), so the list needs no plane tags and the load files each cell by its own `z`. Version 70, magic `CTP0070`.
3. A vision loaded with fewer planes than the world gets unexplored planes for the rest, so a format-69 two-plane game loads with plane 1 unexplored.
4. `NetVision` and `MapFile` address plane 0 through the same accessor; network games and scenario map files stay one plane.

## Consequences

- One-plane games write one extra 32-bit count per player; nothing else in the vision block moves.
- Which units on another plane a unit can see is still decided by the plane-agnostic unit tree; that is slice 4.

## Rejected

- One `Vision` object per plane on `Player` (`m_vision[plane]`): every one of the 88 caller sites would have to pick the plane itself; selecting inside `Vision` keeps them unchanged.
- One last-seen tree for all planes: the tree is spatial on x and y, so lookups at (x, y) would find the other plane's cell.

## AI-Context

- **Constraints:** single-plane vision unchanged; network and map-file vision plane 0 only; old saves load with one grid.
- **Patterns:** `g_saveFileVersion >= k_SAVE_VERSION_PLANE_VISION` gate, as `k_SAVE_VERSION_PLANE_GRIDS`.
- **Anti-patterns:** no `m_vision[plane]` on `Player`; no plane-agnostic last-seen lookup.
- **Verification commands:** build the Debug and Release pair; run the plane probe (vision separation, last-seen, round trip, legacy layout).

---

# ADR-006: The tree template files objects per plane; continents share one number space across planes

**Status:** Proposed
**Date:** 2026-12-07
**Decision owner:** AI, for the Dual Maps feature
**Governs:** `ctp2-dual-maps.spec.md` (slice 4 section), `.specs/reqs/ctp2-dual-maps.rst` DM-ENG-REQ-020..026

## Context

After ADR-005 cells and vision are per plane, but the unit tree (`g_theUnitTree`) and the installation tree (`g_theInstallationTree`) are one `QuadTree` on x and y. A leaf files every object with the same x and y together (`QuadTreeNode::AddObject`), so `GetCount` and `RemoveAt` at (x, y) count and remove both planes' objects, and `SearchRect` returns both planes' units around a position. 16 files call the two trees; two build a search corner from x and y alone and drop the plane (`ArmyData.cpp:1537`, `terrainutil.cpp:532`).

Continents, choke points and the whole-map zone-of-control pass read plane 0 only. `NumberContinents` is called on every game load (`gameinit.cpp:1516`), on city founding and on terrain change; choke points only at world creation; `RecalculateZOC()` on load. All continent helpers read cells through a `MapPoint` and grow through same-plane neighbours; the choke-point helpers write cells through two-coordinate `AccessCell(x, y)`.

## Decision

1. `QuadTree<T>` holds `m_top[k_MAX_MAP_PLANES]`. An insert or remove uses the plane of the object's own position; a point lookup or a rectangle search uses the plane of the given position, chosen once before the search splits at the map edge. Whole-tree operations loop over every plane. Callers do not change, as in ADR-005; the two callers that dropped the plane keep it.
2. `k_MAX_MAP_PLANES` moves from `World.h` to `MapPoint.h`.
3. Continents of all planes share one number space: the counters reset once, plane 0 is numbered first, and each further plane continues the count. The size and neighbour tables stay single arrays indexed by that number, so `IsOnSameContinent`, `LandShareWater` and every per-continent AI table keep working and never match a continent on another plane.
4. Choke points are computed per plane by making each further plane the working plane (ADR-004's `SwapWorkingPlane`), because the helpers write through two-coordinate access.
5. World creation numbers plane 0 alone while it picks starting positions, then numbers every plane once the further planes are generated. Unnumbered planes hold blank cells, which have no continent.
6. No save-format change. No new state is stored, and the stored continent counters are recomputed on load.

## Consequences

- One-plane games file, find and number exactly as before: every loop runs once with z = 0.
- `Vision`'s per-plane last-seen trees are now redundant (each holds one plane of a Plane-Tree). They stay until a refactor removes them; behaviour is the same either way.
- A two-plane `CTP0069`/`CTP0070` save from an earlier build gets plane 1's continents on load. Its plane 1 choke points stay empty, because choke points are only computed at world creation.
- A move that changes z must take the object out of its tree first, exactly as for x and y. That is Wave 5's contract.
- `UnitData::Serialize` previously read four spell stat-buff fields from legacy records that do not contain them, shifting the subsequent unit fields. It now reads them only from version 68 or later and from in-memory archives (DM-ENG-REQ-026). Version 66 files written by this branch's own builds before slice 1 carry those fields and are unsupported because version 66 does not identify that layout.
- The installed `AUTOSAVE2-Alexan` fixture contains the experimental PR469 SLIC layout, including `PR469_UniformTest` and the added boolean fields from commit `07216914b`, which is outside the supported legacy layout.
- **CURRENT validation:** `AUTOSAVE-SunTz` loaded as `CTP0066`, saved as `CTP0070`, and reloaded with the same per-player counts and all 34 units found in the tree at their own positions; the Debug runs reported zero assertions. `AUTOSAVE-Wuraga` loaded with all 13 units found in the tree, but raised SLIC stack assertions. Assertion-free startup for that fixture remains **OPEN**.

## Rejected

- Reading the spell stat buffs from every file and recovering a misread: version 66 has two layouts with no marker between them, so recovery would be a guess on unit data.
- One tree per plane on the globals (`g_theUnitTree[plane]`): every one of the 16 calling files would pick the plane itself; rejected for the same reason as `m_vision[plane]` in ADR-005.
- One tree with plane-filtered leaves: leaves would mix planes, and `RemoveAt` and `SearchRect` would need per-object filtering and partial leaf removal in six node functions.
- A continent number space per plane: continent 3 on plane 0 and continent 3 on plane 1 would compare equal in `IsOnSameContinent`, and every per-continent table would need a plane index.
- Numbering continents of every plane inside the start-position loop: plane 1 is still blank there, and a blank cell is neither land nor water, which trips `GetContinent`'s numbering assertion.

## AI-Context

- **Constraints:** single-plane lookups, continent numbers and choke points unchanged; no save-format change; network games one plane.
- **Patterns:** select the plane inside the shared structure (ADR-005); `SwapWorkingPlane` for code that writes through two-coordinate access (ADR-004).
- **Anti-patterns:** no `g_theUnitTree[plane]`; no `MapPoint(x, y)` corner built from a position that has a plane; no per-plane continent number space.
- **Verification commands:** rebuild the Debug and Release pair; run the plane probe (tree separation, continents, choke points, zones of control); load a `CTP0066` and a `CTP0070` save, save, reload and compare unit counts.

---

# ADR-007: Revive dormant CTP1 Space hooks for Wave 5 pathing and atomic Tower transfer

**Status:** Proposed
**Date:** 2026-12-07
**Decision owner:** AI, for the Dual Maps feature
**Governs:** `ctp2-dual-maps.spec.md` (Wave 5 section), `UnitAstar`, `Path`, `ArmyData`

## Context

Waves 1–4 established `MapPoint.z`, per-plane `World` cell grids (`CTP0069`), per-plane `Vision` (`CTP0070`), per-plane `QuadTree` lookups, and `TiledMap::m_viewPlane` (`v` / `KEY_FUNCTION_TOGGLE_SPACE`). Wave 5 needs cross-plane pathfinding and atomic paired-Tower transfers. Rather than inventing a brand-new order, step encoding, and relocation pipeline from scratch, `civctp2` already contains dormant CTP1 Space-layer hooks:

- `UnitAstar::CanSpaceLaunch()` / `CanSpaceLand()` (`unitastar.cpp:190-198`), currently stubbed `return false;`, paired with `CellUnitList::CanSpaceLaunch()` / `CanSpaceLand()` (`cellunitlist.cpp:827-852`).
- `UnitAstar::GetMaxDir(MapPoint &pos)` (`unitastar.cpp:903`) and `Astar::FindPath` (`astar.cpp:332-337`), which loop `0 .. max_dir`.
- `Path::SpaceMove(start, dest)` (`Path.cpp:424-431`).
- `ArmyData::Launch` / `ArmyData::Reenter` / `UNIT_ORDER_LAUNCH` (`ArmyData.cpp:4918-5063`, `Order.cpp:105`), which already implement atomic world-tree, vision, actor, and director updates plus `k_MAX_ARMY_SIZE` capacity checks.

## Decision

1. **Keep `_SMALL_MAPPOINTS` defined and `NOWHERE == 8` (ADR-003).** Do not re-enable `#if !defined(_SMALL_MAPPOINTS)` in `directions.h` or `MapPoint.cpp`; all 83 AI/Goal loops stay 8-directional.
2. **Revive `UnitAstar::CanSpaceLaunch/Land` and `GetMaxDir` for Tower tiles:** `UnitAstar::GetMaxDir(pos)` returns `SOUTH` (`7`) on normal tiles and expands a single cross-plane step (`PLANE_CROSSING`) only when `pos` is a valid Paired-Tower tile and the army is eligible.
3. **Adapt `Path` (`SpaceMove` / `Next` / `IncDir` / `GetEnd`)** to step across planes on `PLANE_CROSSING` (`z ^ 1` / paired Tower destination).
4. **Adapt `ArmyData::Launch` / `Reenter` for 0-turn Atomic-Tower-Transfer:** Reuse `Reenter()`'s atomic `RemoveUnit` / `SetPosAndNothingElse` / `InsertUnit` / `AddUnitVision` / `ResetPos` / `FixActors` / `AddShow` sequence with `0`-turn delay, paired-Tower validation, `k_MAX_ARMY_SIZE` check, and enemy/guard rejection.

## Rejected

- **Home-rolled Tower order and custom teleport:** Duplicates `ArmyData::Reenter()`'s tested atomic relocation and `CellUnitList::CanSpaceLaunch/Land` DB checks.
- **Undefining `_SMALL_MAPPOINTS`:** Breaks 83 `NOWHERE` loops across AI and goal evaluation (ADR-003).

## AI-Context

- **Constraints:** `_SMALL_MAPPOINTS` stays defined; `NOWHERE == 8`; 0-turn limbo (no multi-turn space limbo); no partial transfer on error; 1-plane games unaffected.
- **Verification commands:** `/t:Rebuild` `Debug-SDL` + `Final-SDL` pair-build; run Wave 5 probes (same-plane path, legal paired transfer, missing pair, ineligible unit, occupied/guarded endpoint).
