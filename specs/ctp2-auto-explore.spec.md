---
description: 'Executable-level auto-explore orders for CTP2 units'

***definitions***

- :Auto-Explore: is a persistent unit order that selects safe movement to reveal useful unknown map tiles and ends when no safe useful route remains.
- :Exploration-Value: is the amount of currently unknown map area a unit could reveal from a reachable destination using its normal vision range.
- :Threat-Posture: is movement to a reachable safe tile with the strongest available terrain defense when a hostile unit is visible nearby.

***implementation reqs***

- The behavior must execute in the compiled game executable and use native unit orders, visibility, pathfinding, movement costs, diplomacy, and terrain defense data.
- SLIC scripts and scenario data must not implement or be required to enable this behavior.
- The implementation must use only map and unit information available to the acting player; it must not inspect hidden enemies or unrevealed terrain.
- The order must be registered as a first-class remappable keyboard action in the executable key-function table, with lowercase `i` as its initial default in `ctp2_data/default/uidata/keymap.txt`; uppercase `I` remains `INVESTIGATE_CITY`.
- The `g_orderInfo` table must keep entries aligned with `UNIT_ORDER_TYPE` values; it must include the existing `UNIT_ORDER_UPGRADE` row before the new Auto-Explore row because engine diagnostics index this table by enum value.
- The player must also be able to start Auto-Explore from the selected army's Army Manager context menu; both entry points must enqueue the same native unit order.
- The default binding must not reuse `A` or `a`: the installed keymap assigns uppercase `A` to `ENDTURN` and lowercase `a` to `CENTER_MAP`; bindings are case-sensitive.
- The order must be remappable through the existing keyboard remapping screen (`K`) and its binding must persist in `ctp2_program/ctp/userkeymap.txt`.
- When an existing `userkeymap.txt` lacks the new action and lowercase `i` is unassigned, the executable must add the lowercase `i` default without changing the player's other bindings. If the player already assigned lowercase `i`, the executable must preserve that binding and expose Auto-Explore as unbound in the `K` remapping screen.
- When the executable reaches the end of an existing `userkeymap.txt`, it must complete keymap migration before returning from keymap initialization.
- Reference: `H:\\freeciv\\server\\advisors\\autoexplorer.c` (`player_may_explore`, `explorer_desirable`, `manage_auto_explorer`) and `H:\\freeciv\\common\\movement.c` (path movement-cost adjustments), inspected 2026-11-14.
- CTP2 keymap references: `ctp2_code/ui/aui_ctp2/keymap.cpp` (`func2key`, `load`, `save`); installed defaults in `ctp2_data/default/uidata/keymap.txt`; player bindings in `ctp2_program/ctp/userkeymap.txt`.
- The Freeciv source is a behavioral reference only; CTP2 path, diplomacy, and defense APIs must be verified against its C++ source before implementation.

***test reqs***

- Exercise at least three varied maps per behavior: open low-cost terrain, road-connected routes, and terrain with a visible hostile contact; include a case where high ground is impassable.
- Exercise at least two short target routes and a journey that takes more than one turn; confirm route endpoints do not delete Auto-Explore, the same order resumes after movement refresh without another keypress, and a player-issued replacement order cancels it.
- Run the 800x600 UIWalk gameplay regression through two owner-turn transitions after issuing Auto-Explore; require each end-turn date change, the same army's Auto-Explore log entries on at least three owner-turn values, and movement to at least three distinct positions without another player command.
- Exercise legacy keymaps with lowercase `i` unassigned and occupied; verify the default is installed only when free, existing bindings remain intact, and Auto-Explore remains remappable.
- Record chosen destinations, traversed route, revealed tiles, and stop reason so target selection can be compared against the contract.

***functional specs***

