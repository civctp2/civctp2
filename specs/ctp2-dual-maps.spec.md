---
description: 'Wave 4: display, navigate, and pick tiles on one selected plane'

***definitions***

- :View-Plane: is the plane the local player sees and interacts with on the map and minimap.

***implementation reqs***

- Governing basis is Dual Maps plan Wave 4 and DM-REQ-02 in the Wave 2 design. Visibility and entity positions follow DM-REQ-03 and DM-REQ-04.
- The map view must own one transient :View-Plane: in the range 0 through the current world's plane count minus one. It must start at 0 for every new or loaded game. The view plane is not saved.
- When the player invokes the remappable switch-plane action during play, the view must cycle to the next plane and wrap at the end. The default key is lowercase `v` when that key is free. Existing key assignments must be preserved.
- If a requested plane is invalid or already active, then the view must keep its state. In a one-plane game, switching must leave the camera, selection and display as they were.
- When the plane changes, the camera must retain its horizontal position and zoom. The UI must clear off-plane selection and stale tile highlights and route previews before showing the destination plane. A selected army already on the destination plane remains selected and its unit panel remains populated.
- While a plane is displayed, the renderer and minimap must read terrain, exploration, fog and last-seen data from that plane. They must draw only units, cities and other position-bound overlays belonging to that plane.
- When a screen or minimap pixel resolves to a map tile, the resulting position must carry the :View-Plane:. When an off-plane entity requests camera focus, it must leave the active view unchanged.
- When the view switches, the simulation must retain every army and unit position, including its plane. Cross-plane travel and Tower rules belong to Wave 5.

***test reqs***

- Rebuild Debug-SDL and Final-SDL from the same revision and record both binary hashes.
- At 800×600, capture both planes from the same camera position using a fixture with distinct terrain and independently set exploration. Check known and unknown tiles in the map and minimap.
- Pick the same map and minimap pixels on both planes and verify that x and y match while z follows the active plane. Compare tracked army positions before switching, after switching and after switching back.
- In a one-plane game, invoke the switch and verify the frame, camera and selection are unchanged.

***functional specs***

- The player can view the other plane without issuing a move.
  - Given a two-plane game with a selected army and a route preview, When the player switches planes, Then the camera stays at the same coordinates, the off-plane selection and preview clear, and the army stays at its original position.
  - Given two planes with different terrain and exploration at matching coordinates, When the player switches planes, Then the map and minimap show the destination plane's terrain and fog.
  - Given a new or loaded game, When the map opens, Then it displays plane 0.
- A click addresses the displayed plane.
  - Given plane 1 is displayed, When the player clicks a map tile or centers the camera using the minimap, Then the position used for that interaction belongs to plane 1.

---
description: 'Plane coordinate for CTP2 map locations: first slice of two persistent map planes'

***definitions***

- :Plane: is one persistent strategic map layer. Plane 0 (`GROUND_Z`) is the first plane and plane 1 (`SPACE_Z`) is the second. This slice supports only the index; it adds no second map.
- :Plane-Coordinate: is the `z` member of `MapPoint`. It names a plane. It is not a spatial axis and it never changes when a unit steps to a neighbouring tile.
- :Plane-Save-Version: is save-format version 68 (`CTP0068`), the first format whose `MapPoint` records carry the plane coordinate.

***implementation reqs***

