# ENG-4: Data-Driven Requirement-Vector Effects

## Scope
Provides a lightweight, requirement-vector modifier table and evaluator (`ReqEffectEvaluator`) modeled on `freeciv` `effects.ruleset`, over Player, City, Building, Government, and Advance prerequisites, with SLIC query and registration builtins.

## Design
1. **`ReqEffectRule` & `ReqEffectEvaluator` (`ctp2_code/gs/gameobj/ReqEffectEvaluator.h/.cpp`)**:
   - Each rule specifies `effect_name`, integer `value`, and prerequisite vectors:
     - `req_advances` / `req_exclude_advances` (`Player::HasAdvance`)
     - `req_buildings` (`CityData::HasBuilding`)
     - `req_gov` (`Player::GetGovernmentType()`, `-1` = any)
     - `req_min_pop` (`CityData::PopCount()`, `-1` = any)
   - `EvaluatePlayer(player, effect_name)` sums matching player-level rules.
   - `EvaluateCity(player, city, effect_name)` sums matching player + city rules.
2. **SLIC Builtins (`slicfunc.cpp`)**:
   - `GetEffectValue(player, effect_name [, city]) -> int`
   - `AddEffectRule(effect_name, value, req_advance, req_building, req_gov, req_min_pop) -> int`
   - `ClearEffectRules() -> int`
