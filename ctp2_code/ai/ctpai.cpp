//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Main Ai File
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
// _DEBUG
// - Generate debug version when set.
//
// USE_LOGGING
// - Enable logging when set, even when not a debug version. This is not
//   original Activision code.
//
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - Add the same action to escort Transports as it exists for Settlers - Calvitix
// - Allow army groups (size > 1) to escort settlers or transports - Calvitix
// - Place Tile Improvement every turn instead of every 5 turns - Calvitix
// - Add goals (Chokepoint - Goodyhuts) if there is only a third of maxeval
//   (and not just when there isn't anymore (if one goal remain and isn't
//   satisfied, it can freeze all the goals of this type)) - Calvitix
// - AI now improves every turn its city tiles. - Calvitex
// - Set explore resolution (an Explore goal every 4 tiles is a good compromise)
// - Undid the last change as I still think it reduces game speed maybe
//   something else has to be improved to avaoid the long pauses caused
//   by some AIs. - Martin Gühmann
// - force to move the transport units out of city (12 units isn't much, and
//   their is problems when a group want to enter in a transport that is in
//   town(example : 5 - units group cannot enter transport if it is in a city
//   and with 7 other garrison units(based on makeRoomForNewUnits code) - Calvitix
// - Add UngroupGarrison method (to ungroup units blocked by garrison
//   (for example seige force) - Calvitix
// - Cleaned up data of dead player.
// - Improved Diplomat cleanup.
// - The explore resolution is now a constant. - Feb. 21st 2005 Martin Gühmann
// - Set back explore resolution to five and set roads are now every second
//   turn computed, tileimps every fifth turn. - Feb. 21st 2005 Martin Gühmann
// - UnGroupGarrisionUnits and MoveOutofCityTransportUnits disabled,
//   at least the later must be reconsidered as I got the feeling that we have
//   in the city units that are waiting for being moved out.
//    - Feb. 21st 2005 Martin Gühmann
// - Improved AI sliders optimization. - Jul 18th 2005 Martin Gühmann
// - Removed unused local variables. (Sep 9th 2005 Martin Gühmann)
// - Moved settle_water check inside the GetSettleTargets method. (May 20th 2006 Martin Gühmann)
// - Replaced old const database by new one. (5-Aug-2007 Martin Gühmann)
// - The AI checks now all cities for rush buying even if there was a city
//   where the item to rush buy was to expensive. (30-Jan-2008 Martin Gühmann)
// - The player's cargo capacity is now calculated before the AI uses its
//   units and not afterwards. (3-Feb-2008 Martin Gühmann)
// - Corrected unit garrison calculation for slave guarding. (8-Feb-2008 Martin Gühmann)
// - Standartized army strength computation. (30-Apr-2008 Martin Gühmann)
// - The AI can settle more than one city per round. (30-Jun-2008 Martin Gühmann)
// - USE_LOGGING now works in a final version. (30-Jun-2008 Martin Gühmann)
// - Moved the startegic state calculation before everthing else, so that
//   each turn has the right startegy even after a reload. (13-Aug-2008 Martin Gühmann)
// - Redesigned AI, so that the matching algorithm is now a greedy algorithm. (13-Aug-2008 Martin Gühmann)
// - Fixed unit garrison assignment. (23-Jan-2009 Martin Gühmann)
// - Remove any settle goals the AI does not want to settle to
//   anymore. (31-Dec-2018 Martin Gühmann)
// - The time for BeginTurn and MapAnalysis needed is now reported in the
//   logs. (31-Dec-2018 Martin Gühmann)
// - Add goals for armies and cities on each turn. Instead when, cities are
//   captured or destroyed, or armies are created, or on reload. This way, we
//   do not miss anything and we can just add the goals that can also be
//   executed by the AI according to the game state for instance diplomacy. (08-Jan-2019 Martin Gühmann)
//
//----------------------------------------------------------------------------

#include "c3.h"

#include <map>

#include "ctpai.h"

#include "profileai.h"
#include "gfx_options.h"
#include "Diplomat.h"
#include "Scheduler.h"
#include "Goal.h"
#include "GoalRecord.h"                     // g_theGoalDB
#include "agent.h"
#include "mapanalysis.h"
#include "governor.h"
#include "AgreementMatrix.h"
#include "Civilisation.h"
#include "DiplomacyProposalRecord.h"
#include "robotastar2.h"
#include "gaiacontroller.h"
#include "OrderRecord.h"
#include "AdvanceListRecord.h"
#include "AdvanceRecord.h"
#include "EndGameObjectRecord.h"
#include "RegardEvent.h"
#include "reactevent.h"
#include "excesscitygift.h"
#include "ProposalResponseEvent.h"
#include "CounterResponseEvent.h"
#include "ThreatResponseEvent.h"
#include "RejectResponseEvent.h"
#include "MotivationEvent.h"
#include "NProposalEvent.h"
#include "ResponseEvent.h"
#include "SStateEvent.h"
#include "DStateEvent.h"
#include "player.h"
#include "newturncount.h"
#include "CTPDatabase.h"
#include "Army.h"
#include "ArmyData.h"
#include "Unit.h"
#include "unitutil.h"
#include "UnitRecord.h"
#include "UnitData.h"
#include "UnitPool.h"
#include "World.h"                          // g_theWorld
#include "time.h"
#include "Cell.h"
#include "Gold.h"
#include "RandGen.h"
#include "GameSettings.h"
#include "SelItem.h"                        // g_selected_item
#include "network.h"                        // g_network
#include "director.h"                       // g_director
#include "SlicEngine.h"
#include "tiledmap.h"
#include "radarmap.h"                       // g_radarMap
#include "MoveFlags.h"
#include <list>
#include <limits>
#include "Events.h"
#include "GameEventUser.h"
#include "settlemap.h"
#include "ctpaidebug.h"
#include "TurnCnt.h"                        // g_turn
#include "ConstRecord.h"
#include "DifficultyRecord.h"
#include "splash.h"

PLAYER_INDEX CtpAi::s_maxPlayers = 0;

const OrderRecord * CtpAi::sm_unloadOrderRec = NULL;
const OrderRecord * CtpAi::sm_spaceLaunchOrderRec = NULL;
const OrderRecord * CtpAi::sm_disbandArmyOrderRec = NULL;
const OrderRecord * CtpAi::sm_moveOrderRec = NULL;
sint32 CtpAi::sm_goalDefendIndex = -1;
sint32 CtpAi::sm_goalSeigeIndex = -1;
sint32 CtpAi::sm_endgameWorldUnionIndex = -1;

namespace
{
	// Settings for periodic actions
	// These should be > 0 (otherwise % will crash).
	// The original ACTIVISION values are 5 for all period.
//	size_t const    PERIOD_COMPUTE_ROADS                = 2; // From 5
//	size_t const    PERIOD_COMPUTE_TILE_IMPROVEMENTS    = 5;
	size_t const    EXPLORE_RESOLUTION                  = 5;

	char const      LOG_SECTION_START[]                 = "\n\n//\n";
} // namespace

STDEHANDLER(CtpAi_CaptureCityEvent)
{
	Unit city;
	if(!args->GetCity(0, city))
		return GEV_HD_Continue;

	sint32 newOwner;
	if(!args->GetPlayer(0, newOwner))
		return GEV_HD_Continue;

	sint32 cause;
	if(!args->GetInt(0, cause))
		return GEV_HD_Continue;

	return GEV_HD_Continue;
}

STDEHANDLER(CtpAi_CreateCityEvent)
{
	sint32 playerId;
	if (!args->GetPlayer(0, playerId))
		return GEV_HD_Continue;

	MapPoint pos;
	if (!args->GetPos(0, pos))
		return GEV_HD_Continue;

	sint32 cause;
	if (!args->GetInt(0, cause))
		return GEV_HD_Continue;

	Unit city;
	if (!args->GetCity(0, city))
		return GEV_HD_Continue;

	return GEV_HD_Continue;
}

void CtpAi::AddGoalsForCitiesAndArmies(const PLAYER_INDEX player)
{
	Scheduler & scheduler = Scheduler::GetScheduler(player);
	const StrategyRecord &strategy = Diplomat::GetDiplomat(player).GetCurrentStrategy();

	Goal newGoal;

	for(GOAL_TYPE goal_type = 0; goal_type < g_theGoalDB->NumRecords(); goal_type++)
	{
		sint16 max_eval = 0;
		sint16 max_exec = 0;

		for(sint32 i = 0; i < strategy.GetNumGoalElement(); i++)
		{
			const StrategyRecord::GoalElement* goal_element_ptr = strategy.GetGoalElement(i);

			if(goal_type == goal_element_ptr->GetGoalIndex())
			{
				scheduler.GetMaxEvalExec(goal_element_ptr, max_eval, max_exec);
				break;
			}
			else
			{
				continue;
			}
		}

		if(max_eval <= 0                           // Nothing to evaluate
		|| max_exec <= 0                           // Nothing to execute
		|| !scheduler.HasAgentToExecute(goal_type) // No army for execution
		){
			scheduler.Remove_Goals_Type(goal_type);
			continue;
		}

		GoalRecord const * goal = g_theGoalDB->Get(goal_type);

		// Remove any existing goals of this type whose target city or army
		// has died since the goal was created (e.g. a city lost to
		// flooding) - otherwise they linger in the scheduler and keep
		// hitting Get_Target_Pos's Assert(pos.IsValid()) every time
		// they're re-evaluated, on every later turn, until the game ends.
		{
			Scheduler::Sorted_Goal_List existingGoals = scheduler.GetGoalsOfType(goal_type);
			for
			(
			    Scheduler::Sorted_Goal_Iter goalIter  = existingGoals.begin();
			                                goalIter != existingGoals.end();
			                              ++goalIter
			)
			{
				Goal_ptr existingGoal = goalIter->second;
				bool const army_dead = (existingGoal->Get_Target_Army() != ID())
				                     && !existingGoal->Get_Target_Army().IsValid();
				bool const city_dead = (existingGoal->Get_Target_City() != ID())
				                     && !existingGoal->Get_Target_City().IsValid();
				if (army_dead || city_dead)
				{
					scheduler.Remove_Goal(existingGoal);
				}
			}
		}

		for(PLAYER_INDEX foreignerId = 0; foreignerId < CtpAi::s_maxPlayers; foreignerId++)
		{
			Player* player_ptr = g_player[foreignerId];
			if(player_ptr == NULL)
				continue;

			if
			  (
			    (   goal->GetTargetTypeCity()
			     || goal->GetTargetTypeTradeRoute()
			     || goal->GetTargetTypeImprovement()
			    )
			     && (goal->GetTargetOwnerSelf() == (foreignerId == player))
			  )
			{
				sint32      num_cities = player_ptr->m_all_cities->Num();
				for(sint32 i = 0; i < num_cities; ++i)
				{
					Unit city = player_ptr->m_all_cities->Access(i);
					Assert(city.IsValid() && city->GetCityData());

					newGoal.SetBasics(player, goal_type, city);
					scheduler.Add_New_Goal(newGoal);
				}
			}

			if
			  (
			    (   goal->GetTargetTypeAttackUnit()
			     || goal->GetTargetTypeSpecialUnit()
			    )
			     && (goal->GetTargetOwnerSelf() == (foreignerId == player))
			  )
			{
				sint32      num_armies = player_ptr->m_all_armies->Num();
				for(sint32 i = 0; i < num_armies; ++i)
				{

					Army army = player_ptr->m_all_armies->Access(i);
					Assert(army.IsValid() && army.AccessData());

					newGoal.SetBasics(player, goal_type, army);
					scheduler.Add_New_Goal(newGoal);
				}
			}
		}
	}
}

STDEHANDLER(CtpAi_SettleEvent)
{
	Army army;
	if (!args->GetArmy(0, army))
		return GEV_HD_Continue;

	return GEV_HD_Continue;
}

STDEHANDLER(CtpAi_GrowCityEvent)
{
	Unit city;
	if(!args->GetCity(0, city))
		return GEV_HD_Continue;

	sint32 oldSizeIndex;
	if(!args->GetInt(0, oldSizeIndex))
		return GEV_HD_Continue;

	SettleMap::s_settleMap.HandleCityGrowth(city, oldSizeIndex);

	return GEV_HD_Continue;
}

STDEHANDLER(CtpAi_KillCityEvent)
{
	Unit u;
	if(!args->GetCity(0, u))
		return GEV_HD_Continue;

	sint32 cause;
	if(!args->GetInt(0, cause))
		return GEV_HD_Continue;

	sint32 killer;
	if(!args->GetPlayer(0, killer))
		killer = -1;

	return GEV_HD_Continue;
}

STDEHANDLER(CtpAi_NukeCityUnit)
{
	Unit unit;
	if (!args->GetUnit(0,unit))
		return GEV_HD_Continue;

	Unit city;
	if (!args->GetCity(0,city))
		return GEV_HD_Continue;

	return GEV_HD_Continue;
}

STDEHANDLER(CtpAi_AddUnitToArmyEvent)
{
	return GEV_HD_Continue;
}

STDEHANDLER(CtpAi_CreatedArmyEvent)
{
	Army army;

	if (!args->GetArmy(0, army))
		return GEV_HD_Continue;

	// @ToDo: Actually also something that should depend on NeedsEscort in Goals.txt
	// @ToDo: Actually, also when Barbarians are around
	if (army->CanSettle() &&
		Diplomat::GetDiplomat(army.GetOwner()).ShouldEscortSettlers())
	{
		CtpAi::GroupWithEscort(army);
	}

	CtpAi::AddAgentForArmy(army);

	return GEV_HD_Continue;
}

void CtpAi::BeginDiplomacy(const PLAYER_INDEX player, sint32 round)
{
	if(g_player[player] != NULL)
	{
		Diplomat::GetDiplomat(player).BeginTurn();
	}
}

