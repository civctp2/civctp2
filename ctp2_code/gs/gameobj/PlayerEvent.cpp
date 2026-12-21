//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Player event handling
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
// _BFR_
// - Force CD checking when set (build final release).
//
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - Moved the autosave file generation to just before the StartMovePhase
//   event, to prevent losing the advance that just was completed.
// - Corrected GrantAdvanceEvent input handling.
// - Corrected memory leaks and invalid arguments for Gaia Controller messages.
// - Corrected recipients for Gaia Controller messages.
// - Propagate PW each turn update
// - Fixed PBEM BeginTurn event execution. (27-Oct-2007 Martin Gühmann)
// - An autosave is now created even if the visible player is a robot. (26-Jab-2008 Martin Gühmann)
// - Separated the Settle event from the Settle in City event. (19-Feb-2008 Martin Gühmann)
// - Added stuff for unit and city gold support. (22-Jul-2009 Maq)
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "PlayerEvent.h"
#include "Events.h"
#include "player.h"
#include "GameEventUser.h"
#include "Wormhole.h"
#include "PlayHap.h"
#include "UnitDynArr.h"
#include "Gold.h"
#include "Readiness.h"
#include "UnitPool.h"
#include "World.h"
#include "SlicEngine.h"
#include "SlicObject.h"
#include "SlicSegment.h"
#include "UnitData.h"
#include "Army.h"
#include "EndGame.h"
#include "TurnCnt.h"
#include "Score.h"

#include "profileDB.h"
#include "civapp.h"
#include "SelItem.h"

#include "controlpanelwindow.h"
#include "c3ui.h"
#include "sciencewin.h"
#include "network.h"
#include "net_info.h"
#include "net_strengths.h"
#include "unitutil.h"
#include "TerrImprove.h"
#include "ArmyData.h"
#include "ctpai.h"
#include "MainControlPanel.h"
#include "AICause.h"
#include "soundmanager.h"
#include "gamesounds.h"
#include "GSLogs.h"
#include "TradeRouteData.h"
#include "Diplomat.h"
#include "net_action.h"
#include "gaiacontroller.h"
#include "director.h"

#include "ctp2_Window.h"

// Propagate PW each turn update
#include "MaterialPool.h"
#include "newturncount.h"               // NewTurnCount::GetStopPlayer
#include "Replay.h"

extern TurnCount *g_turn;
extern CivApp *g_civApp;
extern ControlPanelWindow    *g_controlPanel;
extern C3UI                  *g_c3ui;

extern sint32 g_noai_stop_player;

STDEHANDLER(ContactMadeEvent)
{
	GameEventArgument *firstPlayerArg  = args->GetArg(GEA_Player, 0);
	GameEventArgument *secondPlayerArg = args->GetArg(GEA_Player, 1);

	sint32 p1, p2;

	if(!firstPlayerArg || !(firstPlayerArg->GetPlayer(p1)))
		return GEV_HD_Continue;

	if(!secondPlayerArg || !(secondPlayerArg->GetPlayer(p2)))
		return GEV_HD_Continue;

	g_player[p1]->ContactMade(p2);
	return GEV_HD_Continue;
}

STDEHANDLER(WormholeEvent)
{
	sint32 player;
	if(!args->GetPlayer(0, player))
		return GEV_HD_Continue;

	if(g_wormhole)
		g_wormhole->BeginTurn(player);
	return GEV_HD_Continue;
}

STDEHANDLER(PatienceEvent)
{
	sint32 player;
	if(!args->GetPlayer(0, player))
		return GEV_HD_Continue;

	return GEV_HD_Continue;
}

STDEHANDLER(PeaceMovementEvent)
{
	sint32 player;
	if(!args->GetPlayer(0, player))
		return GEV_HD_Continue;

	Player *p = g_player[player];

	g_player[player]->m_global_happiness->CalcPeaceMovement(g_player[player],
	                                                        *g_player[player]->m_all_armies,
	                                                        *g_player[player]->m_all_cities);


	if(p->m_assasinationTimer > 0) {
		p->m_assasinationTimer--;
		if(p->m_assasinationTimer <= 0)
			p->m_assasinationModifier = 0;
	}

	return GEV_HD_Continue;
}

