//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Feat tracking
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
// - Memory leak repaired.
// - Propagate feat accomplishments.
// - Initialized local variables. (Sep 9th 2005 Martin Gühmann)
// - Added HasFeat to check if a feat has been achieved by E 5-11-2006
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "FeatTracker.h"
#include "civarchive.h"
#include "newturncount.h"
#include "pointerlist.h"
#include "FeatRecord.h"
#include "player.h"
#include "AdvanceRecord.h"
#include "WonderTracker.h"
#include "SlicEngine.h"
#include "SlicObject.h"
#include "BuildingRecord.h"
#include "UnitDynArr.h"
#include "citydata.h"
#include "citywindow.h"
#include "DomesticManagementDialog.h"
#include "SelItem.h"

#include "Events.h"
#include "GameEventUser.h"
#include "GameEventManager.h"
#include "EventTracker.h"
#include "Score.h"

#include "net_info.h"
#include "network.h"

FeatTracker *g_featTracker = NULL;

//----------------------------------------------------------------------------
//
// Name       : Feat::Feat
//
// Description: Constructor for an accomplished feat
//
// Parameters : type            : feat identifier
//              player          : player that accomplished the feat
//              round           : the round in which the feat was accomplished
//
// Globals    : NewTurnCount    : the current round (when not provided)
//
// Returns    : -
//
// Remark(s)  : The special round value USE_CURRENT_ROUND may be used to
//              indicate that the feat has been accomplished right now.
//
//----------------------------------------------------------------------------
Feat::Feat(sint32 type, sint32 player, sint32 round)
:	m_type		(type),
	m_player	(player)
{
	m_round = (USE_CURRENT_ROUND == round)
	          ? NewTurnCount::GetCurrentRound()
	          : round;
}

Feat::Feat(CivArchive &archive)
{
	Serialize(archive);
}

Feat::~Feat()
{
}

void Feat::Serialize(CivArchive &archive)
{
	if(archive.IsStoring())
	{
		archive.StoreChunk((uint8*)this, ((uint8 *)&m_round) + sizeof(m_round));
	}
	else
	{
		archive.LoadChunk((uint8*)this, ((uint8 *)&m_round) + sizeof(m_round));
	}
}

FeatTracker::FeatTracker()
{
	m_activeList = new PointerList<Feat>;
	sint32 i;
	for(i = FEAT_EFFECT_NONE + 1; i < FEAT_EFFECT_MAX; i++)
	{
		m_effectList[i] = NULL;
	}

	m_achieved = new bool[g_theFeatDB->NumRecords()];
	memset(m_achieved, 0, sizeof(bool) * g_theFeatDB->NumRecords());

	m_buildingFeat = new bool[g_theBuildingDB->NumRecords()];
	memset(m_buildingFeat, 0, sizeof(bool) * g_theBuildingDB->NumRecords());

	FindBuildingFeats();
}

FeatTracker::FeatTracker(CivArchive &archive)
{
	m_activeList = new PointerList<Feat>;

	for(sint32 i = FEAT_EFFECT_NONE + 1; i < FEAT_EFFECT_MAX; i++)
	{
		m_effectList[i] = NULL;
	}

	Serialize(archive);
}

FeatTracker::~FeatTracker()
{
	m_activeList->DeleteAll();
	delete m_activeList;

	for(sint32 i = 0; i < FEAT_EFFECT_MAX; i++)
	{
		if(m_effectList[i])
		{
			delete m_effectList[i];
			m_effectList[i] = NULL;
		}
	}

	if(m_achieved)
	{
		delete [] m_achieved;
		m_achieved = NULL;
	}

	if(m_buildingFeat)
	{
		delete [] m_buildingFeat;
		m_buildingFeat = NULL;
	}
}