- Governing basis: the Dual Maps feature (two persistent map planes, such as the Arcanus and Myrror planes of the Masters of Magic scenario). This slice covers only the plane index and the save format; the engine assumptions it addresses are listed in ADR-003. No earlier requirement exists.
- `MapPoint` and `MapPointData` must carry a plane coordinate `z`, default 0, in every build configuration.
- `_SMALL_MAPPOINTS` must stay defined. It also removes `UP` and `DOWN` from `WORLD_DIRECTION`; `NOWHERE` is used by 83 direction loops that must keep visiting the eight map directions only.
- Every two-coordinate construction (`MapPoint(x, y)`, `MapPointData(x, y)`) must still compile and must yield plane 0. `Set(x, y)` must still compile and must leave the plane of the point it is called on unchanged.
- Position equality and inequality (`MapPointData::operator==`, `MapPoint::operator==`, `MapPoint::operator!=`) must compare the plane coordinate as well as x and y.
- Every `MapPoint` operation that derives a position from another position (neighbour lookup, `OrthogonalPoint`, `SquareIterator`, `RadiusIterator`, `xy2rc`, `rc2xy`, `+=`, `-=`) must return a position on the same plane as its source.
- `MapPoint::Serialize` must write x, y and z when storing. When loading, it must read z only if the file version is below zero (an in-memory archive) or at least the Plane-Save-Version; otherwise it must read x and y and set z to 0.
- The save-format table must gain `CTP0068` as its newest entry, and `k_GAME_MAGIC_VALUE` must name it, so an engine without this change rejects a new file instead of misreading it. Version 67 stays reserved for `USE_FORMAT_67`, which also changes the sprite-group format and is not coupled here.
- Map files (`GameMapFile`) follow the same rule: files written by this build carry the header `CTPMAP68`; files with the earlier header `CTPMAP__` must still load and are read as version 66. An engine without this change must not list or load a `CTPMAP68` file.
- Any save-format code that copies a structure or a range of members containing a `MapPoint` as raw memory must be split or rewritten so that a file written before the plane format loads byte for byte as before. After a `CTP0066` load, the archive position must equal the archive length.
- Network and multiplayer behaviour are out of scope. The in-memory archive layout changes with the new member; peers must run the same build.
- Out of scope for this slice: a second cell grid, per-plane vision, per-plane unit trees, rendering or minimap selection of a plane, plane-aware pathfinding, Towers and Planar Travel. Later slices own them.

***test reqs***

- Build both executables from the same source: Release `ctp2.exe` (Final-SDL) and Debug `ctp2-dbg.exe` (Debug-SDL). Both must compile and link with zero error lines.
- Equality: a unit test (or a logged assertion run in the Debug build) must show `MapPoint(3, 4, 0) == MapPoint(3, 4)`, `MapPoint(3, 4, 1) != MapPoint(3, 4, 0)`, and `MapPointData` behaves the same.
- Plane preservation: for centres on plane 0 and plane 1, `GetNeighborPosition` in all eight directions, a `RadiusIterator` of radius 2, and `OrthogonalPoint` round trips must return only positions on the centre's plane, on at least three centres including one that wraps the map edge.
- Round trip: `MapPoint::Serialize` stores then loads x, y and z unchanged for three varied points (plane 0, plane 1, negative `MAP_POINT_UNKNOWN`).
- Stream consumption: after a `CTP0066` load, the number of archive bytes read must equal the number stored (temporary probe at the end of `GameFile::Restore`; a mismatch means a raw-layout site was missed).
- Legacy load: load a real `CTP0066` save (for example an autosave of a Masters of Magic game) from the main-menu Load Game screen in the new Release build; require no load error, and require the same army and city positions in the engine log before and after as the baseline build shows for the same save.
- New-format round trip: save the loaded game (the header must read `CTP0068`), load it again, require that the archive position equals the archive length, and require the same per-player unit counts as the legacy load.
- Rejection: an engine built before this change must refuse the new file with its "not a savegame file" error rather than load it. Record the exact message.
- Neutrality: from the same `CTP0066` save, end three turns in the baseline pair and in the new pair at 800x600; compare the logged army orders and positions. Any difference must be explained before the slice is accepted.

***functional specs***

- A map position should know which plane it is on without changing any single-plane game.
  - Given code that builds a position from two coordinates, When it runs, Then the position is on plane 0 and compares equal to the same x and y built earlier.
  - Given two positions with the same x and y and different planes, When they are compared, Then they are not equal.
  - Given a position on plane 1, When the engine asks for a neighbour or iterates a radius, Then every position returned is on plane 1.