STDEHANDLER(PollutionTurnEvent)
{
	sint32 player;
	if(!args->GetPlayer(0, player))
		return GEV_HD_Continue;

	g_player[player]->BeginTurnPollution();
	return GEV_HD_Continue;
}

STDEHANDLER(BeginTurnAllCitiesEvent)
{
	sint32 player;

	if(!args->GetPlayer(0, player))
		return GEV_HD_Continue;

	Player *p = g_player[player];

	p->m_pop_science = 0;

	p->m_gold->SetSavings();

	p->m_readiness->BeginTurn(p->m_government_type);

	if(p->m_capitol && g_theUnitPool->IsValid(p->m_capitol->m_id)) {
		MapPoint pos;
		p->m_capitol->GetPos(pos);
		g_theWorld->FindCityDistances(p->m_owner, pos);
	}

	g_player[player]->m_virtualGoldSpent = 0;

	if(g_player[player]->GetGaiaController()->CanStartCountdown()) {
		SlicSegment *       seg  = g_slicEngine->GetSegment("GCReadyToActivateUs");
		if (seg && !seg->TestLastShown(player, 10000))
		{
			SlicObject *    so   = new SlicObject("GCReadyToActivateUs");
			so->AddPlayer(player);
			so->AddRecipient(player);
			g_slicEngine->Execute(so);

			so = new SlicObject("GCReadyToActivateThem");
			so->AddPlayer(player);
			so->AddAllRecipientsBut(player);
			g_slicEngine->Execute(so);
		}
	}

	return GEV_HD_Continue;
}

STDEHANDLER(BeginTurnProductionEvent)
{
	sint32 player;
	if(!args->GetPlayer(0, player))
		return GEV_HD_Continue;

	g_player[player]->BeginTurnProduction();
	return GEV_HD_Continue;
}

STDEHANDLER(BeginTurnSupportEvent)
{
	sint32 player;
	if(!args->GetPlayer(0, player))
		return GEV_HD_Continue;

	Player *p = g_player[player];

	p->BeginTurnWonders();
	p->BeginTurnCommodityMarket();
	p->BeginTurnUnitSupportGold();
	p->BeginTurnScience();

	return GEV_HD_Continue;
}

STDEHANDLER(BeginTurnImprovementsEvent)
{
	sint32 player;
	if(!args->GetPlayer(0, player))
		return GEV_HD_Continue;

	g_player[player]->BeginTurnImprovements();
	return GEV_HD_Continue;
}

STDEHANDLER(BeginTurnAgreementsEvent)
{
	sint32 player;
	if(!args->GetPlayer(0, player))
		return GEV_HD_Continue;

	g_player[player]->BeginTurnAgreements();
	return GEV_HD_Continue;
}

STDEHANDLER(ResetAllMovementEvent)
{
	sint32 player;
	if(!args->GetPlayer(0, player))
		return GEV_HD_Continue;

	g_player[player]->ResetAllMovement();

	g_player[player]->m_oversea_lost_unit_count = 0;
	g_player[player]->m_home_lost_unit_count = 0;

	return GEV_HD_Continue;
}

STDEHANDLER(AttemptRevoltEvent)
{
	sint32 player;
	if(!args->GetPlayer(0, player))
		return GEV_HD_Continue;

	g_player[player]->AttemptRevolt();
	return GEV_HD_Continue;
}

STDEHANDLER(BeginTurnEndGameEvent)
{
	return GEV_HD_Continue;
}

STDEHANDLER(BeginTurnGovernmentEvent)
{
	sint32 player;
	if(!args->GetPlayer(0, player))
		return GEV_HD_Continue;

	Player *p = g_player[player];
	Assert(p != NULL);
	if((p != NULL) && p->m_change_government_turn == p->GetCurRound()) {
		p->ActuallySetGovernment(p->m_set_government_type);
		p->m_changed_government_this_turn = TRUE;
	} else {
		p->m_changed_government_this_turn = FALSE;
	}

	g_slicEngine->RunPlayerTriggers(player);

	return GEV_HD_Continue;
}