void FeatTracker::Serialize(CivArchive & archive)
{
	sint32 count;

	if(archive.IsStoring())
	{
		count = m_activeList->GetCount();
		archive << count;

		PointerList<Feat>::Walker walk(m_activeList);
		while(walk.IsValid()) {
			walk.GetObj()->Serialize(archive);
			walk.Next();
		}

		count = g_theFeatDB->NumRecords();
		archive << count;
		archive.Store((uint8*)m_achieved, count * sizeof(bool));

		count = g_theBuildingDB->NumRecords();
		archive << count;
		archive.Store((uint8*)m_buildingFeat, count * sizeof(bool));

	}
	else
	{
		archive >> count;
		sint32 i;
		for(i = 0; i < count; i++)
		{
			Feat *feat = new Feat(archive);
			m_activeList->AddTail(feat);
		}

		archive >> count;
		m_achieved = new bool[count];
		archive.Load((uint8*)m_achieved, count * sizeof(bool));

		if(count != g_theFeatDB->NumRecords())
		{
			delete [] m_achieved;
			m_achieved = new bool[g_theFeatDB->NumRecords()];
			memset(m_achieved, 0, g_theFeatDB->NumRecords() * sizeof(bool));
		}

		archive >> count;
		m_buildingFeat = new bool[count];
		archive.Load((uint8*)m_buildingFeat, count * sizeof(bool));

		if(count != g_theBuildingDB->NumRecords())
		{
			delete [] m_buildingFeat;
			m_buildingFeat = new bool[g_theBuildingDB->NumRecords()];
			memset(m_buildingFeat, 0, g_theBuildingDB->NumRecords() * sizeof(bool));
		}

		PointerList<Feat>::Walker walk(m_activeList);
		while(walk.IsValid())
		{
			Feat *feat = walk.GetObj();
			AddFeatToEffectLists(feat);
			walk.Next();
		}

		FindBuildingFeats();
	}
}

#define CHECK_FEAT_LIST(func, eff) \
if(rec->func()) { \
    if(!m_effectList[eff]) {\
        m_effectList[eff] = new PointerList<Feat>;\
    }\
    m_effectList[eff]->AddTail(feat);\
}

void FeatTracker::AddFeatToEffectLists(Feat *feat)
{
	const FeatRecord *rec = g_theFeatDB->Get(feat->GetType());

	CHECK_FEAT_LIST(HasEffectBoatMovement,              FEAT_EFFECT_BOAT_MOVEMENT);
	CHECK_FEAT_LIST(HasEffectCityDefenseBonus,          FEAT_EFFECT_CITY_DEFENSE_BONUS);
	CHECK_FEAT_LIST(HasEffectReduceCityWalls,           FEAT_EFFECT_REDUCE_CITY_WALLS);
	CHECK_FEAT_LIST(HasEffectIncreaseCityVision,        FEAT_EFFECT_INCREASE_CITY_VISION);
	CHECK_FEAT_LIST(HasEffectIncreaseProduction,        FEAT_EFFECT_INCREASE_PRODUCTION);
	CHECK_FEAT_LIST(HasEffectIncreaseCommerce,          FEAT_EFFECT_INCREASE_COMMERCE);
	CHECK_FEAT_LIST(HasEffectIncreaseHappiness,         FEAT_EFFECT_INCREASE_HAPPINESS);
	CHECK_FEAT_LIST(HasEffectEliminateDistancePenalty,  FEAT_EFFECT_ELIMINATE_DISTANCE_PENALTY);
	CHECK_FEAT_LIST(HasEffectIncreaseBoatVision,        FEAT_EFFECT_INCREASE_BOAT_VISION);
	CHECK_FEAT_LIST(HasEffectIncreaseScience,           FEAT_EFFECT_INCREASE_SCIENCE);
	CHECK_FEAT_LIST(GetEffectGiveMaps,                  FEAT_EFFECT_GIVE_MAPS);
	CHECK_FEAT_LIST(HasEffectIncreaseHitPoints,         FEAT_EFFECT_INCREASE_HIT_POINTS);
	CHECK_FEAT_LIST(HasEffectScriptedTurn,              FEAT_EFFECT_SCRIPTED_TURN);
	CHECK_FEAT_LIST(HasEffectScriptedCity,              FEAT_EFFECT_SCRIPTED_CITY);
}

#define REMOVE_FROM_FEAT_LIST(func, eff) \
    if(m_effectList[eff] && rec->func()) {\
        PointerList<Feat>::PointerListNode *node = m_effectList[eff]->Find(feat);\
        if(node) {\
            m_effectList[eff]->Remove(node); \
        }\
    }