void CtpAi::GroupWithEscort(const Army & army)
{
	if (army.Num() > 1)
		return;

	sint32 min_strength = -1;
	sint32 tmp_strength;
	Army min_army;
	Army tmp_army;
	const UnitRecord *unit_rec;

	CellUnitList candidate_units;
	g_theWorld->GetArmy(army->RetPos(), candidate_units);
	for (sint32 i = 0; i < candidate_units.Num(); i++)
	{
		// Do something here
		tmp_army = candidate_units[i].GetArmy();
		Assert(tmp_army.IsValid());

		if (tmp_army == army)
			continue;

		// A unit already wrapped in an Agent belongs to some goal's own
		// plans, whatever those are - grabbing it here as "free escort
		// material" just because it's standing on the same tile races
		// that goal's own order for it (observed: the goal loaded this
		// exact unit onto a ship the same turn GroupWithEscort tried to
		// group it into a newly-arrived army instead, tripping
		// ArmyData::GroupUnit's Assert(unit.GetArmy().IsValid())).
		if (tmp_army->GetAgent() != NULL)
			continue;

		if (tmp_army.Num() > 1)
			continue;

		if ((tmp_army->GetMovementType() &
			 army->GetMovementType()) != army->GetMovementType())
			continue;

		if (tmp_army->HasTransporter())
			continue;

		unit_rec = tmp_army[0].GetDBRec();
		tmp_strength = static_cast<sint32>
			(unit_rec->GetAttack() *
			 unit_rec->GetDefense() *
			 unit_rec->GetFirepower() *
			 unit_rec->GetArmor()
			);

		if (tmp_strength > 0 && (min_strength < 0 || tmp_strength < min_strength))
		{
			min_strength = tmp_strength;
			min_army = tmp_army;
		}
	}

	if (min_army.IsValid())
	{
		g_gevManager->AddEvent(GEV_INSERT_Tail, GEV_GroupUnitOrder,
			GEA_Army, army,
			GEA_Unit, min_army[0],
			GEA_End);
	}
}

void CtpAi::AddAgentForArmy(const Army &army)
{
	PLAYER_INDEX    playerId = army.GetOwner();

	Scheduler::GetScheduler(playerId).Add_New_Agent(new Agent(army));
}

STDEHANDLER(CtpAi_StartNegotiationsEvent)
{
	PLAYER_INDEX playerId;
	if (!args->GetPlayer(0, playerId))
		return GEV_HD_Continue;

	sint32  round   = g_player[playerId]->GetCurRound();
	time_t  t1      = GetTickCount();
	DPRINTF(k_DBG_AI, (LOG_SECTION_START));
	DPRINTF(k_DBG_AI, ("// START NEGOTIATIONS -- Turn %d\n", round));
	DPRINTF(k_DBG_AI, ("//					     Player %d\n", playerId));

	if (g_player[playerId]->m_civilisation->GetCivilisation() == 0)
	{
		DPRINTF(k_DBG_AI, ("//	*** Barbarians do not conduct diplomacy.\n"));

		g_director->AddBeginScheduler(playerId);

		return GEV_HD_Continue;
	}

	if(
	   (  g_turn->IsHotSeat()
	||    g_turn->IsEmail()
	   )
	&&   !g_player[playerId]->IsRobot()
	  )
	{
		for (sint32 foreignerId = 1; foreignerId < CtpAi::s_maxPlayers; foreignerId++)
		{
			if (g_player[foreignerId] &&
				g_player[foreignerId]->IsRobot())
			{

				Diplomat::GetDiplomat(foreignerId).StartNegotiations(playerId);
			}
		}
	}

	bool found = Diplomat::GetDiplomat(playerId).StartNegotiations();

	if(!found)
	{
		if(!g_network.IsClient())
		{
			g_director->AddBeginScheduler(playerId);
		}
	}

	DPRINTF(k_DBG_AI, ("//  elapsed time = %d ms\n", (GetTickCount() - t1)));

	return GEV_HD_Continue;
}

STDEHANDLER(CtpAi_ConsiderNuclearWar)
{
	PLAYER_INDEX playerId;

	if (!args->GetPlayer(0, playerId))
		return GEV_HD_Continue;

	Player *player_ptr = g_player[playerId];

	if(!player_ptr->IsRobot() ||
	   (g_network.IsActive() && playerId == g_selected_item->GetVisiblePlayer())) {
		return GEV_HD_Continue;
	}

	Diplomat & diplomat = Diplomat::GetDiplomat(playerId);

	PLAYER_INDEX enemy_to_nuke = diplomat.ComputeNuclearLaunchTarget();

	bool fire_now = (enemy_to_nuke != -1) &&
		          (AgreementMatrix::s_agreements.TurnsAtWar(playerId, enemy_to_nuke) > 15);

	diplomat.TargetNuclearAttack(enemy_to_nuke, fire_now);

	return GEV_HD_Continue;
}

STDEHANDLER(CtpAi_BeginSchedulerEvent)
{
	PLAYER_INDEX playerId;
	if (!args->GetPlayer(0, playerId))
		return GEV_HD_Continue;

	sint32 round = g_player[playerId]->GetCurRound();

	DPRINTF(k_DBG_SCHEDULER, ("PLAYER_SYNC: CtpAi_BeginSchedulerEvent(%d), curPlayer=%d\n",
	                          playerId, g_selected_item->GetCurPlayer()));

#ifdef _DEBUG
	static bool s_allOk = true;
	if(s_allOk)
	{
		s_allOk = (playerId == g_selected_item->GetCurPlayer());
		Assert(s_allOk);
	}
#endif

	time_t  t1 = GetTickCount();
	DPRINTF(k_DBG_AI, (LOG_SECTION_START));
	DPRINTF(k_DBG_AI, ("// PROCESS SQUAD CHANGES -- Turn %d\n", round));
	DPRINTF(k_DBG_AI, ("//                          Player %d\n", playerId));

	g_player[playerId]->CalcCargoCapacity();

	Scheduler & scheduler = Scheduler::GetScheduler(playerId);
	scheduler.Process_Agent_Changes();

	scheduler.Reset_Agent_Execution();

	// Refresh agent strengths and each goal's running Get_Squad_Strength()
	// total before Process_Goal_Changes (which can roll back goals) runs -
	// otherwise it uses cached strengths left over from the end of last
	// turn's last CtpAi_ProcessMatchesEvent cycle, which can be stale if an
	// agent's army composition changed since then (e.g. via grouping),
	// tripping Rollback_Agent/Rollback_All_Agents's strength invariants.
	scheduler.Compute_Agent_Strength();
	scheduler.Recompute_Goal_Strength();

	DPRINTF(k_DBG_AI, ("//  elapsed time = %d ms\n", (GetTickCount() - t1)));

	t1 = GetTickCount();
	DPRINTF(k_DBG_AI, (LOG_SECTION_START));
	DPRINTF(k_DBG_AI, ("// PROCESS GOAL CHANGES -- Turn %d\n", round));
	DPRINTF(k_DBG_AI, ("//                         Player %d\n", playerId));

	scheduler.Process_Goal_Changes(); // Computes raw and combined priorities
	DPRINTF(k_DBG_AI, ("//  elapsed time = %d ms\n", (GetTickCount() - t1)));

	t1 = GetTickCount();
	DPRINTF(k_DBG_AI, (LOG_SECTION_START));
	DPRINTF(k_DBG_AI, ("// SORT MATCHES -- Turn %d\n", round));
	DPRINTF(k_DBG_AI, ("//                 Player %d\n", playerId));

	scheduler.Sort_Goals();
	DPRINTF(k_DBG_AI, ("//  elapsed time = %d ms\n", (GetTickCount() - t1)));

	g_gevManager->AddEvent(GEV_INSERT_Tail, GEV_ProcessMatches,
						   GEA_Player, playerId,
						   GEA_Int, 0,
						   GEA_End);

	return GEV_HD_Continue;
}

STDEHANDLER(CtpAi_ProcessMatchesEvent)
{
	PLAYER_INDEX    playerId;
	sint32          cycle;

	if (!args->GetPlayer(0, playerId))
		return GEV_HD_Continue;

	if (!args->GetInt(0, cycle))
		return GEV_HD_Continue;

	cycle++;

	sint32      round       = g_player[playerId]->GetCurRound();
	time_t      t1          = GetTickCount();
	Scheduler & scheduler   = Scheduler::GetScheduler(playerId);

	DPRINTF(k_DBG_AI, (LOG_SECTION_START));
	DPRINTF(k_DBG_AI, ("// PROCESS SQUAD CHANGES -- Turn %d\n", round));
	DPRINTF(k_DBG_AI, ("//                          Player %d\n", playerId));

	g_player[playerId]->CalcCargoCapacity();
	scheduler.Process_Agent_Changes();
	scheduler.Assign_Garrison();
	scheduler.Rollback_Emptied_Transporters();
	scheduler.ResetTransport();
	scheduler.Reset_Agent_Execution();
	scheduler.Compute_Agent_Strength();
	scheduler.Recompute_Goal_Strength();
	scheduler.Sort_Goal_Matches_If_Necessary();
	DPRINTF(k_DBG_AI, ("//  elapsed time = %d ms\n", (GetTickCount() - t1)));

	DPRINTF(k_DBG_AI, (LOG_SECTION_START));
	DPRINTF(k_DBG_AI, ("// PROCESS MATCHES -- Turn %d\n", round));
	DPRINTF(k_DBG_AI, ("//                    Cycle %d\n", cycle));
	DPRINTF(k_DBG_AI, ("//                    Player %d\n", playerId));

	// Match_Resources only kicks off the GEV_ProcessGoal chain and
	// returns right away now - there is nothing left here to time or to
	// follow up on synchronously; see CtpAi_FinishMatchesEvent for what
	// used to run immediately after this call.
	scheduler.Match_Resources(cycle);

	return GEV_HD_Continue;
}

STDEHANDLER(CtpAi_ProcessGoalEvent)
{
	PLAYER_INDEX playerId;
	sint32       cycle;

	if (!args->GetPlayer(0, playerId))
		return GEV_HD_Continue;

	if (!args->GetInt(0, cycle))
		return GEV_HD_Continue;

	Scheduler & scheduler = Scheduler::GetScheduler(playerId);

	if (scheduler.Process_Goal_Step())
	{
		g_gevManager->AddEvent(GEV_INSERT_Tail, GEV_ProcessGoal,
							   GEA_Player, playerId,
							   GEA_Int, cycle,
							   GEA_End);
	}
	else
	{
		// Tail-inserted rather than called inline here, so it's
		// guaranteed to run after anything the match pass itself queued
		// (agent move orders, etc.) rather than racing it.
		g_gevManager->AddEvent(GEV_INSERT_Tail, GEV_FinishMatches,
							   GEA_Player, playerId,
							   GEA_Int, cycle,
							   GEA_End);
	}

	return GEV_HD_Continue;
}

STDEHANDLER(CtpAi_FinishMatchesEvent)
{
	PLAYER_INDEX    playerId;
	sint32          cycle;

	if (!args->GetPlayer(0, playerId))
		return GEV_HD_Continue;

	if (!args->GetInt(0, cycle))
		return GEV_HD_Continue;

	Player *    player_ptr = g_player[playerId];
	Scheduler & scheduler  = Scheduler::GetScheduler(playerId);

	// Orders no longer need a blanket per-army GEV_BeginTurnExecute pass
	// here - Scheduler::Queue_Execute_Orders_For_Goal already queues one
	// for every committed agent right after its own goal gives orders
	// (see scheduler_process_cycles_replacement_idea memory). Any army
	// that got no goal this cycle has nothing queued in m_orders to
	// execute anyway; anything still queued after this player's matching
	// is fully done (e.g. DisbandObsoleteArmies' own disband order,
	// below) is still caught by GameEventManager::EndTurnRequest's own
	// per-army catch-all pass, called further down.

	// A single Match_Resources pass through the sorted goal list is
	// sufficient - a goal can only ever free agents for *lower*-ranked
	// goals (a higher-ranked one already took whatever it needed/
	// preferred before a later, lower-ranked goal could fail and roll
	// anything back), and those still get their turn as m_goal_iter
	// keeps moving forward within this same pass. The old repeat here
	// (re-walking the whole list from the top, up to
	// GetMaxMatchListCycles() + diff_cycles times) bought nothing a
	// single forward pass doesn't already get right, and multiplied
	// every per-agent failure (including any path-failure dialog) by
	// however many cycles ran - observed directly: a genuinely stuck
	// ship's ~58 failed goal matches repeated identically on cycle 2,
	// cycle 3, etc. Scheduler::s_needAnotherCycle's own job (something
	// changed mid-pass, take another look) is now GEV_ReconsiderGoal,
	// queued right where s_needAnotherCycle used to be set
	// (ArmyData.cpp's reveal-during-move handling) - scoped to just the
	// one goal whose agent revealed something, not a global restart.
	// See scheduler_process_cycles_replacement_idea memory.
	if(player_ptr->IsRobot())
	{
		if (player_ptr->GetGaiaController() &&
			player_ptr->GetGaiaController()->CanStartCountdown())
		{
			player_ptr->GetGaiaController()->StartCountdown();
		}

		const StrategyRecord & strategy =
			Diplomat::GetDiplomat(playerId).GetCurrentStrategy();

		sint32 count;
		strategy.GetDisbandArmyCount(count);

		scheduler.DisbandObsoleteArmies(count);

		CtpAi::ExecuteOpportunityActions(playerId);
	}

	if (playerId != NewTurnCount::GetStopPlayer())
	{
		Assert(playerId == g_selected_item->GetCurPlayer());
		if (playerId == g_selected_item->GetCurPlayer())
		{
			if(!g_network.IsActive() || g_network.IsLocalPlayer(playerId))
			{
				if(!g_network.IsClient() ||
					(g_network.IsClient() && player_ptr->IsRobot()))
				{
					DPRINTF(k_DBG_GAMESTATE, ("AI End turn, %d\n", playerId));
					g_gevManager->EndTurnRequest();
				}
			}
		}
	}

	return GEV_HD_Continue;
}