STDEHANDLER(FinishBeginTurnEvent)
{
	sint32 player;
	if(!args->GetPlayer(0, player))
		return GEV_HD_Continue;

	Player *p = g_player[player];

	bool atPeace = true;

	for(sint32 i = 1; i < k_MAX_PLAYERS; i++)
	{
		if(p->m_contactedPlayers & (1 << i) && g_player[i])
		{
			if(p->m_diplomatic_state[i] == DIPLOMATIC_STATE_WAR)
			{
				atPeace = false;
				break;
			}
		}
	}

	if(atPeace)
	{
		p->m_score->AddYearAtPeace();
	}

	if (!p->m_isDead)
	{
		// Something is missing here
	}

	DPRINTF(k_DBG_GAMESTATE, ("It's player %d's turn - year %d.\n", p->m_owner, p->GetCurRound()));
	DPRINTF(k_DBG_GAMESTATE, ("Gold: %d\n", p->m_gold->GetLevel()));
	DPRINTF(k_DBG_GAMESTATE, ("Public Works: %d\n", p->m_materialPool->GetMaterials()));

	if (g_network.IsHost())
	{
		p->m_strengths->Calculate(Strengths::GetHistoryRound());
		g_network.QueuePacketToAll(new NetStrengths(p->m_owner));
	}
	else if (!g_network.IsActive())
	{
		p->m_strengths->Calculate();
	}

	// Once a round, at the turn of the player playing (or watching)
	if (p->m_owner == NewTurnCount::GetStopPlayer())
	{
		replay_RecordRound(p->GetCurRound());
	}

	if ( p->m_owner == g_selected_item->GetVisiblePlayer() )
	{
		g_c3ui->AddAction( new SW_UpdateAction );
	}

	if(g_network.IsHost())
	{
		g_network.Block(p->m_owner);
		g_network.QueuePacketToAll(new NetInfo(NET_INFO_CODE_GOLD,
		                                       p->m_owner, p->m_gold->GetLevel()));
		// propagate PW each turn update
		g_network.QueuePacketToAll(new NetInfo(NET_INFO_CODE_MATERIALS,
		                                       p->m_owner, p->m_materialPool->GetMaterials()));
		g_network.Unblock(p->m_owner);
	}

	if((p->IsHuman() ||
	    p->IsNetwork() && g_network.IsLocalPlayer(p->m_owner)) &&
	    p->m_owner == g_selected_item->GetVisiblePlayer() &&
	    g_theProfileDB->IsAutoSelectFirstUnit())
	{
		if(g_selected_item->GetState() == SELECT_TYPE_NONE)
		{
			g_selected_item->NextUnmovedUnit(TRUE);
		}
		else if(g_selected_item->GetState() != SELECT_TYPE_LOCAL_ARMY)
		{
			g_selected_item->MaybeAutoEndTurn(TRUE);
		}
	}

	if(g_network.IsHost())
	{
		g_network.SyncRand();
		g_network.Enqueue(new NetInfo(NET_INFO_CODE_TURN_SYNC));
	}

	if(!g_network.IsClient())
	{
		g_gevManager->AddEvent(GEV_INSERT_Tail, GEV_FinishBuildPhase,
		                       GEA_Player, player,
		                       GEA_End);
	}

	return GEV_HD_Continue;
}

STDEHANDLER(CreateUnitEvent)
{
	MapPoint    pos;
	sint32      utype;
	sint32      cause;
	Unit        homeCity;
	sint32      pl;

	if(!args->GetPos(0, pos)) return GEV_HD_Continue;
	args->GetCity(0, homeCity);
	if(!args->GetInt(0, utype)) return GEV_HD_Continue;
	if(!args->GetInt(1, cause)) return GEV_HD_Continue;
	if(!args->GetPlayer(0, pl)) return GEV_HD_Continue;

	Assert(g_player[pl]);
	if(!g_player[pl])
		return GEV_HD_Continue;

	Unit u = g_player[pl]->CreateUnit(utype, pos, homeCity, false, (CAUSE_NEW_ARMY)cause);
	if(u.m_id == 0) {
		return GEV_HD_Stop;
	}

	args->Add(new GameEventArgument(GEA_Unit, u));
	return GEV_HD_Continue;
}