- A save should record the plane and an old save should still load.
  - Given a game saved by this build, When the file header is read, Then it is `CTP0068` and every stored position carries its plane.
  - Given a `CTP0066` save, When this build loads it, Then every position is on plane 0 and the game loads without a prompt beyond the existing older-version SLIC reload.
  - Given a `CTP0068` save, When an older build opens it, Then the older build refuses the file.

---
description: 'Slice 2: one cell grid per plane, plane count from Const.txt, save format 69'

***definitions***

- :Plane-Count: is the number of planes a game holds, fixed when the world is created or loaded. It is 1 for every game unless `Const.txt` sets `MAP_PLANES` to 2 for a single-player game.
- :Working-Plane: is the plane that two-coordinate cell access (`GetCell(x, y)`, `AccessCell(x, y)`, `m_map[x][y]` inside `World`) addresses. It is plane 0 at every point outside map generation.
- :Plane-Grid-Version: is save-format version 69 (`CTP0069`), the first format whose world block carries the plane count and one tile-information and cell block per plane.

***implementation reqs***

- Governing basis: Dual Maps plan Wave 3 ("store and persist two worlds"), Wave 2 design `.specs/design/ctp2-dual-maps-design.md`, ADR-004. Scenario requirements DM-REQ-01 and DM-REQ-06.
- `World` must hold one cell grid and one tile-information array per plane, at most `k_MAX_MAP_PLANES` (2) planes, all with the world's width, height and wrap settings.
- `GetCell(const MapPoint &)` and `AccessCell(const MapPoint &)` must return the cell of the position's plane. Same x and y on two planes must be two different cells.
- Two-coordinate access must address the Working-Plane. `World` methods that hold a `MapPoint` must read cells through the position, not through x and y alone (`WrlUnit.cpp`, `WrlEnv.cpp`).
- `GetTileInfoStoragePtr(const MapPoint &)` must return the tile information of the position's plane.
- The Plane-Count of a new game must come from the `Const.txt` field `MAP_PLANES` (default 1), clamped to 1..`k_MAX_MAP_PLANES`, and must be 1 for a network game.
- World creation must generate plane 0 exactly as before, then generate each further plane with the same terrain generator while that plane is the Working-Plane. After the further planes exist, the world-wide good values must again be those computed from plane 0. Player starting positions come from plane 0 only.
- `World::Serialize` must write, after the world size, the Plane-Count and then the tile information and cells of each plane in plane order. When loading a file of a version below the Plane-Grid-Version it must read one plane and set the Plane-Count to 1. When loading the Plane-Grid-Version or later it must read the Plane-Count and every plane.
- The save-format table must gain `CTP0069` as its newest entry and `k_GAME_MAGIC_VALUE` must name it. Map files written by this build carry `CTPMAP69`; `CTPMAP68` must still load as version 68 and `CTPMAP__` as version 66.
- With a Plane-Count of 1, a new game, a load and a save must behave as before this slice apart from the version number and the one Plane-Count field in the file.
- An in-memory archive (version below 0) must read every part of the world block in the current layout, including the 12-byte starting positions; the starting-position gate written in slice 1 read the 8-byte format-66 layout for any version below 68, including -1, and misread the rest of an in-memory world block (found by the slice 2 probe, 2026-12-07).
- Out of scope for this slice: per-plane vision, unit and installation trees, continent numbering and zones of control on planes above 0, rendering or selecting a plane, cross-plane movement, `WorldDistance` searches above plane 0, network sync of planes above 0.

***test reqs***