STDEHANDLER(CtpAi_ReconsiderGoalEvent)
{
	// Replaces Scheduler::s_needAnotherCycle's old job (something changed
	// mid-pass, take another look) - queued right where that flag used to
	// be set (ArmyData.cpp, when a move reveals a unit), scoped to just
	// the one goal whose agent did the revealing, instead of restarting
	// the whole match-list pass. Re-derives the agent's current goal
	// fresh here rather than capturing a Goal_ptr at the point the event
	// was queued - same "look up by id, don't trust a potentially-stale
	// reference" discipline as Goal::Remove_Dead_Agents() and
	// Scheduler::Add_Transport_Matches_For_Goal's own dead-agent check
	// (see scheduler_process_cycles_replacement_idea memory) - whatever
	// ran between queueing this event and it actually firing could have
	// changed or ended this agent's commitment entirely.
	Army army;
	if (!args->GetArmy(0, army) || !army.IsValid())
		return GEV_HD_Continue;

	Agent * agent = army->GetAgent();
	if (agent == NULL)
		return GEV_HD_Continue;

	Goal_ptr goal_ptr = agent->Get_Goal();
	if (goal_ptr == NULL)
		return GEV_HD_Continue;

	// The reveal-during-move handler that queued this event (ArmyData.cpp,
	// MoveUnits) set m_addOrdersAI false specifically to stop this same
	// move loop from re-adding an order to itself - but AutoAddOrders/
	// AutoAddOrdersWrongTurn/AddOrders all check that same flag for a
	// robot player, so it also silently drops the fresh order this event
	// exists to give. That flag otherwise only gets reset by
	// Scheduler::Process_Agent_Changes()'s once-per-outer-cycle sweep, not
	// per GEV_ReconsiderGoal firing - without resetting it here, the
	// reconsideration below is a no-op and the army sits idle with
	// movement points left until the next cycle (observed in-game: a
	// ship stops on revealing a unit and never resumes that turn).
	army->SetAICanAddOrders();

	Scheduler::GetScheduler(army->GetOwner()).Reconsider_Goal(goal_ptr);

	return GEV_HD_Continue;
}

STDEHANDLER(CtpAi_TransportLoaded)
{
	GameEventArgument *armyArg = args->GetArg(GEA_Army, 0);
	GameEventArgument *posArg = args->GetArg(GEA_MapPoint, 0);

	Army a;
	if(!armyArg || !armyArg->GetArmy(a))
		return GEV_HD_Continue;

	MapPoint pos;
	if(!posArg || !posArg->GetPos(pos))
		return GEV_HD_Continue;

	a->ClearOrders();

	return GEV_HD_Continue;
}

// Runs Post (after ArmyFinishUnloadEvent has already physically moved the
// cargo off the transport) so a transport that just delivered everything
// its own goal needed is released from that goal right away, instead of
// waiting for the once-a-turn Scheduler::Rollback_Emptied_Transporters()
// sweep. That sweep runs once, early in the next turn - too late once a
// different goal has already boarded a brand-new passenger onto this same
// still-"committed" transport within the current turn (observed: the
// transport's own goal, unaware its cargo now belongs elsewhere, just sees
// "I'm at my target, unload" again next turn and dumps the new passenger
// right back out, over and over). Reuses Rollback_Emptied_Transporters()'s
// own Pretest_Bid-based "still needed" check rather than duplicating it.
STDEHANDLER(CtpAi_FinishUnloadEvent)
{
	Army transportArmy;
	if(!args->GetArmy(0, transportArmy)) return GEV_HD_Continue;

	if(!transportArmy.IsValid())
		return GEV_HD_Continue;

	Agent * agent = transportArmy->GetAgent();
	if(agent == NULL)
		return GEV_HD_Continue;

	Goal_ptr goal = agent->Get_Goal();
	if(goal != NULL)
	{
		goal->Rollback_Emptied_Transporters();
	}

	return GEV_HD_Continue;
}

STDEHANDLER(CtpAi_ImprovementComplete) // Not regenerated after reload
{
	sint32 owner;
	sint32 type;
	MapPoint pos;

	if(!args->GetPos(0, pos))
		return GEV_HD_Continue;

	if(!args->GetPlayer(0, owner))
		return GEV_HD_Continue;

	if(!args->GetInt(0, type))
		return GEV_HD_Continue;

	Goal newGoal;

	// @ToDo: Move it to its own function that is called in CtpAi::BeginTurn with all the other goal adding stuff
	// @ToDo: Get efficient method to determine endgame positions. Otherwise scan the whole map. But probably that is still cheap compared to adding the goals.
	if (GaiaController::sm_endgameImprovements & ((uint64)0x1 << (uint64)type))
	{
		for (sint32 playerId = 1; playerId < CtpAi::s_maxPlayers; playerId++)
		{
			Scheduler & scheduler = Scheduler::GetScheduler(playerId);
			const StrategyRecord & strategy =
				Diplomat::GetDiplomat(playerId).GetCurrentStrategy();

			for (sint16 goal_element = 0; goal_element < strategy.GetNumGoalElement(); goal_element++)
			{
				StrategyRecord::GoalElement const *
				                    goal_element_ptr    = strategy.GetGoalElement(goal_element);
				sint32              goal_type           = goal_element_ptr->GetGoalIndex();
				GoalRecord const *  goal_rec            = g_theGoalDB->Get(goal_type);

				if ( !goal_rec->GetTargetTypeEndgame() )
					continue;

				if (playerId != owner && goal_rec->GetTargetOwnerSelf())
					continue;

				if (playerId == owner && !goal_rec->GetTargetOwnerSelf())
					continue;

				newGoal.SetBasics(playerId, goal_type, pos);
				scheduler.Add_New_Goal(newGoal);
			}
		}
	}

	return GEV_HD_Continue;
}

STDEHANDLER(CtpAi_BeginMapAnalysis)
{

	PLAYER_INDEX playerId;
	if (!args->GetPlayer(0, playerId))
		return GEV_HD_Continue;

	sint32      round = g_player[playerId]->GetCurRound();
	time_t      t1 = GetTickCount();

	DPRINTF(k_DBG_AI, (LOG_SECTION_START));
	DPRINTF(k_DBG_AI, ("// PROCESS BEGIN MAP ANALYSIS -- Turn %d\n", round));
	DPRINTF(k_DBG_AI, ("//                               Player %d\n", playerId));

	CtpAi::BeginMapAnalysis(playerId);

	DPRINTF(k_DBG_AI, ("//  elapsed time = %d ms\n", (GetTickCount() - t1)));

	return GEV_HD_Continue;
}

STDEHANDLER(CtpAi_BeginTurnEvent)
{

	PLAYER_INDEX playerId;
	if (!args->GetPlayer(0, playerId))
		return GEV_HD_Continue;

	sint32      round = g_player[playerId]->GetCurRound();
	time_t      t1 = GetTickCount();

	DPRINTF(k_DBG_AI, (LOG_SECTION_START));
	DPRINTF(k_DBG_AI, ("// PROCESS BEGIN AI TURN -- Turn %d\n", round));
	DPRINTF(k_DBG_AI, ("//                          Player %d\n", playerId));

	CtpAi::BeginTurn(playerId);

	DPRINTF(k_DBG_AI, ("//  elapsed time = %d ms (PROCESS BEGIN AI TURN)\n", (GetTickCount() - t1)));

	return GEV_HD_Continue;
}

void CtpAi::InitializeEvents()
{
	RegardEventCallbacks::AddCallbacks();
	ReactEventCallbacks::AddCallbacks();
	ProposalResponseEventCallbacks::AddCallbacks();
	CounterResponseEventCallbacks::AddCallbacks();
	ThreatResponseEventCallbacks::AddCallbacks();
	RejectResponseEventCallbacks::AddCallbacks();
	MotivationEventCallbacks::AddCallbacks();
	NewProposalEventCallbacks::AddCallbacks();
	ResponseEventCallbacks::AddCallbacks();
	StrategicStateEventCallbacks::AddCallbacks();
	DiplomaticStateEventCallbacks::AddCallbacks();
	ExcessCityGiftCallbacks::AddCallbacks();

	ArmyData::AssociateEventsWithOrdersDB();

	g_gevManager->AddCallback(GEV_AiBeginTurn,
		GEV_PRI_Primary,
		&s_CtpAi_BeginTurnEvent);

	g_gevManager->AddCallback(GEV_AiBeginMapAnalysis,
		GEV_PRI_Primary,
		&s_CtpAi_BeginMapAnalysis);

	g_gevManager->AddCallback(GEV_StartNegotiations,
		GEV_PRI_Primary,
		&s_CtpAi_StartNegotiationsEvent);

	g_gevManager->AddCallback(GEV_BeginScheduler,
		GEV_PRI_Pre,
		&s_CtpAi_ConsiderNuclearWar);

	g_gevManager->AddCallback(GEV_BeginScheduler,
		GEV_PRI_Primary,
		&s_CtpAi_BeginSchedulerEvent);

	g_gevManager->AddCallback(GEV_ProcessMatches,
		GEV_PRI_Primary,
		&s_CtpAi_ProcessMatchesEvent);

	g_gevManager->AddCallback(GEV_ProcessGoal,
		GEV_PRI_Primary,
		&s_CtpAi_ProcessGoalEvent);

	g_gevManager->AddCallback(GEV_FinishMatches,
		GEV_PRI_Primary,
		&s_CtpAi_FinishMatchesEvent);

	g_gevManager->AddCallback(GEV_ReconsiderGoal,
		GEV_PRI_Primary,
		&s_CtpAi_ReconsiderGoalEvent);

	g_gevManager->AddCallback(GEV_CaptureCity,
		GEV_PRI_Pre,
		&s_CtpAi_CaptureCityEvent);

	g_gevManager->AddCallback(GEV_CreateCity,
		GEV_PRI_Post,
		&s_CtpAi_CreateCityEvent);

	g_gevManager->AddCallback(GEV_Settle,
		GEV_PRI_Pre,
		&s_CtpAi_SettleEvent);

	g_gevManager->AddCallback(GEV_CityInfluenceChanged,
		GEV_PRI_Primary,
		&s_CtpAi_GrowCityEvent);

	g_gevManager->AddCallback(GEV_CreatedArmy,
		GEV_PRI_Post,
		&s_CtpAi_CreatedArmyEvent);

	g_gevManager->AddCallback(GEV_AddUnitToArmy,
		GEV_PRI_Post,
		&s_CtpAi_AddUnitToArmyEvent);

	g_gevManager->AddCallback(GEV_MoveIntoTransport,
		GEV_PRI_Pre,
		&s_CtpAi_TransportLoaded);

	g_gevManager->AddCallback(GEV_FinishUnload,
		GEV_PRI_Post,
		&s_CtpAi_FinishUnloadEvent);

	g_gevManager->AddCallback(GEV_ImprovementComplete,
		GEV_PRI_Post,
		&s_CtpAi_ImprovementComplete);

	g_gevManager->AddCallback(GEV_KillCity,
		GEV_PRI_Pre,
		&s_CtpAi_KillCityEvent);

	g_gevManager->AddCallback(GEV_NukeCityUnit,
		GEV_PRI_Post,
		&s_CtpAi_NukeCityUnit);
}

void CtpAi::CleanupEvents()
{
	ArmyData::DisassociateEventsFromOrdersDB();
}

void CtpAi::Cleanup()
{
	Scheduler::CleanupAll();
	SettleMap::s_settleMap.Cleanup();
	Governor::Cleanup();
	Diplomat::CleanupAll();
	MapAnalysis::GetMapAnalysis().Cleanup();
	AgreementMatrix::Cleanup();
}

void CtpAi::Initialize(bool initDiplomat)
{
	Resize();

	SettleMap::s_settleMap.Initialize();

	GaiaController::InitializeStatics();

	for (PLAYER_INDEX player=0; player < s_maxPlayers; player++)
	{
		Player *player_ptr = g_player[player];
		if(player_ptr == NULL) continue;

		if(initDiplomat)
		{
			Diplomat::GetDiplomat(player).Initialize();
			Diplomat::GetDiplomat(player).InitStrategicState();
		}
		Governor::GetGovernor(player).Resize( (sint16) g_theWorld->GetWidth(),
											  (sint16) g_theWorld->GetHeight(),
											  1 );
	}

	sint32 index;
	g_theDiplomacyDB->GetNamedItem("DIPLOMACY_DEFAULT", index);
	const DiplomacyRecord *default_rec = g_theDiplomacyDB->Get(index);
	for (sint32 i = PROPOSAL_NONE+1; i < PROPOSAL_MAX; i++)
	{
		Diplomat::s_proposalTypeToElemIndex[i] = 0;

		for (index = 0; index < default_rec->GetNumProposalElement(); index++)
		{

			if (strcmp(s_proposalNames[i].c_str(),default_rec->GetProposalElement(index)->GetProposal()->GetType()) == 0)
			{
				Diplomat::s_proposalTypeToElemIndex[i] = index;
				break;
			}
		}
	}

	sm_unloadOrderRec =
		g_theOrderDB->Get(g_theOrderDB->FindRecordNameIndex("ORDER_UNLOAD"));

	sm_spaceLaunchOrderRec =
		g_theOrderDB->Get(g_theOrderDB->FindRecordNameIndex("ORDER_SPACE_LAUNCH"));

	sm_disbandArmyOrderRec =
		g_theOrderDB->Get(g_theOrderDB->FindRecordNameIndex("ORDER_DISBAND_ARMY"));

	sm_moveOrderRec =
		g_theOrderDB->Get(g_theOrderDB->FindRecordNameIndex("ORDER_MOVE"));

	sm_goalDefendIndex =
		g_theGoalDB->FindRecordNameIndex("GOAL_DEFEND");

	sm_goalSeigeIndex =
		g_theGoalDB->FindRecordNameIndex("GOAL_SEIGE");

	sm_endgameWorldUnionIndex =
		g_theEndGameObjectDB->FindRecordNameIndex("ENDGAME_WORLD_UNION");

#if defined (_DEBUG) || defined(USE_LOGGING)
	CellUnitList unit_list;

	CtpAiDebug::SetDebugPlayer(1);
	CtpAiDebug::SetDebugGoalType(-1); // GOAL_SIEGE = 1, all goals = -1
	CtpAiDebug::SetDebugArmies(unit_list);

	// Use this if you need to debug a single army in RobotAstar2
	// or a city as starting pint for a trade route or road for
	// TradeAstar or CityAstar.
	// The ID you get for instance from Astar::FindPath, it will
	// be in the log before the Assert there fires. Then just
	// replace the ID here.
//	CtpAiDebug::SetDebugArmy(0xd00020ed);

#endif
}