STDEHANDLER(SettleEvent)
{
	Army a;
	if(!args->GetArmy(0, a)) return GEV_HD_Continue;

	if(g_player[a.GetOwner()])
	{
		if(g_player[a.GetOwner()]->Settle(a))
		{
			args->Add(new GameEventArgument(GEA_Int, 1));
		}
	}

	return GEV_HD_Continue;
}

STDEHANDLER(SettleInCityEvent)
{
	Army a;
	if(!args->GetArmy(0, a)) return GEV_HD_Continue;

	if(g_player[a.GetOwner()])
	{
		if(g_player[a.GetOwner()]->SettleInCity(a))
		{
			args->Add(new GameEventArgument(GEA_Int, 1));
		}
	}

	return GEV_HD_Continue;
}

STDEHANDLER(CreateCityEvent)
{
	MapPoint pos;
	sint32 player;
	sint32 cause;
	sint32 unitType;

	if(!args->GetPlayer(0, player)) return GEV_HD_Continue;
	if(!args->GetPos(0, pos)) return GEV_HD_Continue;
	if(!args->GetInt(0, cause)) return GEV_HD_Continue;
	if(!args->GetInt(1, unitType)) return GEV_HD_Continue;

	if(g_player[player])
	{
		// Unlike UnitData::Settle(), Player::CreateCity only rejects a tile
		// that already has a city on it or directly adjacent to it
		// (World::IsNextToCity) - it has no notion of a city's wider
		// collection radius. A regular settler is screened by Settle()'s own
		// GetCityOwner() check first, but a goody-hut city is created
		// straight from here, so without this check it could appear right
		// inside - or, since the new city's own radius would then directly
		// touch the existing one with no gap, right next to - another
		// city's collection border.
		if(cause == CAUSE_NEW_CITY_GOODY_HUT)
		{
			bool tooClose = g_theWorld->GetCell(pos)->GetCityOwner().IsValid();

			static const WORLD_DIRECTION k_neighborDirs[8] =
			{
				NORTH, NORTHEAST, EAST, SOUTHEAST,
				SOUTH, SOUTHWEST, WEST, NORTHWEST
			};
			for(sint32 d = 0; !tooClose && d < 8; d++)
			{
				MapPoint n;
				if(pos.GetNeighborPosition(k_neighborDirs[d], n) &&
				   g_theWorld->GetCell(n)->GetCityOwner().IsValid())
				{
					tooClose = true;
				}
			}

			if(tooClose)
			{
				SlicObject *so = new SlicObject("93BesetByNothing");
				so->AddRecipient(player);
				g_slicEngine->Execute(so);
				return GEV_HD_Continue;
			}
		}

		sint32 cityType = unitutil_GetCityTypeFor(pos);
		Unit city = g_player[player]->CreateCity(cityType, pos, (CAUSE_NEW_CITY)cause, NULL, unitType);
		if(city.IsValid())
		{
			args->Add(new GameEventArgument(GEA_City, city));

			if(cause == CAUSE_NEW_CITY_GOODY_HUT)
			{
				SlicObject *so = new SlicObject("80RuinBecomesCity");
				so->AddRecipient(player);
				so->AddCity(city);
				g_slicEngine->Execute(so);
				DPRINTF(k_DBG_GAMESTATE, ("You get a city!\n"));

				if (g_soundManager)
				{
					sint32 visiblePlayer = g_selected_item->GetVisiblePlayer();
					if (visiblePlayer == player)
					{
						g_soundManager->AddSound(SOUNDTYPE_SFX, (uint32)0,
						                         gamesounds_GetGameSoundID(GAMESOUNDS_GOODY_CITY),
						                         pos.x,
						                         pos.y);
					}
				}
			}
		}
		else if(cause == CAUSE_NEW_CITY_GOODY_HUT)
		{
			SlicObject *so = new SlicObject("93BesetByNothing");
			so->AddRecipient(player);
			g_slicEngine->Execute(so);
		}

	}
	return GEV_HD_Continue;
}