- A player should be able to start auto-explore for an eligible selected unit through a native executable order.
  - Given an eligible unit, When the player starts auto-explore, Then the unit receives an auto-explore order without loading or invoking SLIC.
  - Given the installed default keymap, When the player invokes lowercase `i`, Then the executable starts auto-explore and uppercase `I` continues to investigate a city.
  - Given an eligible selected army, When the player chooses Auto-Explore from the Army Manager context menu, Then the executable starts the same native order as lowercase `i`.
  - Given a player with an older `userkeymap.txt` where lowercase `i` is unassigned, When the executable loads the new feature, Then Auto-Explore receives the lowercase `i` default and all existing bindings remain unchanged.
  - Given a player with an older `userkeymap.txt` where lowercase `i` is already assigned, When the executable loads the new feature, Then the saved assignment remains unchanged and Auto-Explore is available to remap through `K`.
  - Given the player remaps auto-explore through `K`, When the executable saves and reloads key bindings, Then the selected binding remains assigned to auto-explore.
- The auto-explorer must reject routes through foreign cities, foreign territory, and tiles occupied by units the owner may not safely enter.
  - Given a route whose only path crosses a rejected tile, When the unit evaluates destinations, Then it must not select or traverse that route.
- While no hostile unit is visible within one normal movement allowance, the auto-explorer should select a reachable destination with high :Exploration-Value: relative to total native movement cost, calculated as unknown tiles revealed divided by one plus path cost, adjusted so routes prefer defensive terrain (forests/hills/mountains, rivers, and roads) and avoid zero-defense desert tiles unless needed.
  - Given two safe destinations where one reveals more unknown tiles for its path cost, When the unit chooses a destination, Then it should choose the destination with the higher information value per movement cost.
  - Given equal information value per movement cost, When the unit chooses a destination, Then it should prefer lower path cost, then higher native terrain defense, then a stable coordinate order.
  - Given a choice between crossing zero-defense desert tiles and higher-defense forest/hill/mountain/river/road routes of comparable cost, When the unit evaluates routes, Then it should avoid zero-defense tiles and prefer rivers, roads, and higher-defense terrain.
  - Given an explored unpopped goody hut within search range, When the exploring army has an offensive/defensive combat unit (or a friendly combat unit nearby to rescue it), Then it should strongly prioritize visiting the hut; a lone non-combatant (e.g. settler) without nearby combat support should treat the hut with lower priority or avoid popping it.
  - Given multiple friendly units or active Auto-Explore targets, When an army selects its Auto-Explore route and destination, Then it should apply maximal marginal relevance (MMR) dispersion: preferring dense nearby unexplored areas that are farthest from other friendly units and their active downstream Auto-Explore coordinates, while avoiding routes through friendly-occupied tiles.
- The auto-explorer must calculate route cost with the unit's normal movement rules, including road discounts where the engine grants them.
  - Given equivalent safe routes and one route has usable roads, When the unit selects its route, Then it should use the lower-cost road route.
- When the exploring unit discovers any non-controlling civ's unit during movement (`MoveUnits`), Auto-Explore must cancel immediately for that unit to preserve player focus; when already-visible non-controlling civ units are present on re-activation, Auto-Explore must avoid stepping onto them and penalize adjacent routes while preferring defensive cover.
- When the player issues another order or no safe useful destination remains, the auto-explore order must stop without replacing the player's order or issuing an unsafe move.
- When an auto-exploring unit exhausts its movement for the turn, the executable must retain the same native Auto-Explore order and re-execute it automatically after that unit receives movement on its next turn; the order must recompute its target from the unit's current location and current owner-visible map.
- Temporary movement exhaustion at turn end must not be treated as order completion; an order with no permanent movement capability or no safe useful destination may complete normally.
- The auto-explorer must commit to a GOTO frontier endpoint/path (including multi-waypoint composed routes) and re-evaluate safety, target value, and route once per turn, on arrival with remaining movement, or when a path blockage or visible hostile unit threatens the upcoming route horizon.
- If an unknown tile blocks a planned route or native movement rejects the next step, the auto-explorer must recompute from the unit's actual location and stop if no safe route remains.
- Given unknown terrain beyond the unit's current visibility, When the auto-explorer ranks targets, Then it must base its decision only on information the owner currently knows.
