//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ header
// Description  : Value-owned Per-player resource and ability pool state (ENG-2)
//
//----------------------------------------------------------------------------

#ifdef HAVE_PRAGMA_ONCE
#pragma once
#endif
#ifndef __PLAYER_RESOURCE_STATE_H__
#define __PLAYER_RESOURCE_STATE_H__

#include "civarchive.h"

struct PlayerResourceState
{
	static const sint32 k_NUM_REALMS      = 5;
	static const sint32 k_SPELL_BIT_WORDS = 8;
	static const sint32 k_MAX_SPELLS      = k_SPELL_BIT_WORDS * 32;

	sint32 mana;
	sint32 skill;
	sint32 power_magic;
	sint32 power_research;
	sint32 power_skill;
	sint32 book_ranks[k_NUM_REALMS];
	uint32 retort_mask;
	uint32 known_spell_bits[k_SPELL_BIT_WORDS];

	PlayerResourceState()
	{
		Reset();
	}

	void Reset()
	{
		mana           = 0;
		skill          = 0;
		power_magic    = 34;
		power_research = 33;
		power_skill    = 33;
		for (sint32 i = 0; i < k_NUM_REALMS; ++i)
			book_ranks[i] = 0;
		retort_mask = 0;
		for (sint32 i = 0; i < k_SPELL_BIT_WORDS; ++i)
			known_spell_bits[i] = 0;
	}

	bool HasSpell(sint32 spell_id) const
	{
		if (spell_id < 0 || spell_id >= k_MAX_SPELLS)
			return false;
		return (known_spell_bits[spell_id >> 5] & (1u << (spell_id & 31))) != 0;
	}

	void SetSpell(sint32 spell_id, bool known)
	{
		if (spell_id < 0 || spell_id >= k_MAX_SPELLS)
			return;
		const uint32 bit = (1u << (spell_id & 31));
		if (known)
			known_spell_bits[spell_id >> 5] |= bit;
		else
			known_spell_bits[spell_id >> 5] &= ~bit;
	}

	void Serialize(CivArchive &archive)
	{
		if (archive.IsStoring()) {
			archive << mana;
			archive << skill;
			archive << power_magic;
			archive << power_research;
			archive << power_skill;
			archive.Store((uint8 *)book_ranks, sizeof(book_ranks));
			archive << retort_mask;
			archive.Store((uint8 *)known_spell_bits, sizeof(known_spell_bits));
		} else {
			archive >> mana;
			archive >> skill;
			archive >> power_magic;
			archive >> power_research;
			archive >> power_skill;
			archive.Load((uint8 *)book_ranks, sizeof(book_ranks));
			archive >> retort_mask;
			archive.Load((uint8 *)known_spell_bits, sizeof(known_spell_bits));
		}
	}
};

#endif // __PLAYER_RESOURCE_STATE_H__