STDEHANDLER(CityInitializedEvent)
{
	// The initial population and buildings are queued after city creation.
	// The first citizen can change happiness and output across the empire.
	Unit city;
	if (args->GetCity(0, city) && city.IsValid() && city.PopCount() > 0)
		Player::RefreshCityResources(city.GetOwner());

	return GEV_HD_Continue;
}

STDEHANDLER(CreateImprovementEvent)
{
	MapPoint pos;
	sint32 player;
	sint32 imptype;

	if(!args->GetPlayer(0, player)) return GEV_HD_Continue;
	if(!args->GetPos(0, pos)) return GEV_HD_Continue;
	if(!args->GetInt(0, imptype)) return GEV_HD_Continue;

	g_player[player]->CreateImprovement(imptype, pos, 0);

	if(g_player[player] && g_player[player]->GetGaiaController()->HasMinTowersBuilt()) {
		SlicSegment *	seg = g_slicEngine->GetSegment("GCMinObelisksReachedUs");
		if (seg && !seg->TestLastShown(player, 10000))
		{
			SlicObject *	so = new SlicObject("GCMinObelisksReachedUs");
			so->AddRecipient(player);
			g_slicEngine->Execute(so);

			so = new SlicObject("GCMinObelisksReachedThem");
			so->AddPlayer(player);
			so->AddAllRecipientsBut(player);
			g_slicEngine->Execute(so);
		}
	}

	return GEV_HD_Continue;
}

STDEHANDLER(GrantAdvanceEvent)
{
	sint32 advance;
	sint32 player;
	sint32 cause;

	if(!args->GetPlayer(0, player))  return GEV_HD_Continue;
	if(!args->GetInt   (0, advance)) return GEV_HD_Continue;
	if(!args->GetInt   (1, cause))   return GEV_HD_Continue;

	g_player[player]->m_advances->GiveAdvance(advance, (CAUSE_SCI)cause, false);
	return GEV_HD_Continue;
}

STDEHANDLER(SendGoodEvent)
{
	sint32 resIndex;
	Unit sourceCity, destCity;

	if(!args->GetInt(0, resIndex)) return GEV_HD_Continue;
	if(!args->GetCity(0, sourceCity)) return GEV_HD_Continue;
	if(!args->GetCity(1, destCity)) return GEV_HD_Continue;

	if(g_network.IsClient()) {
		g_network.SendAction(new NetAction(NET_ACTION_REQUEST_TRADE_ROUTE,
		                                   resIndex, sourceCity.m_id, destCity.m_id));
	} else {
		g_player[sourceCity.GetOwner()]->CreateTradeRoute(sourceCity, ROUTE_TYPE_RESOURCE, // apparently the only active source for the creation of trade routes
		                                                  resIndex, destCity,
		                                                  sourceCity.GetOwner(), 0); // 0 is for gold_in_return which seems to be a ctp1 remainder where this was used to account for trade bids (https://github.com/civctp2/civctp2/blob/67532c1338ad8c0f8e943a6e04633782543fa06a/ctp2_code/gs/gameobj/Player.cpp#L3418-L3422), in ctp2 the values seems to be determined only by tradeutil_GetTradeValue e.g. in TradeRouteData::GetValue()
	}
	return GEV_HD_Continue;
}

STDEHANDLER(TradeBidEvent)
{
	sint32 player;
	sint32 resIndex;
	Unit sourceCity, destCity;

	if(!args->GetPlayer(0, player)) return GEV_HD_Continue;
	if(!args->GetInt(0, resIndex)) return GEV_HD_Continue;
	if(!args->GetCity(0, sourceCity)) return GEV_HD_Continue;
	if(!args->GetCity(1, destCity)) return GEV_HD_Continue;

	g_player[player]->CreateTradeBid(sourceCity, resIndex, destCity);
	return GEV_HD_Continue;
}

