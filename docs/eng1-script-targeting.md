# ENG-1: Script-Triggered Targeting & Custom Unit Actions

## Scope
Extends the `ScriptTargetMode` cursor (`BeginTargetMode` / `IsTargetModeActive`) with typed target filtering, range bounds, and SLIC action builtins modeled on `freeciv` `actions.ruleset` / `tolua_server.pkg`:

1. **Targeting Mode Extensions (`ScriptTargetMode`)**:
   - `BeginTargetModeEx(callback_name, target_kind [, source_unit, min_range, max_range])`
     - `target_kind`: `0=ANY`, `1=TILE`, `2=UNIT`, `3=CITY`, `4=OWN_UNIT`, `5=ENEMY_UNIT`, `6=OWN_CITY`, `7=ENEMY_CITY`.
     - `min_range` / `max_range`: `-1` means unbounded; checked via `MapPoint::NormalizedDistance` from `source_unit` when `source_unit` is valid.
     - Invalid clicks consume the click and remain in targeting mode; `ESC` / right-click / `CancelTargetMode()` exits.
     - Valid clicks populate `SlicObject` with `player`, `location`, `recipient`, `source_unit` (or target top unit), and `city` (if present).
   - `CancelTargetMode()`

2. **Action Builtins (`slicfunc.cpp`)**:
   - `TeleportUnit(unit, location) -> int` (1 on success, 0 if invalid/blocked)
   - `ChangeTerrain(location, terrain_type [, radius]) -> int` (calls `World::SmartSetTerrain`)
   - `CreateUnitFull(player, unit_type, location, hp_pct [, veteran [, home_city [, out_unit]]]) -> int`
   - `TransferCity(city, new_owner) -> int` (calls `Player::GiveCity`)
