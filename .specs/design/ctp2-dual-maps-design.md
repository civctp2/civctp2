# Dual Maps engine design: plane-qualified contract (Wave 2)

<!-- Spec: Scenarios/mom/specs/dual-maps.md DM-REQ-01..07 (scenario feature spec, read-only here);
     specs/ctp2-dual-maps.spec.md; ADR-003 and ADR-004 in specs/ctp2-dual-maps.decision.md.
     Task: Dual Maps plan Wave 2 (lock architecture and compatibility contract). -->

**Status:** CURRENT, 2026-12-06. Supersedes nothing; first design artifact for the feature.
**Evidence base:** `.tmp/dual-maps/wave1-engine-seams.md` in the game folder (assumptions A1-A11), re-checked on
`feature/dual-maps` @ `67f45916d`.

## Wave 1 closure (the two open unknowns)

| Unknown | Observation | Verdict |
|---|---|---|
| Does any per-turn loop read cells for every unit regardless of the viewed plane? (decides the "swap `g_theWorld` on view change" option) | 25 `.cpp` files both iterate `m_all_units`/`m_all_armies`/`m_all_cities` and call `GetCell(`. Concrete chain: `Player.cpp:1636` loops `m_all_units` → `UnitData::ResetMovement` (`UnitData.cpp:553`) → `CheckForRefuel` → `g_theWorld->GetCity(m_pos)` for every fuel unit, every turn. | **CLOSED.** World swap rejected: a plane-1 unit would read plane-0 cells whenever plane 0 is viewed. One `World` with one grid per plane, chosen by `MapPoint.z`. |
| Which callers address cells without a plane? | 60 two-coordinate `GetCell(x, y)`/`AccessCell(x, y)` calls in 15 files outside `World.h`: map generation and continents (`wldgen.cpp`, `WrldPoll.cpp`, `WrldCont.cpp`, `WrlEnv.cpp`, `WrldCity.cpp`), map files (`MapFile.cpp`), network (`net_cell.cpp`, `net_info.cpp`, `network.cpp`), editor and tools (`scenarioeditor.cpp`, `thumbnailmap.cpp`, `c3cmdline.cpp`), `slicfunc.cpp`, `gameinit.cpp`, `Player.cpp`. Inside `World`, 33 `m_map[p.x][p.y]` reads in `WrlUnit.cpp`, `WrlEnv.cpp`, `WorldDistance.cpp` hold a `MapPoint` but ignore its plane. | **CLOSED.** Two-coordinate access means plane 0 (documented contract). `World` reads that hold a `MapPoint` go through `GetCell(MapPoint)`. |

Not a seam: `MAP_SIZE_*` in `Const.txt` carries a third value `2` in base and MoM data; it is the dormant
CTP1 space-layer depth, read only under `!_SMALL_MAPPOINTS` (`tradeutil.cpp:181-202`). It must not become the
plane count, or every base game would get two planes.

## Requirement ownership

| Scenario requirement | Engine owner (file, API) | Engine slice | Test that proves it |
|---|---|---|---|
| Create two planes on a new MoM game (DM-REQ-01) | `World(mapSize, xw, yw, numPlanes)`; `World::CreateTheWorld` generates every plane above 0; plane count from `Const.txt` `MAP_PLANES` (default 1); network games keep 1 | Wave 3, slice 2 (this change) | 2-plane world: both planes hold generated land; same x,y on two planes are different cells |
| Show the selected plane (DM-REQ-02) | one view plane read by `TiledMap` and `RadarMap`; picking builds positions with that plane | Wave 4 | paired 800x600 captures of the two planes differ; army positions unchanged by a view switch |
| Separate exploration per plane (DM-REQ-03) | `Vision` keeps one explored/visible grid per plane, selected by position z inside `Vision`/`Player::IsVisible`/`IsExplored` | Wave 3, slice 3 | unit on plane 1 reveals nothing at the same x,y on plane 0 |
| Plane is part of a unit's location (DM-REQ-04) | `UnitData::m_pos.z` (slice 1); cells route by z (slice 2); `QuadTree` holds one top node per plane, so the unit and installation trees file and search by z, and continents of all planes share one number space (slice 4, ADR-006); `Astar` neighbours keep z (slice 1) | Wave 3, slice 4; Wave 5 | same x,y on two planes hold two separate stacks (tree probe, slice 4); same-plane path never leaves its plane (Wave 5) |
| Cross-plane travel (DM-REQ-05) | see "Cross-plane travel" below; one move transaction that sets x, y and z together in `ArmyData` | Wave 5 | legal Tower step succeeds; missing Tower, ineligible unit, guarded or full destination leave every unit unchanged |
| Both planes survive save and load (DM-REQ-06) | `World::Serialize` plane block (format 69, this change); `Vision` plane block and tree rebuild in their slices | each slice that adds plane state | round trip of a 2-plane game; legacy 66/68 loads consume exactly the stored bytes |
| No claim from data alone (DM-REQ-07) | acceptance rule | Wave 6 | built executable path and hash recorded with the gameplay journey |