- Build both executables from the same source; both must compile and link with zero error lines.
- Storage: in a 2-plane world, for at least three positions (one at a map corner), `GetCell(MapPoint(x, y, 0)) != GetCell(MapPoint(x, y, 1))`, and `GetCell(MapPoint(x, y, 0)) == GetCell(x, y)`.
- Generation: in a 2-plane world both planes hold land and water, and their terrain differs in at least one cell.
- Single-plane neutrality: with `MAP_PLANES` absent, a new game creates exactly one plane.
- Round trip: a 2-plane world stored to an archive and loaded back has 2 planes and the same terrain type in every cell of both planes; the load consumes exactly the stored bytes.
- Legacy: a `CTP0068` and a `CTP0066` save load with one plane and consume exactly the stored bytes.
- Rejection: the slice-1 engine (format 68) must refuse a `CTP0069` file.

***functional specs***

- A game may hold a second plane with its own terrain.
  - Given `MAP_PLANES` set to 2 in a single-player game, When a new world is created, Then the world holds two planes and the same x and y on each plane are different cells.
  - Given `MAP_PLANES` absent, When a new world is created, Then the world holds one plane and plays as before.
- Both planes survive a save.
  - Given a 2-plane game, When it is saved and loaded, Then both planes come back with the same terrain.
  - Given a save from before this slice, When it is loaded, Then the game has one plane.

---
description: 'Slice 3: one visibility grid and one last-seen tree per plane, save format 70'

***definitions***

- :Plane-Vision: is one player's knowledge of one plane: a grid of explored bits and visibility counts, and a tree of last-seen cells for explored tiles out of sight.
- :Plane-Vision-Version: is save-format version 70 (`CTP0070`), the first format whose vision block carries the plane count and one grid per plane.

***implementation reqs***

- Governing basis: Dual Maps plan Wave 3 ("independent per-player exploration"), design `.specs/design/ctp2-dual-maps-design.md` (DM-REQ-03 owner row), ADR-005. Scenario requirements DM-REQ-03 and DM-REQ-06.
- `Vision` must hold one Plane-Vision per plane of the world it was created for (`g_theWorld->GetNumPlanes()`).
- Every `Vision` operation that takes a position (`IsExplored`, `IsVisible`, `GetLastSeen`, `AddVisible`, `RemoveVisible`, `AddExplored`, `AddRadar`, `AddUnseen`, `UpdateUnseen`, `CopyCircle`) must read and change only the Plane-Vision of the position's plane. Every position it builds while doing so (circle points, last-seen cells) must be on that plane.
- `AddUnseen(UnseenCell *)` must file the cell under the plane of the cell's own position.
- Whole-map operations (`SetTheWholeWorldExplored`, `SetTheWholeWorldUnexplored`, `SetTheWholeWorldUnseen`, `Clear`, `ClearUnseen`, `GarbageCollectUnseen`, `MergeMap`, `Copy`, `GetUnseenCellList`) must cover every plane.
- `Vision::Serialize` must write, after the existing header, the plane count and then each plane's grid in plane order, followed by one list of last-seen cells of all planes; each cell carries its plane in its position. When loading a file of a version below the Plane-Vision-Version it must read one grid. When loading the Plane-Vision-Version or later, or an in-memory archive, it must read the stored count. A loaded `Vision` with fewer planes than the world must gain empty (unexplored) Plane-Visions for the missing planes.
- Network vision sync (`NetVision`) and scenario map files (`MapFile` vision chunk) must keep reading and writing plane 0 only; network games have one plane (ADR-004).
- The save-format table must gain `CTP0070` as its newest entry and `k_GAME_MAGIC_VALUE` must name it. Map files (`GameMapFile`) hold no vision; their header stays `CTPMAP69`.
- With a Plane-Count of 1, vision behaviour, saves and loads must be as before this slice apart from the version number and the one plane-count field in each vision block.
- Out of scope: per-plane unit and installation trees (which units another unit can see), rendering a plane, cross-plane movement.

***test reqs***