void FeatTracker::RemoveFeatFromEffectLists(Feat *feat)
{
	const FeatRecord *rec = g_theFeatDB->Get(feat->GetType());

	REMOVE_FROM_FEAT_LIST(HasEffectBoatMovement,                FEAT_EFFECT_BOAT_MOVEMENT);
	REMOVE_FROM_FEAT_LIST(HasEffectCityDefenseBonus,            FEAT_EFFECT_CITY_DEFENSE_BONUS);
	REMOVE_FROM_FEAT_LIST(HasEffectReduceCityWalls,             FEAT_EFFECT_REDUCE_CITY_WALLS);
	REMOVE_FROM_FEAT_LIST(HasEffectIncreaseCityVision,          FEAT_EFFECT_INCREASE_CITY_VISION);
	REMOVE_FROM_FEAT_LIST(HasEffectIncreaseProduction,          FEAT_EFFECT_INCREASE_PRODUCTION);
	REMOVE_FROM_FEAT_LIST(HasEffectIncreaseCommerce,            FEAT_EFFECT_INCREASE_COMMERCE);
	REMOVE_FROM_FEAT_LIST(HasEffectIncreaseHappiness,           FEAT_EFFECT_INCREASE_HAPPINESS);
	REMOVE_FROM_FEAT_LIST(HasEffectEliminateDistancePenalty,    FEAT_EFFECT_ELIMINATE_DISTANCE_PENALTY);
	REMOVE_FROM_FEAT_LIST(HasEffectIncreaseBoatVision,          FEAT_EFFECT_INCREASE_BOAT_VISION);
	REMOVE_FROM_FEAT_LIST(HasEffectIncreaseScience,             FEAT_EFFECT_INCREASE_SCIENCE);
	REMOVE_FROM_FEAT_LIST(GetEffectGiveMaps,                    FEAT_EFFECT_GIVE_MAPS);
	REMOVE_FROM_FEAT_LIST(HasEffectIncreaseHitPoints,           FEAT_EFFECT_INCREASE_HIT_POINTS);
	REMOVE_FROM_FEAT_LIST(HasEffectScriptedTurn,                FEAT_EFFECT_SCRIPTED_TURN);
	REMOVE_FROM_FEAT_LIST(HasEffectScriptedCity,                FEAT_EFFECT_SCRIPTED_CITY);
}

bool FeatTracker::IsFeatExcluded(const FeatRecord *rec, sint32 type, sint32 player) const
{
	if(rec->GetNumExcludeAdvance() > 0)
	{
		for(sint32 a = 0; a < rec->GetNumExcludeAdvance(); a++)
		{
			for(sint32 p = 0; p < k_MAX_PLAYERS; p++)
			{
				if(g_player[p] && g_player[p]->HasAdvance(rec->GetExcludeAdvanceIndex(a)))
				{
					return true;
				}
			}
		}
	}

	if(rec->GetNumExcludeWonder() > 0)
	{
		for(sint32 w = 0; w < rec->GetNumExcludeWonder(); w++)
		{
			if(g_theWonderTracker->HasWonderBeenBuilt(rec->GetExcludeWonderIndex(w)))
				return true;
		}
	}

	if(rec->GetNumExcludeFeat() > 0)
	{
		for(sint32 f = 0; f < rec->GetNumExcludeFeat(); f++)
		{
			if(m_achieved[rec->GetExcludeFeatIndex(f)])
				return true;
		}
	}

	const MBCHAR *slicFunc;
	if(rec->GetExcludeFunction(slicFunc))
	{
		if(g_slicEngine->CallExcludeFunc(slicFunc, type, player))
			return true;
	}

	return false;
}