STDEHANDLER(CreatedArmyEvent)
{
	// Post army creation event doesn't do anything if you call it from slic.

	return GEV_HD_Continue;
}

STDEHANDLER(SubGoldEvent)
{
	sint32 player, amt;
	if(!args->GetPlayer(0, player)) return GEV_HD_Continue;
	if(!args->GetInt(0, amt)) return GEV_HD_Continue;

	g_player[player]->SubGold(amt);
	return GEV_HD_Continue;
}

STDEHANDLER(AddGoldEvent)
{
	sint32 player;
	sint32 amt;
	if(!args->GetPlayer(0, player)) return GEV_HD_Continue;
	if(!args->GetInt(0, amt)) return GEV_HD_Continue;

	g_player[player]->AddGold(amt);
	return GEV_HD_Continue;
}

STDEHANDLER(EstablishEmbassyEvent)
{
	sint32 owner, otherguy;
	if(!args->GetPlayer(0, owner)) return GEV_HD_Continue;
	if(!args->GetPlayer(1, otherguy)) return GEV_HD_Continue;

	g_player[owner]->EstablishEmbassy(otherguy);
	return GEV_HD_Continue;
}

STDEHANDLER(ThrowPartyEvent)
{
	sint32 owner, otherguy;
	if(!args->GetPlayer(0, owner)) return GEV_HD_Continue;
	if(!args->GetPlayer(1, otherguy)) return GEV_HD_Continue;

	Diplomat::GetDiplomat(otherguy).ThrowParty(owner);
	return GEV_HD_Continue;
}

STDEHANDLER(FinishBuildPhaseEvent)
{
	sint32 player;
	if(!args->GetPlayer(0, player)) return GEV_HD_Continue;

	if((g_player[player] && !Player::IsThisPlayerARobot(player))
	||  g_selected_item->GetVisiblePlayer() == player
	){
		if (g_theProfileDB->IsAutoSave() &&
			(!g_network.IsActive() || g_network.IsHost())
		   )
		{
			g_civApp->AutoSave(player);
		}

		// Not sure whether this is needed, but it seems logical to update the
		// control panel data after the build phase.
		if (g_controlPanel && g_controlPanel->GetWindow())
		{
			g_controlPanel->GetWindow()->ShouldDraw(TRUE);
		}
	}

	g_gevManager->AddEvent(GEV_INSERT_Tail, GEV_StartMovePhase,
	                       GEA_Player, player,
	                       GEA_End);

	if(g_network.IsActive()) {
		g_gevManager->AddEvent(GEV_INSERT_Tail, GEV_NetworkTurnSync,
		                       GEA_Player, player,
		                       GEA_End);
	}

	return GEV_HD_Continue;
}

STDEHANDLER(StartMovePhaseEvent)
{
	sint32 player;
	if(!args->GetPlayer(0, player)) return GEV_HD_Continue;

	if(g_player[player]->IsRobot()
	&& (!g_network.IsActive() || g_network.IsHost())
	){
	}

	if(!g_network.IsClient()) {


		g_gevManager->AddEvent(GEV_INSERT_Tail, GEV_AIFinishBeginTurn,
		                       GEA_Player, player,
		                       GEA_End);
	}


#ifndef _BFR_
	gslog_LogPlayerStats(g_selected_item->GetCurPlayer());

	Diplomat::GetDiplomat(player).LogDebugStatus(1);
#endif

	return GEV_HD_Continue;
}

STDEHANDLER(ProcessUnitOrdersEvent)
{
	sint32 player;
	if(!args->GetPlayer(0, player)) return GEV_HD_Continue;

	g_player[player]->ProcessUnitOrders();
	return GEV_HD_Continue;
}

