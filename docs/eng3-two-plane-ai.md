# ENG-3: Two-Plane AI Continent & Portal Evaluation

## Scope
Extends CTP2 AI landmass/settle/reachability evaluation on `feature/dual-maps-portal` so AI wizards evaluate portals and project settlers and armies across Arcanus (`z=0`) and Myrror (`z=1`), modeled on ReMoM `AIMOVE.c` (`AI_Evaluate_Continents`, `AI_Find_Tower_To_Settle_Elsewhere`, `AI_Tower_Target_Worthwhile`).

## Design
1. **Per-Plane `SettleMap` (`settlemap.h` / `settlemap.cpp`)**:
   - Stores `MapGrid<double> m_settleValues[k_MAX_MAP_PLANES]` so settle scores are computed and queried for all active planes (`0 .. g_theWorld->GetNumPlanes() - 1`).
2. **Cross-Plane Continent & Portal Reachability (`agent.cpp` / `agent.h`)**:
   - `Agent::CanReachTargetContinent(const MapPoint &pos)`: when `Get_Pos().z != pos.z`, evaluates whether a plane portal (`Cell::HasPlanePortal()`) on `Get_Pos().z` is reachable from `Get_Pos()` (same continent or `LandShareWater`) AND its twin at `(portal.x, portal.y, pos.z)` can reach `pos` on `pos.z`.
   - Adds `Agent::FindBestPortalToPlane(const MapPoint &target, MapPoint &outPortal) const` to locate the nearest worthwhile portal connecting the agent's plane to the target's continent.
3. **Cross-Plane Settle & Army Goal Scoring (`Goal.cpp`)**:
   - `Goal::Estimate_Route_Utility` / `Goal::Compute_Raw_Priority`: when an agent and goal are on opposite planes, routes utility through the best connecting portal rather than using raw same-plane distance.
