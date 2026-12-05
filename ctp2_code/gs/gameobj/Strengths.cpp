//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Player strength history
// Id           : $Id$
//
//----------------------------------------------------------------------------
//
// Disclaimer
//
// THIS FILE IS NOT GENERATED OR SUPPORTED BY ACTIVISION.
//
// This material has been developed at apolyton.net by the Apolyton CtP2
// Source Code Project. Contact the authors at ctp2source@apolyton.net.
//
//----------------------------------------------------------------------------
//
// Compiler flags
//
// - None
//
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - Crash prevented.
// - Duplicate code removed.
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "Strengths.h"
#include "player.h"
#include "civarchive.h"
#include "UnitDynArr.h"
#include "BuildingRecord.h"
#include "WonderRecord.h"
#include "Unit.h"
#include "UnitData.h"
#include "citydata.h"
#include "Gold.h"
#include "TurnCnt.h"
#include "UnitRecord.h"
#include "wonderutil.h"
#include "newturncount.h"
#include "SelItem.h"
#include "buildingutil.h"
#include "network.h"

#include <algorithm>

Strengths::Strengths(sint32 owner)
{
	m_owner = owner;

	if (g_turn==NULL)
		return;

	sint32 const	curRound = NewTurnCount::GetCurrentRound();

	sint32 c, y;
	for(y = 0; y < curRound; y++)
	{
		for(c = 0; c < sint32(STRENGTH_CAT_MAX); c++)
		{
			m_strengthRecords[c].Insert(0);
		}
	}
}

Strengths::Strengths(CivArchive &archive)
{
	Serialize(archive);
}

Strengths::~Strengths()
{
}

void Strengths::Serialize(CivArchive &archive)
{
	sint32 i;
	if(archive.IsStoring())
	{
		archive << m_owner;
	}
	else
	{
		archive >> m_owner;
	}

	for(i = STRENGTH_CAT_NONE + 1; i < STRENGTH_CAT_MAX; i++) {
		m_strengthRecords[i].Serialize(archive);
	}
}

sint32 Strengths::GetHistoryRound()
{
	if (!g_selected_item || !g_player)
		return 0;

	// Player zero starts each game round, even when a LAN player's turn count lags.
	if (g_network.IsActive() && g_player[PLAYER_INDEX_VANDALS])
		return g_player[PLAYER_INDEX_VANDALS]->GetCurRound();

	return NewTurnCount::GetCurrentRound();
}

sint32 Strengths::GetLastRecordedRound() const
{
	return m_strengthRecords[STRENGTH_CAT_KNOWLEDGE].Num() - 1;
}

void Strengths::SetTurnStrength(STRENGTH_CAT category, sint32 round, sint32 strength)
{
	auto &records = m_strengthRecords[category];
	const sint32 previous = records.Num() ? records.GetLast() : 0;
	while (records.Num() <= round)
		records.Insert(previous);
	records[round] = strength;
}