STDEHANDLER(AIFinishBeginTurnEvent)
{
	sint32 player;
	if(!args->GetPlayer(0, player)) return GEV_HD_Continue;

	CtpAi::FinishBeginTurn(player);

	// Every event queued with GEV_INSERT_Tail while this turn's begin-turn
	// chain (BeginTurnImprovements -> ... -> FinishBeginTurn -> ... ->
	// here) was still pending gets appended behind it and so is processed
	// before it - including the ImprovementAddTurn/ImprovementComplete
	// events that build this turn's tile improvements. So by the time this
	// handler runs, any tunnel placed this turn is already applied, making
	// this the right point to flush continents before the AI scheduler
	// looks at the map. Queuing GEV_AiBeginTurn here instead of eagerly up
	// front (as TurnCntEvent.cpp's BeginTurnEvent used to, right after
	// Player::BeginTurn() returns) is what guarantees that ordering, since
	// a relay-queued event can't be created - let alone processed - before
	// its predecessor in the chain actually runs.
	g_theWorld->FlushContinentsIfDirty();

	if(g_theProfileDB->IsAIOn() && (!g_network.IsClient()))
	{
		g_gevManager->AddEvent(GEV_INSERT_Tail, GEV_AiBeginTurn,
		                       GEA_Player,      player,
		                       GEA_End
		                      );
	}

	return GEV_HD_Continue;
}

STDEHANDLER(GiveMapEvent)
{
	sint32 from_player;
	sint32 to_player;
	if(!args->GetPlayer(0, from_player))
		return GEV_HD_Continue;
	if(!args->GetPlayer(1, to_player))
		return GEV_HD_Continue;

	Assert(g_player[from_player] != NULL);
	g_player[from_player]->GiveMap(to_player);

	return GEV_HD_Continue;
}


STDEHANDLER(GiveCityEvent)
{
	Unit giftCity;
	sint32 player;

	if(!args->GetPlayer(0, player)) return GEV_HD_Continue;
	if(!args->GetCity(0, giftCity)) return GEV_HD_Continue;

	Assert(g_player[player] != NULL);
	g_player[giftCity->GetOwner()]->GiveCity(player, giftCity);

	return GEV_HD_Continue;
}

STDEHANDLER(EnterAgeEvent)
{
	sint32 player;
	sint32 age;

	if(!args->GetPlayer(0, player)) return GEV_HD_Continue;
	if(!args->GetInt(0, age)) return GEV_HD_Continue;

	Assert(g_player[player] != NULL);
	g_player[player]->EnterNewAge(age);
	return GEV_HD_Continue;
}

STDEHANDLER(EndTurnEvent)
{
	sint32 player;

	if(!args->GetPlayer(0, player)) return GEV_HD_Continue;

	Assert(player == g_selected_item->GetCurPlayer());

	if(player == g_selected_item->GetCurPlayer()) {
		NewTurnCount::StartNextPlayer(false);
	}

	return GEV_HD_Continue;
}

STDEHANDLER(BeginSchedulerEvent) {
	g_director->ExternalActionFinished(DEA_BEGIN_SCHEDULER);
	return GEV_HD_Continue;
}