void CtpAi::Load(CivArchive & archive)
{
	Initialize(false);

	// Analyse the map first, we need that to compute desire war in Diplomat::Load from Diplomat::LoadAll
	SPLASH_STRING("Analyse Map...");
	MapAnalysis::GetMapAnalysis().BeginTurn();

	SPLASH_STRING("Load Diplomacy...");
	Diplomat::LoadAll(archive);

	SPLASH_STRING("Compute good values...");
	g_theWorld->ComputeGoodsValues();

	SPLASH_STRING("Assign goals...");
	for (PLAYER_INDEX playerId = 0; playerId < s_maxPlayers; playerId++)
	{
		Player *    player_ptr  = g_player[playerId];
		if (player_ptr == NULL)
			continue;

		MapAnalysis::GetMapAnalysis().CalcEmpireCenter(playerId);

		sint32      num_cities  = player_ptr->m_all_cities->Num();
		for (sint32 cityIndex = 0; cityIndex < num_cities; ++cityIndex)
		{
			Unit city = player_ptr->m_all_cities->Access(cityIndex);
			Assert(city.IsValid() && city->GetCityData());

			SettleMap::s_settleMap.HandleCityGrowth(city, city.CD()->GetSizeIndex());

			city.CD()->AdjustSizeIndices();
		}

		sint32      num_armies  = player_ptr->m_all_armies->Num();
		for (sint32 armyIndex = 0; armyIndex < num_armies; ++armyIndex)
		{
			Army army = player_ptr->m_all_armies->Access(armyIndex);
			Assert(army.IsValid());

			AddAgentForArmy(army);
		}
	}

#if 0
	// Let's see how much memory this takes
	// The class Goal has the most instances in the whole game
	Goal goal;
	goal.PrintSizeOfGoalClass();
#endif
}

void CtpAi::Save(CivArchive & archive)
{
	Diplomat::SaveAll(archive);
}

//----------------------------------------------------------------------------
//
// Name       : CtpAi::RemovePlayer
//
// Description: Remove AI data of a dead player.
//
// Parameters : deadPlayerId	: index of the dead player
//
// Globals    : -
//
// Returns    : -
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
void CtpAi::RemovePlayer(const PLAYER_INDEX deadPlayerId)
{
	Assert(deadPlayerId < s_maxPlayers);

	Scheduler::GetScheduler(deadPlayerId).Cleanup();
	Governor::GetGovernor(deadPlayerId) = Governor(deadPlayerId); // We need here a valid governor

	for (PLAYER_INDEX player = 0; player < s_maxPlayers; ++player)
	{
		if (g_player[player])
		{
			Diplomat::GetDiplomat(player).InitForeigner(deadPlayerId);
			g_player[player]->ContactKilled(deadPlayerId);
			g_player[player]->CloseEmbassy(deadPlayerId);
		}
	}

	AgreementMatrix::s_agreements.ClearAgreementsInvolving(deadPlayerId);

	Diplomat::GetDiplomat(deadPlayerId).Cleanup();

	if (deadPlayerId + 1 >= s_maxPlayers)
	{
		// Last player in array
		Resize();
	}
}

void CtpAi::AddPlayer(const PLAYER_INDEX newPlayerId)
{
	Assert(g_player[newPlayerId]);

	if(newPlayerId >= s_maxPlayers)
	{
		Resize();
	}
	else
	{
		// Needed since this has been cleared in RemovePlayer
		Diplomat::GetDiplomat(newPlayerId).Resize(s_maxPlayers);
		Scheduler::GetScheduler(newPlayerId).Initialize();
	}

	Diplomat::GetDiplomat(newPlayerId).Initialize();
	Diplomat::GetDiplomat(newPlayerId).InitStrategicState();

	for (PLAYER_INDEX player = 0; player < s_maxPlayers; ++player)
	{
		if (g_player[player])
		{
			Diplomat::GetDiplomat(player).InitForeigner(newPlayerId);

			// Reset conact made as this might not have been
			// handled in RemovePlayer from save games of
			// previous versions
			// Also true for embassies
			g_player[player]->ContactKilled(newPlayerId);
			g_player[player]->CloseEmbassy(newPlayerId);
		}
	}
}

void CtpAi::BeginMapAnalysis(const PLAYER_INDEX player)
{
	if(s_maxPlayers <= 0)
		return;

	DPRINTF(k_DBG_SCHEDULER, ("PLAYER_SYNC: BeginMapAnalysis(%d), curPlayer=%d\n",
	                          player, g_selected_item->GetCurPlayer()));

	Assert(player < s_maxPlayers);
	Assert(player == g_selected_item->GetCurPlayer());
	Player * player_ptr = g_player[player];

	if(player_ptr == NULL)
		return;

	sint32 round = player_ptr->GetCurRound();
	uint32 t1 = GetTickCount();
	DPRINTF(k_DBG_AI, (LOG_SECTION_START));
	DPRINTF(k_DBG_AI, ("// MAP ANALYSIS -- Turn   %d\n", round));
	DPRINTF(k_DBG_AI, ("//                 Player %d\n", player));

	Diplomat::GetDiplomat(player).ClearEffectiveRegardCache();

	MapAnalysis::GetMapAnalysis().BeginTurn();
	DPRINTF(k_DBG_AI, ("//  elapsed time = %d ms\n", (GetTickCount() - t1)));
}

void CtpAi::BeginTurn(const PLAYER_INDEX player)
{
	if(s_maxPlayers <= 0)
		return;

	DPRINTF(k_DBG_SCHEDULER, ("PLAYER_SYNC: BeginTurn(%d), curPlayer=%d\n",
	                          player, g_selected_item->GetCurPlayer()));

	Assert(player < s_maxPlayers);
	Assert(player == g_selected_item->GetCurPlayer());
	Player * player_ptr = g_player[player];

	if(player_ptr == NULL)
		return;

	for(sint32 i = 0; i < k_MAX_PLAYERS; ++i)
	{
		if(player == i)
			continue;

		Player * other_player = g_player[player];
		if(other_player == NULL)
			continue;

		sint32 num_cities = other_player->m_all_cities->Num();
		for(sint32 c = 0; c < num_cities; c++)
		{
			Unit city = other_player->m_all_cities->Access(c);

			MapPoint pos = city->GetPos();

			g_theWorld->GetCell(pos)->m_cityHasVisibleTileImprovement = player_ptr->IsExplored(pos) || city->GetCityData()->HasAnyTileImpInRadiusAndIsExploredBy(player);
		}
	}

	sint32 round = player_ptr->GetCurRound();

	uint32 t1 = GetTickCount();

	DPRINTF(k_DBG_AI, (LOG_SECTION_START));
	DPRINTF(k_DBG_AI, ("// CHANGE GOVERNMENT -- Turn %d\n", round));
	DPRINTF(k_DBG_AI, ("//					    Player %d\n", player));

	if (player_ptr != NULL &&
		player_ptr->IsRobot() &&
		!g_network.IsClient())
	{
		sint32 government_type = Governor::GetGovernor(player).ComputeBestGovernment();
		if (government_type >= 0 && government_type != player_ptr->GetGovernmentType())

			player_ptr->SetGovernmentType(government_type);
	}

	DPRINTF(k_DBG_AI, ("//  elapsed time = %d ms\n", (GetTickCount() - t1)));

	t1 = GetTickCount();
	DPRINTF(k_DBG_AI, (LOG_SECTION_START));
	DPRINTF(k_DBG_AI, ("// PROCESS STRATEGY -- Turn %d\n", round));
	DPRINTF(k_DBG_AI, ("//					   Player %d\n", player));

	const StrategyRecord & strategy =
		Diplomat::GetDiplomat(player).GetCurrentStrategy();

	if (player_ptr &&
		player_ptr->IsRobot() &&
		!g_network.IsClient())
	{
		sint32 pw_percent   = 0;
		sint32 sci_percent  = 0;

		strategy.GetPublicWorksPercent(pw_percent);
		strategy.GetSciencePercent(sci_percent);
		sci_percent = SciencePercentForTreasury(player_ptr, sci_percent);

		player_ptr->SetMaterialsTax(pw_percent/100.0);
		player_ptr->SetTaxes(sci_percent/100.0);

		DPRINTF(k_DBG_AI, ("//  elapsed time = %d ms\n", (GetTickCount() - t1)));

		t1 = GetTickCount();
		DPRINTF(k_DBG_AI, (LOG_SECTION_START));
		DPRINTF(k_DBG_AI, ("// SET RESEARCH -- Turn %d\n", round));
		DPRINTF(k_DBG_AI, ("//                 Player %d\n", player));

		SetResearch(player);
		DPRINTF(k_DBG_AI, ("//  elapsed time = %d ms\n", (GetTickCount() - t1)));
	}

	DPRINTF(k_DBG_AI, ("//  elapsed time = %d ms\n", (GetTickCount() - t1)));

	GaiaController *gaia_controller = player_ptr->GetGaiaController();
	if(player_ptr->IsRobot()
	&& gaia_controller
	&& gaia_controller->CanBuildTowers(false)
	&& player_ptr->GetNumCities() >= player_ptr->GetGaiaController()->NumMainframesRequired() // At least we should have enough cities for all Gaia computers
	){
		t1 = GetTickCount();
		DPRINTF(k_DBG_AI, (LOG_SECTION_START));
		DPRINTF(k_DBG_AI, ("// PLACE ENDGAME INSTALLATIONS -- Turn %d\n", round));
		DPRINTF(k_DBG_AI, ("//                                Player %d\n", player));

		gaia_controller->BuildProcessingTowers();
		DPRINTF(k_DBG_AI, ("//  elapsed time = %d ms\n", (GetTickCount() - t1)));
	}

	t1 = GetTickCount();
	DPRINTF(k_DBG_AI, (LOG_SECTION_START));
	DPRINTF(k_DBG_AI, ("// PLACE TILE IMPROVEMENTS -- Turn %d\n", round));
	DPRINTF(k_DBG_AI, ("//                            Player %d\n", player));

	Governor::GetGovernor(player).PlaceTileImprovements();
	DPRINTF(k_DBG_AI, ("//  elapsed time = %d ms\n", (GetTickCount() - t1)));

	if (player_ptr->IsRobot() && !g_network.IsClient())
	{
		t1 = GetTickCount();
		DPRINTF(k_DBG_AI, (LOG_SECTION_START));
		DPRINTF(k_DBG_AI, ("// SET MILITARY READINESS -- Turn %d\n", round));
		DPRINTF(k_DBG_AI, ("//                           Player %d\n", player));

		READINESS_LEVEL level =
			(READINESS_LEVEL) Governor::GetGovernor(player).ComputeBestMilitaryReadiness();

		player_ptr->SetReadinessLevel(level, FALSE);

		DPRINTF(k_DBG_AI, ("//  elapsed time = %d ms\n", (GetTickCount() - t1)));

		t1 = GetTickCount();
		DPRINTF(k_DBG_AI, (LOG_SECTION_START));
		DPRINTF(k_DBG_AI, ("// ADJUST SLIDER SETTINGS -- Turn %d\n", round));
		DPRINTF(k_DBG_AI, ("//                           Player %d\n", player));

		Governor::SlidersSetting sliders_setting;

		Governor::GetGovernor(player).OptimizeSliders(sliders_setting);
		Governor::GetGovernor(player).SetSliders(sliders_setting, player_ptr->m_advances->HasAllAdvances());

		DPRINTF(k_DBG_AI, ("//  elapsed time = %d ms\n", (GetTickCount() - t1)));

		t1 = GetTickCount();
		DPRINTF(k_DBG_AI, (LOG_SECTION_START));
		DPRINTF(k_DBG_AI, ("// COMPUTE GOODS TRADE ROUTES -- Turn %d\n", round));
		DPRINTF(k_DBG_AI, ("//                               Player %d\n", player));

		Governor::GetGovernor(player).ManageGoodsTradeRoutes();

		DPRINTF(k_DBG_AI, ("//  elapsed time = %d ms\n", (GetTickCount() - t1)));
	}

	t1 = GetTickCount();
	DPRINTF(k_DBG_AI, (LOG_SECTION_START));
	DPRINTF(k_DBG_AI, ("// ADD SETTLE, EXPLORE, AND MISC TARGETS -- Turn %d\n", round));
	DPRINTF(k_DBG_AI, ("//                                          Player %d\n", player));

	AddSettleTargets (player);
	AddExploreTargets(player);
	AddMiscMapTargets(player);

	DPRINTF(k_DBG_AI, ("//  elapsed time = %d ms\n", (GetTickCount() - t1)));

	t1 = GetTickCount();
	DPRINTF(k_DBG_AI, (LOG_SECTION_START));
	DPRINTF(k_DBG_AI, ("// ADD ARMY, CITY, IMPROVEMENT, AND TRADE TARGETS -- Turn %d\n", round));
	DPRINTF(k_DBG_AI, ("//                                                   Player %d\n", player));

	AddGoalsForCitiesAndArmies(player);
	Scheduler::GetScheduler(player).Associate_Goals_With_Sub_Goals();
	DPRINTF(k_DBG_AI, ("//  elapsed time = %d ms\n", (GetTickCount() - t1)));

	if (player == 0 && player_ptr->IsRobot())
	{
		Player * player_ptr = g_player[player];
		Assert(player_ptr != NULL);
		sint32 num_cities = player_ptr->m_all_cities->Num();

		for (sint32 i = 0; i < num_cities; i++)
		{
			Unit city = player_ptr->m_all_cities->Access(i);
			Assert( city.IsValid() );

			CtpAi::SellRandomBuildings(city, 0.3);
		}
	}
#if defined(_DEBUG) || defined(USE_LOGGING)
	Scheduler::GetScheduler(player).PrintAllGoals();
#endif
}

