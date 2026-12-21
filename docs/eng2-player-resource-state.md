# ENG-2: Value-Owned Per-Player Resource State Struct

## Scope
Adds an engine-owned `PlayerResourceState` struct directly onto `Player` (`m_resourceState`) so per-player resource state persists across save/load without fragile parallel SLIC arrays.

## Fields (`PlayerResourceState.h`)
- `sint32 mana`, `skill`, `power_magic`, `power_research`, `power_skill`
- `sint32 book_ranks[5]` (5 configurable allocation ranks)
- `uint32 retort_mask`
- `uint32 known_spell_bits[8]` (256-spell bitset)

## Save Compatibility
- Uses format `67` guarded by `USE_FORMAT_67` (no separate save version bump).
- `Player::Serialize` writes `m_resourceState` when `USE_FORMAT_67` is enabled, reads it when `g_saveFileVersion >= 67` (or `< 0` when `USE_FORMAT_67` is enabled), and resets it on older saves (`< 67`).

## SLIC Accessors
- `GetPlayerMana(player)`, `SetPlayerMana(player, value)`, `AddPlayerMana(player, delta)`
- `GetPlayerSkill(player)`, `SetPlayerSkill(player, value)`
- `GetPlayerPowerAlloc(player, channel)`, `SetPlayerPowerAlloc(player, magic, research, skill)`
- `GetPlayerBookRank(player, realm)`, `SetPlayerBookRank(player, realm, rank)`
- `GetPlayerRetortMask(player)`, `SetPlayerRetortMask(player, mask)`
- `HasPlayerSpell(player, spell_id)`, `SetPlayerSpell(player, spell_id, known)`