- Build both executables from the same source with zero error lines.
- Separation: in a 2-plane world, for at least three positions (one at a map corner), revealing radius 2 around (x, y, 1) makes (x, y, 1) explored and visible and leaves (x, y, 0) unexplored and not visible; the reverse holds for plane 0.
- Last-seen: removing that vision leaves a last-seen cell at (x, y, 1) and none at (x, y, 0).
- Whole-map: `SetTheWholeWorldExplored` makes a plane-0 and a plane-1 position explored.
- Round trip: a 2-plane vision stored and loaded at version 70 has 2 planes, the same explored and visible state at every cell of both planes, the same last-seen count per plane, and consumes exactly the stored bytes.
- Legacy: the same stream without the plane count, loaded as version 69, gives one grid read from the file plus an empty plane 1 when the world has 2 planes, and consumes exactly the stored bytes.

***functional specs***

- Each plane is explored separately.
  - Given a 2-plane game, When a unit reveals tiles on Myrror, Then the player's Arcanus map at the same x and y stays unexplored.
  - Given a 2-plane game, When it is saved and loaded, Then each plane's explored and last-seen tiles come back on their own plane.

---
description: 'Slice 4: unit and installation lookups, continents, choke points and zones of control per plane; no save-format change'

***definitions***

- :Plane-Tree: is a `QuadTree` (the unit tree, the installation tree, a last-seen tree) that holds one top node per plane. An object is filed under the plane of its own position, and a lookup at a position or a search around a position reads only that position's plane.
- :Continent-Number-Space: is the one set of continent numbers a world uses. Plane 0 is numbered first and every further plane continues the count, so a continent number names one continent on one plane.

***implementation reqs***

- Governing basis: Dual Maps plan Wave 3 slice 4, design `.specs/design/ctp2-dual-maps-design.md` (DM-REQ-04 owner row), ADR-006. Scenario requirements DM-REQ-04 and DM-REQ-06.
- `QuadTree<T>` must hold one top node per plane, `k_MAX_MAP_PLANES` in all. `Insert` and `Remove` must use the plane of the object's own position. `GetAt`, `GetCount`, `RemoveAt` and `SearchRect` must read only the plane of the position they are given, including the parts of a search that wrap the map edge. `BuildList`, `Clear` and `GarbageCollector` must cover every plane.
- `k_MAX_MAP_PLANES` must be defined in `MapPoint.h`, beside the plane coordinate it bounds, so the tree template can size its planes without including `World.h`.
- Callers that build a search corner from another position must keep that position's plane (`ArmyData::CheckActiveDefenders`, the vision search in `terrainutil.cpp`).
- `World::NumberContinents()` must number every plane in one Continent-Number-Space, plane by plane in plane order. Continent sizes and the land-next-to-water tables must cover every plane. Plane 0's numbers must equal those of numbering plane 0 alone.
- `World::CalcChokePoints()` must compute the choke points of every plane from that plane's terrain only.
- While world creation picks starting positions it must number continents and choke points of plane 0 only, because the planes above 0 are not generated yet. After those planes are generated it must number continents and choke points of every plane.
- `World::RecalculateZOC()` must clear and rebuild zones of control on every plane.
- The save format does not change. The trees are rebuilt from units and installations on load, continents are renumbered on every game load, and choke points and zones of control are already stored in each plane's cells (format 69). The save version stays `CTP0070`.
- With a Plane-Count of 1, unit and installation lookups, continent numbers, choke points, zones of control, saves and loads must be as before this slice.
- Supported unit records in files below the Plane-Save-Version carry no spell stat-buff fields: the engine that writes `CTP0066` without this branch's spell engine does not store them. `UnitData::Serialize` must read `m_attackMod`, `m_defenseMod`, `m_hpMaxMod` and `m_moveMod` only when the file version is below zero (an in-memory archive) or at least the Plane-Save-Version, and must leave them 0 otherwise. The writer does not change. Files of version 66 written by this branch's own builds between the spell-engine merge and slice 1 do carry the fields and stop loading; that cost is accepted because version 66 cannot tell the two layouts apart and the shipped engine's saves are the ones a player holds (ADR-006).
- Out of scope: removing `Vision`'s per-plane last-seen trees (now redundant, since each is a Plane-Tree that holds one plane); AI map analysis and goals on planes above 0; `WorldDistance` searches above plane 0; rendering or selecting a plane; cross-plane movement (a move that changes z must take the object out of its tree before the change, as for x and y today); network sync of planes above 0.