## Cross-plane travel: the two ReMoM mechanisms and what DM-REQ-05 means

ReMoM has no "Tower transfer" transaction. It has two mechanisms (`.tmp/dual-maps/wave1-engine-seams.md`, "Tower and
plane-shift rules"):

1. **Tower dual presence.** A Tower is `(wx, wy, owner)` with no plane, so it stands on both planes. A unit on a Tower
   square (`in_tower`) is drawn, selectable and movable from either plane's view, and `Move_Stack` moves it on the viewed
   plane. Planar Seal switches this off.
2. **Planar Travel shift.** A stack with planar travel (unit ability, enchantment, or item) changes plane at the same
   (wx, wy) when the Plane button is pressed, if `Check_Stack_Plane_Shift` passes (destination terrain usable, no Lair,
   no City, no enemy stack, stack size within 9) and Planar Seal is off.

**Decision for the engine contract:** DM-REQ-05 ("paired Tower route") is mechanism 1, expressed as a CTP2 move: a unit
standing on a Tower square at (x, y, a) may step to any neighbour of (x, y) on plane b, with the same move cost and
checks as a same-plane step to that tile; the step writes x, y and z in one `SetPosition`. A unit stays on its stored
plane while it stands on the Tower. Mechanism 2 belongs to DM-REQ-04 ("unless the unit or route satisfies the
plane-travel rules") and is a separate order. Both are Wave 5. The scenario text "paired Tower" is kept as the
operator's name; ReMoM pairs a Tower with itself at the same coordinates, not with a second site.

Basis: ReMoM source as read in Wave 1; recorded here because Wave 2 required the choice before the API is locked.
`[unknown]` the Plane Shift spell (`Cast_Plane_Shift`, `Spells132.c:836`) and non-corporeal `Square_Is_Sailable`; they
gate Wave 5, not the storage slices.

## Save-format plan

Each slice that changes the file layout takes the next save version, with a `s_magicValue[]` entry and a map-file
header, and must keep every older version loading byte-exact (the consumed == length check of ADR-003).

| Version | Adds | Slice |
|---|---|---|
| 68 | plane coordinate in every `MapPoint` | Wave 3 slice 1 (`e459afcf8`, `b3e4b3d1c`) |
| 69 | plane count after the world size, then tile info and cells per plane | Wave 3 slice 2 (this change) |
| 70 | plane count after the vision header, one vision grid per plane; last-seen cells keep one list, filed by their own plane (ADR-005) | Wave 3 slice 3 |
| 70 (unchanged) | nothing: per-plane trees are rebuilt on load, continents of every plane are renumbered on load, choke points and zones of control already live in each plane's cells (ADR-006) | Wave 3 slice 4 |

Map files: `CTPMAP69` is the current header; `CTPMAP68` reads as 68 and `CTPMAP__` as 66.

## Network

Out of scope for the single-player MoM target. A network game always creates one plane, because `NetWorld` and the cell
packets sync plane 0 only (two-coordinate access). Peers must run the same build (ADR-003).
