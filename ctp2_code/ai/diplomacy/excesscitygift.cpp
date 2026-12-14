#include "c3.h"

#include "excesscitygift.h"

#include <map>
#include <set>

#include "Events.h"
#include "GameEventUser.h"
#include "GameEventManager.h"

#include "DifficultyRecord.h"           // g_theDifficultyDB
#include "Diplomat.h"
#include "diplomattypes.h"              // NewProposal, DiplomacyArg, PROPOSAL_OFFER_GIVE_CITY
#include "GameSettings.h"               // g_theGameSettings
#include "GovernmentRecord.h"           // g_theGovernmentDB
#include "PersonalityRecord.h"          // CitiesOverLimit
#include "player.h"                     // g_player, k_MAX_PLAYERS
#include "Unit.h"

namespace
{
	struct PendingGift
	{
		PLAYER_INDEX           giver;
		std::set<PLAYER_INDEX> tried;
	};

	// Keyed by the city's unit id - at most one excess-city gift chain is
	// ever outstanding for a given city at a time.
	std::map<uint32, PendingGift> s_pending;

	// Also used by AiRazesCapturedCity (CityEvent.cpp, civctp2 #239) via
	// the excesscitygift_PlayerOverCityLimit wrapper below.
	bool PlayerOverCityLimit(const PLAYER_INDEX playerId)
	{
		if
		  (
		       g_theGameSettings->IsNoCityLimit()
		    || g_theDifficultyDB->Get(g_theGameSettings->GetDifficulty())->GetAINoCityLimit()
		  )
			return false;

		Player const *  player  = g_player[playerId];
		sint32          limit   = g_theGovernmentDB->Get(player->GetGovernmentType())->GetTooManyCitiesThreshold();

		PersonalityRecord const * personality = Diplomat::GetDiplomat(playerId).GetPersonality();
		if (personality)
		{
			limit += personality->GetCitiesOverLimit();
		}

		return player->GetNumCities() > limit;
	}

	// The ally with the fewest cities that has not already turned this
	// particular city down.
	PLAYER_INDEX SmallestUntriedAlly(const PLAYER_INDEX giver, const std::set<PLAYER_INDEX> & excluded)
	{
		PLAYER_INDEX    smallest    = PLAYER_UNASSIGNED;
		sint32          smallestNum = 0;

		for (PLAYER_INDEX p = 0; p < k_MAX_PLAYERS; ++p)
		{
			if (p == giver || !g_player[p] || excluded.count(p))
				continue;

			if (!g_player[giver]->HasAllianceWith(p))
				continue;

			sint32 const numCities = g_player[p]->GetNumCities();
			if (smallest == PLAYER_UNASSIGNED || numCities < smallestNum)
			{
				smallest    = p;
				smallestNum = numCities;
			}
		}

		return smallest;
	}

	void OfferTo(const PLAYER_INDEX giver, const PLAYER_INDEX ally, const uint32 cityId)
	{
		DiplomacyArg arg;
		arg.cityId = cityId;

		Diplomat::GetDiplomat(giver).ExecuteSimpleGiftProposal(ally, PROPOSAL_OFFER_GIVE_CITY, arg);
	}
}

bool excesscitygift_PlayerOverCityLimit(const PLAYER_INDEX playerId)
{
	return PlayerOverCityLimit(playerId);
}

void excesscitygift_OfferToSmallestAlly(const PLAYER_INDEX giver, const Unit & city)
{
	std::set<PLAYER_INDEX> const   empty;
	PLAYER_INDEX const             ally = SmallestUntriedAlly(giver, empty);
	if (ally == PLAYER_UNASSIGNED)
		return;

	PendingGift & pending = s_pending[city.m_id];
	pending.giver = giver;
	pending.tried.insert(ally);

	OfferTo(giver, ally, city.m_id);
}

STDEHANDLER(ExcessCityGiftContinueDiplomacy)
{
	PLAYER_INDEX sender;
	PLAYER_INDEX receiver;

	if (!args->GetPlayer(0, sender))
		return GEV_HD_Continue;

	if (!args->GetPlayer(1, receiver))
		return GEV_HD_Continue;

	ProposalData data;
	RESPONSE_TYPE const response = Diplomat::GetDiplomat(sender).GetMyLastNegotiatedProposal(receiver, data);

	if (data.first_type != PROPOSAL_OFFER_GIVE_CITY)
		return GEV_HD_Continue;

	std::map<uint32, PendingGift>::iterator pending_iter = s_pending.find(data.first_arg.cityId);
	if (pending_iter == s_pending.end() || pending_iter->second.giver != sender)
		return GEV_HD_Continue;

	if (response == RESPONSE_ACCEPT)
	{
		// Player::GiveCity already ran via the normal agreement path.
		s_pending.erase(pending_iter);
		return GEV_HD_Continue;
	}

	pending_iter->second.tried.insert(receiver);

	PLAYER_INDEX const next = SmallestUntriedAlly(sender, pending_iter->second.tried);
	if (next == PLAYER_UNASSIGNED)
	{
		// Every ally has turned it down - keep the city rather than loop
		// forever.
		s_pending.erase(pending_iter);
		return GEV_HD_Continue;
	}

	pending_iter->second.tried.insert(next);
	OfferTo(sender, next, data.first_arg.cityId);

	return GEV_HD_Continue;
}

void ExcessCityGiftCallbacks::AddCallbacks()
{
	// GEV_PRI_Post: runs after ContinueDiplomacy's own GEV_PRI_Primary
	// handler (ReactEvent.cpp) has already called Diplomat::
	// ContinueDiplomacy(), which is what stores the resolved response via
	// SetMyLastNegotiatedProposal() - read below via
	// GetMyLastNegotiatedProposal().
	g_gevManager->AddCallback(GEV_ContinueDiplomacy,
	                          GEV_PRI_Post,
	                          &s_ExcessCityGiftContinueDiplomacy);
}