//----------------------------------------------------------------------------
//
// Name       : MoveOutofCityTransportUnits
//
// Description: Move the smallest transport army out of every city?
//
// Parameters : playerId	: index of - computer - player
//
// Globals    : g_player
//              g_theWorld
//              g_gevManager
//
// Returns    : -
//
// Remark(s)  : Assumption: playerId points to a valid computer player.
//
//----------------------------------------------------------------------------
void CtpAi::MoveOutofCityTransportUnits(const PLAYER_INDEX playerId)
{
	Player *		player_ptr	= g_player[playerId];
	sint32 const	num_cities	= player_ptr->m_all_cities->Num();
	CellUnitList	garrison;

	for (sint32 i = 0; i < num_cities; ++i)
	{
		Unit		city		= player_ptr->m_all_cities->Access(i);
		Assert(city.IsValid());
		Assert(city.GetCityData());

		MapPoint	pos(city.RetPos());
		g_theWorld->GetArmy(pos, garrison);

		Army		move_army;
		sint32		min_size	= k_MAX_ARMY_SIZE;

		for (sint32 j = 0; j < garrison.Num(); ++j)
		{
			Unit const &	candidate	= garrison[j];

			if (candidate.IsValid())
			{
				Army const &	candidateArmy	= candidate.GetArmy();

				if (candidateArmy.IsValid()				&&
					candidateArmy.CanTransport()		&&
					(candidateArmy.Num() < min_size)
				   )
				{
					move_army	= candidateArmy;
					min_size	= candidateArmy.Num();
				}
			}
		}

		if (move_army.IsValid())
		{
			bool found = false;

			for (int dir = 0; !found && (dir < NOWHERE); ++dir)
			{
				MapPoint	dest;

				if (pos.GetNeighborPosition
						(static_cast<WORLD_DIRECTION>(dir), dest) &&
					move_army.CanEnter(dest)
				   )
				{
					Path * tmpPath = new Path;
					tmpPath->SetStart(pos);
					tmpPath->AddDir(static_cast<WORLD_DIRECTION>(dir));
					tmpPath->Start(pos);

					g_gevManager->AddEvent(GEV_INSERT_Tail, GEV_MoveOrder,
										   GEA_Army,		move_army,
										   GEA_Path,		tmpPath,
										   GEA_MapPoint,	dest,
										   GEA_Int,			FALSE,
										   GEA_End
										  );

					g_graphicsOptions->AddTextToArmy
						(move_army, "Transport OutOfCity", 255);

					found = true;
				}
			} // for dir
		}
	} // for i
}

//----------------------------------------------------------------------------
//
// Name       : UnGroupGarrisionUnits
//
// Description: -
//
// Parameters : playerId	: index of - computer - player
//
// Globals    : -
//
// Returns    : -
//
// Remark(s)  : Assumption: playerId points to a valid computer player.
//
//----------------------------------------------------------------------------
void CtpAi::UnGroupGarrisonUnits(const PLAYER_INDEX playerId)
{
	Player *		player_ptr = g_player[playerId];
	sint32 const	num_cities = player_ptr->m_all_cities->Num();

	CellUnitList	garrison;

	for (sint32 i = 0; i < num_cities; ++i)
	{
		Unit		city		= player_ptr->m_all_cities->Access(i);
		Assert(city.IsValid());
		Assert(city.GetCityData());

		MapPoint	pos(city.RetPos());
		g_theWorld->GetArmy(pos, garrison);

		for (sint32 j = 0; j < garrison.Num(); ++j)
		{
			//there is a problem to determine if units are in garrison or just pathing through the city
			// If fear it will also ungroup all the units of the tile (garrison points on a cellunitlist that
			// cannot know which units is group tu another.
			// Don't really affect the game, as units with a real goal and rallyrfirst will regroup them to continue... (I hope...) - Calvitix
			Unit const &	candidate	= garrison[j];

			if (candidate.IsValid())
			{
				Army const &	candidateArmy	= candidate.GetArmy();

				if (candidateArmy.IsValid()				&&
					(candidateArmy.Num() > 1)			&&
					(candidateArmy.IsEntrenched() || candidateArmy.IsEntrenching())
				   )
				{
					g_gevManager->AddEvent(GEV_INSERT_Tail, GEV_UngroupOrder,
										   GEA_Army,		candidateArmy,
										   GEA_End
										  );
				}
			}
		} // for j
	} // for i
}

// Recomputes a single city's current-garrison count/strength from scratch,
// the same way ComputeCityGarrisons does for every city once per turn, but
// scoped to one city and able to exclude a specific army - used when an
// army is relocated out of a city outside of that once-per-turn pass, so
// the incremental alternative (subtracting the relocated army's own
// defense_count from the cached total) can't go stale/negative relative
// to whatever ComputeCityGarrisons actually counted it as. Cheap to call
// here since a city can be room-made-for at most once per turn.
void CtpAi::RecomputeCityGarrison(const Unit & city, const Army & excludeArmy)
{
	Player * player_ptr = g_player[city.GetOwner()];
	Assert(player_ptr != NULL);

	double strength = 0.0;
	sint8  count    = 0;

	sint32 num_armies = player_ptr->m_all_armies->Num();
	for (sint32 armyIndex = 0; armyIndex < num_armies; ++armyIndex)
	{
		Army army = player_ptr->m_all_armies->Access(armyIndex);
		Assert(army.IsValid());

		if (army == excludeArmy || army->NumOrders() > 0)
			continue;

		if (g_theWorld->GetCity(army->RetPos()).m_id != city.m_id)
			continue;

		sint32 transports, max, empty;
		if (army->GetCargo(transports, max, empty))
			continue;

		// Only units that can actually sit still and fortify count toward
		// the city's garrison - otherwise a settler/worker idling in the
		// city (e.g. waiting to settle in another city once the map is
		// full) gets tallied as a defender, which can make the governor
		// think the garrison quota is already met. Mirrors the
		// OnlyFortifiable check goals like GOAL_GARRISON already use.
		if (!army->CanEntrench())
			continue;

		sint8 defense_count;
		sint8 tmp_count;
		float tmp;
		float defense_strength;
		army->ComputeStrength(tmp,
		                      defense_strength,
		                      tmp,
		                      defense_count,
		                      tmp_count,
		                      tmp,
		                      tmp,
		                      tmp,
		                      tmp,
		                      false // check
		                     );

		defense_strength += static_cast<float>(city.GetDefendersBonus() * static_cast<double>(defense_count));

		strength += defense_strength;
		count    += defense_count;
	}

	city->GetCityData()->SetCurrentGarrisonStrength(strength);
	city->GetCityData()->SetCurrentGarrison(count);
}

void CtpAi::MakeRoomForNewUnits(const PLAYER_INDEX playerId)
{

	Player * player_ptr = g_player[playerId];
	Assert(player_ptr != NULL);
	sint32 num_cities = player_ptr->m_all_cities->Num();

	CellUnitList garrison;

	sint32 j;
	MapPoint dest;
	for (sint32 i = 0; i < num_cities; i++)
	{
		Unit        city    = player_ptr->m_all_cities->Access(i);
		Assert(city.IsValid() && city->GetCityData());

		MapPoint    pos     = city.RetPos();
		g_theWorld->GetArmy(pos, garrison);
		if ((garrison.Num() >= k_MAX_ARMY_SIZE) &&
			city.CD()->GetBuildQueue() &&
			city.CD()->GetBuildQueue()->GetLen() > 0 &&
			city.CD()->GetBuildQueue()->GetHead() &&
			city.CD()->GetBuildQueue()->GetHead()->m_category == k_GAME_OBJ_TYPE_UNIT)
		{

			Army    move_army;
			Army    fallback_army;
			sint32  min_size = k_MAX_ARMY_SIZE;
			for (j = 0; j < garrison.Num(); j++)
			{
				Army candidate = garrison.Access(j).GetArmy();
				if (fallback_army.m_id == 0x0)
				{
					fallback_army = candidate;
				}
				if (candidate.Num() < min_size)
				{
					min_size = candidate.Num();
					move_army = candidate;
				}
			}

			if (move_army.m_id == 0x0)
			{
				// Every army garrisoned here is already at k_MAX_ARMY_SIZE
				// (e.g. repeated grouping merged the whole garrison into
				// one maxed-out stack, as seen in a playtest: 12 garrison
				// units, all the same single army) - there's no smaller
				// candidate to prefer, but relocating one is still the
				// whole point of this function, so fall back to whichever
				// garrisoned army we saw first instead of giving up.
				// garrison.Num() >= k_MAX_ARMY_SIZE (the condition that got
				// us into this block) guarantees at least one iteration
				// above, so fallback_army is always set here.
				move_army = fallback_army;
				Assert(move_army.m_id != 0x0);

				for (j = 0; j < garrison.Num(); j++)
				{
					DPRINTF(k_DBG_AI,
						("\tMakeRoomForNewUnits: no army smaller than k_MAX_ARMY_SIZE (%d), falling back to the first one seen - player %d, city %s at (%d,%d), garrison unit %d: army 0x%lx, army.Num()=%d\n",
						 k_MAX_ARMY_SIZE, playerId, city.GetName(), pos.x, pos.y,
						 j, garrison.Access(j).GetArmy().m_id, garrison.Access(j).GetArmy().Num()));
				}
			}

			for (j = 0; j < NOWHERE; j++)
			{
				if(pos.GetNeighborPosition((WORLD_DIRECTION)j, dest))
				{
					if (move_army.CanEnter(dest))
					{
						Path *tmpPath = new Path;
						tmpPath->SetStart(pos);
						tmpPath->AddDir((WORLD_DIRECTION)j);
						tmpPath->Start(pos);

						g_gevManager->AddEvent(GEV_INSERT_Tail, GEV_MoveOrder,
							GEA_Army, move_army,
							GEA_Path, tmpPath,
							GEA_MapPoint, dest,
							GEA_Int, FALSE,
							GEA_End);

						g_graphicsOptions->AddTextToArmy(move_army, "MakeRoom", 255);

						// Recompute from scratch (excluding move_army, which
						// is on its way out) rather than subtracting its
						// defense_count from the cached total - that total
						// only reflects idle, non-cargo armies as of this
						// turn's ComputeCityGarrisons pass, which move_army
						// may not have been part of, so the subtraction
						// could underflow (see citydata.cpp's
						// Assert(value >= 0) in SetCurrentGarrison).
						RecomputeCityGarrison(city, move_army);

						break;
					}
				}
			}
		}
	}
}

void CtpAi::FinishBeginTurn(const PLAYER_INDEX player)
{
	Assert(player < s_maxPlayers);
	if (!g_player[player])
		return;

	if (g_network.IsActive() && !g_network.IsLocalPlayer(player))
		return;

	sint32 round = g_player[player]->GetCurRound();

	// @ToDo move to the end of the AI turn, because we need the amount of needed transporters
	time_t  t1 = GetTickCount();
	DPRINTF(k_DBG_AI, (LOG_SECTION_START));
	DPRINTF(k_DBG_AI, ("// FILL EMPTY BUILD QUEUES -- Turn %d\n", round));
	DPRINTF(k_DBG_AI, ("//                    Player %d\n", player));
	if (Player::IsThisPlayerARobot(player))
	{
		CtpAi::MakeRoomForNewUnits(player);
#if 0
		// No idea if this should be done like this,
		// transport can also move out sleeping units
		// to execute the new action :
		CtpAi::MoveOutofCityTransportUnits(player);

		CtpAi::UnGroupGarrisonUnits(player);
#endif
	}

	Governor::GetGovernor(player).FillEmptyBuildQueues();
	DPRINTF(k_DBG_AI, ("//  elapsed time = %d ms\n", (GetTickCount() - t1)  ));

	t1 = GetTickCount();
	DPRINTF(k_DBG_AI, (LOG_SECTION_START));
	DPRINTF(k_DBG_AI, ("// COMPUTE GARRISONS -- Turn %d\n", round));
	DPRINTF(k_DBG_AI, ("//                      Player %d\n", player));
	CtpAi::ComputeCityGarrisons(player);
	DPRINTF(k_DBG_AI, ("//  elapsed time = %d ms\n", (GetTickCount() - t1)  ));

	t1 = GetTickCount();
	DPRINTF(k_DBG_AI, (LOG_SECTION_START));
	DPRINTF(k_DBG_AI, ("// ASSIGN POPULATIONS -- Turn %d\n", round));
	DPRINTF(k_DBG_AI, ("//						 Player %d\n", player));
	Governor::GetGovernor(player).AssignPopulations();
	DPRINTF(k_DBG_AI, ("//  elapsed time = %d ms\n", (GetTickCount() - t1)  ));
}

void CtpAi::NetworkClientBeginTurn(PLAYER_INDEX player)
{
	if(g_network.IsClient() && g_network.IsLocalPlayer(player) &&
	   Player::IsThisPlayerARobot(player)) {
		Player *player_ptr = g_player[player];

		sint32 government_type = Governor::GetGovernor(player).ComputeBestGovernment();
		if (government_type >= 0 && government_type != player_ptr->GetGovernmentType())

			player_ptr->SetGovernmentType(government_type);

		{
			sint32 pw_percent;
			sint32 sci_percent;

			const StrategyRecord & strategy =
				Diplomat::GetDiplomat(player).GetCurrentStrategy();

			strategy.GetPublicWorksPercent(pw_percent);
			strategy.GetSciencePercent(sci_percent);
			sci_percent = SciencePercentForTreasury(player_ptr, sci_percent);

			player_ptr->SetMaterialsTax(pw_percent/100.0);
			player_ptr->SetTaxes(sci_percent/100.0);

			DPRINTF(k_DBG_AI, (LOG_SECTION_START));
			DPRINTF(k_DBG_AI, ("// SET RESEARCH -- Turn %d\n", g_player[player]->m_current_round));
			DPRINTF(k_DBG_AI, ("//                 Player %d\n", player));

			SetResearch(player);
		}

		DPRINTF(k_DBG_AI, (LOG_SECTION_START));
		DPRINTF(k_DBG_AI, ("// SET MILITARY READINESS -- Turn %d\n", g_player[player]->m_current_round));
		DPRINTF(k_DBG_AI, ("//						     Player %d\n", player));

		READINESS_LEVEL level =
			(READINESS_LEVEL) Governor::GetGovernor(player).ComputeBestMilitaryReadiness();

		player_ptr->SetReadinessLevel(level, FALSE);

		DPRINTF(k_DBG_AI, (LOG_SECTION_START));
		DPRINTF(k_DBG_AI, ("// ADJUST SLIDER SETTINGS -- Turn %d\n", g_player[player]->m_current_round));
		DPRINTF(k_DBG_AI, ("//						     Player %d\n", player));

		Governor::SlidersSetting sliders_setting;

		Governor::GetGovernor(player).OptimizeSliders(sliders_setting);
		Governor::GetGovernor(player).SetSliders(sliders_setting, player_ptr->m_advances->HasAllAdvances());

		DPRINTF(k_DBG_AI, (LOG_SECTION_START));
		DPRINTF(k_DBG_AI, ("// COMPUTE GOODS TRADE ROUTES -- Turn %d\n", g_player[player]->m_current_round));
		DPRINTF(k_DBG_AI, ("//				 			     Player %d\n", player));

		Governor::GetGovernor(player).ManageGoodsTradeRoutes();
	}
}