//----------------------------------------------------------------------------
//
// Name       : FeatTracker::AddFeat
//
// Description: Add an accomplished feat to the records
//
// Parameters : type            : feat identifier
//              player          : player that accomplished the feat
//              round           : the round in which the feat was accomplished
//
// Globals    : g_theFeatDB     : database of feat descriptions
//              TODO: add more globals
//
// Returns    : -
//
// Remark(s)  : The special round value USE_CURRENT_ROUND may be used to
//              indicate that the feat has been accomplished right now.
//
//----------------------------------------------------------------------------
void FeatTracker::AddFeat(sint32 type, sint32 player, sint32 round)
{
	// Clients record the host's result, including its round. Local events
	// may run at a different point in the turn sequence.
	if (g_network.IsClient() && round == USE_CURRENT_ROUND)
		return;

	if (type < 0 || type >= g_theFeatDB->NumRecords() ||
	    player < 0 || player >= k_MAX_PLAYERS || !g_player[player] ||
	    m_achieved[type])
		return;

	const FeatRecord *rec = g_theFeatDB->Get(type);
	if (!g_network.IsClient() && IsFeatExcluded(rec, type, player))
		return;

	m_achieved[type] = true;

	Feat * theFeat = new Feat(type, player, round);
	m_activeList->AddTail(theFeat);

	AddFeatToEffectLists(theFeat);
	RefreshPlayerCities(player);

	if (g_network.IsHost())
	{
		// Clients no longer predict feats, including the blocked owner.
		g_network.QueuePacketToAll(new NetInfo(NET_INFO_CODE_ACCOMPLISHED_FEAT,
		                                      type, player, theFeat->GetRound()), true);
	}

	const MBCHAR *slicMessage = nullptr;
	SlicObject *so;
	if(rec->GetSlicMessage(slicMessage))
	{
		so = new SlicObject((char *)slicMessage);
	}
	else
	{
		so = new SlicObject("MGenericFeatAccomplished");
	}

	so->AddPlayer(player);
	so->AddRecipient(player);
	so->AddInt(type);
	g_slicEngine->Execute(so);

	g_player[player]->m_score->AddFeat();

	g_eventTracker->AddEvent(EVENT_TYPE_FEAT, player, theFeat->GetRound(), type);

	sint32 hpBonus;
	if(rec->GetEffectIncreaseHitPoints(hpBonus))
	{
		if(hpBonus > 0)
		{
			g_player[player]->AddFeatHPBonus(hpBonus);
		}
	}
}

void FeatTracker::AddFeat(const MBCHAR *name, sint32 player)
{
	sint32 featIndex;
	if(!g_theFeatDB->GetNamedItem(name, featIndex))
	{
		bool unknown_feat = false;
		Assert(unknown_feat);
		return;
	}

	g_gevManager->AddEvent(GEV_INSERT_Tail, GEV_AccomplishFeat,
						   GEA_Int, featIndex,
						   GEA_Player, player,
						   GEA_End);
}

sint32 FeatTracker::GetEffect(FEAT_EFFECT effect, sint32 player, bool getTotal)
{
	if(!m_effectList[effect])
		return 0;

	sint32 result = 0;
	sint32 sub = 0;
	PointerList<Feat>::Walker walk(m_effectList[effect]);
	while(walk.IsValid())
	{
		if(walk.GetObj()->GetPlayer() == player)
		{
			const FeatRecord *rec = g_theFeatDB->Get(walk.GetObj()->GetType());
			switch(effect)
			{
				case FEAT_EFFECT_BOAT_MOVEMENT:               rec->GetEffectBoatMovement(sub);break;
				case FEAT_EFFECT_CITY_DEFENSE_BONUS:          rec->GetEffectCityDefenseBonus(sub);break;
				case FEAT_EFFECT_REDUCE_CITY_WALLS:           rec->GetEffectReduceCityWalls(sub);break;
				case FEAT_EFFECT_INCREASE_CITY_VISION:        rec->GetEffectIncreaseCityVision(sub);break;
				case FEAT_EFFECT_INCREASE_PRODUCTION:         rec->GetEffectIncreaseProduction(sub);break;
				case FEAT_EFFECT_INCREASE_COMMERCE:           rec->GetEffectIncreaseCommerce(sub);break;
				case FEAT_EFFECT_INCREASE_HAPPINESS:          rec->GetEffectIncreaseHappiness(sub);break;
				case FEAT_EFFECT_ELIMINATE_DISTANCE_PENALTY:  rec->GetEffectEliminateDistancePenalty(sub);break;
				case FEAT_EFFECT_INCREASE_BOAT_VISION:        rec->GetEffectIncreaseBoatVision(sub);break;
				case FEAT_EFFECT_INCREASE_SCIENCE:            rec->GetEffectIncreaseScience(sub);break;

				case FEAT_EFFECT_INCREASE_HIT_POINTS:         rec->GetEffectIncreaseHitPoints(sub);break;
				//increase food
				//increase citylimit
				//increasepopulation
				//increase armysize
				//increase land move
				//increase land vision - C4ISR
				//increase airmove
				//increase attack for unit?
				//increase defense for unit?
				//increase move for unit?
				//increase vision for unit?
				//add other civ4 like promotions - but unit wide

				default:
					Assert(FALSE);
					break;
			}

			if(getTotal)
				result += sub;
			else
				result = std::max(sub, result);
		}

		walk.Next();
	}

	return result;
}

