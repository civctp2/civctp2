#pragma once
#ifndef __EXCESSCITYGIFT_H__
#define __EXCESSCITYGIFT_H__

#include "player.h"                 // PLAYER_INDEX

class Unit;

// Government limit plus what the player's personality is willing to
// accept beyond it. Also used by AiRazesCapturedCity (CityEvent.cpp,
// civctp2 #239).
bool excesscitygift_PlayerOverCityLimit(const PLAYER_INDEX playerId);

// A city a WONDER_EGALITARIAN_ACT holder got from a revolt it could not
// decline and does not want, because it is already over its city limit.
// Offers it as a diplomatic gift to its smallest ally; if that ally (human
// or AI) rejects it, the next-smallest ally is tried, and so on, via
// ExcessCityGiftCallbacks's GEV_ContinueDiplomacy hook.
void excesscitygift_OfferToSmallestAlly(const PLAYER_INDEX giver, const Unit & city);

class ExcessCityGiftCallbacks
{
public:
	static void AddCallbacks();
};

#endif // __EXCESSCITYGIFT_H__