void CtpAi::Resize()
{
	s_maxPlayers = 0;

	for(sint32 index = 0; index < k_MAX_PLAYERS; ++index)
	{
		if(g_player[index])
		{
			s_maxPlayers = std::max<sint32>(index + 1, s_maxPlayers);
		}
	}
	Assert(s_maxPlayers > 0);

#if 0 /// @todo Finish modification of Ai/strategy code before activating this
    Assert(g_theGoalDB);
    size_t const goalTypeCount =
        g_theGoalDB ? static_cast<size_t>(g_theGoalDB->NumRecords()) : 0;
    Scheduler::ResizeAll(s_maxPlayers, goalTypeCount);
#else
    Scheduler::ResizeAll(s_maxPlayers);
#endif

	AgreementMatrix::s_agreements.Resize(s_maxPlayers);

	sint16 resolution = 10;
	MapAnalysis::GetMapAnalysis().Resize( s_maxPlayers,
										  (sint16) g_theWorld->GetWidth(),
										  (sint16) g_theWorld->GetHeight(),
										  resolution);

  Diplomat::ResizeAll(s_maxPlayers);

	Governor::ResizeAll(s_maxPlayers);
}

void CtpAi::AddExploreTargets(const PLAYER_INDEX playerId)
{
	Goal newGoal;

	Scheduler & scheduler = Scheduler::GetScheduler(playerId);
	const StrategyRecord & strategy =
		Diplomat::GetDiplomat(playerId).GetCurrentStrategy();

	Player *player_ptr = g_player[playerId];
	Assert(player_ptr);

	//Added by Martin Gühmann explore resolution is now constant
	sint16 explore_res = EXPLORE_RESOLUTION;
	for (sint16 goal_element = 0; goal_element < strategy.GetNumGoalElement(); goal_element++)
	{
		const StrategyRecord::GoalElement *
		            goal_element_ptr    = strategy.GetGoalElement(goal_element);
		GOAL_TYPE   goal_type           = static_cast<GOAL_TYPE>(goal_element_ptr->GetGoalIndex());

		Assert(goal_type >= 0);

		if ( !g_theGoalDB->Get(goal_type)->GetTargetTypeUnexplored() )
			continue;

		// Add goals every turn (and not just when there isn't
		// anymore (if one goal remains and isn't satisfied,
		// it can freeze all the goals of this type) - Calvitix
		if (scheduler.CountGoalsOfType(goal_type) > (goal_element_ptr->GetMaxEval()/3))
			continue;

		if (g_player[playerId]->m_civilisation->GetCivilisation() == 0)
			continue;

		MapPoint pos;
		for ( pos.x = 0; pos.x <  g_theWorld->GetWidth(); pos.x += explore_res)
		{
			for (pos.y = 0; pos.y <  g_theWorld->GetHeight(); pos.y += explore_res)
			{
				if (player_ptr->IsExplored(pos))
					continue;

				// Something better has to be found than just selecting some
				// points on the map for exploration targets.
				// After completion of one exploration goal a human player
				// goes to the next cell on the map,
				// in most cases a neighbour tile.
				newGoal.SetBasics(playerId, goal_type, pos);
				scheduler.Add_New_Goal(newGoal);
			}
		}
	}
}

void CtpAi::AddSettleTargets(const PLAYER_INDEX playerId)
{
	Scheduler & scheduler = Scheduler::GetScheduler(playerId);
	const StrategyRecord & strategy =
		Diplomat::GetDiplomat(playerId).GetCurrentStrategy();

	Player *player_ptr = g_player[playerId];
	Assert(player_ptr);
	if (player_ptr == NULL)
		return;

	Goal newGoal;
	SettleMap::SettleTargetList targets;
	SettleMap::s_settleMap.GetSettleTargets(playerId, targets);

	for (sint16 goal_element = 0; goal_element < strategy.GetNumGoalElement(); goal_element++)
	{
		const StrategyRecord::GoalElement *
		            goal_element_ptr    = strategy.GetGoalElement(goal_element);
		GOAL_TYPE   goal_type           = static_cast<GOAL_TYPE>(goal_element_ptr->GetGoalIndex());
		Assert(goal_type >= 0);

		if ( !g_theGoalDB->Get(goal_type)->GetTargetTypeSettleLand() &&
			 !g_theGoalDB->Get(goal_type)->GetTargetTypeSettleSea() )
			continue;

		// Remove any settle goals if we have no units for them
		if (targets.empty())
		{
			scheduler.Remove_Goals_Type(goal_type);
			continue;
		}

		// Get rid of any goals that are not was to settle any more, because they
		// are not on the new settle targets list.
		Scheduler::Sorted_Goal_List sortetGoalList = scheduler.GetGoalsOfType(goal_type);

		for (SettleMap::SettleTargetList::iterator iter = targets.begin();
		     iter != targets.end();
		     ++iter
		    )
		{
			Scheduler::Sorted_Goal_Iter goalIter =
				sortetGoalList.begin();

			// Remove everything from this copy of the goals list we want to keep.
			while (goalIter != sortetGoalList.end())
			{
				Goal_ptr goal = goalIter->second;
				if (goal->Get_Target_Pos() == iter->m_pos)
				{
					sortetGoalList.erase(goalIter);
					break;
				}
				goalIter++;
			}
		}

		// Get rid of the goals we want to delete
		Scheduler::Sorted_Goal_Iter goalIter =
			sortetGoalList.begin();

		while (goalIter != sortetGoalList.end())
		{
			scheduler.Remove_Goal(goalIter->second);
			goalIter = sortetGoalList.erase(goalIter);
		}

		// Add new settle goals
		sint32  max_desired_goals = static_cast<sint32>(targets.size());
		sint32  desired_goals     = max_desired_goals;

		for (SettleMap::SettleTargetList::iterator iter = targets.begin();
		     iter != targets.end() && (desired_goals > 0);
		     ++iter
		    )
		{
			SettleMap::SettleTarget settle_target = *iter;

			if ( (!g_theWorld->IsWater(settle_target.m_pos)) &&
				 (g_theGoalDB->Get(goal_type)->GetTargetTypeSettleLand()) ||
				 (g_theWorld->IsWater(settle_target.m_pos)) &&
				 (g_theGoalDB->Get(goal_type)->GetTargetTypeSettleSea()))
			{
				newGoal.SetBasics(playerId, goal_type, settle_target.m_pos);
				scheduler.Add_New_Goal(newGoal);

				uint8   magnitude = (uint8) (((max_desired_goals - desired_goals) * 255) / max_desired_goals);
				char buf[10];
				sprintf(buf, "%4.0f", settle_target.m_value);
				g_graphicsOptions->AddTextToCell(settle_target.m_pos, buf, magnitude, playerId);

				desired_goals--;
			}
		}
	}
}

void CtpAi::AddMiscMapTargets(const PLAYER_INDEX playerId)
{
	Scheduler & scheduler = Scheduler::GetScheduler(playerId);
	const StrategyRecord & strategy =
		Diplomat::GetDiplomat(playerId).GetCurrentStrategy();

	Player *player_ptr = g_player[playerId];
	Assert(player_ptr);

	Goal newGoal;

	for (sint32 goal_element = 0; goal_element < strategy.GetNumGoalElement(); goal_element++)
	{
		const StrategyRecord::GoalElement *
		            goal_element_ptr    = strategy.GetGoalElement(goal_element);
		GOAL_TYPE   goal_type           = static_cast<GOAL_TYPE>(goal_element_ptr->GetGoalIndex());
		Assert(goal_type >= 0);

		if ( !g_theGoalDB->Get(goal_type)->GetTargetTypeGoodyHut() &&
			 !g_theGoalDB->Get(goal_type)->GetTargetTypeChokePoint())
			 continue;

		// Add goals if there is only half or less goals remaining (and not just when there isn't anymore (if one goal remains and isn't satisfied,
		// it can freeze all the goals of this type) - Calvitix
		if (scheduler.CountGoalsOfType(goal_type) > (goal_element_ptr->GetMaxEval()/3))
			continue;

		if (g_player[playerId]->m_civilisation->GetCivilisation() == 0)
			continue;

		MapPoint pos;
		for ( pos.x = 0; pos.x < g_theWorld->GetWidth(); pos.x++)
		{
			for (pos.y = 0; pos.y < g_theWorld->GetHeight(); pos.y++)
			{
				Cell * cell = g_theWorld->GetCell(pos);
				if (cell->GetIsChokePoint() &&
					g_theGoalDB->Get(goal_type)->GetTargetTypeChokePoint())
				{
					newGoal.SetBasics(playerId, goal_type, pos);
					scheduler.Add_New_Goal(newGoal);
				}

				if (cell->GetGoodyHut())
				{
					newGoal.SetBasics(playerId, goal_type, pos);
					scheduler.Add_New_Goal(newGoal);
				}
			}
		}
	}
}

void CtpAi::ComputeCityGarrisons(const PLAYER_INDEX playerId )
{
	Player *player_ptr = g_player[playerId];
	Assert(player_ptr != NULL);

	const StrategyRecord & strategy =
		Diplomat::GetDiplomat(playerId).GetCurrentStrategy();

	sint32 offensive_garrison = strategy.GetOffensiveGarrisonCount();
	sint32 defensive_garrison = strategy.GetDefensiveGarrisonCount();
	sint32 ranged_garrison    = strategy.GetRangedGarrisonCount();
	sint32 flanker_garrison   = strategy.GetFlankerGarrisonCount();
	sint32 min_garrison = offensive_garrison + defensive_garrison + ranged_garrison + flanker_garrison;

	const StrategyRecord::ForceMatch *  force_match;
	if(strategy.HasGarrison())
		strategy.GetGarrison(force_match);
	else
		strategy.GetDefensive(force_match);

	double const threatFactor = force_match->GetDefenseMatch();

	sint32 num_cities = player_ptr->m_all_cities->Num();
	for (sint32 cityIndex = 0; cityIndex < num_cities; ++cityIndex)
	{
		Unit city = player_ptr->m_all_cities->Access(cityIndex);
		Assert( city.IsValid() );

		CityData *  cityData    = city->GetCityData();
		Assert( cityData );

		MapPoint pos = city.RetPos();
		double threat = MapAnalysis::GetMapAnalysis().GetThreat(playerId, pos) * threatFactor;
		cityData->SetNeededGarrisonStrength(threat);

		sint32 slave_garrison = cityData->SlaveCount() / g_theConstDB->Get(0)->GetSlavesPerMilitaryUnit();
		cityData->SetNeededGarrison(std::max<sint32>(slave_garrison, min_garrison));

		cityData->SetCurrentGarrisonStrength(0.0);
		cityData->SetCurrentGarrison(0);
	}

	sint32 num_armies = player_ptr->m_all_armies->Num();
	for (sint32 armyIndex = 0; armyIndex < num_armies; ++armyIndex)
	{
		Army army = player_ptr->m_all_armies->Access(armyIndex);
		Assert( army.IsValid() );

		if (army->NumOrders() > 0)
			continue;

		MapPoint pos = army->RetPos();
		Unit city = g_theWorld->GetCity(pos);
		if (city.m_id == 0)
			continue;

		sint32 transports,max,empty;
		if (army->GetCargo(transports, max, empty))
			continue;

		// See RecomputeCityGarrison: only count units that can actually
		// fortify in place toward the city's garrison.
		if (!army->CanEntrench())
			continue;

		sint8 defense_count;
		sint8 tmp_count;
		float tmp;
		float defense_strength;
		army->ComputeStrength(tmp,
		                      defense_strength,
		                      tmp,
		                      defense_count,
		                      tmp_count,
		                      tmp,
		                      tmp,
		                      tmp,
		                      tmp,
		                      false // check
		                     );

		defense_strength += static_cast<float>(city.GetDefendersBonus() * static_cast<double>(defense_count));

		double prev_city_defense = city->GetCityData()->GetCurrentGarrisonStrength();
		city->GetCityData()->SetCurrentGarrisonStrength( prev_city_defense + defense_strength );
		sint8 prev_garrison = city->GetCityData()->GetCurrentGarrison();
		city->GetCityData()->SetCurrentGarrison( prev_garrison + defense_count );
	}
}

bool CtpAi::GetNearestAircraftCarrier(const Army & army, MapPoint & carrier_pos, double & distance)
{
	Player *player_ptr = g_player[army->GetOwner()];
	Assert(player_ptr);

	sint32 num_armies = player_ptr->m_all_armies->Num();
	sint32 max_squared_dist = (g_theWorld->GetWidth() * g_theWorld->GetHeight());
	max_squared_dist *= max_squared_dist;
	sint32 squared_distance = max_squared_dist;

	for(sint32 i = 0; i < num_armies; i++)
	{
		Army    tmp_army = player_ptr->m_all_armies->Access(i);
		Assert( tmp_army.IsValid() );
		if( !tmp_army.IsValid() )
			continue;

		// Was tmp_army->CanMoveIntoThisTransport(*tmp_army.GetData()) - a
		// candidate asking itself "can I move into a transport matching my
		// own composition", unrelated to whether the searching plane
		// (army, this function's own parameter) could actually board it.
		if(!army->CanMoveIntoThisTransport(*tmp_army.GetData()))
			continue;

		sint32 tmp_squared_distance = MapPoint::GetSquaredDistance(tmp_army->RetPos(), army->RetPos());
		if(tmp_squared_distance < squared_distance)
		{
			squared_distance = tmp_squared_distance;
			carrier_pos      = tmp_army->RetPos();
		}
	}

	// Was never written at all - the caller (GetNearestRefuel) read
	// whatever its own 'distance' local happened to still hold from the
	// immediately preceding GetNearestCity() call, then reported that
	// stale value alongside this function's own (separately correct)
	// carrier_pos as if they were one coherent result. The caller does
	// its own sqrt() on this, matching GetNearestAirfield's squared-
	// distance convention.
	distance = squared_distance;

	return (squared_distance < max_squared_dist);
}