sint32 FeatTracker::GetAdditiveEffect(FEAT_EFFECT effect, sint32 player)
{
	return GetEffect(effect, player, true);
}

sint32 FeatTracker::GetMaxEffect(FEAT_EFFECT effect, sint32 player)
{
	return GetEffect(effect, player, false);
}

// Refresh derived city values only after the complete effect list has changed.
// This is deliberately independent of feat names and effect flags: modded feats
// using city effects receive the same refresh, without a second allow-list.
// ProcessAllResources projects yields; it does not grant production, gold,
// science, population or another turn. Unit movement and HP keep their rules.
void FeatTracker::RefreshPlayerCities(sint32 player)
{
	if(player < 0 || player >= k_MAX_PLAYERS || !g_player[player]) return;

	UnitDynamicArray *cities = g_player[player]->m_all_cities;
	for(sint32 i = 0; i < cities->Num(); i++)
	{
		Unit city = cities->Access(i);
		city.CD()->ProcessAllResources();
		city.CD()->UpdateSprite();
		CityWindow::NotifyResourceChange(city);
	}

	// Refresh an already open empire summary as well as the city model.
	if(g_selected_item && g_selected_item->GetVisiblePlayer() == player)
		DomesticManagementDialog::NotifyResourceChange();
}

void FeatTracker::BeginTurn(sint32 player)
{
	bool effectsChanged = false;
	PointerList<Feat>::Walker walk(m_activeList);
	while(walk.IsValid())
	{
		Feat *feat = walk.GetObj();
		if(feat->GetPlayer() == player)
		{
			const FeatRecord *rec = g_theFeatDB->Get(feat->GetType());
			if(rec->GetDuration() + feat->GetRound() <= NewTurnCount::GetCurrentRound())
			{
				walk.Remove();
				RemoveFeatFromEffectLists(feat);
				effectsChanged = true;
				delete feat;
				continue;
			}
		}

		walk.Next();
	}

	// Expiring several feats in one turn needs one refresh with all removed.
	if(effectsChanged) RefreshPlayerCities(player);
}

void FeatTracker::FindBuildingFeats()
{
	for(sint32 f = 0; f < g_theFeatDB->NumRecords(); f++)
	{
		const FeatRecord *rec = g_theFeatDB->Get(f);
		const FeatRecord::BuildingFeat *bf;
		if(rec->GetBuilding(bf))
		{
			m_buildingFeat[bf->GetBuildingIndex()] = true;
		}
	}
}

void FeatTracker::CheckBuildingFeat(Unit &city, sint32 building)
{
	if(!m_buildingFeat[building]) return;

	for(sint32 f = 0; f < g_theFeatDB->NumRecords(); f++)
	{
		const FeatRecord *rec = g_theFeatDB->Get(f);
		const FeatRecord::BuildingFeat *bf;

		if(rec->GetBuilding(bf))
		{
			if(bf->GetBuildingIndex() == building)
			{
				sint32 numCities = 0;
				for(sint32 c = 0; c < g_player[city.GetOwner()]->m_all_cities->Num(); c++)
				{
					Unit aCity = g_player[city.GetOwner()]->m_all_cities->Access(c);
					if(aCity.CD()->HasBuilding(building))
						numCities++;
				}

				sint32 num = 0;
				sint32 percent = 0;

				if(bf->GetNum(num))
				{
					if(numCities >= num)
					{
						g_gevManager->AddEvent(GEV_INSERT_Tail, GEV_AccomplishFeat,
											   GEA_Int, f,
											   GEA_Player, city.GetOwner(),
											   GEA_End);
					}
				}
				else if(bf->GetPercentCities(percent))
				{
					sint32 havePercent = (numCities * 100) / g_player[city.GetOwner()]->m_all_cities->Num();
					if(havePercent >= percent)
					{
						g_gevManager->AddEvent(GEV_INSERT_Tail, GEV_AccomplishFeat,
											   GEA_Int, f,
											   GEA_Player, city.GetOwner(),
											   GEA_End);
					}
				}
			}
		}
	}
}