***test reqs***

- Rebuild both executables from clean (a header changes) with zero error lines.
- Tree separation: in a `QuadTree` of test objects with one object at (x, y, 0) and one at (x, y, 1), for three positions (one at a map corner): at each position `GetCount` is 1 per plane and `GetAt` lists only that plane's object; a radius-2 `SearchRect` around (x, y, 1), including one that wraps the map edge, returns only plane-1 objects; `RemoveAt(x, y, 1)` leaves the plane-0 object; `BuildList` lists both planes; `Clear` empties both.
- Continents: in a 2-plane world every cell of both planes has a valid continent number, no continent number occurs on both planes, the land and water sizes sum to the cells of both planes, and plane 0's numbers equal those of numbering plane 0 alone.
- Choke points: in a 2-plane world plane 1 has choke points, and recomputing every plane leaves plane 0's unchanged.
- Zones of control: `RecalculateZOC()` clears a zone-of-control value set on plane 1.
- Saves: a `CTP0066` save and a `CTP0070` save load in the new build; saving the loaded game writes `CTP0070`, and reloading that file gives the same per-player unit count and the same unit-tree count as the first load.
- Legacy unit records: supported `CTP0066` layouts with matching game data load in the new Debug build with no assertion, and each loaded unit is found in the unit tree at its own position. Files with this branch's pre-plane spell-buff layout or experimental PR469 SLIC layout are outside that supported set.

***functional specs***

- Stacks on two planes at the same x and y stay separate.
  - Given a 2-plane game with a stack at (x, y) on each plane, When the engine looks up units or installations at (x, y) on plane 1, Then it finds only plane 1's.
  - Given a unit on plane 1, When the engine searches around it for enemies, defenders or installations, Then it finds only objects on plane 1.
- Each plane has its own continents.
  - Given a 2-plane game, When continents are numbered, Then each continent number names land or water on one plane only, and plane 0 keeps the numbers it had.

---
description: 'Wave 5: plane-aware pathfinding and atomic paired Tower transfer via revived CTP1 Space hooks'

***definitions***

- :Paired-Tower: is a pair of tiles at `(x, y, 0)` and `(x, y, 1)` (or explicitly linked Tower endpoints) that bridge plane 0 and plane 1 when both endpoints carry a Tower improvement or feature.
- :Plane-Crossing-Step: is a single `Path` step emitted by `UnitAstar` when expanding a Paired-Tower tile (`GetMaxDir`), flipping `z` between plane 0 and plane 1 without changing `NOWHERE` (`8`).
- :Atomic-Tower-Transfer: is an immediate (`0`-turn limbo) cross-plane army relocation modeled on `ArmyData::Reenter()`, updating world unit trees, vision, actors, and director state together or rejecting with zero state change.

***implementation reqs***