bool CtpAi::GetNearestRefuel(const Army & army, const MapPoint & start_pos, MapPoint & refueling_pos, sint32 & refueling_distance, bool report_if_unreachable)
{
	Player *player = g_player[army->GetOwner()];
	Assert(player);

	sint32 num_tiles_to_half;
	sint32 num_tiles_to_empty;
	army->CalcRemainingFuelTiles(num_tiles_to_half, num_tiles_to_empty);

	refueling_distance = -1;

	bool found = false;

	Unit city;
	double distance;
	if (player->GetNearestCity(start_pos, city, distance, false, -1, true, army->Num()))
	{
		refueling_distance = static_cast<sint32>(distance);
		refueling_pos = city.RetPos();
		// <= not <: a plane that reaches the refuel point on its very last
		// tile of fuel still makes it - landing on a city/carrier/airfield
		// refuels it. Strict < stranded planes sitting exactly one tile
		// from a refuel point with exactly one tile of fuel left.
		found = (refueling_distance <= num_tiles_to_empty);
	}

	MapPoint tmp_pos;
	if (!found && CtpAi::GetNearestAircraftCarrier(army, tmp_pos, distance))
	{
		distance = sqrt(distance);

		if (refueling_distance < 0 || distance < refueling_distance)
		{
			refueling_distance = static_cast<sint32>(distance);
			refueling_pos = tmp_pos;
			found = (refueling_distance <= num_tiles_to_empty);  // <= : see GetNearestCity branch above
		}
	}

	if (!found && player->GetNearestAirfield(start_pos, tmp_pos))
	{
		distance = MapPoint::GetSquaredDistance(start_pos, tmp_pos);
		distance = sqrt(distance);
		if (refueling_distance < 0 || distance < refueling_distance)
		{
			refueling_distance = static_cast<sint32>(distance);
			refueling_pos = tmp_pos;
			found = (refueling_distance <= num_tiles_to_empty);  // <= : see GetNearestCity branch above
		}
	}

	if (refueling_distance < 0)
	{
		// No city (with room), aircraft carrier, or airfield was found at
		// all - can be a legitimate dead end (e.g. a near-eliminated
		// player with no cities/carriers/airfields left), not necessarily
		// a bug. Log the player's actual counts to tell the two apart.
		//
		// Skipped for Pretest_Bid's feasibility-check call (start_pos a
		// hypothetical candidate target, not the army's real position):
		// there, "unreachable" is the routine, expected way of rejecting
		// an infeasible candidate, not a bug - logging/asserting on it
		// just spams every rejected candidate the AI ever considers.
		if (report_if_unreachable)
		{
			DPRINTF(k_DBG_AI,
				("\tGetNearestRefuel: no refuel destination at all - player %d, army 0x%lx, start (%d,%d), num_tiles_to_half=%d, num_tiles_to_empty=%d, city count=%d\n",
				 army->GetOwner(), army.m_id, start_pos.x, start_pos.y,
				 num_tiles_to_half, num_tiles_to_empty,
				 player->m_all_cities ? player->m_all_cities->Num() : -1));

			bool NO_REFUEL_DESTINATION = false;
			Assert(NO_REFUEL_DESTINATION);
		}
		return false;
	}

	if (!found)
	{
		// A city, carrier or airfield was found, but it's farther away
		// than num_tiles_to_empty - the plane would run dry before
		// reaching it. Report this as unreachable too, rather than
		// letting the caller path toward a destination it can never
		// actually get to. See report_if_unreachable comment above.
		if (report_if_unreachable)
		{
			DPRINTF(k_DBG_AI,
				("\tGetNearestRefuel: nearest destination is out of fuel range - player %d, army 0x%lx, start (%d,%d), refueling_pos (%d,%d), refueling_distance=%d, num_tiles_to_half=%d, num_tiles_to_empty=%d\n",
				 army->GetOwner(), army.m_id, start_pos.x, start_pos.y,
				 refueling_pos.x, refueling_pos.y, refueling_distance,
				 num_tiles_to_half, num_tiles_to_empty));

			bool NO_REFUEL_IN_RANGE = false;
			Assert(NO_REFUEL_IN_RANGE);
		}
		return false;
	}
	return true;
}

bool CtpAi::RefuelAirplane(const Army & army)
{
	sint32 num_tiles_to_half;
	sint32 num_tiles_to_empty;
	army->CalcRemainingFuelTiles(num_tiles_to_half, num_tiles_to_empty);

	MapPoint pos;
	if (num_tiles_to_half > 0 && army->GetNextPathPoint(pos))
		return false;

	MapPoint start_pos = army->RetPos();
	Unit city = g_theWorld->GetCity(start_pos);
	if (city.IsValid())
		return false;

	MapPoint refueling_pos;
	sint32 refueling_distance;
	if (!CtpAi::GetNearestRefuel(army, start_pos, refueling_pos, refueling_distance))
		return false;

	// GetNearestRefuel also considers aircraft carriers, not just cities
	// (already excluded above) - a plane already parked on a carrier gets
	// refueling_pos == start_pos, at distance 0. Unlike Agent::FindPath's
	// wrapper (used elsewhere), RobotAstar2::s_aiPathing.FindPath below has
	// no "already there" shortcut and fails outright on a zero-distance
	// request (NO_REFUEL_PATH, confirmed via this exact case in a
	// playtest log). Nothing to path to when already at the destination.
	if (refueling_pos == start_pos)
		return false;

	float const trans_max_r = 0.8f;
	Path new_path;
	float total_cost;
	if (! RobotAstar2::s_aiPathing.FindPath(RobotAstar2::PATH_TYPE_DEFAULT,
		army,
		army->GetMovementType(),
		start_pos,
		refueling_pos,
		true,
		trans_max_r,
		new_path,
		total_cost))
	{
		Unit refuelCity = g_theWorld->GetCity(refueling_pos);

		// Track repeated failures per army so a single log line shows
		// whether this is a one-off or the same army stuck retrying the
		// same failing refuel order turn after turn (the stuck-move-order
		// pattern already seen for the plain NO_REFUEL_DESTINATION case).
		static std::map<uint32, std::pair<sint32, sint32> > s_lastFailure; // army id -> (round, consecutive count)
		sint32 const curRound = g_turn->GetRound();
		std::pair<sint32, sint32> & entry = s_lastFailure[army.m_id];
		entry.second = (entry.first == curRound - 1) ? (entry.second + 1) : 1;
		entry.first = curRound;

		DPRINTF(k_DBG_AI,
		    ("\tRefuelAirplane: no path to refueling_pos (%d,%d) - player %d, army 0x%lx, start (%d,%d), refueling_distance=%d, num_tiles_to_half=%d, num_tiles_to_empty=%d, cell units there=%d, isCity=%d, cityOwner=%d, consecutive failures=%d\n",
		     refueling_pos.x, refueling_pos.y, army->GetOwner(), army.m_id, start_pos.x, start_pos.y, refueling_distance,
		     num_tiles_to_half, num_tiles_to_empty,
		     g_theWorld->GetCell(refueling_pos)->GetNumUnits(),
		     refuelCity.IsValid(),
		     refuelCity.IsValid() ? refuelCity.GetOwner() : -1,
		     entry.second));

		bool NO_REFUEL_PATH = false;
		Assert(NO_REFUEL_PATH);
		return false;
	}

	Path *tmpPath = new Path(new_path);
	MapPoint target_pos = tmpPath->GetEnd();

	g_gevManager->AddEvent(GEV_INSERT_Tail, GEV_MoveOrder,
		GEA_Army, army,
		GEA_Path, tmpPath,
		GEA_MapPoint, target_pos,
		GEA_Int, FALSE,
		GEA_End);

	g_graphicsOptions->AddTextToArmy(army, "Refuel", 255);
	return true;
}

void CtpAi::ExecuteOpportunityActions(const PLAYER_INDEX player)
{
	Player *player_ptr = g_player[player];
	Assert(player_ptr);
	if (player_ptr == NULL)
		return;

	sint32 num_armies = player_ptr->m_all_armies->Num();
	for (sint32 i = 0; i < num_armies; i++)
	{
		Army army = player_ptr->m_all_armies->Access(i);
		Assert( army.IsValid() );
		if ( !army.IsValid() )
			continue;

		// An idle plane out in the field flies back to refuel before it
		// looks for something to bombard: a bombard order used to keep it
		// from the refuel order below, and it ran out of fuel (civctp2 #180).
		bool const has_fuel = (army->GetMinFuel() != 0x7fffffff);
		if (has_fuel
		&&  army->NumOrders() == 0
		&& !g_theWorld->GetCity(army->RetPos()).IsValid()
		){
			// The move order is an event, it is not in the army's orders yet.
			if (CtpAi::RefuelAirplane(army))
				continue;
		}

		// First get max bombard range
		sint32 min_rge = 0;
		sint32 max_rge = 0;
		army->GetBombardRange(min_rge, max_rge);

		// Army is available and can bombard, so find enemies
		if(max_rge && army->NumOrders() == 0)
		{
			CtpAi::BombardNearbyEnemies(army, max_rge);
		}

		if(army->NumOrders() == 0)
		{
			ExpellAdjacentUnits(army);
		}

		if(army->NumOrders() == 0)
		{
			StrikeAdjacentWeakEnemy(army);
		}

		// If we don't have anything to do then we may refuel, otherwise we do something and crash
		if (army->GetMinFuel() != 0x7fffffff &&
			army->GetOrder(0) == NULL)
		{
				CtpAi::RefuelAirplane(army);
				continue;
		}

		if (army->NumOrders() > 0)
			continue;

		if(army.CanEntrench())
		{
			// We need to find something more interesting to do here
			g_gevManager->AddEvent( GEV_INSERT_AfterCurrent,
									GEV_EntrenchOrder,
									GEA_Army, army.m_id,
									GEA_End);
		}
		// No sleep fallback here: this function only ever runs for robot
		// players (see the IsRobot() check above), and sleeping is purely
		// a human-UI convenience (skip this unit in the "next unmoved
		// unit" cycle) that also hides the unit on the map. The scheduler
		// re-evaluates every army's goals every turn regardless of sleep
		// state, so it buys the AI nothing - just leave a non-entrenching
		// idle army without a new order.
	}

	CtpAi::SpendGoldToRushBuy(player);
}

const OrderRecord * CtpAi::GetUnloadOrder()
{
	return sm_unloadOrderRec;
}

const OrderRecord * CtpAi::GetSpaceLaunchOrder()
{
	return sm_spaceLaunchOrderRec;
}

const OrderRecord * CtpAi::GetDisbandArmyOrder()
{
	return sm_disbandArmyOrderRec;
}

const OrderRecord * CtpAi::GetMoveOrder()
{
	return sm_moveOrderRec;
}

const sint32 CtpAi::GetGoalDefendIndex()
{
	return sm_goalDefendIndex;
}

const sint32 CtpAi::GetGoalSeigeIndex()
{
	return sm_goalSeigeIndex;
}

const sint32 CtpAi::GetEndgameWorldUnionIndex()
{
	return sm_endgameWorldUnionIndex;
}

// The strategy's science percent, or as much science as the government
// allows while the treasury holds more than 25 turns of expenses (and at
// least 500 gold): gold that only piles up is better spent on research.
sint32 CtpAi::SciencePercentForTreasury(Player * player_ptr, sint32 sci_percent)
{
	sint32 income, cleric, crime, maintenance, wages, science, old_savings, savings;
	player_ptr->m_gold->GetGoldLevels(&income, &cleric, &crime, &maintenance,
	                                  &wages, &science, &old_savings, &savings);

	sint32 const gold     = player_ptr->m_gold->GetLevel();
	sint32 const expenses = maintenance + wages;
	if (gold >= 500 && gold > 25 * expenses)
	{
		return 100;
	}

	return sci_percent;
}

void CtpAi::SetResearch(const PLAYER_INDEX player)
{
	Player *player_ptr = g_player[player];
	Assert(player_ptr && player_ptr->m_advances);
	if (player_ptr == NULL || player_ptr->m_advances == NULL)
		return;

	if(!Diplomat::HasDiplomat(player)) return;

	const StrategyRecord & strategy =
		Diplomat::GetDiplomat(player).GetCurrentStrategy();
	const AdvanceListRecord * advance_list =
		strategy.GetResearchPtr();
	Assert(advance_list);
	if (advance_list == NULL)
		return;

	AdvanceType advance_index = -1;
	for (sint32 i = 0; i < advance_list->GetNumAdvance(); i++)
	{
		advance_index = advance_list->GetAdvance(i)->GetIndex();
		if (player_ptr->m_advances->CanResearch(advance_index))
		{
			bool stop_research = false;
			sint32 foreignerId;
			for (foreignerId = 1; foreignerId < CtpAi::s_maxPlayers; foreignerId++)
			{
				if (foreignerId == player)
					continue;

				const ai::Agreement	& agreement =
					AgreementMatrix::s_agreements.GetAgreement(player, foreignerId, PROPOSAL_OFFER_STOP_RESEARCH);

				if (agreement.start != -1 && agreement.end == -1)
				{
					if (agreement.proposal.first_arg.advanceType == advance_index)
					{
						stop_research = true;
						break;
					}
				}
			}

			if (stop_research)
			{
				sint32 duration =
					AgreementMatrix::s_agreements.GetAgreementDuration(player, foreignerId, PROPOSAL_OFFER_STOP_RESEARCH);

				if (Diplomat::GetDiplomat(player).GetPersonality()->GetTrustworthinessChaotic())
					break;

				else if (Diplomat::GetDiplomat(player).GetPersonality()->GetTrustworthinessLawful() &&
					duration > 50)
					break;

				else if (duration > 20)
					break;

				continue;
			}

			break;
		}
	}

	if (advance_index < g_theAdvanceDB->NumRecords() && player_ptr->m_advances->CanResearch(advance_index))
	{
		if (player_ptr->m_advances->GetResearching() != advance_index)
			player_ptr->SetResearching(advance_index);
	}
	else
	{
		player_ptr->SetTaxes(0.0);
	}
}