void FeatTracker::CheckConquerFeat(sint32 defeated, sint32 defeatedByWhom)
{
	sint32 featIndex;
	if(g_theFeatDB->GetNamedItem("FEAT_CONQUERED_BY_FORCE", featIndex))
	{
		sint32 minCityCount = 0;
		if(g_theFeatDB->Get(featIndex)->GetMinimumSizeOfCiv(minCityCount))
		{
			if (g_player[defeated]->GetMaxCityCount() >= minCityCount)
			{
				g_gevManager->AddEvent(GEV_INSERT_Tail, GEV_AccomplishFeat,
									   GEA_Int, featIndex,
									   GEA_Player, defeatedByWhom,
									   GEA_End);
			}
		}
	}
	else
	{
		bool unknown_feat = false;
		Assert(unknown_feat);
		return;
	}
}

//EMOD added to check if a player achieved a feat 5-11-2006
bool FeatTracker::HasFeat(sint32 type) const
{
//
//	const FeatRecord *rec = g_theFeatDB->Get(type);
//	Assert(rec);
//	if(!rec) return;

	return m_achieved[type];
}

//EMOD added to check if a player achieved a feat 5-11-2006
bool FeatTracker::PlayerHasFeat(sint32 type, sint32 player) const
{
	PointerList<Feat>::Walker walk(m_activeList);
	while(walk.IsValid())
	{
		Feat *feat = walk.GetObj();
		if(feat->GetPlayer() != player)
		{
			return false;
		}

		if(feat->GetType() != type )
		{
			return false;
		}
	}

	return true;
}

//----------------------------------------------------------------------------
//
// Name       : AccomplishFeat::GEVHookCallback
//
// Description: Handler for GEV_AccomplishFeat events.
//
// Parameters : gameEventType   : should be GEV_AccomplishFeat
//              args            : list of arguments
//
// Globals    : -
//
// Returns    : GEV_HD_Continue always
//
// Remark(s)  : The arguments must contain the identifier of the accomplished
//              feat and the player that accomplished it.
//
//----------------------------------------------------------------------------
STDEHANDLER(AccomplishFeat)
{

	sint32 player, featIndex;
	if(!args->GetInt(0, featIndex)) return GEV_HD_Continue;
	if(!args->GetPlayer(0, player)) return GEV_HD_Continue;

	g_featTracker->AddFeat(featIndex, player);

	return GEV_HD_Continue;
}

STDEHANDLER(FeatBeginTurn)
{
	sint32 player;
	if(!args->GetPlayer(0, player)) return GEV_HD_Continue;

	g_featTracker->BeginTurn(player);
	return GEV_HD_Continue;
}

STDEHANDLER(FeatBuildingBuilt)
{
	Unit city;
	sint32 building;

	if(!args->GetInt(0, building)) return GEV_HD_Continue;
	if(!args->GetCity(0, city)) return GEV_HD_Continue;

	g_featTracker->CheckBuildingFeat(city, building);
	return GEV_HD_Continue;
}

void FeatTracker::InitializeEvents()
{
	g_gevManager->AddCallback(GEV_AccomplishFeat, GEV_PRI_Primary, &s_AccomplishFeat);

	g_gevManager->AddCallback(GEV_BeginTurn, GEV_PRI_Post, &s_FeatBeginTurn);
	g_gevManager->AddCallback(GEV_CreateBuilding, GEV_PRI_Post, &s_FeatBuildingBuilt);
}

void FeatTracker::CleanupEvents()
{
}