- Governing basis: Dual Maps plan Wave 5 (`.tmp/dual-maps/plan.md`), DM-REQ-04, DM-REQ-05, ADR-003, ADR-006, and ADR-007.
- `_SMALL_MAPPOINTS` must stay defined and `WORLD_DIRECTION::NOWHERE` must stay `8`, so all 83 neighbor loops in AI/Goal/ctpai/agent remain 8-directional (ADR-003).
- `UnitAstar::CanSpaceLaunch()` and `UnitAstar::CanSpaceLand()` (`unitastar.cpp:190-198`) must be revived to evaluate Tower/plane-transfer eligibility via `CellUnitList::CanSpaceLaunch()` / `CanSpaceLand()` (`cellunitlist.cpp:827-852`) or Planar Travel rules, rather than returning hardcoded `false`.
- `UnitAstar::GetMaxDir(MapPoint &pos)` (`unitastar.cpp:903`) and `Astar::FindPath` (`astar.cpp:332-337`) must expand a Plane-Crossing-Step **only** when `pos` is a valid Paired-Tower tile and the army is eligible to cross; on all non-Tower tiles `GetMaxDir` must return `SOUTH` (`7`).
- `Path` (`Path.cpp`, `Path.h`; adapting `Path::SpaceMove`, `Path::Next`, `Path::IncDir`, `Path::GetEnd`) must step across planes on a Plane-Crossing-Step (`z ^ 1` / paired Tower destination) while preserving `z` on all 8 planar directions.
- Cross-plane transfer execution in `ArmyData` (adapting `ArmyData::Launch` / `ArmyData::Reenter` / `UNIT_ORDER_LAUNCH` or step-based `ExecuteMove`) must execute as a `0`-turn Atomic-Tower-Transfer:
  1. Pre-check before mutating any unit: valid Paired-Tower destination, army eligibility, destination capacity (`g_theWorld->GetCell(dest)->GetNumUnits() <= k_MAX_ARMY_SIZE - m_nElements`), and no enemy/hostile guard blocking entry.
  2. On rejection: return illegal/failed result and leave every unit's `m_pos`, `m_flags`, world tree membership, and vision unchanged.
  3. On acceptance: move each unit through the existing world and vision update path, update the army position, and queue the destination actor positions.
- Event arguments must preserve all three location coordinates, accept the plane-crossing direction while rejecting `NOWHERE`, and validate the location against the current world plane count. Saved events from formats through `CTP0070` must load their location on plane 0 because their plane field was not initialized. New saves use `CTP0071`.
- When an accepted Tower transfer changes plane, the system must remove source-plane zones of control and insert destination-plane zones of control, and the director must teleport every unit actor to its destination. A selected army that has already crossed remains selected when the view reaches its destination plane.
- Network games remain 1-plane (ADR-004); `World::IsSpace` / `EnvIsSpace` remain superseded by `pos.z` and `World::GetNumPlanes()`.

***test reqs***

- Clean `/t:Rebuild` of both `Debug-SDL` (`ctp2-dbg.exe`) and `Final-SDL` (`ctp2.exe`) with zero error lines and both SHA-256 hashes recorded.
- Same-plane path: an army on plane 0 or plane 1 paths normally without emitting any Plane-Crossing-Step.
- Event arguments: planar directions and plane crossing are accepted, `NOWHERE` and invalid planes are rejected, both planes survive event and save round trips, and older saved event locations load on plane 0.
- Transferred selection: at three distinct Tower tiles, a successful transfer followed by switching to the destination plane shows the army sprite and populated unit panel. Switching away from an off-plane selection clears it.
- Legal paired transfer: an eligible army on a Paired-Tower tile paths across planes and transfers atomically to the paired endpoint; unit tree (`g_theUnitTree`), `Vision`, and `m_pos` match the destination plane, and the source plane no longer holds the army.
- Missing pair rejection: a Tower tile without a valid counterpart on the other plane neither expands a cross-plane edge in `UnitAstar` nor mutates unit state.
- Ineligible unit rejection: an army failing `CanSpaceLaunch`/`CanSpaceLand` (or lacking Planar Travel when required) cannot path or transfer across planes; `m_pos` and `m_flags` remain unchanged.
- Occupied/guarded endpoint rejection: a destination Tower at `k_MAX_ARMY_SIZE` or held by an enemy/guard rejects the transfer with zero partial unit movement.

***functional specs***

- Eligible armies travel between Arcanus and Myrror through paired Towers.
  - Given an eligible army at a paired Tower on Arcanus with an open paired endpoint on Myrror, When ordered to cross or move to Myrror, Then the entire army moves atomically to the paired Tower on Myrror and reveals Myrror vision around the destination.
- Illegal transfers never leave half-moved armies.
  - Given an ineligible army, a missing Tower pair, or a full/enemy-held destination Tower, When a transfer is attempted, Then the transfer is rejected and every unit remains at its original plane and coordinates.