void playerevent_Initialize()
{
	g_gevManager->AddCallback(GEV_ContactMade,           GEV_PRI_Primary, &s_ContactMadeEvent);

	g_gevManager->AddCallback(GEV_WormholeTurn,          GEV_PRI_Primary, &s_WormholeEvent);
	g_gevManager->AddCallback(GEV_PlayerPatience,        GEV_PRI_Primary, &s_PatienceEvent);
	g_gevManager->AddCallback(GEV_PeaceMovement,         GEV_PRI_Primary, &s_PeaceMovementEvent);
	g_gevManager->AddCallback(GEV_PollutionTurn,         GEV_PRI_Primary, &s_PollutionTurnEvent);
	g_gevManager->AddCallback(GEV_BeginTurnAllCities,    GEV_PRI_Primary, &s_BeginTurnAllCitiesEvent);
	g_gevManager->AddCallback(GEV_BeginTurnProduction,   GEV_PRI_Primary, &s_BeginTurnProductionEvent);
	g_gevManager->AddCallback(GEV_BeginTurnSupport,      GEV_PRI_Primary, &s_BeginTurnSupportEvent);
	g_gevManager->AddCallback(GEV_BeginTurnImprovements, GEV_PRI_Primary, &s_BeginTurnImprovementsEvent);
	g_gevManager->AddCallback(GEV_BeginTurnAgreements,   GEV_PRI_Primary, &s_BeginTurnAgreementsEvent);
	g_gevManager->AddCallback(GEV_ResetAllMovement,      GEV_PRI_Primary, &s_ResetAllMovementEvent);
	g_gevManager->AddCallback(GEV_AttemptRevolt,         GEV_PRI_Primary, &s_AttemptRevoltEvent);
	g_gevManager->AddCallback(GEV_BeginTurnEndGame,      GEV_PRI_Primary, &s_BeginTurnEndGameEvent);
	g_gevManager->AddCallback(GEV_BeginTurnGovernment,   GEV_PRI_Primary, &s_BeginTurnGovernmentEvent);
	g_gevManager->AddCallback(GEV_FinishBeginTurn,       GEV_PRI_Primary, &s_FinishBeginTurnEvent);

	g_gevManager->AddCallback(GEV_CreateUnit,            GEV_PRI_Primary, &s_CreateUnitEvent);

	g_gevManager->AddCallback(GEV_Settle,                GEV_PRI_Primary, &s_SettleEvent);
	g_gevManager->AddCallback(GEV_SettleInCity,          GEV_PRI_Primary, &s_SettleInCityEvent);
	g_gevManager->AddCallback(GEV_CreateCity,            GEV_PRI_Primary, &s_CreateCityEvent);
	g_gevManager->AddCallback(GEV_OpenInitialCityInterface, GEV_PRI_Primary, &s_CityInitializedEvent);

	g_gevManager->AddCallback(GEV_CreateImprovement,     GEV_PRI_Primary, &s_CreateImprovementEvent);

	g_gevManager->AddCallback(GEV_GrantAdvance,          GEV_PRI_Primary, &s_GrantAdvanceEvent);

	g_gevManager->AddCallback(GEV_SendGood,              GEV_PRI_Primary, &s_SendGoodEvent);
	g_gevManager->AddCallback(GEV_TradeBid,              GEV_PRI_Primary, &s_TradeBidEvent);

	g_gevManager->AddCallback(GEV_CreatedArmy,           GEV_PRI_Primary, &s_CreatedArmyEvent);
	g_gevManager->AddCallback(GEV_SubGold,               GEV_PRI_Primary, &s_SubGoldEvent);
	g_gevManager->AddCallback(GEV_AddGold,               GEV_PRI_Primary, &s_AddGoldEvent);

	g_gevManager->AddCallback(GEV_EstablishEmbassy,      GEV_PRI_Primary, &s_EstablishEmbassyEvent);
	g_gevManager->AddCallback(GEV_ThrowParty,            GEV_PRI_Primary, &s_ThrowPartyEvent);

	g_gevManager->AddCallback(GEV_FinishBuildPhase,      GEV_PRI_Primary, &s_FinishBuildPhaseEvent);
	g_gevManager->AddCallback(GEV_StartMovePhase,        GEV_PRI_Primary, &s_StartMovePhaseEvent);

	g_gevManager->AddCallback(GEV_ProcessUnitOrders,     GEV_PRI_Primary, &s_ProcessUnitOrdersEvent);
	g_gevManager->AddCallback(GEV_AIFinishBeginTurn,     GEV_PRI_Primary, &s_AIFinishBeginTurnEvent);
	g_gevManager->AddCallback(GEV_GiveMap,               GEV_PRI_Primary, &s_GiveMapEvent);
	g_gevManager->AddCallback(GEV_GiveCity,              GEV_PRI_Primary, &s_GiveCityEvent);

	g_gevManager->AddCallback(GEV_EnterAge,              GEV_PRI_Primary, &s_EnterAgeEvent);
	g_gevManager->AddCallback(GEV_EndTurn,               GEV_PRI_Primary, &s_EndTurnEvent);
	g_gevManager->AddCallback(GEV_BeginScheduler,        GEV_PRI_Post,    &s_BeginSchedulerEvent);
}

void playerevent_Cleanup()
{
}