void Strengths::Calculate(sint32 round)
{
	for(sint32 i = STRENGTH_CAT_NONE + 1; i < STRENGTH_CAT_MAX; i++)
	{
		sint32 strength = 0;
		switch(i)
		{
			case STRENGTH_CAT_KNOWLEDGE:
				strength = g_player[m_owner]->GetKnowledgeStrength();
				break;
			case STRENGTH_CAT_MILITARY:
				strength = g_player[m_owner]->GetMilitaryStrength();
				break;
			case STRENGTH_CAT_POLLUTION:
				strength = g_player[m_owner]->GetCurrentPollution();
				break;
			case STRENGTH_CAT_TRADE:
			{
				sint32 tradeStrength = g_player[m_owner]->GetTradeStrength();
				// Read-side counterpart to MapAnalysis::BeginTurn's own
				// per-city diagnostic - logs the exact value/turn/player
				// actually recorded into the trade-power-graph history, to
				// catch a future spike at its source instead of inferring
				// it indirectly from per-city gold values.
				DPRINTF(k_DBG_AI, ("Strengths::Calculate: player %d turn %d STRENGTH_CAT_TRADE = %d\n",
				        m_owner, NewTurnCount::GetCurrentRound(), tradeStrength));
				strength = tradeStrength;
				break;
			}
			case STRENGTH_CAT_GOLD:
				strength = g_player[m_owner]->m_gold->GetIncome();
				break;
			case STRENGTH_CAT_POPULATION:
				strength = g_player[m_owner]->GetTotalPopulation();
				break;
			case STRENGTH_CAT_CITIES:
				strength = g_player[m_owner]->m_all_cities->Num();
				break;
			case STRENGTH_CAT_GEOGRAPHICAL:
				strength = g_player[m_owner]->GetLandArea();
				break;
			case STRENGTH_CAT_SPACE:
				strength = g_player[m_owner]->GetSpaceStrength();
				break;
			case STRENGTH_CAT_UNDERSEA:
				strength = g_player[m_owner]->GetUnderseaStrength();
				break;

			case STRENGTH_CAT_UNITS:
				strength = GetTotalUnitCost();
				break;
			case STRENGTH_CAT_BUILDINGS:
				strength = GetTotalBuildingCost();
				break;
			case STRENGTH_CAT_WONDERS:
				strength = GetTotalWonderCost();
				break;
			case STRENGTH_CAT_PRODUCTION:
				strength = GetTotalProduction();
				break;
			default:
				Assert(FALSE);
				break;
		}

		if (round >= 0)
			SetTurnStrength(static_cast<STRENGTH_CAT>(i), round, strength);
		else
			m_strengthRecords[i].Insert(strength);
	}
}

sint32 Strengths::GetStrength(STRENGTH_CAT category) const
{
	const auto &records = m_strengthRecords[category];
	if (records.Num() == 0)
		return 0;

	const sint32 last = records.Num() - 1;
	const sint32 round = g_network.IsActive() ? std::min(last, GetHistoryRound()) : last;
	return records[round];
}

sint32 Strengths::GetTurnStrength(STRENGTH_CAT category, sint32 turn) const
{
	if (!m_strengthRecords[category].Num()) return 0;

	if (turn < 0) turn = m_strengthRecords[category].Num() -1;

	if (turn >= m_strengthRecords[category].Num()) return 0;

	return m_strengthRecords[category][turn];
}

sint32 Strengths::GetTotalUnitCost() const
{
	sint32 i;
	sint32 c = 0;
	UnitDynamicArray *units = g_player[m_owner]->m_all_units;
	for(i = units->Num() - 1; i >= 0; i--)
	{
		c += units->Access(i).GetDBRec()->GetShieldCost();
	}
	return c;
}

sint32 Strengths::GetTotalBuildingCost() const
{
	sint32 c = 0;
	UnitDynamicArray *cities = g_player[m_owner]->m_all_cities;
	for(sint32 i = cities->Num() - 1; i >= 0; i--)
	{
		const CityData* city = cities->Get(i).GetCityData();
		for(sint32 j = g_theBuildingDB->NumRecords() - 1; j >= 0; j--)
		{
			if(city->HasBuilding(j))
			{
				c += buildingutil_Get(j, m_owner)->GetProductionCost();
			}
		}
	}
	return c;
}

sint32 Strengths::GetTotalWonderCost() const
{
	sint32 c = 0;
	for(sint32 i = g_theWonderDB->NumRecords() - 1; i >= 0; i--)
	{
		if(g_player[m_owner]->HasWonder(i))
		{
			c += wonderutil_Get(i, m_owner)->GetProductionCost();
		}
	}

	return c;
}

sint32 Strengths::GetTotalProduction() const
{
	sint32 c = 0;
	UnitDynamicArray *cities = g_player[m_owner]->m_all_cities;
	for(sint32 i = cities->Num() - 1; i >= 0; i--)
	{
		c += cities->Access(i).GetData()->GetCityData()->GetNetCityProduction();
	}

	return c;
}