void CtpAi::SpendGoldToRushBuy(const PLAYER_INDEX player)
{
	std::list< std::pair<sint32, Unit> > rush_buy_list;
	std::pair<sint32, Unit> rush_buy;

	Player *player_ptr = g_player[player];
	Assert(player_ptr != NULL);
	sint32 num_cities = player_ptr->m_all_cities->Num();

	const StrategyRecord & strategy =
		Diplomat::GetDiplomat(player).GetCurrentStrategy();

	sint32 threat_bonus = 0;
	(void) strategy.GetRushBuyThreatBonus(threat_bonus);

	double reserve_percent = 0.0;
	(void) strategy.GetRushBuyReservePercent(reserve_percent);

	sint32 lost_to_cleric;
	sint32 lost_to_crime;
	sint32 maintenance;
	sint32 wages;
	sint32 science;
	sint32 old_savings;
	sint32 current_savings;
	sint32 income;
	player_ptr->m_gold->
		GetGoldLevels(&income, &lost_to_cleric, &lost_to_crime, &maintenance,
					  &wages, &science, &old_savings, &current_savings);

	// The reserve covers the expenses paid from the treasury. The science
	// share of the commerce is not one of them; counted in, it made the
	// reserve larger than the treasury of a civilisation researching at the
	// maximum, which then never rush bought and piled up gold.
	sint32 reserve = sint32((lost_to_cleric + lost_to_crime + maintenance + wages)
		* reserve_percent /* * 0.01*/); // It is percent, not a fraction, however it is now treated as fraction.

	current_savings -= reserve;

	sint32 i;
	Unit city;

	bool hasSmallCities       = false;
	bool hasDefenselessCities = false;

	for(i = 0; i < num_cities; i++)
	{
		city = player_ptr->m_all_cities->Access(i);
		Assert( city.IsValid() );
		Assert( city->GetCityData() != NULL );

		sint32 citySize;
		city->GetPop(citySize);

		// Only decrease utility if the city has grown beyond the first ring.
		if(citySize <= unitutil_GetSmallCityMaxSize())
		{
			hasSmallCities = true;
		}
	}

	for(i = 0; i < num_cities; i++)
	{
		city = player_ptr->m_all_cities->Access(i);
		Assert( city.IsValid() );
		Assert( city->GetCityData() != NULL );

		// Only decrease utility if the city has grown beyond the first ring.
		if(g_theWorld->GetCell(city->GetPos())->GetNumUnits() <= 0)
		{
			hasDefenselessCities = true;
		}
	}

	// Undefended cities first, then small ones, then the others; each group
	// by turns left. Before, the other cities were left out altogether while
	// there was an undefended or small city, so a civilisation with a few
	// new cities never rush bought in its big ones and its gold piled up.
	sint32 const k_group = 100000;
	for(i = 0; i < num_cities; i++)
	{
		city = player_ptr->m_all_cities->Access(i);
		Assert( city.IsValid() );
		Assert( city->GetCityData() != NULL );

		sint32 citySize;
		city->GetPop(citySize);

		sint32 group = 2;
		if (hasDefenselessCities && g_theWorld->GetCell(city->GetPos())->GetNumUnits() <= 0)
		{
			group = 0;
		}
		else if (hasSmallCities && citySize <= unitutil_GetSmallCityMaxSize())
		{
			group = 1;
		}

		rush_buy.first = city.CD()->HowMuchLonger();
		if(rush_buy.first > 1)
		{
			// The threat adjustment can exceed two turns. Clamp the complete sum,
			// rather than reserving a fixed amount of headroom in the turn count.
			double priority = static_cast<double>(rush_buy.first) +
				ceil(1.0 - MapAnalysis::GetMapAnalysis().GetThreatRank(city.CD()) * threat_bonus) +
				static_cast<double>(group) * k_group;
			rush_buy.first = static_cast<sint32>(std::max<double>(
				std::numeric_limits<sint32>::min(), std::min<double>(
				std::numeric_limits<sint32>::max(), priority)));
			rush_buy.second = city.m_id;

			rush_buy_list.push_back(rush_buy);
		}
	}

	rush_buy_list.sort();

	std::list< std::pair<sint32, Unit> >::iterator iter;
	for(iter = rush_buy_list.begin(); iter != rush_buy_list.end(); iter++)
	{
		city = iter->second;

		sint32 rush_buy_cost = city.CD()->GetOvertimeCost();

		if(current_savings - rush_buy_cost < 0)
			continue;

		current_savings -= rush_buy_cost;

		g_gevManager->AddEvent(GEV_INSERT_Tail,
		                       GEV_BuyFront,
		                       GEA_City, city,
		                       GEA_End);
	}
}

void CtpAi::SellRandomBuildings(const Unit & city, const double chance)
{
	uint64 buildings = city.GetCityData()->GetEffectiveBuildings();
	for (sint32 which = 0; which < 64; which++)
	{
		if((buildings & ((uint64)1 << uint64(which))))
		{
			if(g_rand->Next(100) <= (100 * chance) )
			{
				g_gevManager->AddEvent(GEV_INSERT_Tail,
				                       GEV_SellBuilding,
				                       GEA_City, city,
				                       GEA_Int, which,
				                       GEA_End);
			}
		}
	}
}

//PFT 12 apr 05, replaces BombardAdjacentEnemies to accomodate bombarding from range
void CtpAi::BombardNearbyEnemies(const Army & army, const sint32 & max_rge)
{
	if (!army->CanBombard())
		return;

	if (!army->CanPerformSpecialAction())
		return;

	PLAYER_INDEX playerId = army->GetOwner();

	// Bombard all including barbs
	for(sint32 foreigner = 0; foreigner < CtpAi::s_maxPlayers; foreigner++)
	{
		if
		  (
		           playerId != foreigner
		   &&      g_player[foreigner]
		   &&      Diplomat::GetDiplomat(playerId).HasWarOrDesiresPreemptivelyWith(foreigner)
		  )
		{  //try to bombard one of his armies or cities within max range

			Player *foreigner_ptr = g_player[foreigner];

			sint32 num_armies = foreigner_ptr->m_all_armies->Num();

			MapPoint pos;
			army->GetPos(pos);

			Army def_army;
			MapPoint def_pos;
			sint32 i, dist = 0, min_dist = 0x7fffffff;
			//bombard the first enemy army within range
			for(i = 0; i < num_armies; i++)
			{
				def_army = foreigner_ptr->m_all_armies->Access(i);

				// def_army can be stale - Army::operator->()/AccessData()
				// silently returns NULL for an id no longer in the
				// ArmyPool (e.g. killed in combat elsewhere this turn but
				// not yet pruned from m_all_armies) instead of asserting.
				// Dereferencing it unconditionally segfaulted a live
				// playtest in CellUnitList::IsVisible. Same stale-army
				// pattern as Goal::Recompute_Matching_Value (86dc4a691).
				ArmyData * const defArmyData = def_army.AccessData();
				if(!defArmyData)
				{
					DPRINTF(k_DBG_AI, ("CtpAi::BombardNearbyEnemies: stale army %x in player %d's m_all_armies - no longer exists in the ArmyPool\n",
					        def_army.m_id, foreigner));
				}
				Assert(defArmyData);
				if(!defArmyData)
					continue;

				//visibility check
				if(!defArmyData->IsVisible(playerId))
					continue;

				defArmyData->GetPos(def_pos);

				if(!army->CanBombard(def_pos))
					continue;

				dist = pos.NormalizedDistance(def_pos);
				if(dist < min_dist)
				{
					min_dist = dist;
					if(min_dist <= max_rge)
					{
						g_gevManager->AddEvent( GEV_INSERT_Tail,
						                        GEV_BombardOrder,
						                        GEA_Army, army.m_id,
						                        GEA_MapPoint, def_pos,
						                        GEA_End);
						return;
					}
				}
			}

			//bombard the first enemy city within range
			Unit def_city;
			sint32 num_cities = foreigner_ptr->m_all_cities ->Num();
			dist = 0;
			min_dist = 0x7fffffff;

			for(i = 0; i < num_cities; i++)
			{
				def_city = foreigner_ptr->m_all_cities->Access(i);

				// Same stale-reference risk as def_army above - a city
				// destroyed elsewhere this turn but not yet pruned from
				// m_all_cities would leave AccessData() NULL here.
				UnitData * const defCityData = def_city.AccessData();
				if(!defCityData)
				{
					DPRINTF(k_DBG_AI, ("CtpAi::BombardNearbyEnemies: stale city %x in player %d's m_all_cities - no longer exists in the pool\n",
					        def_city.m_id, foreigner));
				}
				Assert(defCityData);
				if(!defCityData)
					continue;

				//should test if def_city is visible to player
				if(!(defCityData->GetVisibility() & (1 << playerId)))
					continue;

				defCityData->GetPos(def_pos);
				if(!army->CanBombard(def_pos))
					continue;

				dist = pos.NormalizedDistance(def_pos);
				if(dist < min_dist)
				{
					min_dist = dist;
					if(min_dist <= max_rge)
					{
						g_gevManager->AddEvent( GEV_INSERT_Tail,
						                        GEV_BombardOrder,
						                        GEA_Army, army.m_id,
						                        GEA_MapPoint, def_pos,
						                        GEA_End);
						return;
					}
				}
			}
		}
	}
}

// An army in one of our cities attacks an enemy army on an adjacent tile
// that it clearly outmatches, as long as the city keeps other defenders.
// The goals never do it: the units in a city belong to its garrison
// (GOAL_GARRISON outranks GOAL_ATTACK), so a lone pirate or raider next to
// a well defended city was left alone (scenario test ai_attack_pirate).
void CtpAi::StrikeAdjacentWeakEnemy(const Army & army)
{
	PLAYER_INDEX const playerId = army->GetOwner();
	Player * player_ptr = g_player[playerId];
	if (player_ptr == NULL)
		return;

	MapPoint const pos = army->RetPos();
	if (g_theWorld->GetCity(pos).m_id == 0)
		return;

	// Somebody stays in the city
	if (g_theWorld->GetCell(pos)->GetNumUnits() <= army->Num())
		return;

	if (army->HasCargo())
		return;

	float attack, defense, ranged, land_bombard, water_bombard, air_bombard, value;
	sint8 defenders, ranged_units;
	army->ComputeStrength(attack, defense, ranged, defenders, ranged_units,
	                      land_bombard, water_bombard, air_bombard, value, false);
	if (attack <= 0.0f)
		return;

	MapPoint adj;
	for (sint8 dir = 0; dir < (sint8) NOWHERE; dir++)
	{
		if (!pos.GetNeighborPosition((WORLD_DIRECTION)dir, adj))
			continue;

		Cell * cell = g_theWorld->GetCell(adj);
		if (cell->GetNumUnits() <= 0 || g_theWorld->GetCity(adj).m_id != 0)
			continue;

		CellUnitList * enemy = cell->UnitArmy();
		PLAYER_INDEX const enemyId = enemy->GetOwner();
		if (enemyId == playerId
		|| !enemy->IsVisible(playerId)
		|| !player_ptr->HasWarWith(enemyId))
			continue;

		float e_attack, e_defense, e_ranged, e_land, e_water, e_air, e_value;
		sint8 e_defenders, e_ranged_units;
		enemy->ComputeStrength(e_attack, e_defense, e_ranged, e_defenders, e_ranged_units,
		                       e_land, e_water, e_air, e_value, false);

		if (attack >= 3.0f * e_defense)
		{
			g_gevManager->AddEvent(GEV_INSERT_Tail,
			                       GEV_MoveToOrder,
			                       GEA_Army, army.m_id,
			                       GEA_Direction, dir,
			                       GEA_End);
			return;
		}
	}
}

void CtpAi::ExpellAdjacentUnits(const Army & army)
{
	if (!army->CanExpel())
		return;

	if (!army->CanPerformSpecialAction())
		return;

	PLAYER_INDEX playerId = army->GetOwner();

	MapPoint pos = army->RetPos();
	MapPoint adj;

	for(sint8 dir = 0; dir < (sint8) NOWHERE; dir++)
	{
		if
		  (
		       pos.GetNeighborPosition((WORLD_DIRECTION)dir, adj)
		    && g_theWorld->GetCell(adj)->GetNumUnits() > 0
		  )
		{
			CellUnitList* adj_army = g_theWorld->GetCell(adj)->UnitArmy();

			if( adj_army->GetOwner() != playerId
			&&  adj_army->CanBeExpelled()
			&&  adj_army->IsVisible(playerId)
			&&  g_player[playerId]
			&& !g_player[playerId]->HasAllianceWith(adj_army->GetOwner())
			){
				// Was GEV_INSERT_Tail - on a busy turn (hundreds of pending
				// events) that could delay GEV_ExpelOrder past this army's
				// own order-processing pass for the turn, pushing the whole
				// expel chain (UNIT_ORDER_EXPEL -> GEV_GetExpelledOrder ->
				// UNIT_ORDER_EXPEL_TO) into next turn instead. By then the
				// victim's precomputed return destination can have changed
				// hands, tripping ExecuteTeleportOrder's foreign-occupied
				// block (see foreign_tile_sharing_root_cause memory,
				// 2026-11-08 analysis). AfterCurrent runs it promptly
				// instead, so the whole chain has a much better chance of
				// resolving within this same turn.
				g_gevManager->AddEvent( GEV_INSERT_AfterCurrent,
				                        GEV_ExpelOrder,
				                        GEA_Army, army.m_id,
				                        GEA_MapPoint, adj,
				                        GEA_End);

				return;
			}
		}
	}
}
