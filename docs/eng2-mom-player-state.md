# ENG-2: Value-Owned Player Magic/Wizard State Struct

## Scope
Adds an engine-owned `mom_player_state` struct directly onto `Player` (`m_momState`) so MoM wizard state persists across save/load without fragile parallel SLIC arrays.

## Fields (`MomPlayerState.h`)
- `sint32 mana`, `skill`, `power_magic`, `power_research`, `power_skill`
- `sint32 book_ranks[5]` (Life, Death, Chaos, Nature, Sorcery)
- `uint32 retort_mask`
- `uint32 known_spell_bits[8]` (256-spell bitset)

## Save Compatibility
- Defines `k_SAVE_VERSION_MOM_STATE = 68` in `gamefile.h` and registers `CTP0068` in `GameFile.cpp`.
- `Player::Serialize` writes `m_momState` on save, reads it when `g_saveFileVersion < 0 || g_saveFileVersion >= k_SAVE_VERSION_MOM_STATE`, and resets it on older saves (`< 68`).

## SLIC Accessors
- `GetPlayerMana(player)`, `SetPlayerMana(player, value)`, `AddPlayerMana(player, delta)`
- `GetPlayerSkill(player)`, `SetPlayerSkill(player, value)`
- `GetPlayerPowerAlloc(player, channel)`, `SetPlayerPowerAlloc(player, magic, research, skill)`
- `GetPlayerBookRank(player, realm)`, `SetPlayerBookRank(player, realm, rank)`
- `GetPlayerRetortMask(player)`, `SetPlayerRetortMask(player, mask)`
- `HasPlayerSpell(player, spell_id)`, `SetPlayerSpell(player, spell_id, known)`
