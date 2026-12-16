//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ header file
// Description  : the Goal motherclass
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
// - Resolved ambiguous sqrt calls.
// - Added the Target Position (X,Y) to The ArmyText (the text that is
//   shown on the screen in Debug mode, with the command 'armytext') - calvitix
//   update : it now show if the Army is grouping or going to board...
// - Added an attribute for the goal subtask (used by armytext display)
// - Changed the task forces for goals (based on objectif's threat)
// - Added a Debug Log (activated with k_dbg_scheduler_all) to see the goal priority computing
//   (raw priority, plus value of each modifier)
// - Added an Ungroup condition that can be associated to goals (as it exists RallyFirst) - Calvitix
// - Added consitions for Treaspassing units : (to favorise their Retreat) - Calvitix
// - Added conditions for wounded units : IsWoundedbonus (see goals.txt) - Calvitix
// - Added conditions for territory owner and IsVisible (see goals.txt) - Calvitix
// - Correct the determination of Empire Center and foreign Empire center - Calvitix
// - Invalid goals if in territory with nontrespassing treaty - Calvitix
// - Consider a goal with max armies engaged as satisfied - the limitation of
//   army size : we cannot form a group with more armies than the max (can
//   disturb the goals with RallyFirst() - Calvitix
// - Changes the const attribute for Compute_Matching_Value (Raw_Priority will
//   be changed on wounded case) - Calvitix
// - Linux support modifications + cleanup.
// - Allow incursion permission to stealth units
// - Rollback the determination of check_dest (problem with special units that couldn't find
//   their path to goal anymore
// - Added other conditions to determine the RETREAT goals (and set max of 2 units per city
//   for that goals, hardcoded (to not depend on threat)
// - Forbid to army with settlers to perform ATTACK or SEIGE goals
// - Allow Units that are grouping to both move (if they are far enough)
// - Corrected condition to give unowned bonus in Compute_Raw_Priority, now it is
//   given if the according territory has owner -1 instead of 0
//   - Feb. 21st 2005 Martin Gühmann
// - Removed unnecessary reinitialization in Compute_Needed_Troop_Flow for trade
//   routes and tileimps. - Feb. 21st 2005 Martin Gühmann
// - Started to reimplement the refuel order. - May 7th 2005 Martin Gühmann
// - Removed .NET warnings - May 7th 2005 Martin Gühmann
// - Initialized local variables. (Sep 9th 2005 Martin Gühmann)
// - Added checks and Asserts to try to prevent crashes.
// - Improved AI debug goal report. (Jan 2nd 2007 Martin Gühmann)
// - Matching value computation now uses the distance measurement from Agent. (25-Jan-2008 Martin Gühmann)
// - Added goody hut goal bonuses, so that there is a bonus if a goody hut is
//   in vision range of the agent and whether there could Barbarians pop up from
//   the goody hut and the goody hut opeing army can defend against such Barbarians. (25-Jan-2008 Martin Gühmann)
// - Fixed Goal subtask handling. (26-Jan-2008 Martin Gühmann)
// - Improved transporter cargo loading. (30-Jan-2008 Martin Gühmann)
// - The AI does not use settlers for attack anymore. (3-Feb-2008 Martin Gühmann)
// - The AI now uses the closest transport to the unit transported, even if
//   there is only one army to be transported. (3-Feb-2008 Martin Gühmann)
// - Use more than one transporter if the goal needs more than one. (8-Feb-2008 Martin Gühmann)
// - Standartized army strength computation. (30-Apr-2008 Martin Gühmann)
// - AI force matches are now based on attack, defense, ranged, land bombard,
//   sea bombard, and air bombard. (30-Apr-2008 Martin Gühmann)
// - USE_LOGGING now works in a final version. (30-Jun-2008 Martin Gühmann)
// - Redesigned AI, so that the matching algorithm is now a greedy algorithm. (13-Aug-2008 Martin Gühmann)
// - Now the goals are used for the matching process, the goal match value
//   is the avarage match value of the matches needed for the goal.
// - Strength calcualtion for offensive goals is now based on the average of
//   grid values and target position vales. For Barbarian targets it is
//   only the position strength. (13-Aug-2008 Martin Gühmann)
// - Slavers now go to cities with enough population. (13-Aug-2008 Martin Gühmann)
// - Rally is now complete if there is only one stack left with less than
//   twelve units. (13-Aug-2008 Martin Gühmann)
// - Added new rally algorithm. (13-Aug-2008 Martin Gühmann)
// - Slavers don't go to cities with city walls. (06-Sep-2008 Martin Gühmann)
// - Fixed unit garrison assignment. (23-Jan-2009 Martin Gühmann)
// - Merged in CTPGoal, removed virtual functions, for design and speed
//   improvement. (28-Jan-2009 Martin Gühmann)
// - Changed occurances of UnitRecord::GetMaxHP to
//   UnitData::CalculateTotalHP. (Aug 3rd 2009 Maq)
// - Renamed Get_Totally_Complete to IsTotallyComplete and split it into subfunctions
//   so that we can distinquish between goals with invalid target, goals that cannot
//   be executed, goals without a diplomacy fit and goals that cannot be executed now. (08-Jan-2019 Martin Gühmann)
// - Slavey goals cannot be executed either if slavery has been abolished.(08-Jan-2019 Martin Gühmann)
// - The AI does not incite revolutions in 1 city civs. (08-Jan-2019 Martin Gühmann)
// - Execute_Task is now more explicit why a goal failed. (11-Jan-2019 Martin Gühmann)
//
//----------------------------------------------------------------------------

#include "c3.h"

#include "Goal.h"

#include <inttypes.h>

using namespace std;

const Utility Goal::BAD_UTILITY = -99999999;
const Utility Goal::MAX_UTILITY =  99999999;

#include "ConstRecord.h"
#include "GoalRecord.h"
#include "OrderRecord.h"
#include "StrategyRecord.h"
#include "WonderRecord.h"

#include "advanceutil.h"
#include "terrainutil.h"
#include "wonderutil.h"
#include "WonderTracker.h"

#include "squad_Strength.h"
#include "agent.h"
#include "ArmyPool.h"
#include "ArmyData.h"
#include "UnitData.h"
#include "UnitPool.h"
#include "CityInfluenceIterator.h"
#include "ctpai.h"
#include "Diplomat.h"
#include "Barbarians.h"
#include "mapanalysis.h"
#include "settlemap.h"
#include "AgreementMatrix.h"
#include "CityAstar.h"

#include "debugassert.h"

#include "gstypes.h"
#include "gfx_options.h"
#include "World.h"
#include "SelItem.h"
#include "MessageBoxDialog.h"
#include "GameEventManager.h"
#include "tiledmap.h"
#include "director.h"

#include "ctpaidebug.h"

extern CityAstar g_city_astar;

Goal::Goal()
:
    m_current_needed_strength       (),
    m_current_attacking_strength    (),
    m_matches                       (),
    m_agents                        (),
    m_sub_goal                      (nullptr),
    m_raw_priority                  (BAD_UTILITY),
    m_combinedUtility               (0),
    m_target_pos                    (),
    m_target_city                   (),
    m_target_army                   (),
    m_sub_task                      (SUB_TASK_GOAL),
    m_goal_type                     (GOAL_TYPE_NULL),
    m_playerId                      (PLAYER_UNASSIGNED),
    m_needs_sorting                 (false),
    m_rally_attempted               (false),
    m_transport_just_filled         (false),
    m_group_retry_needed            (false)
{
}

Goal::Goal(const Goal &goal)
:
    m_current_needed_strength       (goal.m_current_needed_strength),
    m_current_attacking_strength    (0),                         // Nothing since the agent list is not copied
    m_matches                       (),                          // Contains refernces that are invalid after copy
    m_agents                        (),                          // Agents are just pointers, which are changed on copy
    m_sub_goal                      (nullptr),                   // Might be invalid after copying
    m_raw_priority                  (goal.m_raw_priority),
    m_combinedUtility               (goal.m_combinedUtility),
    m_target_pos                    (goal.m_target_pos),
    m_target_city                   (goal.m_target_city),
    m_target_army                   (goal.m_target_army),
    m_sub_task                      (goal.m_sub_task),
    m_goal_type                     (goal.m_goal_type),
    m_playerId                      (goal.m_playerId),
    m_needs_sorting                 (goal.m_needs_sorting),
    m_rally_attempted               (goal.m_rally_attempted),
    m_transport_just_filled         (false),                     // Transient per-call signal, not copied
    m_group_retry_needed            (false)                      // Transient per-call signal, not copied
{
}

Goal::~Goal()
{
	// Nothing to delete, references only
}

Goal& Goal::operator= (const Goal &goal)
{
	m_goal_type                  = goal.m_goal_type;
	m_playerId                   = goal.m_playerId;
	m_raw_priority               = goal.m_raw_priority;
	m_current_needed_strength    = goal.m_current_needed_strength;
	m_current_attacking_strength = goal.m_current_attacking_strength;
	m_matches                    = goal.m_matches;
	m_agents                     = goal.m_agents;
	m_combinedUtility            = goal.m_combinedUtility;
	m_needs_sorting              = goal.m_needs_sorting;
	m_rally_attempted            = goal.m_rally_attempted;
	m_transport_just_filled      = false;                      // Transient per-call signal, not copied
	m_group_retry_needed         = false;                      // Transient per-call signal, not copied
	m_target_pos                 = goal.m_target_pos;
	m_target_city                = goal.m_target_city;
	m_target_army                = goal.m_target_army;
	m_sub_task                   = goal.m_sub_task;
	m_sub_goal                   = goal.m_sub_goal;

	Assert(false); // Hopefully not used
	return *this;
}

bool Goal::operator == (const Goal & rval) const
{
	return (m_playerId    == rval.m_playerId)       &&
	       (m_goal_type   == rval.m_goal_type)      &&
	       (m_target_army == rval.m_target_army)    &&
	       (m_target_city == rval.m_target_city)    &&
	       (m_target_pos  == rval.m_target_pos);
}

bool Goal::Is_Satisfied() const
{
	if(Get_Agent_Count_All() == 0)
		return false;

	// Limitation of army size: Cannot form a group with more
	// armies than the max (without that limitation, it can
	// disturb the goals with RallyFirst() - Calvitix
//	if (m_current_attacking_strength.Get_Unit_Count() == k_MAX_ARMY_SIZE)
//		return true;

	if(g_theGoalDB->Get(m_goal_type)->GetNeverSatisfied())
	{
//		return false; // Another problem to be fixed but this has to wait, and not here
	}

//	if(m_current_needed_strength > m_current_attacking_strength)
	return m_current_attacking_strength.HasEnough(m_current_needed_strength);
}

void Goal::Commit_Agent(const Agent_ptr & agent)
{
#ifdef _DEBUG_SCHEDULER
	for
	   (
	    Agent_List::iterator agent_iter  = m_agents.begin();
	                         agent_iter != m_agents.end();
	                       ++agent_iter
	   )
	{
		Assert((*agent_iter) != agent);
	}
#endif

	if
	(
	     (m_target_army != ID() && !m_target_army.IsValid())
	  || (m_target_city != ID() && !m_target_city.IsValid())
	)
	{
		// The target died before the scheduler's next pass could prune this
		// goal (e.g. a debarking army inheriting its transport's still-live
		// goal handle, see Agent::Agent) - evacuate whatever is already
		// committed and decline to add this agent too, instead of falling
		// through to Get_Target_Pos's Assert(pos.IsValid()).
		Rollback_All_Agents();
		return;
	}

	MapPoint dest_pos = Get_Target_Pos();     // Get cheap target position first, no need for pillage checking, yet.
	MapPoint curr_pos = agent->Get_Pos();

	if(agent->IsNeededForGarrison() && dest_pos != curr_pos)
	{
		return;
	}

	// Hard ceiling on the total units one goal can commit, expressed as a
	// multiple of k_MAX_ARMY_SIZE (worth of several full stacks, since a
	// siege force is meant to be organized into multiple stacks, not
	// squeezed into one) rather than a raw agent count - an agent isn't
	// necessarily a full stack (most committed agents in the playtest log
	// below were lone single-unit armies), so capping by agent count
	// alone could cap a siege at just a handful of units if they happen
	// to arrive unstacked. 8 stacks' worth (up to 96 units) is already an
	// enormous commitment, but it keeps Squad_Strength's sint8 fields
	// (m_unit_count and friends) nowhere near their +-127 range regardless
	// of how a goal's own satisfaction logic behaves. Without this, a
	// NeverSatisfied goal (or any goal whose satisfaction check has a
	// bug) can greedily absorb every available agent in one matching
	// pass - confirmed in a playtest log where one GOAL_SEIGE instance
	// reached 255 committed agents, wrapping m_unit_count repeatedly.
	// See squad_strength_stack_ceiling memory.
	static const sint32 k_MaxGoalUnitCount = 8 * k_MAX_ARMY_SIZE;
	if(m_current_attacking_strength.Get_Unit_Count() >= k_MaxGoalUnitCount)
	{
		return;
	}

	// Only refresh the cache when the agent is actually unowned - nobody
	// else has counted its strength yet, so it's safe to update. An agent
	// already owned by m_sub_goal can be re-evaluated as a candidate here
	// many times without ever leaving it (including evaluations that end
	// up rejected below); refreshing its cache each time silently
	// invalidates whatever m_sub_goal already added, since it added the
	// old value but Remove_Agent_Strength will later subtract the new
	// one - the same residual-strength issue fixed for Commit_Agent's
	// double-add, just via a stale-cache route instead of a double-add.
	Squad_Strength strength = (agent->Get_Goal() == nullptr)
	                        ? agent->Compute_Squad_Strength()
	                        : agent->Get_Squad_Strength();
	strength += m_current_attacking_strength;
	double oldMissingStrength = m_current_needed_strength.GetTotalMissing(m_current_attacking_strength);
	double newMissingStrength = m_current_needed_strength.GetTotalMissing(strength);

	if(
	      oldMissingStrength > newMissingStrength
	   ||
	      (
	           Needs_Transporter() // Add function
	        && strength.Get_Transport() > m_current_attacking_strength.Get_Transport()
	      )
	){
		if(agent->Get_Goal() == nullptr)
		{
			// Only add the strength when the agent is actually being newly
			// committed to m_agents here - an agent already owned by
			// m_sub_goal can get re-evaluated as a match candidate many
			// times without ever leaving m_agents, and adding its strength
			// again each time (without a corresponding extra remove) left
			// a residual in m_current_attacking_strength that later tripped
			// Rollback_All_Agents's Assert(NothingNeeded()).
			m_current_attacking_strength.Add_Agent_Strength(agent);
			m_agents.push_back(agent);

			// Unconditional (unlike Rollback_Agent's own "already gone
			// wrong" diagnostic below) - pairs with the matching
			// Remove_Agent_Strength trace so a full-game log can be
			// grepped for one goal_type+army pair and the exact point
			// m_unit_count first goes negative can be bisected, instead
			// of only ever seeing the already-corrupted end state. Its
			// own debug channel (not k_DBG_SCHEDULER_DETAIL) so enabling
			// it doesn't also pull in that channel's much heavier,
			// unrelated scheduler-detail output. Plain DPRINTF, not
			// AI_DPRINTF - every recorded occurrence of this bug (players
			// 9, 10, 10, 4 across sessions) has hit a different player,
			// never the hardcoded debug player, so AI_DPRINTF's own
			// DebugLogCheck player filter would silently drop every line
			// that actually matters here. Player/goal_type now spelled
			// out in the message itself since AI_DPRINTF isn't doing it.
			// 'this' (the goal pointer) is included because goal_type is
			// only a type index shared by every city's own instance of a
			// goal (e.g. every city's own GOAL_DEFEND) - without it, an
			// add to one city's goal and a later remove from a different
			// city's goal of the same type look like a single mismatched
			// round-trip on one goal, which they are not.
			DPRINTF(k_DBG_SQUAD_STRENGTH,
			    ("\tAdd_Agent_Strength: player %d goal_type %d goal %x army 0x%lx -> unit_count=%d (Get_Agent_Count()=%zu)\n",
			     m_playerId, m_goal_type, this, agent->Get_Army().m_id,
			     m_current_attacking_strength.Get_Unit_Count(),
			     Get_Agent_Count()));

			agent->Set_Goal(this);

			// Get_Last_Move_Points()/Get_Last_Cargo_Num() are meant to
			// catch "my last attempt THIS SAME retry chain achieved
			// nothing" - sound only within one goal's own chain, but
			// nothing scopes them to a goal. Reset_Agent_Execution()
			// clears them once per outer cycle, which isn't enough: an
			// agent freshly committing to THIS goal, right here, can
			// still be carrying a value some OTHER goal wrote earlier
			// THIS SAME cycle (e.g. just rolled back from one goal and
			// immediately picked up by another). Since both goals'
			// checks happen before either has actually moved the agent
			// this cycle, the reading is almost always identical
			// (typically the agent's full, unspent per-turn movement
			// allowance) - RallyTroops() then reads that coincidental
			// match as "stuck" and disables the agent on its very first
			// real chance with the new goal, confirmed via playtest log
			// (army 0xd0001f50: rolled back from GOAL_SEIGE Sulcis with
			// 400 movement points untouched, immediately re-matched to
			// a different GOAL_SEIGE, disabled there on the very next
			// check with the exact same stale 400 reading, and sat
			// idle entrenching the rest of the turn). Resetting here,
			// at the one point an agent's goal ownership changes,
			// scopes the comparison to this goal's own chain the way
			// it was always meant to. See rally_unnecessary_delay
			// memory.
			agent->Set_Last_Move_Points(-1.0);
			agent->Set_Last_Cargo_Num(-1);
		}
		else
		{
			Assert(agent->Get_Goal() == m_sub_goal);
		}

		// That is starange
		Assert(m_current_attacking_strength.Get_Unit_Count() >= static_cast<sint8>(Get_Agent_Count()));
	}
}

void Goal::Rollback_Agent(Agent_ptr agent_ptr)
{
	if(m_agents.size() == 0)
		return;

	Agent_List::iterator next_agent_iter;
	for
	(
	      next_agent_iter  = m_agents.begin();
	      next_agent_iter != m_agents.end();
	    ++next_agent_iter
	)
	{
		if(agent_ptr == *next_agent_iter)
		{
			break;
		}
	}

	Assert(next_agent_iter != m_agents.end());

	if(next_agent_iter == m_agents.end())
	{
		return;
	}

	Rollback_Agent(next_agent_iter);
}

void Goal::Rollback_Agent(Agent_List::iterator & agent_iter)
{
	Agent_ptr agent_ptr = *agent_iter;

	Assert(agent_ptr);

	// TEMP DIAGNOSTIC (2026-11-18) - every path that releases an agent
	// from a goal funnels through here (both Rollback_Agent overloads).
	// Catching cargo state at the exact moment of release, to find
	// whether a transport still carrying this goal's cargo ever gets
	// rolled back while loaded - a Navajoa GOAL_GARRISON goal was seen
	// releasing a Karavelle with 3 units still aboard, which then got
	// picked up fresh (not stolen) by an unrelated GOAL_DEFEND goal and
	// stranded the cargo when it ran out of movement en route.
	if(agent_ptr->Get_Army().IsValid())
	{
		sint32 cargoTransports = 0, cargoMax = 0, cargoEmpty = 0;
		agent_ptr->Get_Army()->GetCargo(cargoTransports, cargoMax, cargoEmpty);
		bool const hasCargo = agent_ptr->Get_Army()->HasCargo();
		DPRINTF(k_DBG_SCHEDULER,
		    ("ROLLBACKDIAG goal %x goal_type %d player %d army 0x%lx pos (%d,%d) hasCargo %d cargoNum %d max %d empty %d\n",
		     this, m_goal_type, m_playerId, agent_ptr->Get_Army().m_id,
		     agent_ptr->Get_Pos().x, agent_ptr->Get_Pos().y,
		     hasCargo, agent_ptr->Get_Army()->GetCargoNum(),
		     cargoMax, cargoEmpty));

		// TEMP DIAGNOSTIC (2026-11-23) - ROLLBACKDIAG above only ever
		// confirmed the mechanism (a loaded transport losing its goal)
		// still happens, not whether it actually strands the cargo the
		// original 2026-11-18 comment described. The real signature of
		// that: this transport still carrying cargo, but with no
		// movement left to carry it anywhere THIS turn, at the exact
		// moment it also loses the goal that was steering it - the
		// combination most likely to leave that cargo sitting wherever
		// it happens to be, picked up fresh by whatever goal wants the
		// hull next, without regard for the passenger still aboard.
		if(hasCargo)
		{
			double curMovePoints = 0.0;
			agent_ptr->Get_Army()->CurMinMovementPoints(curMovePoints);
			if(curMovePoints <= 0.0)
			{
				DPRINTF(k_DBG_SCHEDULER,
				    ("STRANDDIAG goal %x goal_type %d player %d army 0x%lx pos (%d,%d) cargoNum %d out of movement at the exact moment it lost its goal\n",
				     this, m_goal_type, m_playerId, agent_ptr->Get_Army().m_id,
				     agent_ptr->Get_Pos().x, agent_ptr->Get_Pos().y,
				     agent_ptr->Get_Army()->GetCargoNum()));
			}
		}
	}

	if(!agent_ptr->Get_Is_Dead()
	&&  g_player[m_playerId]
	&&  g_player[m_playerId]->IsRobot()
	){
		agent_ptr->ClearOrders();
	}

#if defined(_DEBUG) || defined(USE_LOGGING)
	Squad_Strength before_removal = m_current_attacking_strength;
#endif

	m_current_attacking_strength.Remove_Agent_Strength(agent_ptr);

	// Unconditional counterpart to Commit_Agent's Add_Agent_Strength
	// trace above - see its comment, including why this is plain
	// DPRINTF (not AI_DPRINTF) and spells out player/goal_type/goal
	// itself. The goal pointer ('this') disambiguates between different
	// cities' own instances of the same goal_type - see the Add side.
	DPRINTF(k_DBG_SQUAD_STRENGTH,
	    ("\tRemove_Agent_Strength: player %d goal_type %d goal %x army 0x%lx -> unit_count=%d (Get_Agent_Count()=%zu)\n",
	     m_playerId, m_goal_type, this, agent_ptr->Get_Army().m_id,
	     m_current_attacking_strength.Get_Unit_Count(),
	     Get_Agent_Count()));

#if defined(_DEBUG) || defined(USE_LOGGING)
	if (!m_current_attacking_strength.NothingNeeded())
	{
		// Pinpoints the exact Rollback_Agent call that first drives a
		// field negative (vs. Rollback_All_Agents's Assert, which only
		// sees the already-summed end state) - distinguishes two possible
		// causes: agent_ptr's own cached Get_Squad_Strength() already
		// carrying a negative field (a ComputeStrength issue), vs. this
		// goal's own running total not having had enough of that field
		// to remove (an Add/Remove_Agent_Strength cache-mismatch, the
		// same bug class as the two fixes referenced in Commit_Agent
		// above, whose Assert(NothingNeeded()) this feeds into
		// (Goal.cpp:1097)).
		DPRINTF(k_DBG_SCHEDULER,
		    ("\tRollback_Agent: removal drove a field negative - player %d, goal_type %d, army 0x%lx, owner %d\n",
		     m_playerId, m_goal_type,
		     agent_ptr->Get_Army().m_id,
		     agent_ptr->Get_Army().IsValid() ? agent_ptr->Get_Army()->GetOwner() : -1));
		before_removal.Log_Debug_Info_Unconditional(k_DBG_SCHEDULER, "current_attacking_strength before this removal");
		agent_ptr->Get_Squad_Strength().Log_Debug_Info_Unconditional(k_DBG_SCHEDULER, "agent_ptr strength being removed");
		m_current_attacking_strength.Log_Debug_Info_Unconditional(k_DBG_SCHEDULER, "current_attacking_strength after this removal");
	}
#endif

	agent_iter = m_agents.erase(agent_iter);

	// That is starange
	if (m_current_attacking_strength.Get_Unit_Count() < static_cast<sint8>(Get_Agent_Count()))
	{
		DPRINTF(k_DBG_SCHEDULER,
		    ("\tRollback_Agent: Get_Unit_Count() < Get_Agent_Count() - player %d, goal_type %d, army 0x%lx, owner %d, Num() %d, HasCargo %d, Get_Is_Dead %d, Get_Agent_Count() %zu\n",
		     m_playerId, m_goal_type,
		     agent_ptr->Get_Army().m_id,
		     agent_ptr->Get_Army().IsValid() ? agent_ptr->Get_Army()->GetOwner() : -1,
		     agent_ptr->Get_Army().IsValid() ? agent_ptr->Get_Army()->Num() : -1,
		     agent_ptr->Get_Army().IsValid() ? agent_ptr->Get_Army()->HasCargo() : -1,
		     agent_ptr->Get_Is_Dead(),
		     Get_Agent_Count()));
		agent_ptr->Get_Squad_Strength().Log_Debug_Info_Unconditional(k_DBG_SCHEDULER, "agent_ptr just-removed strength");
		m_current_attacking_strength.Log_Debug_Info_Unconditional(k_DBG_SCHEDULER, "current_attacking_strength after remove");
	}
	Assert(m_current_attacking_strength.Get_Unit_Count() >= static_cast<sint8>(Get_Agent_Count()));

	agent_ptr->Set_Goal(NULL);
}

bool Goal::Can_Be_Executed() const
{
	bool can_be_executed = false;

	Agent_List::const_iterator agent_iter;

	for
	(
	      agent_iter  = m_agents.begin();
	      agent_iter != m_agents.end();
	    ++agent_iter
	)
	{
		can_be_executed |= (*agent_iter)->Get_Can_Be_Executed();
	}

	return can_be_executed;
}

void Goal::Set_Can_Be_Executed(const bool & can_be_executed)
{
	Agent_List::iterator agent_iter;

	for
	(
	      agent_iter  = m_agents.begin();
	      agent_iter != m_agents.end();
	    ++agent_iter
	)
	{
		(*agent_iter)->Set_Can_Be_Executed(can_be_executed);
	}
}

void Goal::Set_Needs_Transporter(const bool needs_transporter)
{
	for
	(
	    Plan_List::iterator match_iter  = m_matches.begin();
	                        match_iter != m_matches.end();
	                      ++match_iter
	)
	{
		match_iter->Set_Needs_Transporter(needs_transporter);
	}
}

void Goal::Set_Needs_Transporter(Agent_ptr agent_ptr)
{
	for
	(
	    Plan_List::iterator match_iter  = m_matches.begin();
	                        match_iter != m_matches.end();
	                      ++match_iter
	)
	{
		if(agent_ptr == match_iter->Get_Agent())
			match_iter->Set_Needs_Transporter(true);
	}
}

void Goal::Set_Type(const GOAL_TYPE & type)
{
	m_goal_type = type;
}

void Goal::Set_Raw_Priority(const Utility & priority)
{
	m_raw_priority = priority;
}

bool Goal::Get_Is_Appropriate() const
{
	return m_matches.size() > 0;
}

bool Goal::Satisfied_By(const Squad_Strength & army_strength) const
{
	Squad_Strength needed_strength = m_current_needed_strength;
	needed_strength -= m_current_attacking_strength;

	if ( army_strength.Get_Transport() > 0)
	{
		if ( needed_strength.Get_Transport() > 0)
			return true;
	}

	//Check if the army has too much units to fit in one tile - Calvitix
	if (m_current_attacking_strength.Get_Unit_Count() +
		army_strength.Get_Unit_Count() > k_MAX_ARMY_SIZE)
		return false;

	if ((needed_strength.Get_Unit_Count() > 0) &&
		(army_strength.Get_Unit_Count() > 0))
		return true;

	if ((needed_strength.Get_Attack() > 0) &&
		(army_strength.Get_Attack() > 0))
		return true;

	if ((needed_strength.Get_Defense() > 0) &&
		(army_strength.Get_Defense() > 0) )
		return true;

	if ((needed_strength.Get_Defenders() > 0) &&
		(army_strength.Get_Defenders() > 0))
		return true;

	if ((needed_strength.Get_Ranged() > 0) &&
		(army_strength.Get_Ranged() > 0))
		return true;

	if ((needed_strength.Get_Ranged_Units() > 0) &&
		(army_strength.Get_Ranged_Units() > 0))
		return true;

	return false;
}

bool Goal::Needs_Transporter() const
{
	Assert(m_current_attacking_strength.Get_Transport() >= 0);

	return m_current_needed_strength.Get_Transport() - m_current_attacking_strength.Get_Transport() > 0;
}

const Squad_Strength Goal::Get_Strength_Needed() const // Rename to missing strength
{
	Squad_Strength needed_strength  = m_current_needed_strength;
	               needed_strength -= m_current_attacking_strength;

	return needed_strength;
}

const char* Goal::GetTargetName(const MapPoint & pos)
{
	return g_theWorld->HasCity(pos) ? g_theWorld->GetCity(pos).GetName() : (pos.IsValid() ? "field" : "invalid");
}


Utility Goal::Compute_Matching_Value(Plan_List & matches, const bool update, const bool markGarrison)
{
	if(IsInvalid())
	{
		AI_DPRINTF
		          (
		           k_DBG_SCHEDULER_DETAIL,
		           m_playerId,
		           m_goal_type,
		           -1,
		           (
		            "\tCompute Matching Value for goal: %s, raw_match: %i (%s)\n",
		            g_theGoalDB->Get(m_goal_type)->GetNameText(),
		            m_raw_priority,
		            "Invalid"
		           )
		          );

		m_combinedUtility = Goal::BAD_UTILITY;

		return m_combinedUtility;
	}

	AI_DPRINTF
	          (
	           k_DBG_SCHEDULER_DETAIL,
	           m_playerId,
	           m_goal_type,
	           -1,
	           (
	            "\tCompute Matching Value for goal: %s, raw_match: %i, target: %s, subtarget: %s\n",
	            g_theGoalDB->Get(m_goal_type)->GetNameText(),
	            m_raw_priority,
	            GetTargetName(),
	            m_sub_goal != nullptr ? m_sub_goal->GetTargetName() : "None"
	           )
	          );

	sint32 count = 0;

	AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, -1, ("\t\t[ No] ", count));
	AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, -1,
		("\t\t  GoalPtr,\t    ArmyID,\t AgentPtr ( aX, aY),\t                      GoalName ( tX, tY) (stX,stY),\t    match,\traw match,\t square dist,\tturns to target,\t       bonus,\t has wounded,\thas obsolete,\tis treaspassing,\ttime to goal (direct),\tin vision range,\tno barbs there,\tgarrison bonus,\tis transporter,\tagent goal,\ttie breaker,\t            top unit,\t       army name,\t       city here,\t     city target \n"));

	for
	(
	    Plan_List::iterator match_iter  = matches.begin();
	                        match_iter != matches.end();
	                      ++match_iter
	)
	{
		// Maybe this also needs to be handled.
		if(!match_iter->Plan_Is_Needed_And_Valid())
		{
			Assert(false);
			continue;
		}

		AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, -1, ("\t\t[%3d] ", count));

		Utility matchUtility = match_iter->Compute_Matching_Value(this);

		++count;
	}

	AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, -1,
			("\t\tThere were %3d matches\n", count));

	Sort_Matches(matches);

	if(markGarrison)
		return Mark_For_Garrison(matches);
	else
		return Recompute_Matching_Value(matches, update);
}

Utility Goal::Mark_For_Garrison(Plan_List & matches)
{
	AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, -1,
	           ("\tMark agents for garrison using goal: %x, %s, raw_match: %i, Commited agents: %d for sub: %d\n", this, g_theGoalDB->Get(m_goal_type)->GetNameText(), m_raw_priority, Get_Agent_Count(), GetSubGoalCount()));

	const GoalRecord * goal_record  = g_theGoalDB->Get(m_goal_type);

	Utility combinedUtility = 0;

	Assert(m_target_city.IsValid());

	bool firstBadMatch = false;
	bool hasEnough     = false;

	const MapPoint pos = Get_Target_Pos();
	sint32 count = 0;
	Squad_Strength projected_strength;
	for
	(
	    Plan_List::iterator
	            match_iter  = matches.begin();
	            match_iter != matches.end();
	          ++match_iter
	)
	{
		Agent* agent = match_iter->Get_Agent();

		if(
		      !match_iter->All_Unused_Or_Used_By_This(this)
		   && !match_iter->All_Unused_Or_Used_By_This(m_sub_goal)
		  )
			continue;

		if(match_iter->Get_Needs_Cargo())
			continue;

		if(!projected_strength.HasEnough(m_current_needed_strength)
		&& !projected_strength.HasEnoughGarrisonUnits(m_current_needed_strength, m_playerId)
		){
			Utility matchUtility = match_iter->Get_Matching_Value();

			if(matchUtility > Goal::BAD_UTILITY)
			{
				projected_strength += agent->Get_Squad_Strength();

				combinedUtility += matchUtility;
				AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, -1,
				            ("\t\t[%3d] match = %d combined = %d %s Army: %9x Agent: %9x (%3d, %3d)\t%20s\t Name: \t%16s (units %2d, cargo %2d) \t (is_used=%d) \t (by_this=%d) \t (by_sub=%d) \t (garrison=%d)\n",
				             count,
				             matchUtility,
				             combinedUtility / (count + 1),
				             g_theGoalDB->Get(m_goal_type)->GetNameText(),
				             agent->Get_Army(),
				             agent,
				             agent->Get_Pos().x,
				             agent->Get_Pos().y,
				             g_theUnitDB->GetNameStr(agent->Get_Army()->Get(0).GetType()),
				             agent->Get_Army()->GetName(),
				             agent->Get_Army()->Num(),
				             agent->Get_Army()->GetCargoNum(),
				             (agent->Get_Goal() ? 1 : 0),
				             ((agent->Get_Goal() == this) ? 1 : 0),
				             ((agent->Get_Goal() == m_sub_goal && m_sub_goal != nullptr) ? 1 : 0),
				             (match_iter->Get_Agent()->IsNeededForGarrison() ? 1 : 0)
				          ));
				++count;

				if(pos == agent->Get_Pos()) // Mark only those agents for garrison that are at the target
					agent->SetIsNeededForGarrison(true);

				if(agent->Has_Any_Goal() && !agent->Has_Goal(this))
				{
					AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, -1, -1,("Remove %s (%9x) for agent %9x (%9x) for garrison in %s\n",
					                                                       g_theGoalDB->GetNameStr(agent->Get_Goal_Type()),
					                                                       agent->Get_Goal(),
					                                                       agent, agent->Get_Army().m_id,
					                                                       m_target_city.GetName()
					          ));

					agent->Get_Goal()->Rollback_Agent(agent);
				}
			}
			else
			{
				if(agent->Has_Goal(this)) // Agents with this goal have to be freed
				{
					AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, -1, -1,("Remove %s (%9x) for agent %9x (%9x) in %s not needed for garrison\n", g_theGoalDB->GetNameStr(agent->Get_Goal_Type()), agent->Get_Goal(), agent, agent->Get_Army().m_id, m_target_city.GetName()));
					Rollback_Agent(agent);
				}

				if(firstBadMatch)
					continue;
				else
					firstBadMatch = true;

				AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, -1,
					("\t\t[%3d]First match with bad utility for goal %s, not enough, last match in list: %i\n", count, g_theGoalDB->Get(m_goal_type)->GetNameText(), matches.rbegin()->Get_Matching_Value()));
				if(count == 0)
				{
					Log_Debug_Info(k_DBG_SCHEDULER_DETAIL);
				}
			}
		}
		else
		{
			if(agent->Has_Goal(this)) // Agents with this goal have to be freed
			{
				AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, -1, -1,("Remove %s (%9x) for agent %9x (%9x) in %s not needed for garrison\n", g_theGoalDB->GetNameStr(agent->Get_Goal_Type()), agent->Get_Goal(), agent, agent->Get_Army().m_id, m_target_city.GetName()));
				Rollback_Agent(agent);
			}

			/* This clutters the debug log
			AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, -1, -1,("\t\t      match = %d Agent %16x (%9x) %20s, Army name: %16s not needed for garrison in %s\n",
			                                                       match_iter->Get_Matching_Value(),
			                                                       agent,
			                                                       agent->Get_Army().m_id,
			                                                       g_theUnitDB->GetNameStr(agent->Get_Army()->Get(0).GetType()),
			                                                       agent->Get_Army()->GetName(),
			                                                       m_target_city.GetName()
			          ));*/
		}
	}

#if defined(_DEBUG) || defined(USE_LOGGING)
	if(projected_strength.HasEnough(m_current_needed_strength))
	{
		AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, -1,
			("\t\t[%3d] Enough ressources found for goal %s\n", count, g_theGoalDB->Get(m_goal_type)->GetNameText()));
	}
	else if(!projected_strength.HasEnough(m_current_needed_strength)
	     &&  projected_strength.HasEnoughGarrisonUnits(m_current_needed_strength, m_playerId)
	){
		AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, -1,
			("\t\t[%3d] Maximum number of units found, use ressources for other goals than %s\n", count, g_theGoalDB->Get(m_goal_type)->GetNameText()));
	}
	else
	{
		AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, -1,
			("\t\t[%3d] Ressources missing for goal %s\n", count, g_theGoalDB->Get(m_goal_type)->GetNameText()));
	}

	Log_Strength_Debug_Info(projected_strength);
#endif

	if(count == 0)
	{
		combinedUtility = Goal::BAD_UTILITY;
	}
	else
	{
		combinedUtility /= count;
	}

	AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, -1,("\tMatch value combined utility: %i, raw priority: %i, execute incrementally: %i\n", combinedUtility, m_raw_priority, goal_record->GetExecuteIncrementally()));
	AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, -1, ("\t\n"));

	return combinedUtility;
}

Utility Goal::Recompute_Matching_Value(Plan_List & matches, const bool update)
{
	if(!update)
	{
		AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, -1,
		           ("\tCompute Matching Value for goal: %x, %s, raw_match: %i, Commited agents: %d, Agents for sub: %d\n", this, g_theGoalDB->Get(m_goal_type)->GetNameText(), m_raw_priority, Get_Agent_Count(), GetSubGoalCount()));
	}

	const GoalRecord * goal_record  = g_theGoalDB->Get(m_goal_type);

	Utility combinedUtility = 0;

	bool isGarrison = goal_record->GetIsGarrison();

	sint32 count = 0;
	Squad_Strength projected_strength;
	for
	(
	    Plan_List::iterator
	            match_iter  = matches.begin();
	            match_iter != matches.end();
	          ++match_iter
	)
	{
		if(
		      !match_iter->All_Unused_Or_Used_By_This(this)
		   && !match_iter->All_Unused_Or_Used_By_This(m_sub_goal)
		  )
			continue;

		if(match_iter->Get_Needs_Cargo())
			continue;

		if( isGarrison && !projected_strength.HasEnough(m_current_needed_strength)
		&&                !projected_strength.HasEnoughGarrisonUnits(m_current_needed_strength, m_playerId)
		|| !isGarrison && !projected_strength.HasEnough(m_current_needed_strength)
//		||  goal_record->GetNeverSatisfied() // Should be considered in Commit_Agents
		){
			Utility matchUtility = match_iter->Get_Matching_Value();

			if(matchUtility > Goal::BAD_UTILITY)
			{
				projected_strength += match_iter->Get_Agent()->Get_Squad_Strength();

				combinedUtility += matchUtility;

				// Diagnostic: Get_Army() can be a dead army - GameObj_Access
				// (via Army::AccessData/ArmyPool/ObjPool) silently returns
				// NULL for an id no longer in the pool instead of asserting,
				// e.g. an army wiped out in combat whose Agent/Plan wasn't
				// cleaned up here in the Scheduler. This block used to
				// dereference it unconditionally (->Get(0)/->GetName()/
				// ->Num()/->GetCargoNum()), which segfaulted mid-playtest
				// (turn 204, player 4, army 0xd0000673 - killed as a
				// defender in combat, deleted from the ArmyPool, then still
				// matched here two turns later). Assert to catch the actual
				// stale-Agent root cause instead of crashing on it.
				ArmyData * const agentArmyData =
				        match_iter->Get_Agent()->Get_Army().AccessData();
				if(!agentArmyData)
				{
					DPRINTF(k_DBG_GAMESTATE, ("Goal::Recompute_Matching_Value: stale Agent %x matched for player %d goal %s (%s) - its Army %x no longer exists in the ArmyPool\n",
					        match_iter->Get_Agent(),
					        m_playerId,
					        g_theGoalDB->Get(m_goal_type)->GetNameText(),
					        (m_sub_goal != nullptr) ? "has sub_goal" : "no sub_goal",
					        match_iter->Get_Agent()->Get_Army().m_id));
				}
				Assert(agentArmyData);
				if(agentArmyData)
				{
					AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, -1,
					            ("\t\t[%3d] match = %d combined = %d %s Army: %9x Agent: %9x (%3d, %3d)\t%20s\t Name: \t%16s (units %2d, cargo %2d) \t (is_used=%d) \t (by_this=%d) \t (by_sub=%d) \t (garrison=%d)\n",
					             count,
					             matchUtility,
					             combinedUtility / (count + 1),
					             g_theGoalDB->Get(m_goal_type)->GetNameText(),
					             match_iter->Get_Agent()->Get_Army(),
					             match_iter->Get_Agent(),
					             match_iter->Get_Agent()->Get_Pos().x,
					             match_iter->Get_Agent()->Get_Pos().y,
					             g_theUnitDB->GetNameStr(agentArmyData->Get(0).GetType()),
					             agentArmyData->GetName(),
					             agentArmyData->Num(),
					             agentArmyData->GetCargoNum(),
					             (match_iter->Get_Agent()->Get_Goal() ? 1 : 0),
					             ((match_iter->Get_Agent()->Get_Goal() == this) ? 1 : 0),
					             ((match_iter->Get_Agent()->Get_Goal() == m_sub_goal && m_sub_goal != nullptr) ? 1 : 0),
					             (match_iter->Get_Agent()->IsNeededForGarrison() ? 1 : 0)
					            ));
				}
				++count;
			}
			else
			{
				AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, -1,
					("\t\t[%3d]First match with bad utility for goal %s, not enough, stop matching, last match in list: %i\n", count, g_theGoalDB->Get(m_goal_type)->GetNameText(), matches.rbegin()->Get_Matching_Value()));
				if(count == 0)
				{
					Log_Debug_Info(k_DBG_SCHEDULER_DETAIL);
				}
				break;
			}
		}
		else
		{
			break;
		}
	}

#if defined(_DEBUG) || defined(USE_LOGGING)
	if(projected_strength.HasEnough(m_current_needed_strength))
	{
		AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, -1,
		           ("\t\t[%3d] Enough ressources found for goal %s\n", count, g_theGoalDB->Get(m_goal_type)->GetNameText()));
	}
	else if( isGarrison
	     && !projected_strength.HasEnough(m_current_needed_strength)
	     &&  projected_strength.HasEnoughGarrisonUnits(m_current_needed_strength, m_playerId)
	){
		AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, -1,
			("\t\t[%3d] Maximum number of units found, use ressources for other goals than %s\n", count, g_theGoalDB->Get(m_goal_type)->GetNameText()));
	}
	else
	{
		AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, -1,
		           ("\t\t[%3d] Ressources missing for goal %s\n", count, g_theGoalDB->Get(m_goal_type)->GetNameText()));
	}

	Log_Strength_Debug_Info(projected_strength);
#endif

	// RallyFirst goals (e.g. GOAL_SEIGE) are designed to accumulate force
	// over multiple turns via their own RallyComplete()/Is_Satisfied() gate
	// in Execute_Task, so being under-strength mid-rally shouldn't wipe
	// every already-committed agent and start over from zero - but only
	// once the rally has visibly started. Get_Rally_Attempted() (not a
	// per-agent Num() > 1 || HasCargo() test - that tested a static
	// property of the army that can already be true the moment it's
	// first committed, with no connection to whether this goal's own
	// rallying ever actually did anything, see
	// scheduler_process_cycles_replacement_idea memory) is true once
	// RallyTroops() has made a genuine attempt with the current set of
	// committed agents. A goal that hasn't gotten that far yet hasn't
	// made any real progress; holding onto its agents indefinitely
	// would just take them away from other uses (e.g. defense) for
	// nothing.
	bool rallyInProgress = goal_record->GetRallyFirst() && Get_Rally_Attempted();

	if
	  (
	       (
	            !projected_strength.HasEnough(m_current_needed_strength)
	         && !goal_record->GetExecuteIncrementally()
	         && !rallyInProgress
	       )
	    || count == 0
	  )
	{
		combinedUtility = Goal::BAD_UTILITY;
	}
	else
	{
		combinedUtility /= count;
	}

	AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, -1,("\tMatch value combined utility: %i, raw priority: %i, execute incrementally: %i\n", combinedUtility, m_raw_priority, goal_record->GetExecuteIncrementally()));
	AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, -1, ("\t\n"));

	if(update)
	{
		m_combinedUtility = combinedUtility;

		return Get_Matching_Value();
	}
	else
	{
		return (  !g_theGoalDB->Get(m_goal_type)->GetIsGlobalGoal()
		        || combinedUtility == Goal::BAD_UTILITY) ?
		           combinedUtility : m_raw_priority;
	}
}

#if defined(_DEBUG) || defined(USE_LOGGING)
void Goal::Log_Strength_Debug_Info(const Squad_Strength & projected_strength) const
{
	if(CtpAiDebug::DebugLogCheck(m_playerId, -1, -1))
	{
		AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, -1, ("\n"));
		projected_strength           .Log_Debug_Info(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, "The Projected Strength:          ");
		m_current_needed_strength    .Log_Debug_Info(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, "The Needed Strength:             ");
		// The real, actually-committed total (unlike projected_strength,
		// which Mark_For_Garrison only ever builds by skipping every
		// Get_Needs_Cargo() match - so it never reflects transport
		// capacity/need at all). This is the Squad_Strength that
		// Needs_Transporter() actually compares m_current_needed_strength
		// against, so logging it here is what lets a caller elsewhere
		// (e.g. right where Needs_Transporter() is checked in
		// Execute_Task()) see the real numbers behind that decision.
		m_current_attacking_strength .Log_Debug_Info(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, "The Current Attacking Strength:  ");
		Squad_Strength strength;
		strength.Set_Pos_Strength(Get_Target_Pos());
		strength                     .Log_Debug_Info(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, "The Target Pos Strength:         ");
		Squad_Strength grid_strength;
		grid_strength.Set_Enemy_Grid_Strength(Get_Target_Pos(), m_playerId);
		grid_strength                .Log_Debug_Info(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, "The Target Enemy Grid Strength:  ");
		grid_strength.Set_Allied_Grid_Strength(Get_Target_Pos(), m_playerId);
		grid_strength                .Log_Debug_Info(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, "The Target Allied Grid Strength: ");
	}
}
#endif

Utility Goal::Get_Matching_Value() const
{
	return (  !g_theGoalDB->Get(m_goal_type)->GetIsGlobalGoal()
	        || m_combinedUtility == Goal::BAD_UTILITY) ?
	           m_combinedUtility : m_raw_priority;
}

void Goal::Set_Matching_Value(Utility combinedUtility)
{
	m_combinedUtility = combinedUtility;
}

bool Goal::Add_Match(const Agent_ptr & agent, const bool update_match_value, const bool needsCargo, const char * caller)
{
	// Was debug/logging-only diagnosis (DUPEMATCHDIAG) that let the
	// duplicate through regardless - every one of 200+ hits across several
	// playtests still fell through to the unconditional push_back below,
	// so m_matches kept gaining a genuine second Plan for the same agent
	// every time this fired, in every build (release included, just with
	// no diagnostic to see it happening). b367e406d only ever fixed
	// cleanup (Remove_Match erasing every Plan for an agent, not just the
	// first) - it never stopped a duplicate from being added in the first
	// place. Root cause (which caller double-adds) still unconfirmed -
	// strong suspects are Add_New_Matches_For_Goal's full agent rescan
	// (whenever Get_Matches_Num() drops to 0, e.g. right after a
	// Rollback_Agent) racing a brand-new agent that's already been added
	// via the transfer-goal-from hint or Add_New_Matches_For_Agent, most
	// often following an ArmyData::Split/UngroupUnits army split - but
	// regardless of which caller it is, adding the same agent twice was
	// never correct, so skip it here instead of just asserting past it.
	// See transfergoalfrom_stale_agent_pointer memory.
	for
	   (
	    Plan_List::iterator   plan_test_iter  = m_matches.begin();
	                          plan_test_iter != m_matches.end();
	                        ++plan_test_iter
	   )
	{
		if (plan_test_iter->Get_Agent() == agent)
		{
#if defined(_DEBUG) || defined(USE_LOGGING)
			DPRINTF(k_DBG_SCHEDULER,
			    ("DUPEMATCHDIAG goal %x (%s) target %s: Add_Match called by %s for agent %x army 0x%lx player %d, already present in m_matches (size %zu, first added by %s), agent dead %d, agent has goal %d\n",
			     this, g_theGoalDB->Get(m_goal_type)->GetNameText(), GetTargetName(),
			     caller,
			     agent, agent->Get_Army().m_id, m_playerId,
			     m_matches.size(),
			     plan_test_iter->Get_Added_By() ? plan_test_iter->Get_Added_By() : "unknown",
			     agent->Get_Is_Dead(),
			     agent->Has_Any_Goal()));
			Assert(plan_test_iter->Get_Agent() != agent);
#endif
			return false;
		}
	}

	if(!agent->Get_Is_Dead())
	{
		Plan the_match(agent, needsCargo, caller);

		Utility matchingValue = Goal::BAD_UTILITY;

		if(update_match_value)
		{
			matchingValue = the_match.Compute_Matching_Value(this);
		}

		if(!update_match_value || matchingValue > Goal::BAD_UTILITY)
		{
			m_matches.push_back(the_match);

			m_needs_sorting = true;

			return true;
		}
	}

	return false;
}

bool Goal::CanGoalBeReevaluated() const
{
	GoalRecord const *  goalRecord      = g_theGoalDB->Get(m_goal_type);

	Assert(goalRecord);

	return goalRecord && !goalRecord->GetNoRollback();
}

bool Goal::Commited_Agents_Need_Orders() const
{
	// RallyFirst goals routinely have an agent sitting idle (zero pending
	// orders) at the muster point while waiting for the rest of the group to
	// arrive - that is expected, not a sign anything is wrong. The caller
	// (Scheduler::Raw_Prioritize_Goals) responds to a true return here by
	// rolling back every committed agent, which would otherwise scatter an
	// in-progress rally on every raw-priority pass. Once the rally has
	// visibly started (same Get_Rally_Attempted() criteria as the
	// BAD_UTILITY exemption in Recompute_Matching_Value), don't treat
	// idle waiting as needing orders.
	bool rallyInProgress = g_theGoalDB->Get(m_goal_type)->GetRallyFirst() && Get_Rally_Attempted();

	if (rallyInProgress)
		return false;

	for
	(
	    Plan_List::const_iterator   match_iter  = m_matches.begin();
	                                match_iter != m_matches.end();
	                              ++match_iter
	)
	{
		if(match_iter->Get_Agent()->Has_Goal(this))
		{
			if(match_iter->Get_Agent()->Get_Army()->NumOrders() <= 0)
				return true;
		}
	}

	return false;
}

void Goal::Rollback_All_Agents()
{
	// A full wipe - whatever rally progress m_rally_attempted was
	// protecting is gone with the agents it was committed for; the next
	// set that gets matched in hasn't been attempted yet and should say
	// so honestly, not inherit a stale true from before this rollback.
	m_rally_attempted = false;

	if(m_agents.size() == 0)
		return;

	// A goal that missed a recent Prune_Goals cutoff (m_goals only holds
	// this cycle's max_eval/max_exec survivors, m_goals_of_type holds
	// every goal) stops getting resynced by Scheduler::Recompute_Goal_
	// Strength(), which only walks m_goals - while Compute_Agent_Strength()
	// keeps refreshing its still-committed agents' caches regardless
	// (e.g. to cargo strength once one boards a transport, a different
	// quantity than what was added at commit time, see Agent::Compute_
	// Squad_Strength). This isn't only reached via Remove_Matches() -
	// Scheduler::Raw_Prioritize_Goals() and others call this directly too
	// - so resync here, at the one place every caller goes through,
	// rather than at each call site individually (a goal re-prioritized
	// there without ever passing through Remove_Matches() hit the exact
	// same staleness: m_current_attacking_strength.m_unit_count already
	// negative before this loop even started).
	Recompute_Current_Attacking_Strength();

	Agent_List::iterator agent_iter;
	for
	(
	      agent_iter  = m_agents.begin();
	      agent_iter != m_agents.end();
	      Rollback_Agent(agent_iter)
	)
	{
	}

	if (!m_current_attacking_strength.NothingNeeded())
	{
		DPRINTF(k_DBG_SCHEDULER, ("\tRollback_All_Agents: !NothingNeeded() - player %d, goal_type %d\n", m_playerId, m_goal_type));
		m_current_attacking_strength.Log_Debug_Info_Unconditional(k_DBG_SCHEDULER, "current_attacking_strength after Rollback_All_Agents");
	}
	Assert(m_current_attacking_strength.NothingNeeded());
}

void Goal::Commit_Agents()
{
#if defined(_DEBUG) || defined(USE_LOGGING)
	bool notFirst = true;
#endif

	const GoalRecord * goal_record  = g_theGoalDB->Get(m_goal_type);
	bool isGarrison = goal_record->GetIsGarrison();

	// Was: m_current_attacking_strength += m_sub_goal->m_current_attacking_
	// strength; - Commit_Agents() runs again on every GOAL_IN_PROGRESS
	// retry of this same goal (e.g. SUB_TASK_TRANSPORT_TO_BOARD/
	// Has_Agent_Still_Boarding() keeps retrying the same goal without
	// advancing, see Dispatch_Goal_Result), and that blind += re-added the
	// sub-goal's whole current total every single retry with no matching
	// subtract anywhere - confirmed via a playtest log where a GOAL_DEFEND
	// stuck boarding its GOAL_GARRISON sub_goal's agents retried enough
	// times to overflow m_current_attacking_strength.m_unit_count's sint8
	// and wrap negative, permanently defeating Commit_Agent's own
	// k_MaxGoalUnitCount cap (a negative count always compares less than
	// the cap). Recompute_Current_Attacking_Strength() already does this
	// same own-agents-plus-sub-goal aggregation correctly, from a zeroed
	// base each time - same fix already used for the same invariant in
	// Rollback_All_Agents, for the same reason (see its own comment).
	if(m_sub_goal != nullptr)
	{
		Recompute_Current_Attacking_Strength();
	}

	for
	(
	    Plan_List::iterator match_iter  = m_matches.begin();
	                        match_iter != m_matches.end();
	                      ++match_iter
	)
	{
		if(match_iter->Get_Matching_Value() <= Goal::BAD_UTILITY)
		{
			break;
		}
		else if(Is_Satisfied()
		     || IsTotallyComplete()
		     || isGarrison && m_current_attacking_strength.HasEnoughGarrisonUnits(m_current_needed_strength, m_playerId)
		){
			AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, -1,
				("\t\tNO MORE AGENTS NEEDED:           (goal: %x agent: %x, id: 0%x)\n", this, match_iter->Get_Agent(), match_iter->Get_Agent()->Get_Army().m_id));
			break;
		}
		else
		{
#if defined(_DEBUG) || defined(USE_LOGGING)
			if(notFirst)
			{
				notFirst = false;
				AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, -1,
					("\t\tMORE AGENTS ARE NEEDED:       (goal: %x agent: %x, id: 0%x)\n", this, match_iter->Get_Agent(), match_iter->Get_Agent()->Get_Army().m_id));
			}
#endif

			if(!match_iter->Get_Needs_Cargo())
			{
				match_iter->Commit_Agent_Common(this);
			}
		}
	}

	if(Get_Agent_Count_All() > 0)
	{
		Log_Debug_Info(
		               (Is_Satisfied() || Is_Execute_Incrementally()) ?
		               k_DBG_SCHEDULER :
		               k_DBG_SCHEDULER_DETAIL
		              );
	}
}

void Goal::Commit_Transport_Agents()
{
	for
	(
	    Plan_List::iterator match_iter  = m_matches.begin(); // Maybe resort the matches, by agents that need a transporter and their distance
	                        match_iter != m_matches.end();
	                      ++match_iter
	)
	{
		if(match_iter->Get_Matching_Value() <= Goal::BAD_UTILITY)
		{
			break;
		}
		else if(!Needs_Transporter() || IsTotallyComplete())
		{
			AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, m_goal_type, -1,
				("\t\tNO MORE TRANSPORT AGENTS NEEDED: (goal: %x agent: %x, id: 0%x)\n", this, match_iter->Get_Agent(), match_iter->Get_Agent()->Get_Army().m_id));
			break;
		}
		else if(match_iter->Get_Cannot_Be_Used())
		{
			break;
		}
		else if(match_iter->Get_Needs_Cargo())
		{
			if(match_iter->Get_Agent()->Get_Army()->CanTransport())
			{
				AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, m_goal_type, -1,
					("\t\tTRANSPORT AGENTS COMMITTED:    (goal: %x agent: %x, id: 0%x)\n", this, match_iter->Get_Agent(), match_iter->Get_Agent()->Get_Army().m_id));
				match_iter->Commit_Agent_Common(this);
			}
		}
	}
}

void Goal::Remove_Matches()
{
	// Rollback_All_Agents() resyncs the strength tracker itself now
	// (see its own comment) - no need to do it again here.
	Rollback_All_Agents();

	m_matches.clear();
}

void Goal::Remove_Match(const Agent_ptr & agent)
{
	// Was "erase the first match, then return" - left any OTHER duplicate
	// Plan for this same agent still sitting in m_matches. Confirmed root
	// cause of the Add_Match duplicate-guard assert (Goal.cpp's own
	// DUPEMATCHDIAG, see transfergoalfrom_stale_agent_pointer memory): once
	// an agent somehow gets 2+ Plan entries in one goal's m_matches, this
	// function's caller (Process_Agent_Changes, right before `delete
	// theAgent`) only ever purged the first one - the Agent object was then
	// deleted while a stale second Plan still pointed at it. The freed
	// address gets reused by a later, unrelated Agent, which then
	// "collides" with that dangling Plan the instant it's added anywhere.
	// Removing every match for this agent (not just the first) closes that
	// resurrection path, and also explains why long-lived siege goals'
	// m_matches kept growing unbounded (100+ entries) - stale duplicates
	// were never fully cleaned up, only ever added to.
	Plan_List::iterator match_iter = m_matches.begin();
	while(match_iter != m_matches.end())
	{
		if(agent == match_iter->Get_Agent())
		{
			if(agent->Has_Goal(this))
			{
				AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, -1, -1,("Remove %s (%9x) for agent %9x (%9x)\n", g_theGoalDB->GetNameStr(agent->Get_Goal_Type()), agent->Get_Goal(), agent, agent->Get_Army().m_id));
				Rollback_Agent(agent);
			}

			match_iter = m_matches.erase(match_iter);
		}
		else
		{
			++match_iter;
		}
	}
}
void Goal::Rollback_Emptied_Transporters()
{
	if(m_agents.size() == 0)
		return;

	Agent_List::iterator agent_iter = m_agents.begin();
	while (agent_iter != m_agents.end())
	{
		Agent_ptr agent_ptr = *agent_iter;

		// This function now runs on every single GEV_FinishUnload (see
		// CtpAi_FinishUnloadEvent, transport_cargo_pingpong_fix memory),
		// not just once a turn like Process_Goal_Match's own
		// Remove_Dead_Agents() pass - so an agent whose army died via
		// some unrelated event in between (same general gap Remove_
		// Dead_Agents() exists to close) is far more likely to still be
		// sitting in m_agents here. Pretest_Bid() below dereferences
		// Get_Army() unconditionally (ArmyData::GetMinFuel()) with no
		// validity guard of its own - confirmed via an actual SIGSEGV,
		// not just an Assert, with "GameObj.cpp Error, No such object"
		// logged right before it. Same skip-and-rollback idiom as
		// Remove_Dead_Agents() just below.
		if(agent_ptr->Get_Is_Dead())
		{
			Rollback_Agent(agent_iter); // increases the agent iterator
			continue;
		}

		// Revalidate a committed loaded transport against the goal it is
		// carrying cargo for. This is the cheap order-eligibility test only;
		// the authoritative connectivity check is the combined path search
		// in GotoGoalTaskSolution(). A transport whose cargo can no longer
		// take the order at the target (or a goal that forbids transport)
		// must not stay committed.
		if(agent_ptr->Get_Army()->HasCargo() && !agent_ptr->Get_Army()->GetMovementTypeAir())
		{
			const MapPoint loaded_target = Get_Target_Pos(agent_ptr->Get_Army());

			if(!loaded_target.IsValid()
			|| g_theGoalDB->Get(m_goal_type)->GetNoTransport()
			|| !Pretest_Bid(agent_ptr, loaded_target))
			{
				AI_DPRINTF(k_DBG_SCHEDULER, agent_ptr->Get_Army()->GetOwner(), m_goal_type, -1,
					("\t\tLoaded transporter (%s) no longer eligible for this goal, removing\n",
					 g_theUnitDB->GetNameStr(agent_ptr->Get_Army()->Get(0)->GetType())));

				Rollback_Agent(agent_iter);
				continue;
			}
		}

		const MapPoint pos     = agent_ptr->Get_Target_Pos();
		MapPoint goalPos(-1,-1);

		// Mirrors Get_Target_Pos()'s own two branches - a dead target ARMY
		// was already guarded here, but a dead target CITY wasn't (e.g.
		// this goal's city was captured/destroyed): Get_Target_Pos() would
		// still get called below, hit its own dead-city fallback
		// (pos.x=pos.y=-1), trip its Assert(pos.IsValid()), and return that
		// invalid pos straight into Pretest_Bid's CanEnter(point) check,
		// tripping CellUnitList::CanEnter's own Assert(point.IsValid()) too
		// - confirmed via a playtest log burst of both asserts repeating
		// many times once this function started getting called right
		// after every transport delivery instead of just once a turn. See
		// transport_cargo_pingpong_fix memory.
		if((Get_Target_Army().m_id == 0 || Get_Target_Army().IsValid())
		&& (Get_Target_City().m_id == 0 || Get_Target_City().IsValid()))
		{
			goalPos = Get_Target_Pos();
		}

		if(pos == goalPos)
		{
			if(!Pretest_Bid(agent_ptr, goalPos))
			{
				AI_DPRINTF(k_DBG_SCHEDULER, agent_ptr->Get_Army()->GetOwner(), m_goal_type, -1,
					("\t\tTransporter (%s) not needed anymore, removing from goal\n", g_theUnitDB->GetNameStr(agent_ptr->Get_Army()->Get(0)->GetType())));

				Rollback_Agent(agent_iter); // increases the agent iterator
				continue;
			}
		}
		++agent_iter;
	}
}

// No event runs during Process_Goal_Step()/Execute_Task() itself - it's
// plain synchronous C++ - but whatever ran in between two GEV_ProcessGoal
// dispatches for this goal (e.g. some other goal's cargo finishing
// MoveIntoTransport) can leave an agent this goal still holds - in
// m_agents (a committed transport/cargo, scanned live by e.g.
// FindTransporters()) or m_matches (an uncommitted candidate, Commit_Agents()
// does not clear it out of there) - pointing at an Army that's gone
// (Agent::Get_Is_Dead()). Scoped to just this one goal's own two lists,
// unlike Scheduler::Process_Agent_Changes() which walks every agent and
// every goal and only runs once per outer cycle.
void Goal::Remove_Dead_Agents()
{
	Agent_List::iterator agent_iter = m_agents.begin();
	while (agent_iter != m_agents.end())
	{
		if((*agent_iter)->Get_Is_Dead())
		{
			Rollback_Agent(agent_iter); // increases the agent iterator
			continue;
		}
		++agent_iter;
	}

	Plan_List::iterator match_iter = m_matches.begin();
	while (match_iter != m_matches.end())
	{
		if(match_iter->Get_Agent()->Get_Is_Dead())
		{
			match_iter = m_matches.erase(match_iter);
			continue;
		}
		++match_iter;
	}
}

bool Goal::Can_Transport_Any_Width_Need(Agent* agent)
{
	for
	(
	    Plan_List::iterator match_iter  = m_matches.begin();
	                        match_iter != m_matches.end();
	                      ++match_iter
	)
	{
		if(match_iter->Get_Needs_Transporter() && match_iter->Get_Agent()->Get_Army()->NumUnitsCanMoveIntoThisTransport(*agent->Get_Army().GetData()))
		{
			return true;
		}
	}

	return false;
}

bool Goal::Has_Agent_And_Set_Needs_Cargo(Agent* agent)
{
	for
	(
	    Plan_List::iterator match_iter  = m_matches.begin();
	                        match_iter != m_matches.end();
	                      ++match_iter
	)
	{
		if(agent == match_iter->Get_Agent())
		{
			match_iter->Set_Needs_Cargo(true);
			return true;
		}
	}

	return false;
}

bool Goal::Needs_Cargo(Agent* agent)
{
	for
	(
	    Plan_List::iterator match_iter  = m_matches.begin();
	                        match_iter != m_matches.end();
	                      ++match_iter
	)
	{
		if(agent == match_iter->Get_Agent())
		{
			return match_iter->Get_Needs_Cargo();
		}
	}

	return false;
}

bool Goal::Cannot_Be_Used(Agent* agent)
{
	for
	(
	    Plan_List::iterator match_iter  = m_matches.begin();
	                        match_iter != m_matches.end();
	                      ++match_iter
	)
	{
		if(agent == match_iter->Get_Agent())
		{
			return match_iter->Get_Cannot_Be_Used();
		}
	}

	return false;
}

void Goal::Set_Cannot_Be_Used(Agent* agent, bool cannotBeUsed)
{
	for
	(
	    Plan_List::iterator match_iter  = m_matches.begin();
	                        match_iter != m_matches.end();
	                      ++match_iter
	)
	{
		if(agent == match_iter->Get_Agent())
		{
			match_iter->Set_Cannot_Be_Used(cannotBeUsed);
		}
	}
}

void Goal::Reset_Unusable_Matches()
{
	for
	(
	    Plan_List::iterator match_iter  = m_matches.begin();
	                        match_iter != m_matches.end();
	                      ++match_iter
	)
	{
		match_iter->Set_Cannot_Be_Used(false);
	}
}

void Goal::Recompute_Current_Attacking_Strength()
{
	m_current_attacking_strength = Squad_Strength(0);

	for
	(
	    Agent_List::iterator agent_iter  = m_agents.begin();
	                         agent_iter != m_agents.end();
	                       ++agent_iter
	)
	{
		m_current_attacking_strength += (*agent_iter)->Get_Squad_Strength();
	}

	if(m_sub_goal != nullptr)
	{
		m_sub_goal->Recompute_Current_Attacking_Strength();
		m_current_attacking_strength += m_sub_goal->GetCurrentAttackStrenght();
	}
}

void Goal::Sort_Matches(Plan_List & matches)
{
	matches.sort(greater< Plan >());
	m_needs_sorting = false;
}

void Goal::Sort_Matches_If_Necessary()
{
	if(m_needs_sorting)
	{
		Sort_Matches(m_matches);
	}
}

void Goal::Set_Target_Pos(const MapPoint & pos)
{
	m_target_pos = pos;
}

void Goal::Set_Target_Army(const Army & army)
{
	m_target_army = army;
}

void Goal::Set_Target_City(const Unit & city)
{
	m_target_city = city;
}

const MapPoint Goal::Get_Target_Pos(const Army & army) const
{
	const GoalRecord *rec               = g_theGoalDB->Get(m_goal_type);

	if (rec->GetTargetTypeTradeRoute())
	{
		const sint32      max_squared_dist  = 0x7fffffff;
		sint32            best_squared_dist = 0x7fffffff;
		MapPoint          best_target_pos;

		Assert( m_target_city.m_id != 0);

		const TradeDynamicArray* trade_routes =
			m_target_city.GetCityData()->GetTradeSourceList();
		for(sint32 i = 0; i < trade_routes->Num(); i++)
		{
			const DynamicArray<MapPoint>* path = (*trade_routes)[i].GetPath();

			for (sint32 j = 1; j < path->Num()-1; j++)
			{
				Cell *cell = g_theWorld->GetCell(path->Get(j));

				if (cell->HasCity())
					continue;

				if (cell->CanEnter(army->GetMovementType()))
				{
					sint32 tmp_squared_dist =
					MapPoint::GetSquaredDistance(path->Get(j), army->RetPos());
					if (tmp_squared_dist < best_squared_dist)
					{
						best_squared_dist = tmp_squared_dist;
						best_target_pos = path->Get(j);
					}
				}
			}

			if (best_squared_dist < max_squared_dist)
				return best_target_pos;
			else
			{
				bool NO_TRADE_ROUTE_TARGET_POS_FOUND = true;
				Assert(NO_TRADE_ROUTE_TARGET_POS_FOUND);
			}
		}
	}
	else if (rec->GetTargetTypeImprovement())
	{
		Assert( m_target_city.m_id != 0);

		if (m_target_city->GetCityData()->WasTerrainImprovementBuilt())
		{
			const sint32      max_squared_dist  = 0x7fffffff;
			sint32            best_squared_dist = 0x7fffffff;
			MapPoint          best_target_pos;
			CityInfluenceIterator it(m_target_city.RetPos(), m_target_city.GetCityData()->GetSizeIndex());
			for(it.Start(); !it.End(); it.Next())
			{
				Cell *cell = g_theWorld->GetCell(it.Pos());

				if (m_target_city.RetPos() == it.Pos())
					continue;

				if (!(cell->GetCityOwner() == m_target_city))
					continue;

				if (cell->GetNumBuiltImprovementTypes() <= 0)
					continue;

				if (cell->GetNumPillagableTerrainImprovements() <= 0)
					continue;

				if (cell->CanEnter(army->GetMovementType()))
				{
					sint32 tmp_squared_dist = MapPoint::GetSquaredDistance(it.Pos(), army->RetPos());
					if (tmp_squared_dist < best_squared_dist)
					{
						best_squared_dist = tmp_squared_dist;
						best_target_pos = it.Pos();
					}
				}
			}

			if (best_squared_dist < max_squared_dist)
				return best_target_pos;
			else
			{
				bool NO_TILE_IMPROVEMENT_TARGET_POS_FOUND = true;
				Assert(NO_TILE_IMPROVEMENT_TARGET_POS_FOUND);
			}
		}
	}
	else if (rec->GetTargetTypePetrolStation())
	{
		sint32 distance_to_refuel;
		MapPoint refuel_pos;
		CtpAi::GetNearestRefuel(army, army->RetPos(), refuel_pos, distance_to_refuel);
		return refuel_pos;
	}

	return Get_Target_Pos();
}

const MapPoint & Goal::Get_Target_Pos() const
{
	static MapPoint pos;    // ugly life-time extension

	if (m_target_army != ID())
	{
		if (m_target_army.IsValid())
		{
			m_target_army->GetPos(pos);
		}
		else
		{
			// This goal should have been removed once its target army
			// died, well before anything tries to read a position from it
			// here - check the log for this army id (e.g. a nearby
			// "clearing orders" line) to see what actually happened to it.
			DPRINTF(k_DBG_SCHEDULER,
			    ("\tGoal::Get_Target_Pos: target army 0x%lx is no longer valid - player %d, goal_type %d\n",
			     m_target_army.m_id, m_playerId, m_goal_type));
			pos.x = -1;
			pos.y = -1;
		}
	}
	else if (m_target_city != ID())
	{
		if (m_target_city.IsValid())
		{
			m_target_city.GetPos(pos);
		}
		else
		{
			// Same reasoning as the target-army case above.
			DPRINTF(k_DBG_SCHEDULER,
			    ("\tGoal::Get_Target_Pos: target city 0x%lx is no longer valid - player %d, goal_type %d\n",
			     m_target_city.m_id, m_playerId, m_goal_type));
			pos.x = -1;
			pos.y = -1;
		}
	}
	else
	{
		return m_target_pos;
	}

	Assert(pos.IsValid());

	return pos;
}

const Army & Goal::Get_Target_Army() const
{
	return m_target_army;
}

void Goal::Set_Sub_Task(const SUB_TASK_TYPE & sub_task)
{
	m_sub_task = sub_task;
}

const SUB_TASK_TYPE & Goal::Get_Sub_Task() const
{
	return m_sub_task;
}

const Unit & Goal::Get_Target_City() const
{
	return m_target_city;
}

sint32 Goal::Get_Target_Value() const
{
	sint32              value   = 0;
	const GoalRecord *  rec     = g_theGoalDB->Get(m_goal_type);
	Assert(rec);

	if(rec->GetTargetTypeAttackUnit()
	|| rec->GetTargetTypeSpecialUnit()
	){
		const Army &    army = Get_Target_Army();
		sint8           tmpCount;
		float           tmp;
		float           tmpValue;
		army->ComputeStrength(tmp,tmp,tmp,tmpCount,tmpCount,tmp,tmp,tmp,tmpValue, false);
		value = static_cast<sint32>(tmpValue);
	}
	else if(rec->GetTargetTypeCity())
	{
		if(m_target_city.IsValid())
		{
			value = m_target_city->GetCityData()->GetValue();
		}
	}
	else if( rec->GetTargetTypeTradeRoute() )
	{
		const Unit & city = Get_Target_City();
		value = city->GetCityData()->GetGoldFromTradeRoutes();
	}

	return value;
}

PLAYER_INDEX Goal::Get_Target_Owner() const
{
	PLAYER_INDEX       target_owner = PLAYER_UNASSIGNED;
	GoalRecord const * goal_record  = g_theGoalDB->Get(m_goal_type);
	Assert(goal_record);

	if(
	      m_target_army.m_id != 0
	   &&
	   (
	       goal_record->GetTargetTypeAttackUnit()
	    || goal_record->GetTargetTypeSpecialUnit()
	   )
	  )
	{
		target_owner = m_target_army.GetOwner();
	}
	else if(goal_record->GetTargetTypePetrolStation())
	{
		if(m_target_city != ID() || g_theWorld->IsAirfield(Get_Target_Pos()))
		{
			target_owner = g_theWorld->GetOwner(Get_Target_Pos());
		}
		else if(m_target_army != ID())
		{
			target_owner = m_target_army.GetOwner();
		}
	}
	else
	{
		MapPoint pos(Get_Target_Pos());
		if(pos.x >= 0)
		{
			target_owner = g_theWorld->GetOwner(Get_Target_Pos());
		}
	}

	return target_owner;
}

bool Goal::Is_Execute_Incrementally() const
{
	return g_theGoalDB->Get(m_goal_type)->GetExecuteIncrementally();
}

void Goal::Compute_Needed_Troop_Flow()
{
	MapAnalysis &  mapAnalysis = MapAnalysis::GetMapAnalysis();
	const MapPoint pos         = Get_Target_Pos();
	const float    threat      = static_cast<float>(mapAnalysis.GetThreat          (m_playerId, pos));
	const float    attack      = static_cast<float>(mapAnalysis.GetEnemyAttack     (m_playerId, pos));
	const float    defense     = static_cast<float>(mapAnalysis.GetEnemyDefense    (m_playerId, pos));
	const float    ranged      = static_cast<float>(mapAnalysis.GetEnemyRanged     (m_playerId, pos));
	const float    bombardLand = static_cast<float>(mapAnalysis.GetEnemyBombardLand(m_playerId, pos));
	const float    bombardSea  = static_cast<float>(mapAnalysis.GetEnemyBombardSea (m_playerId, pos));
	const float    bombardAir  = static_cast<float>(mapAnalysis.GetEnemyBombardAir (m_playerId, pos));
	const float    value       = static_cast<float>(mapAnalysis.GetEnemyValue      (m_playerId, pos));

	m_current_needed_strength   = Squad_Strength(1);
		// why only one unit ? Why then zero units? - Martin Gühmann
		// by bringing a real army to pirate or pillage, it can be ready for seige or attack
		// a single unit is quite defenseless - Calvitix
		// A real army may not be ready for siege but a few turns later some more units would be
		// there and in the meantime the army was dissolved

	const GoalRecord *goal_record = g_theGoalDB->Get(m_goal_type);
	if(goal_record->GetTargetTypeChokePoint())
	{
		// Need also attack and ranged strength - Calvitix
		m_current_needed_strength.Set_Attack      (attack       * 0.5f);
		m_current_needed_strength.Set_Defense     (defense      * 0.5f);
		m_current_needed_strength.Set_Ranged      (ranged       * 0.5f);
		m_current_needed_strength.Set_Bombard_Land(bombardLand  * 0.5f);
		m_current_needed_strength.Set_Bombard_Sea (bombardSea   * 0.5f);
		m_current_needed_strength.Set_Bombard_Air (bombardAir   * 0.5f);
		m_current_needed_strength.Set_Value       (value        * 0.5f);
	}
	else if(goal_record->GetTargetTypeImprovement()
	     || goal_record->GetTargetTypeTradeRoute()
	     ){

		m_current_needed_strength.Set_Attack(attack  * 0.5f);
		m_current_needed_strength.Set_Ranged(defense * 0.5f);
		m_current_needed_strength.Set_Value(value);
	}
	else if(goal_record->GetTargetTypeEndgame())
	{
		if(goal_record->GetTargetOwnerSelf())
			m_current_needed_strength.Set_Defense(threat);
		else
			m_current_needed_strength.Set_Attack(threat);

		//to be sure that the global force of the army will be enough
		// (not only a wounded unit for example)
		m_current_needed_strength.Set_Value(value);

	}
	else if(goal_record->GetTargetTypeCity()
	     && goal_record->GetTargetOwnerSelf()
	     ){

		// tweak to obtain RETREAT Goal definition : TO DO - 'cleaner' method - Calvitix
		// Set to 2 to so that units with no goals will retreat to the nearest city
		// (I Prefer that method than the GARRISON troops, that are not able to leave the city)
		// cities will be better defended if there are enough units, otherwise units will be
		// affected to relevant goals
		if(goal_record->GetTreaspassingArmyBonus() > 0)
		{
			m_current_needed_strength.Set_Unit_Count(2);
		}
		else
		{
			const StrategyRecord & strategy =
				Diplomat::GetDiplomat(m_playerId).GetCurrentStrategy();

			// Have at least one unit as garrison if this is not defined in strategies.txt
			sint32 offensive_garrison = strategy.HasOffensiveGarrisonCount()
			                          ? strategy.GetOffensiveGarrisonCount() : 1;
			sint32 defensive_garrison = strategy.GetDefensiveGarrisonCount();
			sint32 ranged_garrison    = strategy.GetRangedGarrisonCount();
			sint32 flanker_garrison   = strategy.GetFlankerGarrisonCount();

			// Why only defensive units?
			// Added ranged units - Calvitix
			m_current_needed_strength.Set_Defense(threat * 2 / 3);
			m_current_needed_strength.Set_Ranged(threat / 3);
//			m_current_needed_strength.Set_Defense(attack); // Unclear whether this is better
//			m_current_needed_strength.Set_Ranged(ranged);
			m_current_needed_strength.Set_Value(value);
			// Must be consitent with the garrison calculation
			// Original code
			//m_current_needed_strength.Set_Defense(threat);

			//not used for the moment (only attack or defense strength is considerated
			//(see army_strength > operator) - Calvitix
			if(!goal_record->GetForceMatchSpecial())
			{
				m_current_needed_strength.Set_Defenders(static_cast<sint8>(defensive_garrison + offensive_garrison + flanker_garrison));
				m_current_needed_strength.Set_Ranged_Units(static_cast<sint8>(ranged_garrison));
			}

			// This includes also the slave garrison
			Assert(m_target_city.IsValid());
			if(m_target_city.IsValid() && !goal_record->GetForceMatchSpecial())
				m_current_needed_strength.Set_Unit_Count(m_target_city.CD()->GetNeededGarrison());
		}
	}
	else if
	       (
	        (    goal_record->GetTargetTypeAttackUnit()
	          || goal_record->GetTargetTypeCity()
	        )
	        && !goal_record->GetTargetOwnerSelf()
	        && !goal_record->GetTargetTypeSpecialUnit()
	       )
	{
		// A real Attack force, depending on threat
		m_current_needed_strength.Set_Attack      (attack);
		m_current_needed_strength.Set_Defense     (defense);
	//	m_current_needed_strength.Set_Attack      (defense); // Reverse attack and defense
	//	m_current_needed_strength.Set_Defense     (attack);
		m_current_needed_strength.Set_Ranged      (ranged);
		m_current_needed_strength.Set_Bombard_Land(bombardLand);
		m_current_needed_strength.Set_Bombard_Sea (bombardSea);
		m_current_needed_strength.Set_Bombard_Air (bombardAir);
		m_current_needed_strength.Set_Value       (value);

		Squad_Strength strength;
		strength.Set_Pos_Strength(pos);
		//
		if
		  (
		       Get_Target_Owner() != 0
		    || strength.Get_Unit_Count() > 0
		  )
		{
			// Set this to zero, since how many units we need doesn't depent on the number of units at the target.
			strength.Set_Unit_Count(0);
			strength.Set_Defenders(0);
			strength.Set_Ranged_Units(0);
			m_current_needed_strength += strength;
			m_current_needed_strength.Set_Force_Matching(0.5,0.5,0.5,0.5,0.5);
		}
	}
	else if(goal_record->GetTargetTypeBorder())
	{
		// assuming threat is the global strength to use (to be coherent with other changes) - Calvitix
		m_current_needed_strength.Set_Attack      (attack       * 0.5f);
		m_current_needed_strength.Set_Defense     (defense      * 0.5f);
		m_current_needed_strength.Set_Ranged      (ranged       * 0.5f);
		m_current_needed_strength.Set_Bombard_Land(bombardLand  * 0.5f);
		m_current_needed_strength.Set_Bombard_Sea (bombardSea   * 0.5f);
		m_current_needed_strength.Set_Bombard_Air (bombardAir   * 0.5f);
		m_current_needed_strength.Set_Value       (value        * 0.5f); // Actually this stuff should go to the force matches
	}
	else if (   goal_record->GetTargetTypeSettleLand()
	        ||  goal_record->GetTargetTypeSettleSea()
	        ||  goal_record->GetTargetTypePetrolStation()
	        )
	{
		// No strength is needed
	}
	else
	{
		m_current_needed_strength.Set_Pos_Strength(pos);
	}

	const StrategyRecord & strategy =
		Diplomat::GetDiplomat(m_playerId).GetCurrentStrategy();
	const StrategyRecord::ForceMatch *force_match = NULL;

	switch(goal_record->GetForceMatch())
	{
		case k_Goal_ForceMatch_Offensive_Bit:
			force_match = strategy.GetOffensivePtr();
			break;
		case k_Goal_ForceMatch_Defensive_Bit:
			force_match = strategy.GetDefensivePtr();
			break;
		case k_Goal_ForceMatch_StealthAttack_Bit:
			force_match = strategy.GetStealthAttackPtr();
			break;
		case k_Goal_ForceMatch_Bombard_Bit:
			force_match = strategy.GetBombardPtr();
			break;
		case k_Goal_ForceMatch_Special_Bit:
			force_match = strategy.GetSpecialPtr();
			break;
		case k_Goal_ForceMatch_Harass_Bit:
			force_match = strategy.GetHarassPtr();
			break;
		case k_Goal_ForceMatch_Garrison_Bit:
			force_match = strategy.GetGarrisonPtr();
			break;
		default:

			Assert(false);
	}

	Assert(force_match);
	m_current_needed_strength.Set_Force_Matching(
	    static_cast<float>(force_match->GetAttackMatch()),
	    static_cast<float>(force_match->GetDefenseMatch()),
	    static_cast<float>(force_match->GetRangedMatch()),
	    static_cast<float>(force_match->GetBombardMatch()),
	    static_cast<float>(force_match->GetValueMatch()));

	// Set_Pos_Strength also retrieves the transport capacity at pos
	// which of course need not be matched
	m_current_needed_strength.Set_Transport(0);
}

Utility Goal::Compute_Agent_Matching_Value(const Agent_ptr agent_ptr) const
{
#if defined(_DEBUG) || defined(USE_LOGGING)
	Player *player_ptr = g_player[ m_playerId ];
	Assert(player_ptr && agent_ptr);
#endif

	if(agent_ptr->Get_Is_Dead())
	{
		AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, -1, ("\t\tGoal::BAD_UTILITY: \t%s, Is dead\n", g_theGoalDB->Get(m_goal_type)->GetNameText()));
		return Goal::BAD_UTILITY;
	}

	// The real, reliable source of the long-chased pos.IsValid() assert -
	// this is called from Compute_Matching_Value() during
	// Process_Goal_Match(), which runs before Execute_Task()'s own
	// IsTotallyComplete() guard ever gets a chance to catch a target that
	// died since this turn's one-time Raw_Prioritize_Goals() check. Same
	// army/city validity check as Commit_Agent/Rollback_Emptied_
	// Transporters/RallyTroops needed before calling Get_Target_Pos() -
	// this one was missing it too, and unlike those, nothing upstream of
	// it ever checks first. See transport_cargo_pingpong_fix memory.
	if((Get_Target_Army().m_id != 0 && !Get_Target_Army().IsValid())
	|| (Get_Target_City().m_id != 0 && !Get_Target_City().IsValid()))
	{
		AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, -1, ("\t\tGoal::BAD_UTILITY: \t%s, target died since last reprioritize\n", g_theGoalDB->Get(m_goal_type)->GetNameText()));
		return Goal::BAD_UTILITY;
	}

	MapPoint dest_pos = Get_Target_Pos();     // Get cheap target position first, no need for pillage checking, yet.
	MapPoint curr_pos = agent_ptr->Get_Pos();

	Utility bonus = 0;

	if(agent_ptr->IsNeededForGarrison())
	{
		if(dest_pos != curr_pos)
		{
			AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, -1, ("\t\tGoal::BAD_UTILITY: \t%s, \t%16s, Needed for garrison, but not in target city\n", g_theGoalDB->Get(m_goal_type)->GetNameText(), agent_ptr->Get_Army()->GetName()));
			return Goal::BAD_UTILITY;
		}
		else
		{
			bonus = g_theGoalDB->Get(m_goal_type)->GetGarrisonBonus();
		}
	}

#if defined(_DEBUG) || defined(USE_LOGGING)  // Add a debug report of goal computing (raw priority and all modifiers)
	Utility report_garrison_bonus = bonus;
#endif //_DEBUG

	// This is expensive, because of pillage, get city target first.
	dest_pos = Get_Target_Pos(agent_ptr->Get_Army());

	// This is expensive, so remove first the garrison units.
	if(!Pretest_Bid(agent_ptr, dest_pos))
	{
		AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, -1, ("\t\tGoal::BAD_UTILITY: \t%s, \t%16s, No pretest bid\n", g_theGoalDB->Get(m_goal_type)->GetNameText(), agent_ptr->Get_Army()->GetName()));
		return Goal::BAD_UTILITY;
	}

	if(
	       g_theGoalDB->Get(m_goal_type)->GetNoTransport()
	    &&
	       (
	           (
	                !g_theWorld->IsOnSameContinent(dest_pos, curr_pos)
	             && !agent_ptr->Get_Army()->GetMovementTypeAir()
	           )
	        || agent_ptr->Get_Army()->HasCargo() // Actually we do not want to have any transporters involved
	       )
	  )
	{
		AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, -1, ("\t\tGoal::BAD_UTILITY: \t%s, \t%16s, No transport allowed\n", g_theGoalDB->Get(m_goal_type)->GetNameText(), agent_ptr->Get_Army()->GetName()));
		return Goal::BAD_UTILITY;
	}

	PLAYER_INDEX target_owner = Get_Target_Owner();
	const Diplomat & diplomat = Diplomat::GetDiplomat(m_playerId);

	if( target_owner > 0 &&
		(!diplomat.IncursionPermission(target_owner)))
	{
		bool isspecial, cancapture, haszoc, canbombard;
		bool isstealth, canthrowparty, canestablishembassy;
		sint32 maxattack, maxdefense;

		if(!agent_ptr->Get_Army()->HasCargo())
		{
			agent_ptr->Get_Army()->CharacterizeArmy(isspecial,
			    isstealth,
			    maxattack,
			    maxdefense,
			    cancapture,
			    haszoc,
			    canbombard,
			    canthrowparty,
			    canestablishembassy);
		}
		else
		{
			agent_ptr->Get_Army()->CharacterizeCargo(isspecial,
			    isstealth,
			    maxattack,
			    maxdefense,
			    cancapture,
			    haszoc,
			    canbombard,
			    canthrowparty,
			    canestablishembassy);
		}

		if (!isspecial || maxattack > 0 || haszoc)
		{
			AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, -1, ("\t\tGoal::BAD_UTILITY: \t%s, \t%16s, IsNotSpecial, CanAttack, HasZOC\n", g_theGoalDB->Get(m_goal_type)->GetNameText(), agent_ptr->Get_Army()->GetName()));
			return Goal::BAD_UTILITY;
		}
	}

#if defined(_DEBUG) || defined(USE_LOGGING)
	// Maybe this is of some use later
	bool is_transporter = false;
#endif

	if(agent_ptr->Get_Army()->HasCargo() && !CanReachTargetContinent(agent_ptr))
	{
		AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, -1, ("\t\tGoal::BAD_UTILITY: \t%s, \t%16s, Cargo cannot reach target continent\n", g_theGoalDB->Get(m_goal_type)->GetNameText(), agent_ptr->Get_Army()->GetName()));
		return Goal::BAD_UTILITY;
	}

	sint32 transports, max,empty;
	if(Needs_Transporter()
	&& agent_ptr->Get_Army()->GetCargo(transports, max, empty)
	&& empty > 0
	){
		Utility transport_utility = 0;
		Utility           utility = 0;

		sint32            count   = 0;

		for
		(
		    Plan_List::const_iterator match_iter  = m_matches.begin();
		                              match_iter != m_matches.end();
		                            ++match_iter
		)
		{
			Agent_ptr agent_trans_ptr = match_iter->Get_Agent();

			if
			  (
			      !agent_trans_ptr->Get_Is_Dead()
			   &&  match_iter->Get_Needs_Transporter()
			   &&  agent_trans_ptr->EstimateTransportUtility(agent_ptr, utility)
			  )
			{
				transport_utility += utility;

				++count;
			}
		}

		if(count > 0)
		{
			Utility match = (transport_utility / count);
			return match + Get_Raw_Priority();
		}

#if defined(_DEBUG) || defined(USE_LOGGING)
// Maybe this is of some use later
		is_transporter = true;
#endif
	}


	//Set if unit is wounded and it is a retreat of defense goal, add bonus
	//to goalpriority + matching

	PLAYER_INDEX PosOwner = g_theWorld->GetOwner(curr_pos);

	if(g_theGoalDB->Get(m_goal_type)->GetTargetTypeCity()
	&& g_theGoalDB->Get(m_goal_type)->GetTargetOwnerSelf()
	){
		if(g_theGoalDB->Get(m_goal_type)->GetNeedsRoom()
		&& agent_ptr->Get_Army()->Num() + g_theWorld->GetCell(dest_pos)->GetNumUnits() > k_MAX_ARMY_SIZE)
		{
			AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, -1, ("\t\tGoal::BAD_UTILITY: \t%s, \t%16s, Not enough room in target city\n", g_theGoalDB->Get(m_goal_type)->GetNameText(), agent_ptr->Get_Army()->GetName()));
			return Goal::BAD_UTILITY;
		}

		// For Defend or Retreat goals
		if
		  (
		        agent_ptr->Get_Army()->HasCargo()
		    &&  agent_ptr->Get_Army()->IsCargoWounded()
		    && !agent_ptr->Get_Army()->IsCargoObsolete()
		    || !agent_ptr->Get_Army()->HasCargo()
		    &&  agent_ptr->Get_Army()->IsWounded()
		    && !agent_ptr->Get_Army()->IsObsolete()
		  )
		{
			bonus+= g_theGoalDB->Get(m_goal_type)->GetWoundedArmyBonus();
		}
		if(PosOwner != m_playerId
		&&!diplomat.IncursionPermission(PosOwner)
		){
			bonus+= g_theGoalDB->Get(m_goal_type)->GetTreaspassingArmyBonus();
		}
	}
	else if((g_theGoalDB->Get(m_goal_type)->GetTargetOwnerColdEnemy()
	     ||  g_theGoalDB->Get(m_goal_type)->GetTargetOwnerHotEnemy())
	     && (g_theGoalDB->Get(m_goal_type)->GetTargetTypeAttackUnit()
	     ||  g_theGoalDB->Get(m_goal_type)->GetTargetTypeCity())
	     )  //For Attack goals (unit or city)
	{
		if(agent_ptr->Get_Army()->CanSettle())
		{
			if
			  (
			       g_theGoalDB->Get(m_goal_type)->GetTargetTypeCity()
			    && m_target_city.IsValid()
			    && g_theWorld->GetCell(m_target_city->GetPos())->GetNumUnits() == 0
			  )
			{
				// Opportunity action march into the city even if the army contains a settler
			}
			else
			{
				// If there is a settler in the army...
				AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, -1, ("\t\tGoal::BAD_UTILITY: \t%s, \t%16s, Do not fight with a settler in the army\n", g_theGoalDB->Get(m_goal_type)->GetNameText(), agent_ptr->Get_Army()->GetName()));
				return Goal::BAD_UTILITY;
			}
		}

		if( m_target_army.IsValid()
		&& !agent_ptr->Get_Army()->CanFight(*m_target_army.AccessData())
		&& !agent_ptr->Get_Army()->CanCargoFight(*m_target_army.AccessData()))
		{
			AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, -1, ("\t\tGoal::BAD_UTILITY: \t%s, \t%16s, Army cannot fight\n", g_theGoalDB->Get(m_goal_type)->GetNameText(), agent_ptr->Get_Army()->GetName()));
			return Goal::BAD_UTILITY;
		}

		if
		  (
		        agent_ptr->Get_Army()->HasCargo()
		    &&  agent_ptr->Get_Army()->IsCargoWounded()
		    && !agent_ptr->Get_Army()->IsCargoObsolete()
		    || !agent_ptr->Get_Army()->HasCargo()
		    &&  agent_ptr->Get_Army()->IsWounded()
		    && !agent_ptr->Get_Army()->IsObsolete()
		  )
		{
			bonus+= g_theGoalDB->Get(m_goal_type)->GetWoundedArmyBonus();
		}

		if(PosOwner != m_playerId && !diplomat.IncursionPermission(PosOwner))
		{
			bonus += g_theGoalDB->Get(m_goal_type)->GetTreaspassingArmyBonus();
		}
	}
	else if((g_theGoalDB->Get(m_goal_type)->GetTargetOwnerColdEnemy()
	     ||  g_theGoalDB->Get(m_goal_type)->GetTargetOwnerHotEnemy())
	     && (g_theGoalDB->Get(m_goal_type)->GetTargetTypeTradeRoute())
	     )  // For trade routes
	{
		if(agent_ptr->Get_Army()->CanSettle()) // CargoCanSettle
		{
			// If there is a settler in the army...
			AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, -1, ("\t\tGoal::BAD_UTILITY: \t%s, \t%16s, Settler in the army\n", g_theGoalDB->Get(m_goal_type)->GetNameText(), agent_ptr->Get_Army()->GetName()));
			return Goal::BAD_UTILITY;
		}
	}
#if defined(_DEBUG) || defined(USE_LOGGING)  // Add a debug report of goal computing (raw priority and all modifiers)
	Utility report_wounded = bonus - report_garrison_bonus;
#endif //_DEBUG

	if(agent_ptr->Get_Army()->HasCargo() ? agent_ptr->Get_Army()->IsCargoObsolete() : agent_ptr->Get_Army()->IsObsolete())
		bonus += g_theGoalDB->Get(m_goal_type)->GetObsoleteArmyBonus();

#if defined(_DEBUG) || defined(USE_LOGGING)  // Add a debug report of goal computing (raw priority and all modifiers)
	Utility report_obsolete = bonus - report_wounded - report_garrison_bonus;
#endif //_DEBUG

	MapPoint point(-1, -1);

	if(Needs_Transporter())
	{
		sint32 transports;
		sint32 max;
		sint32 empty;

		if(
		       agent_ptr->Get_Army()->GetCargo(transports, max, empty)
		    && empty > 0
		  )
		{
			point = GetClosestCargoPos(agent_ptr);       // If is transporter
		}
		else
		{
			point = GetClosestTransporterPos(agent_ptr); // If needs to be transported
		}
	}
	else
	{
		point = dest_pos;
	}

	point = (!point.IsValid()) ? dest_pos : point;

	sint32 squared_distance = 0;
	double eta = agent_ptr->GetRoundsPrecise(point, squared_distance);
	double cell_dist = sqrt(static_cast<double>(squared_distance));

	if(agent_ptr->Get_Army()->HasCargo())
	{
		// If it is about the cargo, we need another turn to unload
		eta += 1.0;
#if defined(_DEBUG) || defined(USE_LOGGING)
		// Maybe this is of some use later
		is_transporter = true;
#endif
	}

	Utility raw_priority = Get_Raw_Priority();

	const StrategyRecord & strategy =
		Diplomat::GetDiplomat(m_playerId).GetCurrentStrategy();

	sint32 distance_modifier = 1;
	strategy.GetDistanceModifierFactor(distance_modifier);
	Utility time_term = static_cast<Utility>( (eta * distance_modifier) + cell_dist);

	if(g_theGoalDB->Get(m_goal_type)->GetTreaspassingArmyBonus() > 0)
	{
		PLAYER_INDEX pos_owner = g_theWorld->GetCell(curr_pos)->GetOwner();

		// Unowned tiles (owner -1) have no permission to ask about: 1 << -1 is undefined
		if (pos_owner >= 0 && !Diplomat::GetDiplomat(m_playerId).IncursionPermission(pos_owner))
		{
			bonus += g_theGoalDB->Get(m_goal_type)->GetTreaspassingArmyBonus();
		}
	}
#if defined(_DEBUG) || defined(USE_LOGGING) // Add a debug report of goal computing (raw priority and all modifiers)
	Utility report_Treaspassing   = bonus - report_obsolete - report_wounded - report_garrison_bonus;
	Utility report_InVisionRange  = 0;
	Utility report_NoBarbsPresent = 0;
#endif //_DEBUG

	if(agent_ptr->Get_Army()->IsInVisionRangeAndCanEnter(dest_pos))
	{
		/// @ToDo: Use the actual path cost, to check whether the goody hut is really so close.
		bonus += g_theGoalDB->Get(m_goal_type)->GetInVisionRangeBonus();

#if defined(_DEBUG) || defined(USE_LOGGING) // Add a debug report of goal computing (raw priority and all modifiers)
		report_InVisionRange  = bonus - report_Treaspassing - report_obsolete - report_wounded - report_garrison_bonus;
#endif //_DEBUG

		if (!Barbarians::InBarbarianPeriod()
		||  wonderutil_GetProtectFromBarbarians(g_player[agent_ptr->Get_Army()->GetOwner()]->m_builtWonders)
		){
			bonus += g_theGoalDB->Get(m_goal_type)->GetNoBarbarianBonus();
		}
		else if ((agent_ptr->Get_Squad_Class() & k_Goal_SquadClass_CanAttack_Bit) != 0x0)
		{
			bonus += g_theGoalDB->Get(m_goal_type)->GetCanAttackBonus();
		}
#if defined(_DEBUG) || defined(USE_LOGGING) // Add a debug report of goal computing (raw priority and all modifiers)
		// That's now getting a bit freaky, but that is just debug code, of course you can still fix it properly,
		report_NoBarbsPresent = bonus - report_InVisionRange - report_Treaspassing - report_obsolete - report_wounded - report_garrison_bonus;
#endif //_DEBUG
	}

	if(!agent_ptr->Get_Army()->HasCargo())
	{
		if(!g_theWorld->IsOnSameContinent(dest_pos, curr_pos)) // Same continent problem
		{
			if((!agent_ptr->Get_Army()->GetMovementTypeAir()
			&&   g_player[m_playerId]->GetCargoCapacity() <= 0)
			|| (!g_theGoalDB->Get(m_goal_type)->GetTargetOwnerSelf()
			&&  !g_theWorld->HasAdjacentFreeLand(dest_pos, m_playerId)
			&&   g_theWorld->GetCell(dest_pos)->GetNumUnits() > 0
			&&  !agent_ptr->Get_Army()->CanBeachAssault())
			){
				AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, -1, ("\t\tGoal::BAD_UTILITY: \t%s, \t%16s, Army cannot beach assault\n", g_theGoalDB->Get(m_goal_type)->GetNameText(), agent_ptr->Get_Army()->GetName()));
				return Goal::BAD_UTILITY;
			}
		}
	}
	else
	{
		if(!g_theGoalDB->Get(m_goal_type)->GetTargetOwnerSelf()
		&& !g_theWorld->HasAdjacentFreeLand(dest_pos, m_playerId)
		&&  g_theWorld->GetCell(dest_pos)->GetNumUnits() > 0
		&& !agent_ptr->Get_Army()->CanSomeCargoBeachAssault())
		{
			AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, -1, ("\t\tGoal::BAD_UTILITY: \t%s, \t%16s, Cargo cannot beach assault\n", g_theGoalDB->Get(m_goal_type)->GetNameText(), agent_ptr->Get_Army()->GetName()));
			return Goal::BAD_UTILITY;
		}
	}

	Utility match = bonus + time_term + raw_priority;

	const ArmyData* army = agent_ptr->Get_Army().GetData();

	Utility tieBreaker = 0;

	if(agent_ptr->Get_Army()->HasCargo())
	{
		sint32 cargoNum = 0;
		for(sint32 i = 0; i < army->Num(); ++i) // HasCargo, maybe has not be corrected, since we just want to make the sort order stable.
		{
			UnitDynamicArray const * cargo =
				army->Get(i).AccessData()->GetCargoList();

			if(cargo && cargo->Num() > 0)
			{
				cargoNum += cargo->Num();

				for(sint32 j = 0; j < cargo->Num(); ++j)
				{
					const UnitRecord* rec = cargo->Get(j)->GetDBRec();

					tieBreaker += static_cast<Utility>(rec->GetAttack());
					tieBreaker += static_cast<Utility>(rec->GetDefense());
					tieBreaker +=                      rec->GetZBRangeAttack();
					tieBreaker +=                      rec->GetFirepower();
					tieBreaker += static_cast<Utility>(rec->GetArmor());
					tieBreaker +=                      army->Get(i)->CalculateTotalHP();//rec->GetMaxHP();
				}
			}
		}

		// Take the number into account so that we prefer the closest one
		tieBreaker /= cargoNum;
	}
	else
	{
		for(sint32 i = 0; i < army->Num(); ++i) // HasCargo, maybe has not be corrected, since we just want to make the sort order stable.
		{
			const UnitRecord* rec = army->Get(i)->GetDBRec();

			tieBreaker += static_cast<Utility>(rec->GetAttack());
			tieBreaker += static_cast<Utility>(rec->GetDefense());
			tieBreaker +=                      rec->GetZBRangeAttack();
			tieBreaker +=                      rec->GetFirepower();
			tieBreaker += static_cast<Utility>(rec->GetArmor());
			tieBreaker +=                      army->Get(i)->CalculateTotalHP();//rec->GetMaxHP();
		}

		// Take the number into account so that we prefer the closest one
		tieBreaker /= army->Num();
	}

	match += tieBreaker;

#if defined(_DEBUG) || defined(USE_LOGGING) // Add a debug report of goal computing (raw priority and all modifiers) - Calvitix
	MapPoint target_pos = Get_Target_Pos();

	AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, -1,
	("\t\t%9x,\t %9x,\t%9x (%3d,%3d),\t%30s (%3d,%3d) (%3d,%3d),\t%9d,\t%9d,\t%12f,\t%15f,\t%12d,\t%12d,\t%12d,\t%15d,\t%21d,\t%15d,\t%14d,\t%14d,\t%14d,\t%10x,\t%11d,\t%20s,\t%16s,\t%16s,\t%16s \n",
	this,                                          // This goal
	agent_ptr->Get_Army().m_id,                    // The army
	agent_ptr,                                     // The agent
	curr_pos.x,                                    // Agent pos.x
	curr_pos.y,                                    // Agent pos.y
	g_theGoalDB->Get(m_goal_type)->GetNameText(),  // Goal name
	target_pos.x,                                  // Target pos.x
	target_pos.y,                                  // Target pos.y
	dest_pos.x,                                    // Sub target pos.x
	dest_pos.y,                                    // Sub target pos.y
	match,                                         // Computed match value
	raw_priority,                                  // Raw match value
	cell_dist,                                     // Distance to target (Quare rooted quare distance), not identical with path distance
	eta,                                           // Rounds to target
	bonus,                                         // Total bonus
	report_wounded,                                // Whether there wounded units
	report_obsolete,                               // Whether there are obselete units
	report_Treaspassing,                           // Whether we are treaspassing
	time_term,                                     // Time needed to goal, if we would follow a bee line
	report_InVisionRange,                          // In vision range bonus
	report_NoBarbsPresent,                         // If no Barbarian are present bonus
	report_garrison_bonus,                         // If an agent is needed for garrison add a bonus so that it is also selected for garrison
	is_transporter,                                // Whether the agent is a transporter, not really used
	agent_ptr->Get_Goal(),                         // The goal to that this agent is asigned to
	tieBreaker,
	g_theUnitDB->GetNameStr(agent_ptr->Get_Army()->Get(0).GetType()),
	agent_ptr->Get_Army()->GetName(),
	Goal::GetTargetName(curr_pos),
	GetTargetName()
	));
#endif //_DEBUG

	return match;
}

Utility Goal::Get_Initial_Priority() const
{
	const StrategyRecord & strategy = Diplomat::GetDiplomat(m_playerId).GetCurrentStrategy();

	for(sint32 i = 0; i < strategy.GetNumGoalElement(); i++)
	{
		Assert(strategy.GetGoalElement(i)->GetGoalIndex() >= 0);

		if(m_goal_type == strategy.GetGoalElement(i)->GetGoalIndex())
		{
			return strategy.GetGoalElement(i)->GetPriority();
		}
	}

	return Goal::BAD_UTILITY;
}

Utility Goal::Compute_Raw_Priority()
{
	Player *    player_ptr = g_player[m_playerId];
	Assert(player_ptr);

	if (!player_ptr || IsTotallyComplete())
	{
		m_raw_priority = Goal::BAD_UTILITY;
		return m_raw_priority;
	}

	const MapPoint & target_pos = Get_Target_Pos();

	if(!player_ptr->CanUseSeaTab()
	&& (g_theWorld->IsWater(target_pos) || g_theWorld->IsShallowWater(target_pos))
	){
		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, m_goal_type, -1, ("\t  No sea tab\n"));
		m_raw_priority = Goal::BAD_UTILITY;
		return m_raw_priority;
	}

	const GoalRecord * goal_rec = g_theGoalDB->Get(m_goal_type);

	if
	  (
	        goal_rec->GetHasTransportersOrNoCoastalCities()
	    &&
	       (
	            !player_ptr->CanUseSeaTab()
	         ||
	            (
	                  player_ptr->HasCostalCities()
	              && !player_ptr->HasTransporters()
	            )
	       )
	  )
	{
		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, m_goal_type, -1, ("\t  No sea tab\n"));
		m_raw_priority = Goal::BAD_UTILITY;
		return m_raw_priority;
	}

	const MapAnalysis & map = MapAnalysis::GetMapAnalysis();
	PLAYER_INDEX target_owner = Get_Target_Owner();

	// Allways compute a foreign center (even if the target is owned by the player
	// otherwise it compute with coords (0,0) !!
	MapPoint empire_center         = map.GetEmpireCenter(m_playerId);
	MapPoint foreign_empire_center = (target_owner > 0 && m_playerId != target_owner) ? map.GetEmpireCenter(target_owner) : map.GetNearestForeigner(m_playerId, target_pos);

	double cell_value = Get_Initial_Priority();

	if(cell_value == Goal::BAD_UTILITY)
	{
		m_raw_priority = Goal::BAD_UTILITY;
		return m_raw_priority;
	}

#if defined(_DEBUG) || defined(USE_LOGGING) // Add a debug report of goal computing (raw priority and all modifiers) - Calvitix
	double report_cell_initvalue         = cell_value;
	double report_cell_lastvalue         = cell_value;
	double report_cell_threat            = 0.0;
	double report_cell_EnemyValue        = 0.0;
	double report_cell_AlliedValue       = 0.0;
	double report_cell_HomeDistance      = 0.0;
	double report_cell_EnemyDistance     = 0.0;
	double report_cell_Settle            = 0.0;
	double report_cell_Chokepoint        = 0.0;
	double report_cell_MaxPower          = 0.0;
	double report_cell_Unexplored        = 0.0;
	double report_cell_NotVisible        = 0.0;
	double report_cell_NoOwnerTerritory  = 0.0;
	double report_cell_InHomeTerritory   = 0.0;
	double report_cell_InEnemyTerritory  = 0.0;
	double report_cell_SlaveryProtection = 0.0;
	double report_cell_SmallCitySize     = 0.0;
	double report_cell_CityConnected     = 0.0;
	double report_cell_SmallEmpireBonus  = 0.0;
	double report_cell_WeakestEnemyBonus = 0.0;
	double report_cell_BarbarianBonus    = 0.0;
#endif //_DEBUG

	double maxThreat = static_cast<double>(map.GetMaxThreat(m_playerId));
	if ( maxThreat > 0.0 )
	{
		cell_value +=
		( ( static_cast<double>(map.GetThreat(m_playerId, target_pos)) /
		     maxThreat) *
		  g_theGoalDB->Get(m_goal_type)->GetThreatBonus() );

#if defined(_DEBUG) || defined(USE_LOGGING) // Add a debug report of goal computing (raw priority and all modifiers) - Calvitix
		report_cell_threat    = cell_value - report_cell_lastvalue;
		report_cell_lastvalue = cell_value;
#endif //_DEBUG
	}

	double maxEnemyValue = static_cast<double>(map.GetMaxEnemyCityValue(m_playerId));
	if(maxEnemyValue > 0.0)
	{
		cell_value +=
		( ( static_cast<double>(map.GetEnemyCityValue( m_playerId, target_pos)) /
		    maxEnemyValue ) *
		  goal_rec->GetEnemyValueBonus() );

#if defined(_DEBUG) || defined(USE_LOGGING) // Add a debug report of goal computing (raw priority and all modifiers) - Calvitix
		report_cell_EnemyValue = cell_value - report_cell_lastvalue;
		report_cell_lastvalue  = cell_value;
#endif //_DEBUG
	}

	double maxAlliedValue = static_cast<double>(map.GetMaxAlliedCityValue(m_playerId));
	if ( maxAlliedValue > 0)
	{
		cell_value +=
		( ( static_cast<double>(map.GetAlliedCityValue(m_playerId, target_pos)) /
		    maxAlliedValue ) *
		  goal_rec->GetAlliedValueBonus() );

#if defined(_DEBUG) || defined(USE_LOGGING) // Add a debug report of goal computing (raw priority and all modifiers) - Calvitix
		report_cell_AlliedValue = cell_value - report_cell_lastvalue;
		report_cell_lastvalue   = cell_value;
#endif //_DEBUG
	}

	double maxPower = static_cast<double>(map.GetMaxPower(m_playerId)); // Get Max Power of all Allies
	if (maxPower > 0)
	{
		cell_value +=
		( ( static_cast<double>(map.GetPower( m_playerId, target_pos)) /  // Allies' Power at target_pos
		    maxPower ) *
		goal_rec->GetPowerBonus() );

#if defined(_DEBUG) || defined(USE_LOGGING) // Add a debug report of goal computing (raw priority and all modifiers) - Calvitix
		report_cell_MaxPower  = cell_value - report_cell_lastvalue;
		report_cell_lastvalue = cell_value;
#endif //_DEBUG
	}

#if 0
	if(!goal_rec->GetIsGlobalGoal())
	{
		cell_value += sqrt(static_cast<double>
		(MapPoint::GetSquaredDistance(target_pos, empire_center))) * goal_rec->GetDistanceToHomeBonus();
	}
	else
	{
		if(g_theWorld->IsOnSameContinent(target_pos, empire_center))
		{
			sint32 distance;
			float costs = 0.0f;
			g_city_astar.IsLandConnected(m_playerId, target_pos, empire_center, costs, distance);

			cell_value += static_cast<double>(distance * goal_rec->GetDistanceToHomeBonus());
		}
		else
		{
			sint32 distance;
			float costs = 0.0f;
			g_city_astar.FindCityDist(m_playerId, target_pos, empire_center, costs, distance);

			cell_value += static_cast<double>(distance * goal_rec->GetDistanceToHomeBonus());
		}
	}

#if defined(_DEBUG) || defined(USE_LOGGING) // Add a debug report of goal computing (raw priority and all modifiers) - Calvitix
	report_cell_HomeDistance = cell_value - report_cell_lastvalue;
	report_cell_lastvalue    = cell_value;
#endif //_DEBUG

	if (foreign_empire_center.x != 0 && foreign_empire_center.y != 0)//Dangerious if the empire center has coords (0,0)
	{
		if(!goal_rec->GetIsGlobalGoal())
		{
			cell_value += sqrt(static_cast<double>
			(MapPoint::GetSquaredDistance(target_pos, foreign_empire_center))) * goal_rec->GetDistanceToEnemyBonus();
		}
		else
		{
			if(g_theWorld->IsOnSameContinent(target_pos, foreign_empire_center))
			{
				sint32 distance;
				float costs = 0.0f;
				g_city_astar.IsLandConnected(m_playerId, target_pos, foreign_empire_center, costs, distance);

				cell_value += static_cast<double>(distance * goal_rec->GetDistanceToEnemyBonus());
			}
			else
			{
				sint32 distance;
				float costs = 0.0f;
				g_city_astar.FindCityDist(m_playerId, target_pos, foreign_empire_center, costs, distance);

				cell_value += static_cast<double>(distance * goal_rec->GetDistanceToEnemyBonus());
			}
		}
	}

#else
	cell_value += sqrt(static_cast<double>
	(MapPoint::GetSquaredDistance(target_pos, empire_center))) * goal_rec->GetDistanceToHomeBonus();

#if defined(_DEBUG) || defined(USE_LOGGING) // Add a debug report of goal computing (raw priority and all modifiers) - Calvitix
	report_cell_HomeDistance = cell_value - report_cell_lastvalue;
	report_cell_lastvalue    = cell_value;
#endif //_DEBUG

//	if (foreign_empire_center.IsValid()) // Replace when default values of MapPoint are invalid
	if (foreign_empire_center.x != 0 && foreign_empire_center.y != 0)//Dangerious if the empire center has coords (0,0)
	{
		cell_value += sqrt(static_cast<double>
		(MapPoint::GetSquaredDistance(target_pos, foreign_empire_center))) * goal_rec->GetDistanceToEnemyBonus();
	}
#endif

#if defined(_DEBUG) || defined(USE_LOGGING) // Add a debug report of goal computing (raw priority and all modifiers) - Calvitix
	report_cell_EnemyDistance = cell_value - report_cell_lastvalue;
	report_cell_lastvalue     = cell_value;
#endif //_DEBUG

	if (g_theWorld->GetCell( target_pos )->GetIsChokePoint())
	{
		cell_value += goal_rec->GetChokePointBonus();
	}

#if defined(_DEBUG) || defined(USE_LOGGING) // Add a debug report of goal computing (raw priority and all modifiers) - Calvitix
	report_cell_Chokepoint = cell_value - report_cell_lastvalue;
	report_cell_lastvalue  = cell_value;
#endif //_DEBUG

	if(!player_ptr->IsExplored(target_pos))
	{
		if
		  (
		       g_theWorld->IsCity(target_pos)
		    && g_theWorld->GetCell(target_pos)->m_cityHasVisibleTileImprovement
		  )
		{
			// Nothing to add
		}
		else
		{
			cell_value += goal_rec->GetUnexploredBonus();
		}
	}

#if defined(_DEBUG) || defined(USE_LOGGING) // Add a debug report of goal computing (raw priority and all modifiers) - Calvitix
	report_cell_Unexplored = cell_value - report_cell_lastvalue;
	report_cell_lastvalue  = cell_value;
#endif //_DEBUG

	if(!player_ptr->IsVisible(target_pos))
	{
		cell_value += goal_rec->GetNotVisibleBonus();
	}

#if defined(_DEBUG) || defined(USE_LOGGING) // Add a debug report of goal computing (raw priority and all modifiers) - Calvitix
	report_cell_NotVisible = cell_value - report_cell_lastvalue;
	report_cell_lastvalue  = cell_value;
#endif //_DEBUG

	PLAYER_INDEX territoryOwner = g_theWorld->GetCell( target_pos )->GetOwner();
	if(m_playerId == territoryOwner)
	{
		cell_value += goal_rec->GetInHomeTerritoryBonus();
	}

#if defined(_DEBUG) || defined(USE_LOGGING) // Add a debug report of goal computing (raw priority and all modifiers) - Calvitix
	report_cell_InHomeTerritory = cell_value - report_cell_lastvalue;
	report_cell_lastvalue       = cell_value;
#endif //_DEBUG

	if(m_playerId != territoryOwner && territoryOwner >= 0) // 0: Barbarian player
	{
		cell_value += goal_rec->GetInEnemyTerritoryBonus();
	}

#if defined(_DEBUG) || defined(USE_LOGGING) // Add a debug report of goal computing (raw priority and all modifiers) - Calvitix
	report_cell_InEnemyTerritory = cell_value - report_cell_lastvalue;
	report_cell_lastvalue        = cell_value;
#endif //_DEBUG

	if(territoryOwner == PLAYER_UNASSIGNED)
	{
		cell_value += goal_rec->GetNoOwnerTerritoryBonus();
	}

#if defined(_DEBUG) || defined(USE_LOGGING) // Add a debug report of goal computing (raw priority and all modifiers) - Calvitix
	report_cell_NoOwnerTerritory = cell_value - report_cell_lastvalue;
	report_cell_lastvalue        = cell_value;
#endif //_DEBUG

	if ( goal_rec->GetTargetTypeSettleLand() ||
		 goal_rec->GetTargetTypeSettleSea() )
	{
		cell_value += SettleMap::s_settleMap.GetValue(target_pos);

#if defined(_DEBUG) || defined(USE_LOGGING)
		report_cell_Settle    = cell_value - report_cell_lastvalue;
		report_cell_lastvalue = cell_value;
#endif //_DEBUG

	}

	if(m_target_city.IsValid())
	{
		cell_value += goal_rec->GetSlaveryProtectionBonus() * (1.0 - m_target_city.IsProtectedFromSlavery());

#if defined(_DEBUG) || defined(USE_LOGGING)
		report_cell_SlaveryProtection    = cell_value - report_cell_lastvalue;
		report_cell_lastvalue            = cell_value;
#endif //_DEBUG

		sint32 pop;
		m_target_city->GetPop(pop);
		cell_value += (1.0 - (static_cast<double>(pop) / static_cast<double>(m_target_city.CD()->GetOverallMaxPop()))) * static_cast<double>(goal_rec->GetSmallCitySizeBonus());

#if defined(_DEBUG) || defined(USE_LOGGING)
		report_cell_SmallCitySize = cell_value - report_cell_lastvalue;
		report_cell_lastvalue     = cell_value;
#endif //_DEBUG
	}

	const sint32 doubleDistanceFactor = 4;
	sint32 distance = std::numeric_limits<sint32>::max();
	bool isLandConnected = goal_rec->HasConnectionBoni() && player_ptr->IsConnected(target_pos, doubleDistanceFactor * g_theConstDB->Get(0)->GetBorderSquaredRadius(), distance);
	bool isConnected     = goal_rec->HasConnectionBoni() && player_ptr->IsConnected(target_pos, doubleDistanceFactor * g_theConstDB->Get(0)->GetBorderSquaredRadius(), distance, false);

	const GoalRecord::ConnectionBoni* cbRec = goal_rec->GetConnectionBoniPtr();

	// A little ugly but this way I don't have to mess with the debug reports
	if(cbRec != NULL)
	{
		if(isLandConnected)
		{
			double value  =      -static_cast<double>(cbRec->GetLandToCloseCityConnectionBonus() * distance);
			       value /= sqrt( static_cast<double>(doubleDistanceFactor * doubleDistanceFactor * g_theConstDB->Get(0)->GetBorderSquaredRadius())); // Maybe this factor is not the possible maximum
			       value += static_cast<double>(cbRec->GetLandToCloseCityConnectionBonus());

			if(value > 0)
			{
				cell_value += value;
			}
		}

		if(isConnected)
		{
			double value  =      -static_cast<double>(cbRec->GetCloseCityConnectionBonus() * distance);
			       value /= sqrt( static_cast<double>(doubleDistanceFactor * doubleDistanceFactor * g_theConstDB->Get(0)->GetBorderSquaredRadius())); // Maybe this factor is not the possible maximum
			       value += static_cast<double>(cbRec->GetCloseCityConnectionBonus());

			if(value > 0)
			{
				cell_value += value;
			}
		}
	}

#if defined(_DEBUG) || defined(USE_LOGGING)
	report_cell_CityConnected = cell_value - report_cell_lastvalue;
	report_cell_lastvalue     = cell_value;
#endif //_DEBUG

	if
	  (
	       cbRec != NULL
	    && cbRec->GetSmallTargetEmpireBonus() != 0
	    && target_owner != m_playerId
	    && target_owner > -1
	    && g_player[target_owner]->GetNumCities() < cbRec->GetSmallTargetEmpireSize()
	  )
	{
		cell_value += cbRec->GetSmallTargetEmpireBonus();
	}

#if defined(_DEBUG) || defined(USE_LOGGING)
	report_cell_SmallEmpireBonus = cell_value - report_cell_lastvalue;
	report_cell_lastvalue        = cell_value;
#endif //_DEBUG

	if
	  (
	       target_owner != m_playerId
	    && cbRec
	    && cbRec->GetWeakestEnemyBonus() != 0
	    && target_owner > -1
	    && (
	            Diplomat::GetDiplomat(m_playerId).IsBestHotwarEnemy(target_owner)
	         || target_owner == 0
	       )
	  )
	{
		cell_value += cbRec->GetWeakestEnemyBonus();
	}

#if defined(_DEBUG) || defined(USE_LOGGING)
	report_cell_WeakestEnemyBonus = cell_value - report_cell_lastvalue;
	report_cell_lastvalue         = cell_value;
#endif //_DEBUG

	if
	  (
	       target_owner == 0
	    && cbRec
	    && cbRec->GetBarbarianBonus() != 0
	  )
	{
		cell_value += cbRec->GetBarbarianBonus();
	}

#if defined(_DEBUG) || defined(USE_LOGGING)
	report_cell_BarbarianBonus    = cell_value - report_cell_lastvalue;
	report_cell_lastvalue         = cell_value;
#endif //_DEBUG

	sint32 threaten_bonus = GetThreatenBonus();

	m_raw_priority = (Utility) cell_value + threaten_bonus;

	Assert(m_raw_priority <  Goal::MAX_UTILITY);
	Assert(m_raw_priority >= Goal::BAD_UTILITY);
	if (m_raw_priority > Goal::MAX_UTILITY)
		m_raw_priority = Goal::MAX_UTILITY-1;
	else if (m_raw_priority < Goal::BAD_UTILITY)
		m_raw_priority = Goal::BAD_UTILITY;

#if defined(_DEBUG) || defined(USE_LOGGING) // Add a debug report of goal computing (raw priority and all modifiers) - Calvitix
	if(CtpAiDebug::DebugLogCheck(this->Get_Player_Index(), this->Get_Goal_Type(), -1))
	{
		char buff[1024];
		sprintf(buff, "\t %9" PRIXPTR ",\t%s,\t%i, \t\trc(%3d,%3d),\t%14f,\t%14f,\t%14f,\t%14f,\t%14f,\t%14f,\t%14f, rc(%3d,%3d),\t%8f, rc(%3d,%3d), \t%8f,\t%8f,\t%8f,\t%8f,\t\t%8f,\t\t%8f,\t\t%8f,",
		    (uintptr_t)this,
		        goal_rec->GetNameText(),
		        m_raw_priority,
		        target_pos.x,
		        target_pos.y,
		        report_cell_initvalue,
		        report_cell_lastvalue,
		        report_cell_threat,
		        report_cell_EnemyValue,
		        report_cell_AlliedValue,
		        report_cell_MaxPower,
		        report_cell_HomeDistance,
		        empire_center.x,
		        empire_center.y,
		        report_cell_EnemyDistance,
		        foreign_empire_center.x,
		        foreign_empire_center.y,
		        report_cell_Settle,
		        report_cell_Chokepoint,
		        report_cell_Unexplored,
		        report_cell_NotVisible,
		        report_cell_InHomeTerritory,
		        report_cell_InEnemyTerritory,
		        report_cell_NoOwnerTerritory
		       );

		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, m_goal_type, -1, ("%s\t\t%8f,\t\t\t%8f,\t%i,\t\t\t%8f,\t%8f,\t%8f,\t%8f,\t%s\n",
		                                 buff,
		                                 report_cell_SlaveryProtection,
		                                 report_cell_SmallCitySize,
		                                 threaten_bonus,
		                                 report_cell_CityConnected,
		                                 report_cell_SmallEmpireBonus,
		                                 report_cell_WeakestEnemyBonus,
		                                 report_cell_BarbarianBonus,
		                                 GetTargetName()));
	}
	// For some reason the following does not work in VC6:
/*	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, m_goal_type, -1,
	("\t %9x,\t%s,\t%i, \t\trc(%3d,%3d),\t%8f,\t%8f,\t%8f,\t%8f,\t%8f,\t%8f,\t%8f, rc(%3d,%3d),\t%8f, rc(%3d,%3d), \t%8f,\t%8f,\t%8f,\t%8f,\t%8f,\t%s \n",
	this,
	goal_rec->GetNameText(),
	m_raw_priority,
	target_pos.x,
	target_pos.y,
	report_cell_initvalue,
	report_cell_lastvalue,
	report_cell_threat,
	report_cell_EnemyValue,
	report_cell_AlliedValue,
	report_cell_MaxPower,
	report_cell_HomeDistance,
	empire_center.x,
	empire_center.y,
	report_cell_EnemyDistance,
	foreign_empire_center.x,
	foreign_empire_center.y,
	report_cell_Settle,
	report_cell_Chokepoint,
	report_cell_Unexplored,
	report_cell_NotVisible,
	threaten_bonus,
	GetTargetName()
	));*/
#endif //_DEBUG

	return m_raw_priority;
}

bool Goal::CanGoWithoutGrouping(const Agent_ptr & agent_ptr) const
{
	// Add this condition to avoid that a 12 units army with SEIGE goal retreat
	// at 1 tile near the city, because it has left 1 unit and has to group with
	// another one. I Think it is better to go on an seige the city (if there is
	// more than 2/3 left, if more than 8 units).
	MapPoint const target_pos  = Get_Target_Pos(agent_ptr->Get_Army());
	MapPoint const current_pos = agent_ptr->Get_Pos();

	return MapPoint::GetSquaredDistance(target_pos, current_pos) <= 1
	    && (agent_ptr->Get_Army()->Num() > (2*k_MAX_ARMY_SIZE/3)
	     || agent_ptr->Get_Army()->Num() > m_current_attacking_strength.Get_Unit_Count());
}

GOAL_RESULT Goal::Execute_Task()
{
	if(IsTotallyComplete())
		return GOAL_COMPLETE;

	if(!Can_Be_Executed())
		return GOAL_ALREADY_MOVED;

	Assert(m_agents.begin() != m_agents.end());

	const GoalRecord * goal_record  = g_theGoalDB->Get(m_goal_type);

	Set_Sub_Task(SUB_TASK_GOAL);

	// Only ever meant to reflect what LoadTransporters()/RallyTroops()
	// does during THIS call - cleared here so a retry's
	// Dispatch_Goal_Result read sees this call's own outcome, not a
	// stale true left over from an earlier one.
	m_transport_just_filled = false;

	// Captured before resetting - true here means the PREVIOUS call
	// gave an agent a fresh order straight into the rally point, which
	// is exactly the call whose queued order(s) (move, and/or
	// GroupTroops()' own Group_With() merge) have now actually
	// executed by the time this call runs (same ordering guarantee
	// Queue_Execute_Orders_For_Goal relies on elsewhere). Used below to
	// re-enable this goal's agents, scoped to exactly the one call
	// where that matters - see rally_unnecessary_delay memory.
	bool const groupRetryWasPending = m_group_retry_needed;
	m_group_retry_needed = false;

	bool hastogowithoutgrouping = false;

	Agent_List tmpTransporters;
	for
	(
	    Agent_List::iterator agent_iter  = m_agents.begin();
	                         agent_iter != m_agents.end();
	)
	{
		Agent_List::iterator current = agent_iter++;
		Agent_ptr agent_ptr = (Agent_ptr) *current;

		sint32 transporters = 0;
		sint32 max = 0;
		sint32 empty = 0;
		if(agent_ptr->Get_Army()->GetCargo(transporters, max, empty) && empty > 0)
		{
			tmpTransporters.splice(tmpTransporters.end(), m_agents, current);
		}
	}

	m_agents.splice(m_agents.end(), tmpTransporters);

	if(goal_record->GetNeverSatisfied())
	{
		for
		(
		    Agent_List::iterator agent_iter  = m_agents.begin();
		                         agent_iter != m_agents.end();
		                       ++agent_iter
		)
		{
			Agent_ptr    agent_ptr       = (Agent_ptr) *agent_iter;

			/// @ToDo: Reconsider NeverSatisfied
			if(CanGoWithoutGrouping(agent_ptr))
			{
				hastogowithoutgrouping = true;
				break;
			}
		}
	}

	if(Is_Satisfied() || Is_Execute_Incrementally() || hastogowithoutgrouping)
	{
		if(goal_record->GetRallyFirst())
		{
			if(Goal_Too_Expensive())
				return GOAL_FAILED_TOO_EXPENSIVE;

			if(!RallyComplete())
			{
				Set_Sub_Task(SUB_TASK_RALLY);

				if(Ok_To_Rally())
				{
					if(!RallyTroops())
					{
						return GOAL_FAILED_RALLY;
					}
					else
					{
						// RallyTroops()' own order-giving (move orders,
						// GroupTroops()' Group_With() merge) is entirely
						// queued/asynchronous - nothing it does can make
						// RallyComplete() synchronously true within this
						// same call, so there's no "did rally just
						// finish THIS call" case to catch here the way
						// UnGroupFirst's sibling branch below catches
						// UnGroupComplete(). The actual fix for that
						// shape (rally completing one call later, once
						// the queued merge has executed) is at this
						// if's own outer `else` below, using
						// groupRetryWasPending - see its comment and
						// rally_unnecessary_delay memory.
						//
						// If hastogowithoutgrouping is true, execute the
						// goal even if the rally is not complete.
						if(!hastogowithoutgrouping)
						{
							return GOAL_IN_PROGRESS;
						}
						else
						{
							Set_Sub_Task(SUB_TASK_GOAL);

							// TEMP DIAGNOSTIC (2026-12-01) - Semarang siege
							// investigation, player 10. Unlike the sibling
							// groupRetryWasPending branch below (which
							// re-enables EVERY agent because RallyComplete()
							// being true there means the whole force just
							// finished converging), hastogowithoutgrouping
							// firing means the opposite: RallyComplete() is
							// still false, most of this goal is deliberately
							// NOT ready yet - only the specific stack(s)
							// CanGoWithoutGrouping() found are. Without this,
							// RallyTroops()' own per-agent loop had already
							// cleared Get_Can_Be_Executed() on everyone it
							// touched this same call (arrived-at-rally-point,
							// given a move order, or is the rallyAgent
							// itself), so the attack loop just below finds
							// nothing executable and gives no order at all
							// THIS pass - confirmed live (civ3log004.txt
							// turn=761, goal cd3f6fa0, pass 28: sub_task hit
							// SUB_TASK_GOAL with 11 agents, but zero orders
							// logged, force just sat at its rally point and
							// auto-entrenched). Re-enabling the WHOLE goal
							// here instead (mirroring the sibling branch
							// verbatim) would send every still-scattered
							// straggler into its own solo attack order too -
							// the fragmented, piecemeal-loss shape this
							// mechanism exists specifically to avoid.
							sint32 reenabledCount = 0;
							for
							(
							    Agent_List::iterator cgwg_iter  = m_agents.begin();
							                         cgwg_iter != m_agents.end();
							                       ++cgwg_iter
							)
							{
								Agent_ptr cgwg_ptr = (Agent_ptr) *cgwg_iter;

								if(!cgwg_ptr->Get_Is_Dead() && CanGoWithoutGrouping(cgwg_ptr))
								{
									cgwg_ptr->Set_Can_Be_Executed(true);
									++reenabledCount;
								}
							}
							DPRINTF(k_DBG_GAMESTATE,
							    ("CANGOWITHOUTGROUPINGDIAG goal %x re-enabled %d of %zu agents for the attack order\n",
							     this, reenabledCount, m_agents.size()));
						}
					}
				}
				else
				{
					// Ok_To_Rally() can legitimately stay false forever
					// (e.g. an agent stranded on a continent different
					// from the target, never boarding a transport - see
					// its own IsOnSameContinent() check) - confirmed live
					// via gdb (Ok_To_Rally() false, Get_Sub_Task() still
					// SUB_TASK_RALLY, Has_Agent_Still_Rallying() true) for
					// a goal stuck retrying GOAL_IN_PROGRESS forever.
					// RallyTroops() never runs down this path, so without
					// this, m_sub_task stays SUB_TASK_RALLY (set just
					// above) permanently - Dispatch_Goal_Result keeps
					// reading Has_Agent_Still_Rallying()'s per-agent
					// canExec/move-points state, which only RallyTroops()
					// ever updates, so it can never resolve. Same idiom
					// as the two sibling branches right here that already
					// correct it (RallyComplete()==true below, and
					// hastogowithoutgrouping==true just above).
					Set_Sub_Task(SUB_TASK_GOAL);
				}
			}
			else
			{
				// RallyComplete() is already true at entry here - either
				// this goal was never incomplete this cycle, or (the
				// case groupRetryWasPending catches) the PREVIOUS call
				// gave an agent a successful order straight into the
				// rally point, and that order's queued effects (the
				// move, and/or GroupTroops()' own Group_With() merge)
				// have now actually executed, which is exactly what
				// just made RallyComplete() go true for THIS call.
				// Group_With() unconditionally disables both merging
				// parties (agent.cpp) the same way any other successful
				// order-giving call does - correct for the rally sub-
				// task itself, but without re-enabling here, the main
				// per-agent loop below (gated on the same flag,
				// Goal.cpp:3304) would skip the now-complete stack too
				// and never give it its real attack/move order until a
				// fresh outer cycle, even with movement points to
				// spare. Scoped to this goal's own non-dead agents and
				// to exactly this one call (groupRetryWasPending is
				// only ever true once per merge) - not a blanket
				// Reset_Agent_Execution(). See rally_unnecessary_delay
				// memory (Truppe #864 had movement points left to
				// reach Malaca the same turn it finished grouping, but
				// the AI never tried).
				if(groupRetryWasPending)
				{
					for
					(
					    Agent_List::iterator reenable_iter  = m_agents.begin();
					                         reenable_iter != m_agents.end();
					                       ++reenable_iter
					)
					{
						Agent_ptr reenable_ptr = (Agent_ptr) *reenable_iter;

						if(!reenable_ptr->Get_Is_Dead())
						{
							reenable_ptr->Set_Can_Be_Executed(true);
						}
					}
				}

				Set_Sub_Task(SUB_TASK_GOAL);
			}
		}

		// Added an Ungroup method (sometimes, for example to explore,
		// it is more interessant to have a lot of small units rather
		// than a huge army
		else if(goal_record->GetUnGroupFirst())
		{
			Set_Sub_Task(SUB_TASK_UNGROUP);
			if (!UnGroupTroops())
			{
				return GOAL_FAILED_UNGROUP;
			}

			if (!UnGroupComplete())
			{
				return GOAL_IN_PROGRESS;
			}
			else
			{
				Set_Sub_Task(SUB_TASK_GOAL);
			}
		}
/*		else
		{
			Set_Sub_Task(SUB_TASK_GOAL);
		}*/

		for
		(
		    Agent_List::iterator agent_iter  = m_agents.begin();
		                         agent_iter != m_agents.end();
		                       ++agent_iter
		)
		{
			Agent_ptr agent_ptr = (Agent_ptr) *agent_iter;

			if(agent_ptr->Get_Is_Dead())
				continue;

			if(!agent_ptr->Get_Can_Be_Executed())
				continue;

			MapPoint pos = Get_Target_Pos(agent_ptr->Get_Army());

			if(!GotoGoalTaskSolution(agent_ptr, pos))
			{
				// The authoritative search rejected this loaded transport for
				// the goal's own target (see GotoGoalTaskSolution) - fail the
				// execution instead of falling through to TryTransport(),
				// which would look for a transport for the transport itself.
				if(agent_ptr->Get_Army()->HasCargo() && Cannot_Be_Used(agent_ptr))
				{
					return GOAL_FAILED;
				}

				// Partial transport is now accepted (Scheduler::Commit_
				// Transporters_For_Goal only requires at least one
				// transporter, not full capacity), but Needs_Transporter()
				// can still be true afterward (more cargo still wants a
				// ride) - check it first, regardless of how many
				// transporters are already committed, so the goal keeps
				// actively searching for more via Dispatch_Goal_Result's
				// GOAL_NEEDS_TRANSPORT case (Add_Transport_Matches_For_Goal
				// is only ever called from there) instead of settling
				// permanently for whatever it happened to find first.
				if(Needs_Transporter())
				{
					// Which agent gets flagged here is whichever m_agents
					// happens to iterate to first this pass - see if that's
					// a different agent turn to turn even when the
					// top-ranked candidates' own scores barely move (the
					// "boat changes its mind" investigation).
					AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, agent_ptr->Get_Army().m_id,
					    ("\t\tSet_Needs_Transporter: goal %x (%s) flags agent %9x (%9x) at (%d,%d) for ride to (%d,%d)\n",
					     this, g_theGoalDB->Get(m_goal_type)->GetNameText(), agent_ptr, agent_ptr->Get_Army().m_id,
					     agent_ptr->Get_Pos().x, agent_ptr->Get_Pos().y, pos.x, pos.y));

					// No separate "projected" value exists at this call
					// site (unlike Mark_For_Garrison's own walk) - pass
					// the real committed total for both so the Needed vs
					// Current Attacking Strength lines show what
					// Needs_Transporter() itself just compared.
#if defined(_DEBUG) || defined(USE_LOGGING)
					Log_Strength_Debug_Info(m_current_attacking_strength);
#endif

					Set_Needs_Transporter(agent_ptr);
					return GOAL_NEEDS_TRANSPORT;
				}
				else if(Get_Transporters_Num() >= 1)
				{
					// Doesn't need any more transport, but already has at
					// least one committed (possibly already loaded with
					// cargo from an earlier retry) - this one straggler's
					// own path failure is unrelated to transport, so leave
					// it for a later retry instead of failing the whole
					// goal and rolling back what's already working.
					continue;
				}
				else
				{
					return GOAL_FAILED_NEEDS_TRANSPORT;
				}
			}
		}
	}

	return GOAL_IN_PROGRESS; // Maybe this is good as it is
}

bool Goal::IsTotallyComplete() const
{
	return IsComplete() || IsCurrentlyUnavailable();
}

bool Goal::IsComplete() const
{
	return IsInvalid() || IsTargetImmune() || IsInvalidByDiplomacy();
}

bool Goal::IsInvalidByDiplomacy() const
{
	const GoalRecord *goal_record = g_theGoalDB->Get(m_goal_type);
	Diplomat & diplomat = Diplomat::GetDiplomat(m_playerId);
	PLAYER_INDEX target_owner = Get_Target_Owner();

#if defined(_DEBUG) || defined(USE_LOGGING)
	MapPoint target_pos = Get_Target_Pos();
#endif

	Player *player_ptr = g_player[m_playerId];
	Assert(player_ptr != NULL);

	if(m_playerId != 0 && target_owner > 0 && target_owner != m_playerId)
	{
		bool regard_checked = false;
		bool diplomacy_match = true;

		if(player_ptr->HasContactWith(target_owner))
		{
			if(!goal_record->GetTargetOwnerHotEnemy()
			&&  player_ptr->HasWarWith(target_owner))
			{
				return true;
			}

			// Founding a city on another civilisation's territory while
			// we've agreed to withdraw our troops from it (or they
			// demanded it of us) is a far bigger violation than merely
			// passing through, which ArmyData::DoLeaveOurLandsCheck
			// already guards at move time; don't let a Good/Neutral AI
			// even plan it. An Evil AI disregards this, same as it
			// already disregards IncursionPermission below.
			if
			  (
			       (goal_record->GetTargetTypeSettleLand() || goal_record->GetTargetTypeSettleSea())
			    && (diplomat.GetPersonality()->GetAlignmentGood() || diplomat.GetPersonality()->GetAlignmentNeutral())
			    && (AgreementMatrix::s_agreements.HasAgreement(target_owner, m_playerId, PROPOSAL_REQUEST_WITHDRAW_TROOPS)
			     || AgreementMatrix::s_agreements.HasAgreement(m_playerId, target_owner, PROPOSAL_OFFER_WITHDRAW_TROOPS))
			  )
			{
				return true;
			}

			/* disabling, see https://github.com/civctp2/civctp2/pull/217#issuecomment-565860162
			bool iscivilian = false;
			if(
			       m_target_army.m_id != 0
			   &&
			    (
			         goal_record->GetTargetTypeAttackUnit()
			      || goal_record->GetTargetTypeSpecialUnit()
			    )
			  )
			{
				iscivilian = m_target_army->IsCivilian();
			}
			
			if(iscivilian &&
			   !goal_record->GetExecute()->GetUnitPretest_CanEnslaveSettler() &&
			   goal_record->GetTargetOwnerHotEnemy() &&
			   (diplomat.GetPersonality()->GetAlignmentGood() ||
				diplomat.GetPersonality()->GetAlignmentNeutral()))
				return true;
			*/

			if(goal_record->GetTargetOwnerNeutral())
			{
				diplomacy_match =
					diplomat.TestEffectiveRegard(target_owner, NEUTRAL_REGARD);

				regard_checked = true;
			}

			if((!regard_checked || !diplomacy_match) &&
			   goal_record->GetTargetOwnerColdEnemy())
			{
				diplomacy_match =
					diplomat.TestEffectiveRegard(target_owner, COLDWAR_REGARD);

				regard_checked = true;
			}

			if((!regard_checked || !diplomacy_match) &&
			   goal_record->GetTargetOwnerHotEnemy())
			{
				diplomacy_match =
					diplomat.TestEffectiveRegard(target_owner, HOTWAR_REGARD);

				regard_checked = true;
			}

			if((!regard_checked || !diplomacy_match) &&
			   goal_record->GetTargetOwnerAlly())
			{
				diplomacy_match =
					diplomat.TestEffectiveRegard(target_owner, ALLIED_REGARD);

				regard_checked = true;
			}
			// If the goal is not executed by stealth units, forbid to
			// execute it if there is no incursion permission
			// (depending on alignement) - Calvitix
			if((!diplomat.IncursionPermission(target_owner) &&
			    (diplomat.GetPersonality()->GetAlignmentGood() ||
			     diplomat.GetPersonality()->GetAlignmentNeutral()))
			   && (!goal_record->GetSquadClassStealth()
			   &&  !goal_record->GetSquadClassCanEstablishEmbassy()
			   &&  !goal_record->GetSquadClassCanThrowParty()))
			{
				AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, m_goal_type, 0,
					("\t Player %d GOAL %x (%s) (%3d,%3d): Diplomacy match failed : No permission to enter territory of player %d\n", m_playerId, this, g_theGoalDB->Get(m_goal_type)->GetNameText(), target_pos.x, target_pos.y, target_owner));
				return true;
			}

			if(!diplomacy_match)
			{
				AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, m_goal_type, 0,
					("\t Player %d GOAL %x (%s) (%3d,%3d): Diplomacy match failed with player %d.\n", m_playerId, this, g_theGoalDB->Get(m_goal_type)->GetNameText(), target_pos.x, target_pos.y, target_owner));

				return true;
			}
		}
		else if(!goal_record->GetTargetOwnerNoContact())
		{
			AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, m_goal_type, 0,
				("\t Player %d GOAL %x (%s) (%3d,%3d): Target owner %d not contacted.\n", m_playerId, this, g_theGoalDB->Get(m_goal_type)->GetNameText(), target_pos.x, target_pos.y, target_owner));

			return true;
		}
	}

	return false;
}

bool Goal::IsTargetImmune() const
{
	const GoalRecord *goal_record = g_theGoalDB->Get(m_goal_type);
	const OrderRecord * order_record = goal_record->GetExecute();
	PLAYER_INDEX target_owner = Get_Target_Owner();
	MapPoint target_pos = Get_Target_Pos();

	// Don't attack as Barbarian a target that is protected by the Great Wall
	if
	  (
	       m_playerId == PLAYER_INDEX_VANDALS
	    && target_owner > 0
	    && wonderutil_GetProtectFromBarbarians(g_player[target_owner]->m_builtWonders)
	  )
	{
		return true;
	}

	if(m_playerId > 0 && target_owner > 0 && goal_record->HasTargetProtectionWonder())
	{
		const WonderRecord *wonder_rec = goal_record->GetTargetProtectionWonderPtr();

		if(AgreementMatrix::s_agreements.TurnsAtWar(m_playerId, target_owner) < 0
		&& g_player[target_owner]->HasWonder(wonder_rec->GetIndex()))
			return true;
	}

	if(
	      m_target_army.m_id != 0
	   &&
	   (
	       goal_record->GetTargetTypeAttackUnit()
	    || goal_record->GetTargetTypeSpecialUnit()
	   )
	  )
	{
		if(g_theWorld->GetCity(m_target_army->RetPos()).m_id != 0)
			return true;

		bool isspecial;
		bool isstealth;
		sint32 maxattack;
		sint32 maxdefense;
		bool cancapture;
		bool haszoc;
		bool canbombard;
		bool canthrowparty;
		bool canestablishembassy;

		m_target_army->CharacterizeArmy
		                               (
		                                isspecial,
		                                isstealth,
		                                maxattack,
		                                maxdefense,
		                                cancapture,
		                                haszoc,
		                                canbombard,
		                                canthrowparty,
		                                canestablishembassy);

		if(isspecial && !m_target_army->IsVisible(m_playerId))
			return true;

		if(!goal_record->GetTargetTypeAttackUnit()
		&&  maxattack > 0
		){
			return true;
		}
	}

	if(!MapAnalysis::GetMapAnalysis().PlayerCanEnter(m_playerId, target_pos))
		return true;

	// Will be explored once there
/*	if(goal_record->GetTargetTypeUnexplored())
	{
		Unit city = g_theWorld->GetCity(target_pos);
		CellUnitList army;
		g_theWorld->GetArmy(target_pos, army);
		if(army.Num() > 0 || city.m_id != 0x0)
			return true;
	}*/

	switch(order_record->GetTargetPretest())
	{
		case k_Order_TargetPretest_EnemyArmy_Bit:
		case k_Order_TargetPretest_EnemySpecialUnit_Bit:
		case k_Order_TargetPretest_EnemySettler_Bit:
		case k_Order_TargetPretest_EnemyTradeUnit_Bit:
		case k_Order_TargetPretest_AttackPosition_Bit:
			if((m_target_army.m_id != 0) && (m_target_army.GetOwner() == m_playerId))
			{
				Assert(false);
				return true;
			}
			break;
		case k_Order_TargetPretest_TradeRoute_Bit:

			Assert(m_target_city.m_id != 0);
			if((m_target_city.m_id == 0) ||
				(m_target_city.GetCityData()->GetTradeSourceList() == NULL) ||
			   (m_target_city.GetCityData()->GetTradeSourceList()->Num() <= 0))
				return true;
			break;
		case k_Order_TargetPretest_TerrainImprovement_Bit:

			if(goal_record->GetTargetTypeImprovement())
			{
				Assert(m_target_city.m_id != 0);
				if(m_target_city.m_id == 0 ||
				   !m_target_city->GetCityData()->WasTerrainImprovementBuilt())
					return true;
			}
			else
			{
				if(g_theWorld->GetCell(target_pos)->GetNumBuiltImprovementTypes() <= 0)
					return true;
			}
			break;
	}

	if(    !order_record->GetTargetPretestTerrainImprovement()
	    && !order_record->GetTargetPretestTradeRoute()
	  )
	{
		if(!ArmyData::TargetValidForOrder(order_record, target_pos))
			return true;
	}

	// Just exchanges the player, at that size you should conquer
	// @ToDo adapt for players that have the give city wonder and are not at the city limit
	// @ToDo adapt if no new civ is created but Barbarians.
	if(order_record->GetUnitPretest_CanInciteRevolution())
	{
		// target_owner can be PLAYER_UNASSIGNED (e.g. unowned target
		// territory); PLAYER_BARBARIAN and PLAYER_UNASSIGNED are both <= 0,
		// so check that first, before dereferencing g_player[target_owner].
		if(target_owner <= PLAYER_BARBARIAN || g_player[target_owner]->GetNumCities() == 1)
			return true;
	}

	if(order_record->GetUnitPretest_CanPlantNuke())
	{
		if(!g_player[m_playerId]->CanUseNukes())
			return true;
	}

	if(order_record->GetUnitPretest_CanReformCity())
	{
		if(!m_target_city.GetCityData()->IsConverted())
			return true;
	}

	if(order_record->GetUnitPretest_CanSueFranchise())
	{
		if(!m_target_city.GetCityData()->IsFranchised())
			return true;
	}

	if(     order_record->GetUnitPretest_CanSue()
	    &&  m_target_army.m_id != 0
	    && !m_target_army->CanBeSued()
	  )
	{
		return true;
	}

	if(order_record->GetUnitPretest_EstablishEmbassy())
	{
		if(    g_player[m_playerId]->HasWarWith(m_target_city.GetOwner())
		    || g_player[m_playerId]->HasEmbassyWith(m_target_city->GetOwner())
		    || wonderutil_GetCloseEmbassies(g_player[m_target_city.GetOwner()]->m_builtWonders)
		  )
		{
			return true;
		}
	}

	if (order_record->GetUnitPretest_ThrowParty())
	{
		if(    g_player[m_playerId]->HasWarWith(m_target_city.GetOwner())
		    || !Diplomat::GetDiplomat(m_target_city.GetOwner()).ReadyToParty()
		  )
		{
			return true;
		}
	}

	if(order_record->GetUnitPretest_CanCreateFranchise())
	{
		if(m_target_city.GetCityData()->GetFranchiseOwner() == m_playerId)
			return true;
	}

	if(order_record->GetUnitPretest_CanBioTerror())
	{
		if(m_target_city.GetCityData()->IsBioInfected())
			return true;
	}

	if(order_record->GetUnitPretest_CanNanoInfect())
	{
		if(m_target_city.GetCityData()->IsNanoInfected())
			return true;
	}

	if(order_record->GetUnitPretest_CanConvertCity())
	{
		if(m_target_city.GetCityData()->GetConvertedTo() == m_playerId)
			return true;
	}

	if(order_record->GetUnitPretest_CanInterceptTrade())
	{
		Assert(m_target_city.m_id != 0);
		if((m_target_city.m_id == 0) ||
		  ((m_target_city.GetCityData()->GetTradeSourceList()) &&
		   (m_target_city.GetCityData()->GetTradeSourceList()->Num() <= 0)))
			return true;
	}

	// Try to steal technology only if the other civ has more advances than player
	// Otherwise, spy can do anything else
	if(order_record->GetUnitPretest_CanStealTechnology())
	{
		// target_owner can be PLAYER_UNASSIGNED (e.g. unowned target
		// territory), which is not a valid g_player[] index.
		if(target_owner == PLAYER_UNASSIGNED)
			return true;

		sint32 num = 0;
		delete[] g_player[m_playerId]->m_advances->CanAskFor(g_player[target_owner]->m_advances, num);

		if(num <= 0)
			return true;
	}

	if(!wonderutil_GetProhibitSlavers(g_theWonderTracker->GetBuiltWonders()))
	{
		// Abolitionist has to go to cities with slaves
		if(    order_record->GetUnitPretest_CanInciteUprising()
		    || order_record->GetUnitPretest_CanUndergroundRailway()
		  )
		{
			if(m_target_city.GetCityData()->SlaveCount() == 0)
				return true;
		}

		if(order_record->GetUnitPretest_CanSlaveRaid())
		{
			sint32 popCount;
			m_target_city.GetCityData()->GetPop(popCount);

			// Slavers must go to cities with population to enslave, give an extra point so that the city isn't killed on conquest
			if(popCount <= 2)
				return true;
		}

		if(      order_record->GetUnitPretest_CanEnslaveSettler()
		     &&  m_target_army.m_id != 0
		     && !m_target_army->CanBeEnslaved()
		   )
		{
			return true;
		}
	}
	else
	{
		if(order_record->GetUnitPretest_CanInciteUprising()
		|| order_record->GetUnitPretest_CanUndergroundRailway()
		|| order_record->GetUnitPretest_CanSlaveRaid()
		|| order_record->GetUnitPretest_CanEnslaveSettler()
		  )
		{
			return true;
		}
	}

	return false;
}

bool Goal::IsCurrentlyUnavailable() const
{
	const GoalRecord *goal_record = g_theGoalDB->Get(m_goal_type);
	Diplomat & diplomat = Diplomat::GetDiplomat(m_playerId);
	PLAYER_INDEX target_owner = Get_Target_Owner();
	MapPoint target_pos = Get_Target_Pos();

	const OrderRecord * order_record = g_theGoalDB->Get(m_goal_type)->GetExecute();

	if(g_player[m_playerId]->GetGold() < order_record->GetGold()) // Keep
	{
		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, m_goal_type, 0,
		    ("GOAL %x (%s): Not enough gold to perform goal.\n", this, g_theGoalDB->Get(m_goal_type)->GetNameText()));

		return true;
	}

	// Questionable whether it should be here, looks like we have also only one launch target, shouldn't there be more?
	if(order_record->GetUnitPretest_CanNukeCity())
	{
		if(diplomat.GetNuclearLaunchTarget() == target_owner)
			return true;
	}

	if(goal_record->GetAvoidWatchfulCity())
	{
		Assert(m_target_city.m_id != 0);
		if(m_target_city->IsWatchful())
			return true;
	}

	if(goal_record->GetTargetTypeChokePoint())
	{
		CellUnitList army;

		g_theWorld->GetArmy(target_pos, army);
		if(g_theWorld->GetCell(target_pos)->GetNumUnits() > 0
		&& army.GetOwner() != m_playerId)
			return false;

		// Don't report a satisfied-and-held chokepoint as unavailable:
		// IsCurrentlyUnavailable() feeds IsTotallyComplete(), which makes
		// Execute_Task() return GOAL_COMPLETE and release the agents
		// holding the position - tearing down the very garrison that just
		// got established there. A chokepoint is a position to be held,
		// like GOAL_DEFEND/GOAL_GARRISON; Is_Satisfied() alone (checked
		// separately in Commit_Agent) already stops recruiting more units
		// once enough are committed, without disbanding the ones in place.
	}

	if(order_record->GetUnitPretest_CanInciteRevolution())
	{
		sint32 cost;
		if(ArmyData::GetInciteRevolutionCost(target_pos, cost) &&
			(cost > g_player[m_playerId]->GetGold()))
			return true;
	}

	if(order_record->GetUnitPretest_NoFuelThenCrash())
	{
		if(g_theUnitPool->IsValid(m_target_city)
		&& target_owner != m_playerId
		  )
		{
			return true;
		}
		else if(g_theArmyPool->IsValid(m_target_army)
		     && target_owner != m_playerId
		       )
		{
			return true;
		}
		else if(!g_theWorld->IsAirfield(target_pos)) // Changes if units are there
		{
			return true;
		}
	}

	return false;
}

bool Goal::IsInvalid() const
{
	if(m_playerId < 0)
	{
		Assert(false);
		return true;
	}

	bool isArmy = m_target_army.m_id != 0;

	const GoalRecord *goal_record = g_theGoalDB->Get(m_goal_type);

	if(   isArmy
	   &&
	      (
	          goal_record->GetTargetTypeAttackUnit()
	       || goal_record->GetTargetTypeSpecialUnit()
	      )
	  )
	{
		if(!g_theArmyPool->IsValid(m_target_army))
			return true;
		else if(m_target_army->Num() <= 0)
			return true;
		else
			return false;
	}

	if(goal_record->GetTargetTypeCity()
	|| goal_record->GetTargetTypeTradeRoute()
	|| goal_record->GetTargetTypeImprovement()
	){
		if(!g_theUnitPool->IsValid(m_target_city))
			return true;

		CityData *city = m_target_city->GetCityData();
		if(city == NULL)
		{
			Assert(false);
			return true;
		}

		if(goal_record->GetTargetOwnerSelf())
		{
			if(city->GetOwner() != m_playerId)
				return true;
		}
		else
		{
			if(city->GetOwner() == m_playerId)
				return true;
		}
	}

	if(goal_record->GetTargetTypeEndgame())
	{
		return(!terrainutil_HasEndgame( Get_Target_Pos() ));
	}

	if (goal_record->GetTargetTypeUnexplored() )
		return(g_player[m_playerId]->IsExplored(Get_Target_Pos()));

	if(goal_record->GetTargetTypeSettleLand()
	|| goal_record->GetTargetTypeSettleSea()
	){
		if(!SettleMap::s_settleMap.CanSettlePos(Get_Target_Pos()))
			return true;

		if(g_theWorld->HasCity(Get_Target_Pos()))
			return true;
	}

	if(goal_record->GetTargetTypeGoodyHut())
		return(g_theWorld->GetGoodyHut(Get_Target_Pos()) == NULL);

	// Check whether the target can refuel the given army
	if(goal_record->GetTargetTypePetrolStation())
	{
		if(g_theUnitPool->IsValid(m_target_city))
		{
			CityData *city = m_target_city->GetCityData();
			if(city == NULL){
				Assert(0);
				return true;
			}

			if(goal_record->GetTargetOwnerSelf()
			&& city->GetOwner() != m_playerId)
				return true;
			else if(!goal_record->GetTargetOwnerSelf()
				 &&  city->GetOwner() == m_playerId)
				return true;
		}
//		else if(g_theArmyPool->IsValid(m_target_army)){ // Aircraft carriers are missing
//			return Cannot carry aircrafts;
//		}
		return !g_theWorld->IsAirfield(Get_Target_Pos());
	}

	return false;
}

bool Goal::IsTimeToRemove() const
{
	if ( IsInvalid() || IsComplete() ||
		 (g_theGoalDB->Get(m_goal_type)->GetRemoveWhenComplete() &&
		  IsTotallyComplete() ) )
		 return true;
	return false;
}

bool Goal::Pretest_Bid(const Agent_ptr agent_ptr, const MapPoint & target_pos) const
{
	const Army & army = agent_ptr->Get_Army();

	if (army->GetMinFuel() != 0x7fffffff)
	{
		sint32 num_tiles_to_half;
		sint32 num_tiles_to_empty;
		army->CalcRemainingFuelTiles(num_tiles_to_half, num_tiles_to_empty);

		sint32 distance_to_refuel;
		sint32 distance_to_target;
		MapPoint refuel_pos(-1, -1);
		// target_pos is a candidate bid target being fuel-feasibility
		// tested here, not the army's real position - an "unreachable"
		// result below is the routine, expected way this loop rejects an
		// infeasible candidate, not a bug, so don't let GetNearestRefuel
		// log/assert on it.
		CtpAi::GetNearestRefuel(army, target_pos, refuel_pos, distance_to_refuel, false);

		distance_to_target =
		    static_cast<sint32>(sqrt(static_cast<double>
		    (MapPoint::GetSquaredDistance(army->RetPos(), target_pos))
		    ));

		// A plane burns the fuel for all its movement points in every turn
		// that it ends away from a city, airfield or carrier, also for the
		// points it does not use - an attack ends its turn, and so does
		// waiting. Only the last leg, back to the refuelling place, can end
		// early on landing. Counting just the tiles (distance to the target
		// plus distance back) sent planes on trips they could not finish:
		// they crashed on the way back (civctp2 #180). Single use units
		// (missiles) do not come back, the old count is fine for them.
		bool single_use = true;
		for (sint32 i = 0; i < army->Num(); ++i)
		{
			if (!army->Get(i).GetDBRec()->GetSingleUse())
			{
				single_use = false;
				break;
			}
		}

		sint32 fuel_needed = distance_to_target + distance_to_refuel;
		if (!single_use)
		{
			double cur_move = 0.0;
			double max_move = 0.0;
			army->CurMinMovementPoints(cur_move);
			army->MinMovementPoints(max_move);

			double const tile_cost  = g_theConstDB->Get(0)->GetMoveAirCost();
			sint32 const tiles_now  = static_cast<sint32>(cur_move / tile_cost);
			sint32 const tiles_turn = std::max<sint32>(1, static_cast<sint32>(max_move / tile_cost));

			sint32 burnt = tiles_now; // the rest of this turn is used up in any case
			if (distance_to_target > tiles_now)
			{
				sint32 const later = distance_to_target - tiles_now;
				burnt += ((later + tiles_turn - 1) / tiles_turn) * tiles_turn;
			}

			fuel_needed = burnt + std::max<sint32>(distance_to_refuel, 0);
		}

		if (num_tiles_to_empty < fuel_needed)
			return false;
	}

	const GoalRecord *goal_rec = g_theGoalDB->Get(m_goal_type);

	if (goal_rec->GetSquadClassCanBombard())
	{
		if(g_theWorld->GetCell(target_pos)->IsAnyUnitInCell())
		{
			CellUnitList* defenders = g_theWorld->GetCell(target_pos)->UnitArmy();
			if(!army->CanBombardTargetType(*defenders))
				return false;
		}
		else
		{
			return false;
		}
	}

	const OrderRecord *order_rec = goal_rec->GetExecute();

	sint32 transports;
	sint32 max_cargo_slots;
	sint32 empty_cargo_slots;

	army->GetCargo(transports, max_cargo_slots, empty_cargo_slots);

	if (transports > 0 )
	{
		if ((empty_cargo_slots < max_cargo_slots) || (army->HasCargo()))
		{
			ORDER_TEST cargo_test = army->CargoTestOrderHere(order_rec, target_pos);
			if ( cargo_test == ORDER_TEST_ILLEGAL ||
				 cargo_test == ORDER_TEST_INVALID_TARGET )
				return false;
			else
				return true;
		}
		else if (Needs_Transporter())
			return true;
	}

	bool needs_land_unit  = goal_rec->GetTargetTypeCity() && !m_target_city.CD()->IsCoastal();
	     needs_land_unit &= goal_rec->GetTargetOwnerSelf();
//	     needs_land_unit &= !m_target_city.CD()->IsCoastal(); // This is evaluated, even if needs_land_unit is false
	     needs_land_unit |= goal_rec->GetTargetTypeGoodyHut();

	uint32 movement_type  = army->GetMovementType();
	if (army->HasCargo())
	       movement_type |= army->GetCargoMovementType();

	bool land_movement = ((movement_type &
	        (k_Unit_MovementType_Land_Bit | k_Unit_MovementType_Mountain_Bit)) != 0x0);
	land_movement &= ((movement_type & k_Unit_MovementType_Air_Bit) == 0x0);

	if (needs_land_unit && !land_movement)
	{
		return false;
	}

	if ( army->CanNukeCity() &&
		 (g_theWorld->GetCell(target_pos)->GetOwner() != m_playerId ||
		  g_theWorld->GetCity(target_pos).m_id != 0x0) )
		return false;

	if ( army->TestOrder(order_rec) == ORDER_TEST_ILLEGAL && army->CargoTestOrder(order_rec) == ORDER_TEST_ILLEGAL)
		return false;

	if ( !army->CanEnter(target_pos) )
		return false;

	return true;
}

void Goal::Log_Debug_Info(const int &log) const
{
#if defined(_DEBUG) || defined(USE_LOGGING)

	const char *name = g_theGoalDB->Get(m_goal_type)->GetNameText();

	MapPoint pos  = Get_Target_Pos();

	if(m_raw_priority > BAD_UTILITY)
	{
		AI_DPRINTF
		          (
		           log,
		           m_playerId,
		           m_goal_type,
		           -1,
		           (
		                "\tGoal %9x,\t%s,\tRaw priority: %8d, Combined priority%8d,\t(%3d,%3d) (%s)\n",
		                this,
		                name,
		                m_raw_priority,
		                m_combinedUtility,
		                pos.x,
		                pos.y,
		                GetTargetName()
		           )
		          );
	}
	else
	{
		AI_DPRINTF
		          (
		           log,
		           m_playerId,
		           m_goal_type,
		           -1,
		           (
		                "\tGoal %9x,\t%s,\tBAD_UTILITY,\t(%d,%d) (%s)\n",
		                this,
		                name,
		                pos.x,
		                pos.y,
		                GetTargetName()
		           )
		          );
	}

	Plan_List::const_iterator plan_iter;
	sint32 count = 0;
	for
	(
	      plan_iter  = m_matches.begin();
	      plan_iter != m_matches.end();
	    ++plan_iter
	)
	{
		Agent_ptr agent = plan_iter->Get_Agent();
		Utility value   = plan_iter->Get_Matching_Value();

		if(value > Goal::BAD_UTILITY)
		{
			SQUAD_CLASS goal_squad_class = g_theGoalDB->Get(m_goal_type)->GetSquadClass();
			AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, -1,
				("\t\t[%3d] match=%d %s (agent: %10x, \t%16s), goal class=%3x, squad class=%3x, test class=%d\t",
					count++, value, g_theGoalDB->Get(m_goal_type)->GetNameText(), agent, agent->Get_Army()->GetName(), goal_squad_class, agent->Get_Squad_Class(), ((goal_squad_class & agent->Get_Squad_Class()) == goal_squad_class)));

			agent->Log_Debug_Info(k_DBG_SCHEDULER_DETAIL, this);
		}
		else
		{
			AI_DPRINTF
			          (
			           k_DBG_SCHEDULER_DETAIL,
			           m_playerId,
			           m_goal_type,
			           -1,
			             (
			              "\t\t[%3d] First match with bad utility: In all, there were %d matches with bad utility.\n",
			              count,
			              m_matches.size() - count
			             )
			            );

			break;
		}
	}

	bool log_army = false;
	bool log_goal = CtpAiDebug::DebugLogCheck(m_playerId, m_goal_type, -1);

	Agent_List::const_iterator agent_iter;
	for
	(
	      agent_iter  = m_agents.begin();
	      agent_iter != m_agents.end();
	    ++agent_iter
	)
	{
		Agent_ptr agent_ptr = (Agent_ptr) *agent_iter;

		if(CtpAiDebug::DebugLogCheck(m_playerId, m_goal_type, agent_ptr->Get_Army().m_id))
		{
			log_army = true;

			pos = Get_Target_Pos(agent_ptr->Get_Army());
			break;
		}
	}

	if(!log_army || !log_goal)
	{
		return;
	}

	if (GetSubGoalCount() > 0)
		AI_DPRINTF(log,  m_playerId, m_goal_type, -1, ("\t\t\tCommitted Agents by sub: %d\n", GetSubGoalCount()));

	if(m_sub_goal != nullptr)
	{
		for( agent_iter  = m_sub_goal->m_agents.begin();
		     agent_iter != m_sub_goal->m_agents.end();
		     agent_iter++
		){
			Agent_ptr agent_ptr = (Agent_ptr) *agent_iter;
			agent_ptr->Log_Debug_Info(log, this);
		}
	}

	if (m_agents.size())
		AI_DPRINTF(log,  m_playerId, m_goal_type, -1, ("\t\t\tCommitted Agents: %d\n", m_agents.size()));

	for( agent_iter  = m_agents.begin();
	     agent_iter != m_agents.end();
	     agent_iter++
	){
		Agent_ptr agent_ptr = (Agent_ptr) *agent_iter;
		agent_ptr->Log_Debug_Info(log, this);
	}

#endif // _DEBUG
}

bool Goal::FollowPathToTask( Agent_ptr first_army,
                                Agent_ptr second_army,
                                MapPoint &dest_pos,
                                Path &found_path)
{
	Unit city = g_theWorld->GetCity(first_army->Get_Pos());
	if(city.m_id != 0)
	{
		if(first_army->Get_Pos() != dest_pos)
		{
			if(first_army->IsNeededForGarrison())
			{
				Assert(false);
				AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, m_goal_type, first_army->Get_Army().m_id,
					("GOAL %x (%d): FollowPathToTask::Can not send army needed for garrison to destination (x=%d,y=%d):\n", this,
					m_goal_type, dest_pos.x, dest_pos.y));
				first_army->Log_Debug_Info(k_DBG_SCHEDULER, this);
				uint8 magnitude = 220;
				g_graphicsOptions->AddTextToArmy(first_army->Get_Army(), "GARRISON", magnitude, m_goal_type, this);
				return false;
			}
			else
			{
				// Do nothing, city garrisons are calculated before build phase, where it only matters.
				// Garrison units are only calculated ones, so that nothing changes between process matches.
			}
		}
	}

	const GoalRecord *goal_rec = g_theGoalDB->Get(m_goal_type);
	const OrderRecord *order_rec;
	ORDER_TEST test = ORDER_TEST_OK;

	if (m_sub_task == SUB_TASK_GOAL
	||  m_sub_task == SUB_TASK_TRANSPORT_TO_GOAL) // @ToDo clean this
	{
		order_rec = goal_rec->GetExecute();
		if (first_army->Get_Army()->HasCargo() )
		{
			test = first_army->Get_Army()->CargoTestOrderHere(order_rec, dest_pos );

			if
			  (
			       (    first_army->Get_Army()->GetMovementTypeAir()
			         // Sea transporters can't themselves enter a foreign
			         // water-tile city, so for an underwater
			         // target its cargo needs the same "carrier can't, cargo
			         // can" handling air transporters already get: Unload
			         // before the destination and let the cargo continue on foot
			         // via any tunnel connection. Left scoped to water
			         // targets only - a land target's full path stays
			         // unsnipped, which is still useful to see on the map
			         // for debugging.
			         ||  g_theWorld->IsWater(dest_pos)
			       )
			   && !first_army->Get_Army()->TestOrderAny(order_rec)
			   &&  first_army->Get_Army()->TestCargoOrderAny(order_rec)
			  )
			{
				order_rec = CtpAi::GetUnloadOrder();
				dest_pos  = found_path.SnipEndUntilCargoCanEnter(first_army->Get_Army());
			}
			else if
			  (
			   (
			        first_army->Get_Pos() == dest_pos
			     && city.m_id != 0x0
			   )
			    ||
			   (
			        g_theWorld->HasCity(dest_pos)
			     && g_theWorld->GetCity(dest_pos)->GetOwner() == first_army->Get_Army()->GetOwner()
			   )
			  )
			{
				order_rec = CtpAi::GetUnloadOrder();
			}
		}
		else
		{
			test = first_army->Get_Army()->TestOrderHere(order_rec, dest_pos );
		}
	}
//	else if(m_sub_task == SUB_TASK_CARGO_TO_BOARD)
//	{
//		order_rec = CtpAi::GetBoardTransportOrder();
//	}
	else
	{
		order_rec = CtpAi::GetMoveOrder();
	}

	if(test == ORDER_TEST_OK
	|| test == ORDER_TEST_NO_MOVEMENT
	){

		//I want to see armytext even in optimized test version - Calvitix
		Utility val = Compute_Agent_Matching_Value(first_army);
		uint8 magnitude = (uint8) (((5000000 - val)* 255.0) / 5000000);
		const char * myText = goal_rec->GetNameText();
		MBCHAR * myString   = new MBCHAR[strlen(myText) + 80];
		MBCHAR * goalString = new MBCHAR[strlen(myText) + 40];
		memset(goalString, 0, strlen(myText) + 40);
		memset(myString,   0, strlen(myText) + 80);

		for (uint8 myComp = 0; myComp < strlen(myText) - 5; myComp++)
		{
			goalString[myComp] = myText[myComp + 5];
		}

		MapPoint targetPos = Get_Target_Pos(first_army->Get_Army());
		switch (m_sub_task)
		{
			case SUB_TASK_RALLY:
				sprintf(myString, "Group to (%d,%d), %s %s (%d,%d)", dest_pos.x, dest_pos.y, goalString, GetTargetName(), targetPos.x, targetPos.y);
				break;
			case SUB_TASK_TRANSPORT_TO_BOARD:
				sprintf(myString, "Boat to (%d,%d), %s %s (%d,%d)", dest_pos.x, dest_pos.y, goalString, GetTargetName(), targetPos.x, targetPos.y);
				break;
			case SUB_TASK_TRANSPORT_TO_GOAL:
				sprintf(myString, "Transp. to (%d,%d), %s %s (%d,%d)", dest_pos.x, dest_pos.y, goalString, GetTargetName(), targetPos.x, targetPos.y);
				break;
			case SUB_TASK_CARGO_TO_BOARD:
				sprintf(myString, "Cargo. to (%d,%d), %s %s (%d,%d)", dest_pos.x, dest_pos.y, goalString, GetTargetName(), targetPos.x, targetPos.y);
				break;
			case SUB_TASK_AIRLIFT:
				sprintf(myString, "Airlift to (%d,%d), %s %s (%d,%d)", dest_pos.x, dest_pos.y, goalString, GetTargetName(), targetPos.x, targetPos.y);
				break;
			case SUB_TASK_GOAL:
			default:
				sprintf(myString, "%s %s (%d,%d)", goalString, GetTargetName(), dest_pos.x, dest_pos.y);
				break;
		}

		g_graphicsOptions->AddTextToArmy(first_army->Get_Army(), myString, magnitude, m_goal_type, this);
		delete[] myString;
		delete[] goalString;

		if (first_army->Get_Can_Be_Executed())
		{
			Assert(order_rec);
			if (order_rec)
			{
				if(m_sub_task == SUB_TASK_RALLY)
				{
					if(first_army->Get_Pos() != dest_pos)
					{
						first_army->PerformOrderHere(order_rec, (Path *)&found_path, GEV_INSERT_Tail);
					}
				}
				else if(m_sub_task != SUB_TASK_CARGO_TO_BOARD)
				{
					first_army->PerformOrderHere(order_rec, (Path *)&found_path);
				}
				else
				{
					first_army->PerformOrderHere(order_rec, (Path *) &found_path, GEV_INSERT_Tail);
				}
			}
		}
		else
		{
			// Nothing
		}

		return true;
	}
	else
	{
		const char * myText = goal_rec->GetNameText();
		MBCHAR * myString = new MBCHAR[strlen(myText) + 80];
		memset(myString, 0, strlen(myText) + 80);
		sprintf(myString, "%s failed at (%d, %d), order: %s", goal_rec->GetNameText(), dest_pos.x, dest_pos.y, order_rec->GetNameText());

		g_graphicsOptions->AddTextToArmy(first_army->Get_Army(), myString, 0, m_goal_type, this);
		delete[] myString;

		if(test != ORDER_TEST_OK && test == ORDER_TEST_NO_MOVEMENT)
		{
			AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, m_goal_type, first_army->Get_Army().m_id,
				("GOAL %x (%d): FollowPathToTask:: failed TestOrderHere( %s, (%d,%d))\n", this, m_goal_type,
				order_rec->GetNameText(),dest_pos.x,dest_pos.y));
		}

		return false;
	}
}

bool Goal::GotoTransportTaskSolution(Agent_ptr the_army, Agent_ptr the_transport, MapPoint & pos)
{
	MapPoint dest_pos;
	Path found_path;
	bool check_dest;

	bool found = false;

	switch (m_sub_task)
	{

	case SUB_TASK_AIRLIFT:
	{
		MapPoint start_pos = the_army->Get_Pos();

		sint16 cargo_cont = g_theWorld->GetContinent(start_pos).GetLandContinent(); // Dangerous with transport target can be closer

		Unit nearest_city;
		MapPoint nearest_airfield;
		double airfield_distance = 0.0;
		double     city_distance = 0.0;
		bool airfield_found = g_player[m_playerId]->
		                      GetNearestAirfield(start_pos, nearest_airfield, cargo_cont);
		bool     city_found = g_player[m_playerId]->
		                      GetNearestCity(start_pos, nearest_city, city_distance, false);
		if (airfield_found)
		{
			airfield_distance = MapPoint::GetSquaredDistance(start_pos, nearest_airfield);
		}

		if (airfield_found && city_found && (airfield_distance < city_distance))
			dest_pos = nearest_airfield;
		else if (city_found)
		{
			dest_pos = nearest_city.RetPos();
		}
		else
		{
			return false;
		}

		if
		  (
		       dest_pos == start_pos
		    && dest_pos == the_transport->Get_Army()->RetPos()
		  )
		{
			the_army->MoveIntoTransport();

			the_transport->Set_Can_Be_Executed(false);

			pos = dest_pos;
			return true;
		}

		check_dest = true;

		found = Agent::FindPath(the_army->Get_Army(), dest_pos, check_dest, found_path);

		if (found && FollowPathToTask(the_army, the_transport, dest_pos, found_path) )
		{
			// move_intersection = the_transport->Get_Army().GetMovementType();

			found = Agent::FindPath(the_transport->Get_Army(), dest_pos, check_dest, found_path);

			if (found && FollowPathToTask(the_transport, the_army, dest_pos, found_path) )
			{
				pos = dest_pos;
				return true;
			}
		}

		break;
	}
	case SUB_TASK_TRANSPORT_TO_BOARD:
	{
		if(!pos.IsValid())
		{
			dest_pos = the_army->Get_Pos();
			check_dest = false;
		}
		else
		{
			dest_pos = pos;
			check_dest = true;
		}

		if(!the_transport->Get_Can_Be_Executed())
		{
			pos = the_transport->Get_Target_Pos();
			Assert(pos.IsValid());
			return true;
		}

		Cell*  theCell = g_theWorld->GetCell(the_transport->Get_Pos());
		sint32 numUnitsInCity = the_transport->GetUnitsAtPos();
		sint32 numUnitsInArmy = the_army->Get_Army()->Num();

		if(theCell->HasCity()
		   && numUnitsInCity + numUnitsInArmy > k_MAX_ARMY_SIZE)
		{
			if(!pos.IsValid())
			{
				pos = dest_pos;
			}

			dest_pos = MoveTransportOutOfCity(the_transport, the_army);

			the_transport->Set_Target_Pos(dest_pos);
			the_transport->Set_Can_Be_Executed(false);
			return true;
		}

		if(dest_pos == the_transport->Get_Pos()
		|| the_transport->Get_Army()->CheckValidDestination(dest_pos)
		){
			if(!pos.IsValid())
			{
				pos = dest_pos;
			}

			const GoalRecord *goal_rec = g_theGoalDB->Get(m_goal_type);
			Utility val = Compute_Agent_Matching_Value(the_transport);
			uint8 magnitude = (uint8) (((5000000 - val)* 255.0) / 5000000);
			const char * myText = goal_rec->GetNameText();
			MBCHAR * myString   = new MBCHAR[strlen(myText) + 80];
			MBCHAR * goalString = new MBCHAR[strlen(myText) + 40];
			memset(goalString, 0, strlen(myText) + 40);
			memset(myString,   0, strlen(myText) + 80);

			for (uint8 myComp = 0; myComp < strlen(myText) - 5; myComp++)
			{
				goalString[myComp] = myText[myComp + 5];
			}

			sprintf(myString, "Boat waiting at (%d,%d) to board %s for %s", dest_pos.x, dest_pos.y, GetTargetName(), goalString);
			g_graphicsOptions->AddTextToArmy(the_transport->Get_Army(), myString, magnitude, m_goal_type, this);
			delete[] myString;
			delete[] goalString;

			the_transport->Set_Target_Pos(dest_pos);
			the_transport->Set_Can_Be_Executed(false);
			return true;
		}

		uint32 move_intersection =
			the_transport->Get_Army().GetMovementType() | the_army->Get_Army().GetMovementType();

		found = the_transport->FindPathToPickUpCargo(move_intersection, dest_pos, check_dest, found_path, the_army->Get_Army()->Num());

		if (!found)
		{
			AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, m_goal_type, the_transport->Get_Army().m_id,
			        ("GOAL %x (%d):GotoTransportTaskSolution:: No path found from army to destination (x=%d,y=%d) (SUB_TASK_TRANSPORT_TO_BOARD):\n",
			        this, m_goal_type, dest_pos.x, dest_pos.y));
			the_transport->Log_Debug_Info(k_DBG_SCHEDULER, this);

			const GoalRecord *goal_rec = g_theGoalDB->Get(m_goal_type);
			Utility val = Compute_Agent_Matching_Value(the_transport);
			uint8 magnitude = (uint8) (((5000000 - val)* 255.0) / 5000000);
			const char * myText = goal_rec->GetNameText();
			MBCHAR * myString   = new MBCHAR[strlen(myText) + 80];
			MBCHAR * goalString = new MBCHAR[strlen(myText) + 40];
			memset(goalString, 0, strlen(myText) + 40);
			memset(myString,   0, strlen(myText) + 80);

			for (uint8 myComp = 0; myComp < strlen(myText) - 5; myComp++)
			{
				goalString[myComp] = myText[myComp + 5];
			}

			sprintf(myString, "NO PATH -> BOARD (%d,%d) %s for %s", dest_pos.x, dest_pos.y, GetTargetName(), goalString);
			g_graphicsOptions->AddTextToArmy(the_army->Get_Army(), myString, magnitude, m_goal_type, this);

			delete[] myString;
			delete[] goalString;

			Set_Cannot_Be_Used(the_transport, true);
		}
		else
		{
			MapPoint last = found_path.SnipEndUntilCanEnter(the_transport->Get_Army());

			if ( (found_path.GetMovesRemaining() > 0) &&
				 !FollowPathToTask(the_transport, the_army, last, found_path) )
				return false;

			if(!pos.IsValid())
			{
				pos = last;
			}

			if(found_path.GetMovesRemaining() == 0)
			{
				// FollowPathToTask above is skipped whenever there are no
				// moves left to make, so this is the only place left to
				// report that the transport is in position and waiting.
				const GoalRecord *goal_rec = g_theGoalDB->Get(m_goal_type);
				Utility val = Compute_Agent_Matching_Value(the_transport);
				uint8 magnitude = (uint8) (((5000000 - val)* 255.0) / 5000000);
				const char * myText = goal_rec->GetNameText();
				MBCHAR * myString   = new MBCHAR[strlen(myText) + 80];
				MBCHAR * goalString = new MBCHAR[strlen(myText) + 40];
				memset(goalString, 0, strlen(myText) + 40);
				memset(myString,   0, strlen(myText) + 80);

				for (uint8 myComp = 0; myComp < strlen(myText) - 5; myComp++)
				{
					goalString[myComp] = myText[myComp + 5];
				}

				sprintf(myString, "Boat waiting at (%d,%d) to board %s for %s", pos.x, pos.y, GetTargetName(), goalString);
				g_graphicsOptions->AddTextToArmy(the_transport->Get_Army(), myString, magnitude, m_goal_type, this);
				delete[] myString;
				delete[] goalString;

				the_transport->Set_Can_Be_Executed(false);
				the_transport->Set_Target_Pos(pos);
			}

			return true;
		}

		break;
	}
	case SUB_TASK_CARGO_TO_BOARD:
	{
		dest_pos = pos;
		MapPoint start_pos = the_army->Get_Pos();

		Assert(pos.IsValid());

		if (dest_pos == start_pos)
		{
			the_army->Set_Can_Be_Executed(true);
			the_army->MoveIntoTransport();

			return true;
		}

		bool transport_at_rendezvous;
		if(!the_transport->Get_Army()->AtEndOfPath())
		{
			// This maybe a problem
			MapPoint next_pos;

			transport_at_rendezvous  =  the_transport->Get_Army()->GetNextPathPoint(next_pos);
			transport_at_rendezvous &= !the_transport->Get_Army()->CanEnter(next_pos);
		}
		else
		{
			transport_at_rendezvous = true;
		}

		if(transport_at_rendezvous)
		{
			uint32 move_intersection = the_army->Get_Army().GetMovementType();

			check_dest = true;

			found =  the_army->FindPathToBoard(move_intersection, dest_pos, check_dest, found_path);
		}
		else
		{
			check_dest =  false;

			found = Agent::FindPath(the_army->Get_Army(), dest_pos, check_dest, found_path);

			if(!found)
			{
				uint32 move_intersection = the_transport->Get_Army().GetMovementType() |
				                                the_army->Get_Army().GetMovementType();

				found =  the_army->FindPathToBoard(move_intersection, dest_pos, check_dest, found_path);
			}
		}

		if(!found)
		{
			AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, m_goal_type, the_army->Get_Army().m_id,
			        ("GOAL %x (%d): GotoTransportTaskSolution: No path found from army to destination (x=%d,y=%d) (SUB_TASK_CARGO_TO_BOARD):\n",
			        this, m_goal_type, dest_pos.x, dest_pos.y));
			the_army->Log_Debug_Info(k_DBG_SCHEDULER, this);
			        uint8 magnitude = 220;
			        MBCHAR * myString = new MBCHAR[256];
			        sprintf(myString, "NO PATH -> BOARD (%d,%d)", dest_pos.x, dest_pos.y);
			        g_graphicsOptions->AddTextToArmy(the_army->Get_Army(), myString, magnitude, m_goal_type, this);
			        delete[] myString;
		}

		if (found)
		{
			if (found_path.GetMovesRemaining() == 0)
			{
				// Same reasoning as SUB_TASK_TRANSPORT_TO_BOARD's own
				// GetMovesRemaining() == 0 case just above - calling
				// FollowPathToTask here would just give a fresh, useless
				// order every retry (it has no movement-points gate of
				// its own). Disable instead and report waiting, same as
				// that case already does for the_transport.
				the_army->Set_Can_Be_Executed(false);
				return true;
			}

			if (FollowPathToTask(the_army, the_transport, dest_pos, found_path))
			{
				return true;
			}
		}
	/*	else
		{
			Set_Cannot_Be_Used(the_army, true);
		}*/

		break;
	}
	default:

		Assert(false);
	}

	return false;
}

#if defined(_DEBUG) || defined(USE_LOGGING)
namespace
{
	// SetNeedUserInput only blocks *future* scheduler ticks - it does not
	// unwind the call stack currently inside Scheduler::Match_Resources, so
	// a second, unrelated army can still fail a path-finding check later in
	// the same pass, before the first dialog has been answered.
	// MessageBoxDialog has no protection against a second Query() colliding
	// with a still-open one, so track that ourselves and just skip the
	// popup - the log line and Assert still fire either way - until the
	// pending one is resolved. Shared across every caller of
	// PathFailure_InspectOrContinue below (GotoGoalTaskSolution,
	// MoveToTarget, ...), so unrelated failures can't collide either.
	bool s_pathFailureDialogPending = false;

	struct PathFailure_InspectContext
	{
		PathFailure_InspectContext(PLAYER_INDEX p, const Army & a)
		: playerId(p), army(a) {}

		PLAYER_INDEX playerId;
		Army army;
	};

	// Processing is halted the instant the failure is detected (before the
	// message box even appears) - otherwise the game keeps running while
	// the box sits unanswered, and by the time a choice is made the
	// moment being inspected has already passed.
	//
	// "Inspect" (left button, response == true): bring the affected
	// player on screen (they stay a robot - this only changes who is
	// shown, not who is in control), select the stuck army, and center
	// the map on it, so it can be looked at freely. Stays paused.
	// "Continue" (right button, response == false): resume immediately,
	// no screen changes.
	void PathFailure_InspectOrContinue(bool response, Cookie userData)
	{
		PathFailure_InspectContext * context =
		    static_cast<PathFailure_InspectContext *>(userData.m_voidPtr);

		s_pathFailureDialogPending = false;

		if (response)
		{
			sint32 const oldVisiblePlayer = g_selected_item->GetVisiblePlayer();
			g_selected_item->SetPlayerOnScreen(context->playerId);
			if (oldVisiblePlayer != g_selected_item->GetVisiblePlayer())
			{
				// SetPlayerOnScreen only updates game-logic state (who's
				// selected, UI panels); the renderer's cached vision
				// pointer is separate and needs this to actually redraw
				// the new player's tiles/units/cities instead of the old
				// player's.
				g_tiledMap->CopyVision();
			}
			g_selected_item->ForceDirectorSelect(context->army);

			// Other ForceDirectorSelect callers piggyback on a unit-selection
			// action that's already about to run as part of normal turn
			// processing. There isn't one here, so queue it ourselves.
			g_director->AddSelectUnit(0);

			g_director->AddCenterMap(context->army->RetPos());
		}
		else
		{
			g_gevManager->GotUserInput();
		}

		delete context;
	}
}
#endif

bool Goal::GotoGoalTaskSolution(Agent_ptr the_army, MapPoint & goal_pos)
{
	if(the_army->Get_Army()->CheckValidDestination(goal_pos)) // If we are already moving along a path
		return true;

	Path found_path;

	sint32 range = 0;
	(void) g_theGoalDB->Get(m_goal_type)->GetExecute()->GetRange(range);

	bool check_dest;
	const GoalRecord * goal_rec = g_theGoalDB->Get(m_goal_type);
	if (range > 0  ||
		goal_rec->GetExecute()->GetTargetPretestAttackPosition() ||
		(goal_rec->GetTargetTypeCity() && goal_rec->GetTargetOwnerSelf()))
		check_dest = false;
	else
		check_dest = true;

	// A stack that has already filled up to k_MAX_ARMY_SIZE on its own
	// never needs to wait on the rest of the goal's stragglers - let it
	// go, regardless of the goal's shared m_sub_task. Deliberately just
	// this army's own size, not IsArmyPosFilled()/IsOneArmyAtPos() (that
	// pair also demands nothing else share the tile - the wrong ask
	// here, that's RallyComplete()'s "has grouping fully converged"
	// question, not "is this stack big enough to go").
	bool     waiting_for_buddies = !Ok_To_Rally()
	                            && m_sub_task == SUB_TASK_RALLY
	                            && the_army->Get_Army()->Num() < k_MAX_ARMY_SIZE
	                            && g_theWorld->IsOnSameContinent(goal_pos, the_army->Get_Pos())
	                            && g_theWorld->IsLand(goal_pos)
	                            && g_theWorld->IsLand(the_army->Get_Pos());

	bool     found               = false;

	if(the_army->Get_Army()->HasCargo()
	&& the_army->Get_Army()->GetMovementTypeAir()
	&& the_army->Get_Army()->CanSpaceLaunch()
	){
		sint16 target_cont = g_theWorld->GetContinent(goal_pos).GetLandContinent();

		Unit   nearest_city;
		double city_distance = 0.0;
		bool   city_found    = g_player[m_playerId]->
		                       GetNearestCity(goal_pos, nearest_city, city_distance, false, target_cont);

		if (city_found)
		{
			found = Agent::FindPath(the_army->Get_Army(), nearest_city.RetPos(), true, found_path);
			if (found)
			{
				Set_Sub_Task(SUB_TASK_AIRLIFT);

				if (the_army->Get_Pos() == nearest_city.RetPos())
				{
					the_army->PerformOrderHere(CtpAi::GetUnloadOrder(), (Path *) &found_path);
				}
				else if(!the_army->Get_Army()->HasLeftMap())
				{
					the_army->PerformOrderHere(CtpAi::GetSpaceLaunchOrder(), (Path *) &found_path);
				}
			}

			return true;
		}
	}
	else if ( the_army->Get_Army()->HasCargo()
	     &&  !the_army->Get_Army()->GetMovementTypeAir())
	{
		// Check if is single squad
		// Return true if we are a transporter and we need transporters
		// SUB_TASK_TRANSPORT_TO_GOAL
		uint32 move_union =
		        the_army->Get_Army()->GetMovementType() | the_army->Get_Army()->GetCargoMovementType();

		found = the_army->FindPathToGoalWhileLoaded(move_union, goal_pos, false, found_path);

		// A search that explored every reachable node without reaching the
		// destination is a definitive "no path right now", not a sign of a
		// pathfinder problem - the same class as a genuinely unreachable
		// target. Only a search that ran into its node budget leaves the
		// result inconclusive, and that is what the assert/dialog below is
		// there to catch. There is deliberately no pre-search heuristic
		// here: the engine's own search is the only authority on
		// reachability (a coastal target whose neighbours are all full can
		// still be a legal direct unload, and tunnels or canal cities can
		// bridge water bodies that CanReachTargetContinent() does not
		// model).
		bool const search_exhausted =
		    !found && Agent::WasLastFindPathExhausted();
		bool const expected_failure = search_exhausted;

		if (search_exhausted)
		{
			DPRINTF(k_DBG_SCHEDULER,
			        ("GOAL %x (%s): GotoGoalTaskSolution: path search exhausted the reachable area for army 0x%lx from (x=%d,y=%d) to (x=%d,y=%d) - treating as expected no-path\n",
			         this,
			         g_theGoalDB->Get(m_goal_type)->GetNameText(),
			         the_army->Get_Army().m_id,
			         the_army->Get_Pos().x, the_army->Get_Pos().y,
			         goal_pos.x, goal_pos.y));
		}

		if (!found)
		{
			const Unit & first_unit = the_army->Get_Army()->Get(0);
			// Same "is land" definition HasAdjacentFreeLand uses.
			bool const targetIsLand =
			    g_theWorld->IsLand(goal_pos) || g_theWorld->IsMountain(goal_pos);
			bool const targetIsNextToWater =
			    g_theWorld->IsNextToWater(goal_pos.x, goal_pos.y);
			bool const targetHasAdjacentFreeLand =
			    g_theWorld->HasAdjacentFreeLand(goal_pos, m_playerId);
			DPRINTF(k_DBG_SCHEDULER,
			        ("GOAL %x (%s): GotoGoalTaskSolution: FindPathToGoalWhileLoaded failed for army 0x%lx, unit type %d (%s), from (x=%d,y=%d) to (x=%d,y=%d) - %s, %d units there, %s, %s, %s\n",
			         this,
			         g_theGoalDB->Get(m_goal_type)->GetNameText(),
			         the_army->Get_Army().m_id,
			         first_unit.GetType(),
			         g_theUnitDB->GetNameStr(first_unit.GetType()),
			         the_army->Get_Pos().x, the_army->Get_Pos().y,
			         goal_pos.x, goal_pos.y,
			         GetTargetName(),
			         g_theWorld->GetCell(goal_pos)->GetNumUnits(),
			         targetIsLand ? "land" : "not land",
			         targetIsNextToWater ? "next to water" : "not next to water",
			         targetHasAdjacentFreeLand ? "has adjacent free land" : "has no adjacent free land"));
		}

		// A coast can become occupied after this transport was assigned.
		// No legal landing is a failed task, not a pathfinder invariant.
		if (!found && g_theWorld->IsLand(goal_pos) &&
		    !g_theWorld->HasAdjacentFreeLand(goal_pos, m_playerId) &&
		    !the_army->Get_Army().CanAtLeastOneCargoUnloadAt(goal_pos, false, false))
		{
			return false;
		}

		Assert(found || expected_failure); // Problem

#if defined(_DEBUG) || defined(USE_LOGGING)
		if (!found && !expected_failure && !s_pathFailureDialogPending)
		{
			// Halt immediately so the game doesn't keep running out from
			// under the message box while it sits unanswered. Screen
			// switch/selection/centering stay deferred to "Inspect"; see
			// PathFailure_InspectOrContinue.
			s_pathFailureDialogPending = true;
			g_gevManager->SetNeedUserInput();
			MessageBoxDialog::Query
			(
			    "GotoGoalTaskSolution: FindPathToGoalWhileLoaded failed - see log for details.",
			    "GotoGoalTaskSolutionFindPathToGoalWhileLoadedFailed",
			    &PathFailure_InspectOrContinue,
			    new PathFailure_InspectContext(m_playerId, the_army->Get_Army()),
			    "str_ldl_MB_Inspect",
			    "str_ldl_MB_Continue"
			);
		}
#endif

		// The authoritative search says this transport cannot reach the
		// goal's own target right now. Remember that for this goal and turn
		// so the scheduler does not immediately re-select the same pairing,
		// and fail the execution instead of falling through to
		// TryTransport() (which would look for a transport for the
		// transport itself). Intermediate rally positions are deliberately
		// excluded: failing to reach one is not evidence about the target.
		if(search_exhausted && goal_pos == Get_Target_Pos(the_army->Get_Army()))
		{
			Set_Cannot_Be_Used(the_army, true);
			return false;
		}

		if (found)
		{
			if(Get_Target_Pos(the_army->Get_Army()) == goal_pos)
			{
				Set_Sub_Task(SUB_TASK_TRANSPORT_TO_GOAL);
			}
			else
			{
				Set_Sub_Task(SUB_TASK_RALLY);
			}
		}
		else if (!expected_failure)
		{
			bool test = the_army->CanReachTargetContinent(goal_pos);
			Assert(test);
		}
	}
	else if ( the_army->Get_Army()->CanTransport()
	     &&  !the_army->Get_Army()->GetMovementTypeAir()
	     &&  !the_army->Get_Army()->CanEnter(goal_pos) )
	{
		// There is still a problem with air transporters
		return true;
	}
	else if ( the_army->Get_Army()->HasCargo()
	     &&   the_army->Get_Army()->GetMovementTypeAir()
	     &&   the_army->Get_Army()->RetPos().IsNextTo(goal_pos)
	     &&   goal_rec->GetTargetTypeCity()
	     &&   goal_rec->GetTargetOwnerSelf()
	     &&   g_theWorld->IsOnSameContinent(goal_pos, the_army->Get_Pos())
	     &&   the_army->Get_Army()->Num() + g_theWorld->GetCell(goal_pos)->GetNumUnits() > k_MAX_ARMY_SIZE)
	{
		// Same cargo-no-progress hazard as RallyTroops' own UnloadCargo()
		// call (see Agent::Get_Last_Cargo_Num()'s comment) - cargo that
		// boarded this same turn can't be unloaded this same turn, and
		// this call has no Get_Can_Be_Executed() guard at all, so it
		// would otherwise retry every single pass forever.
		sint32 const cargoNum = the_army->Get_Army()->GetCargoNum();
		bool const cargoNoProgressSinceLastCheck =
		    the_army->Get_Last_Cargo_Num() >= 0
		 && the_army->Get_Last_Cargo_Num() == cargoNum;
		the_army->Set_Last_Cargo_Num(cargoNum);

		if(!cargoNoProgressSinceLastCheck)
		{
			the_army->UnloadCargo();
		}
	}
	else
	{
		if (!waiting_for_buddies)
		{
			found = Agent::FindPath(the_army->Get_Army(), goal_pos, check_dest, found_path);
		}
	}

	switch (m_sub_task) {
		case SUB_TASK_GOAL:
			if (!found)
			{
				AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, m_goal_type, the_army->Get_Army().m_id,
				           ("GOAL %x (%s): GotoGoalTaskSolution: No path found from army %s (x=%d,y=%d) to goal (x=%d,y=%d) (SUB_TASK_GOAL):\n",
				            this, g_theGoalDB->Get(m_goal_type)->GetNameText(), the_army->Get_Army()->GetName(), the_army->Get_Pos().x, the_army->Get_Pos().y, goal_pos.x, goal_pos.y));
				the_army->Log_Debug_Info(k_DBG_SCHEDULER, this);
				uint8 magnitude = 220;
				MBCHAR * myString = new MBCHAR[256];
				sprintf(myString, "NO PATH to (%d,%d) - %s", goal_pos.x, goal_pos.y, g_theGoalDB->Get(m_goal_type)->GetNameText());
				g_graphicsOptions->AddTextToArmy(the_army->Get_Army(), myString, magnitude, m_goal_type, this);

				delete[] myString;
			}

			break;

		case SUB_TASK_RALLY:

			if (waiting_for_buddies)
			{
				Utility val = Compute_Agent_Matching_Value(the_army);
				uint8 magnitude = (uint8)(((5000000 - val) * 255.0) / 5000000);
				MBCHAR * myString = new MBCHAR[256];
				sprintf(myString, "Waiting GROUP to GO %s (%d,%d)\n", GetTargetName(), goal_pos.x, goal_pos.y);
				g_graphicsOptions->AddTextToArmy(the_army->Get_Army(), myString, magnitude, m_goal_type, this);
				delete[] myString;

				return true;
			}

			if (!found)
			{
				AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, m_goal_type, the_army->Get_Army().m_id,
				           ("GOAL %x (%d):GotoGoalTaskSolution: No path found from army %s (x=%d,y=%d) to goal (x=%d,y=%d) (SUB_TASK_RALLY):\n",
				           this, m_goal_type, the_army->Get_Army()->GetName(), the_army->Get_Pos().x, the_army->Get_Pos().y, goal_pos.x, goal_pos.y));
				the_army->Log_Debug_Info(k_DBG_SCHEDULER, this);
				uint8 magnitude = 220;
				MBCHAR * myString = new MBCHAR[256];
				sprintf(myString, "NO PATH (GROUP)(%d,%d)", goal_pos.x, goal_pos.y);
				g_graphicsOptions->AddTextToArmy(the_army->Get_Army(), myString, magnitude, m_goal_type, this);
				delete[] myString;
			}

			break;

		default:
		{
			if (!found)
			{
				AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, m_goal_type, the_army->Get_Army().m_id,
				           ("GOAL %x (%d):GotoGoalTaskSolution: No path found from army %s (x=%d,y=%d) to goal (x=%d,y=%d) (SUB_TASK_TRANSPORT):\n",
				           this, m_goal_type, the_army->Get_Army()->GetName(), the_army->Get_Pos().x, the_army->Get_Pos().y, goal_pos.x, goal_pos.y));
				the_army->Log_Debug_Info(k_DBG_SCHEDULER, this);
				uint8 magnitude = 220;
				MBCHAR * myString = new MBCHAR[256];
				sprintf(myString, "NO PATH (TRANSP.)(%d,%d)", goal_pos.x, goal_pos.y);
				g_graphicsOptions->AddTextToArmy(the_army->Get_Army(), myString, magnitude, m_goal_type, this);
				delete[] myString;
			}
		}
	}

	bool move_success = false;
	if ( found )
	{
		move_success = FollowPathToTask(the_army, NULL, goal_pos, found_path);
	}
	else
	{
		move_success = TryTransport(the_army, goal_pos);
	}

	if (move_success)
	{
		the_army->Set_Can_Be_Executed(false);
	}

	return move_success;
}

bool Goal::Ok_To_Rally() const
{
	if (m_agents.size() == 1)
		return false;

	if (!g_theWorld->IsLand(Get_Target_Pos())) // Problematic if we want to attack a stack of Destroyers
		return true;

	sint32          num_in_water    = 0;
	sint32          num_at_dest     = 0;
	sint32          count           = 0;
	MapPoint        targetPos       = Get_Target_Pos();

	for
	(
	    Agent_List::const_iterator agent_iter  = m_agents.begin();
	                               agent_iter != m_agents.end();
	                             ++agent_iter
	)
	{
		const Agent_ptr agent_ptr = (Agent_ptr) *agent_iter;
		Assert(agent_ptr);

		if(!agent_ptr->Get_Is_Dead())
		{
			MapPoint const	army_pos		= agent_ptr->Get_Pos();

			if (g_theWorld->IsLand(army_pos))
			{
				if(g_theWorld->IsOnSameContinent(army_pos, targetPos))
				{
					++num_at_dest;
				}
				// Would have been removed for the outcommented stuff below
				else if(agent_ptr->Get_Army()->HasCargo())
				{
					++num_in_water; // Actually is beeing transported
				}
				else
				{
					return false;
				}
			}
			else
			{
				++num_in_water;
			}

			++count;
		}
	}
/*	//So far this isn't good it makes transporters to take part in the rally
	if(m_current_needed_strength.Get_Transport() > 0)
	{
		if(!Needs_Transporter())
		{
			return true;
		}
	}
*/
	return (num_in_water + num_at_dest) == count;
}

bool Goal::RallyComplete() const
{
	if (m_agents.size() == 1)
		return true;

	bool incompleteStackFound   = false;

	for
	(
	    Agent_List::const_iterator agent_iter  = m_agents.begin();
	                               agent_iter != m_agents.end();
	                             ++agent_iter
	)
	{
		Agent_ptr agent_ptr   = (Agent_ptr) *agent_iter;
		Assert(agent_ptr);

		if (agent_ptr->Get_Is_Dead())
			continue;

		if(!agent_ptr->IsArmyPosFilled() || !agent_ptr->IsOneArmyAtPos())
		{
			if(incompleteStackFound)
			{
				return false;
			}

			incompleteStackFound = true;
		}
	}

	return true;
}

bool Goal::Has_Executable_Agent() const
{
	// Only used by Dispatch_Goal_Result's SUB_TASK_UNGROUP retry check
	// (stillUngrouping), so this means "is there still an agent this
	// goal could usefully send another Ungroup_Order() to" - NOT "has
	// every agent been given some decision this pass" the way
	// Get_Can_Be_Executed() reads everywhere else. An agent with
	// Num() <= 1 has nothing left to ungroup and UnGroupTroops()
	// deliberately leaves its flag untouched (see its own comment) so
	// Execute_Task()'s main loop can still give it its real order the
	// same pass - counting it here too would make this always return
	// true for as long as that single-unit agent exists, regardless of
	// whether anything else can still progress, hard-freezing the goal
	// in an unconditional GOAL_IN_PROGRESS retry loop (confirmed via a
	// playtest log showing the same NOCAPDIAG line repeating tens of
	// thousands of times with nothing else interleaved). See
	// ungrouptroops_hard_freeze memory.
	for
	(
	    Agent_List::const_iterator agent_iter  = m_agents.begin();
	                               agent_iter != m_agents.end();
	                             ++agent_iter
	)
	{
		Agent_ptr agent_ptr = (Agent_ptr) *agent_iter;

		if(!agent_ptr->Get_Is_Dead()
		&&  agent_ptr->Get_Can_Be_Executed()
		&&  agent_ptr->Get_Army().Num() > 1)
		{
			return true;
		}
	}

	return false;
}

bool Goal::Has_Agent_Still_Rallying() const
{
	// The anchor's own job (wait here, or go straight to the goal if its
	// own stack is already full) never involves moving to the rally
	// point - RallyTroops' own main loop excludes it from this exact
	// question the same way (agent_ptr == rallyAgent), so re-derive it
	// here too rather than treating it like a regular mover.
	Agent_ptr rallyAgent = GetRallyAgent();

	for
	(
	    Agent_List::const_iterator agent_iter  = m_agents.begin();
	                               agent_iter != m_agents.end();
	                             ++agent_iter
	)
	{
		Agent_ptr agent_ptr = (Agent_ptr) *agent_iter;

		if(agent_ptr->Get_Is_Dead() || agent_ptr == rallyAgent)
		{
			continue;
		}

		if(agent_ptr->Get_Pos() == agent_ptr->Get_Target_Pos())
		{
			// Already at the real, reachable endpoint of whatever order
			// it was last given - nothing left for this one to move
			// toward right now. Per-agent rather than a single shared
			// rally point, since that point can itself shift mid-pass
			// (an overflow split retargets the split-off remainder to a
			// new point of its own).
			continue;
		}

		// Same condition RallyTroops' own loop uses to decide an agent
		// is genuinely done for the turn (not just done for now) -
		// mirrored here, not reinvented. CanMove()/curMovePoints alone
		// both stay "yes, can move" forever for an agent that already
		// moved once this turn and is now short of the exact terrain
		// cost ahead, so they can't be recomputed independently here -
		// Get_Can_Be_Executed() instead trusts RallyTroops' own, richer
		// verdict (it just ran, same pass, moments ago, and compares
		// this agent's own move-points reading across passes to catch
		// exactly this case - see its own comment).
		double curMovePoints;
		agent_ptr->Get_Army()->CurMinMovementPoints(curMovePoints);

		// HasCargo() alone isn't earned unless it's actually somewhere
		// its cargo could disembark right now - see RallyTroops' own
		// comment (same fix, same army 0xd0000065/turn 63 evidence).
		// Get_Can_Be_Executed() gates BOTH branches, not just the move
		// one - RallyTroops' valve already folds its own equivalent
		// cargo exemption together with noProgressSinceLastCheck (see
		// its own comment, army 0xd00003fa/turn 170), so trusting that
		// one verdict covers this function's cargo branch too, instead
		// of this function granting the SAME exemption all over again
		// independently of whatever RallyTroops just decided.
		// TEMP DIAGNOSTIC (2026-11-18) - find out which branch/agent
		// keeps this goal "in progress" forever with no outer cycle
		// cap to ever interrupt it.
		DPRINTF(k_DBG_GAMESTATE,
		    ("RALLYSTILLDIAG goal %x army 0x%lx pos (%d,%d) target (%d,%d) canMove %d cur %.4f hasCargo %d cargoCanEnter %d canExec %d\n",
		     this, agent_ptr->Get_Army().m_id, agent_ptr->Get_Pos().x, agent_ptr->Get_Pos().y,
		     agent_ptr->Get_Target_Pos().x, agent_ptr->Get_Target_Pos().y,
		     agent_ptr->CanMove(), curMovePoints, agent_ptr->Get_Army()->HasCargo(),
		     agent_ptr->CargoCanEnter(), agent_ptr->Get_Can_Be_Executed()));

		if(agent_ptr->Get_Can_Be_Executed()
		&& (  (agent_ptr->CanMove() && curMovePoints > 0.0)
		   || (agent_ptr->Get_Army()->HasCargo() && agent_ptr->CargoCanEnter()))
		){
			return true;
		}
	}

	return false;
}

bool Goal::Has_Agent_Still_Boarding() const
{
	for
	(
	    Agent_List::const_iterator agent_iter  = m_agents.begin();
	                               agent_iter != m_agents.end();
	                             ++agent_iter
	)
	{
		Agent_ptr agent_ptr = (Agent_ptr) *agent_iter;

		if(agent_ptr->Get_Is_Dead() || agent_ptr->Get_Army()->Num() == 0)
		{
			continue;
		}

		if(agent_ptr->Get_Pos() == agent_ptr->Get_Target_Pos())
		{
			// Already at the real, reachable endpoint of whatever order
			// it was last given. Per-agent rather than a single shared
			// rendezvous point: covers the transport once it reaches
			// the rendezvous, the cargo once boarded (its position then
			// tracks wherever the transport is), and - the reason this
			// isn't just a single goal-level point - a cargo unit that
			// can't yet occupy a water rendezvous tile until the
			// transport is actually there. Its Get_Target_Pos() tracks
			// the real reachable endpoint of its last order (e.g. the
			// coast), not the far-side boarding tile, so it correctly
			// reads as "arrived" once it's as close as it can currently
			// get, instead of comparing against an unreachable exact
			// point forever.
			continue;
		}

		double curMovePoints;
		agent_ptr->Get_Army()->CurMinMovementPoints(curMovePoints);

		// Confirmed via a playtest diagnostic to hit the exact same gap
		// as Has_Agent_Still_Rallying() (see its own comment) - a ZOC
		// "Move Failure" (CanMoveIntoCell) or an unaffordable next step
		// both leave curMovePoints unchanged without ever advancing
		// Get_Pos(), and CanMove()/curMovePoints alone can't tell that
		// apart from genuinely still progressing. This sub-task's own
		// order-giving (GotoTransportTaskSolution et al.) isn't audited
		// closely enough to reuse Get_Can_Be_Executed() the way
		// RallyTroops' valve does, but there's only one reader/writer
		// of Get_Last_Move_Points() for this sub-task (this function
		// alone, once per pass) so comparing and recording it directly
		// here, with no intermediate step, is safe.
		bool const noProgressSinceLastCheck =
		    agent_ptr->Get_Last_Move_Points() >= 0.0
		 && agent_ptr->Get_Last_Move_Points() == curMovePoints;
		agent_ptr->Set_Last_Move_Points(curMovePoints);

		// Same HasCargo()-needs-CargoCanEnter() fix as RallyTroops' own
		// valve - a stranded carrier with nowhere to unload isn't
		// earning the exemption just by carrying cargo. Also gate the
		// cargo branch on !noProgressSinceLastCheck, same as
		// RallyTroops' own valve now does (see its comment, army
		// 0xd00003fa/turn 170) - a carrier stuck mid-transit was
		// getting exempted here too just because CargoCanEnter()
		// happened to be true for its current, not-yet-arrived
		// position.
		// TEMP DIAGNOSTIC (2026-11-18) - find out which branch/agent
		// keeps this goal "in progress" forever with no outer cycle
		// cap to ever interrupt it.
		DPRINTF(k_DBG_GAMESTATE,
		    ("BOARDDIAG goal %x army 0x%lx pos (%d,%d) target (%d,%d) canMove %d cur %.4f last %.4f noProgress %d hasCargo %d cargoCanEnter %d canExec %d\n",
		     this, agent_ptr->Get_Army().m_id, agent_ptr->Get_Pos().x, agent_ptr->Get_Pos().y,
		     agent_ptr->Get_Target_Pos().x, agent_ptr->Get_Target_Pos().y,
		     agent_ptr->CanMove(), curMovePoints, agent_ptr->Get_Last_Move_Points(),
		     noProgressSinceLastCheck, agent_ptr->Get_Army()->HasCargo(), agent_ptr->CargoCanEnter(),
		     agent_ptr->Get_Can_Be_Executed()));

		if((agent_ptr->CanMove() && curMovePoints > 0.0 && !noProgressSinceLastCheck)
		|| (agent_ptr->Get_Army()->HasCargo() && agent_ptr->CargoCanEnter() && !noProgressSinceLastCheck))
		{
			return true;
		}
	}

	return false;
}

void Goal::GroupTroops()
{
	// Maybe sort the agent list by id
	// so that we use the lower ids.

	// Call-local only - tracks agents already used as an ABSORBER
	// (agent1_ptr) earlier in THIS call, so none of them can also be
	// picked up as agent2_ptr (the absorbed party) by a later, different
	// agent1_ptr in the same call. Confirmed live (2026-12-01, Semarang
	// siege, player 10): without this, a same-tile chain like
	// 0xd0003642 absorbs 0xd0003ad5, then 0xd0003b3b absorbs 0xd0003642,
	// then 0xd0003786 absorbs 0xd0003b3b, all within one call. Group_With()
	// reads the absorbed army's units synchronously at QUEUE time
	// (agent.cpp's army.Access()), before any earlier merge in the same
	// chain has actually executed - so the middle links (0xd0003642,
	// 0xd0003b3b) each get drained of their ORIGINAL unit by the next
	// link up the chain, while the unit queued INTO them from the link
	// below lands separately, leaving them existing as a perpetually
	// reshuffled 1-unit straggler instead of ever actually consolidating.
	// Deliberately NOT using Get_Group_Order_Pending() for this - that
	// flag is set (only) on the absorbed side and read by both this
	// function's loops AND Execute_Task()'s groupRetryWasPending, so
	// setting it on the absorber too was already tried and reverted
	// (see Agent::Group_With()'s own comment): it blocked the absorber
	// from merging with any OTHER partner later the same turn, even
	// though nothing about its own identity was in flight. This list is
	// scoped to one GroupTroops() call only, so it can't affect that -
	// an absorber from this call is free to absorb someone else again
	// next pass, it just can't be swallowed by a third party THIS call.
	Agent_List absorbers_this_call;

	for
	(
	    Agent_List::iterator agent1_iter  = m_agents.begin();
	                         agent1_iter != m_agents.end();
	                       ++agent1_iter
	)
	{
		Agent_ptr agent1_ptr = (Agent_ptr) *agent1_iter;

		// No cheap "nothing to group here" pre-check anymore -
		// GetUnitsAtPos() (the tile's total unit count) was never scoped
		// to this goal's own agents or to movement-type compatibility, so
		// it could read as "still more to group" forever once separate
		// movement-type stacks stop merging with each other. The inner
		// loop below is already bounded by this goal's own agent count
		// and correctly no-ops when nothing eligible is left.
		//
		// Deliberately NOT gated on Get_Can_Be_Executed() (dropped
		// 2026-11-27) - that flag means "already given a movement
		// decision this pass," which is irrelevant to whether this army
		// can still be grouped with a buddy that just arrived at the
		// same tile. An agent that was disabled by a successful rally
		// move THIS SAME turn (see RallyTroops()' own "just arrived"
		// retry flag) is exactly the case that needs to still be
		// groupable on the immediate retry - excluding it here was why
		// two armies already sharing a tile only merged next turn. See
		// rally_unnecessary_delay memory.
		//
		// Still gated on Get_Group_Order_Pending() though (added
		// 2026-11-27, same memory) - Group_With() only queues its merge
		// (GEV_GroupUnitOrder per unit), it doesn't execute
		// synchronously, so without this an agent whose merge is
		// already queued but not yet landed would get re-selected and
		// re-merged on every retry until it does. Confirmed via
		// playtest log: several unit ids grouped into army 0xd0001f9c
		// (Truppe #1087) 2-3 times each over consecutive retries one
		// turn. Harmless (UnitData::ChangeArmy() no-ops once a unit is
		// already in the target army) but pure waste.
		if (agent1_ptr->Get_Is_Dead() || agent1_ptr->Get_Group_Order_Pending())
		{
			continue;
		}

		for
		(
		    Agent_List::iterator agent2_iter  = m_agents.begin();
		                         agent2_iter != m_agents.end();
		                       ++agent2_iter
		)
		{
			Agent_ptr agent2_ptr = (Agent_ptr) *agent2_iter;

			if( agent2_ptr->Get_Is_Dead()
			||  agent2_ptr->Get_Group_Order_Pending()
			||  agent1_ptr == agent2_ptr
			){
				continue;
			}

			// See absorbers_this_call's own comment above - agent2_ptr
			// already absorbed someone else earlier in this very call,
			// so its current Num()/unit list is a stale snapshot of what
			// it's ABOUT to hold, not what Group_With() would actually
			// transfer if picked again now.
			bool agent2_already_absorbed_this_call = false;
			for
			(
			    Agent_List::const_iterator absorber_iter  = absorbers_this_call.begin();
			                               absorber_iter != absorbers_this_call.end();
			                             ++absorber_iter
			)
			{
				if((Agent_ptr) *absorber_iter == agent2_ptr)
				{
					agent2_already_absorbed_this_call = true;
					break;
				}
			}
			if(agent2_already_absorbed_this_call)
			{
				continue;
			}

			if(agent1_ptr->Get_Pos() == agent2_ptr->Get_Pos())
			{
				// Same cargo-no-progress hazard as RallyTroops' own
				// UnloadCargo() call (see Agent::Get_Last_Cargo_Num()'s
				// comment) - cargo that boarded this same turn can't be
				// unloaded this same turn. Tracked and recorded for
				// both agents regardless of which branch below actually
				// ends up taken, same as RallyTroops' own single check.
				sint32 const cargoNum1 = agent1_ptr->Get_Army()->GetCargoNum();
				bool const agent1NoProgress =
				    agent1_ptr->Get_Last_Cargo_Num() >= 0
				 && agent1_ptr->Get_Last_Cargo_Num() == cargoNum1;
				agent1_ptr->Set_Last_Cargo_Num(cargoNum1);

				sint32 const cargoNum2 = agent2_ptr->Get_Army()->GetCargoNum();
				bool const agent2NoProgress =
				    agent2_ptr->Get_Last_Cargo_Num() >= 0
				 && agent2_ptr->Get_Last_Cargo_Num() == cargoNum2;
				agent2_ptr->Set_Last_Cargo_Num(cargoNum2);

				if(agent1_ptr->CargoCanEnter() && !agent1NoProgress)
				{
					agent1_ptr->UnloadCargo();
				}
				else if(agent2_ptr->CargoCanEnter() && !agent2NoProgress)
				{
					agent2_ptr->UnloadCargo();
				}
				else if
				  (
				       (agent1_ptr->Get_Army()->GetMovementType() &
				        agent2_ptr->Get_Army()->GetMovementType()) != 0
				  )
				{
					agent1_ptr->Group_With(agent2_ptr);
					absorbers_this_call.push_back(agent1_ptr);

					// Group_With() only queues its merge (GEV_GroupUnitOrder
					// per unit) - the actual unit transfer, and therefore
					// RallyComplete() ever seeing this as one army, only
					// happens once that executes, after this call returns.
					// Force one more retry so the goal gets looked at again
					// once it has - otherwise a goal that just became fully
					// grouped sits with the merge queued but unobserved
					// until next turn's fresh cycle. Reuses RallyTroops()'
					// own "just arrived" flag - same shape, same consumer
					// (Execute_Task()'s groupRetryWasPending). See
					// rally_unnecessary_delay memory.
					m_group_retry_needed = true;
				}
				else
				{
					// No shared movement type - ArmyData::GetMovementType()
					// intersects every member's bits, so grouping these two
					// would zero out the combined army's movement mask and
					// leave it unable to enter any tile at all
					// (Cell::CanEnter is movement_mask & army_mask != 0,
					// always false when army_mask is 0). Keep looking for a
					// compatible partner instead of merging blindly.
					continue;
				}

				// agent1_ptr has now been given an action this cycle (all
				// three branches above end up clearing its or agent2_ptr's
				// Get_Can_Be_Executed()) - stop matching it against further
				// agent2_ptr candidates, or a second match at the same
				// position could call UnloadCargo() on it again and trip
				// its Assert(Get_Can_Be_Executed()).
				break;
			}
		}
	}
}

MapPoint Goal::MoveToTarget(Agent_ptr rallyAgent)
{
	// Called unconditionally every single RallyTroops() call, before any
	// of the per-agent loop's own Get_Can_Be_Executed() guard even comes
	// into play for this specific agent (the rally anchor) - an already-
	// executed-this-pass rallyAgent (its decision already made, whether
	// it succeeded or genuinely failed) would otherwise get a brand new
	// Agent::FindPath search and a fresh FollowPathToTask order every
	// single retry regardless, forever. Confirmed via a hard loop: an
	// army repeatedly executing then clearing an identical order at the
	// same position, no event yield in between (same mechanism as
	// gototaskgoal_endless_dialog_loop, just a different, previously
	// unguarded call site).
	if(!rallyAgent->Get_Can_Be_Executed())
	{
		return rallyAgent->Get_Pos();
	}

	bool check_dest;
	const GoalRecord * goal_rec = g_theGoalDB->Get(m_goal_type);
	sint32 range = 0;
	(void) goal_rec->GetExecute()->GetRange(range);
	if (range > 0  ||
		goal_rec->GetExecute()->GetTargetPretestAttackPosition() ||
		(goal_rec->GetTargetTypeCity() && goal_rec->GetTargetOwnerSelf()))
		check_dest = false;
	else
		check_dest = true;

	Path found_path;
	MapPoint const target_pos = Get_Target_Pos(rallyAgent->Get_Army());
	bool found = Agent::FindPath(rallyAgent->Get_Army(), target_pos, check_dest, found_path);
	bool const search_exhausted = !found && Agent::WasLastFindPathExhausted();

	if (!found)
	{
		// No rich diagnostic previously existed for this specific call
		// site (unlike the sibling GotoGoalTaskSolution's cargo-transport
		// branch) - mirroring that style since this is a real, recurring
		// failure (17 hits across 8 different turns in one 800-turn
		// playtest, not a one-off).
		const Unit & first_unit = rallyAgent->Get_Army()->Get(0);
		DPRINTF(k_DBG_SCHEDULER,
		        ("GOAL %x (%s): MoveToTarget: FindPath failed for army 0x%lx, unit type %d (%s), from (x=%d,y=%d) to (x=%d,y=%d), check_dest %d, HasCargo %d\n",
		         this,
		         g_theGoalDB->Get(m_goal_type)->GetNameText(),
		         rallyAgent->Get_Army().m_id,
		         first_unit.GetType(),
		         g_theUnitDB->GetNameStr(first_unit.GetType()),
		         rallyAgent->Get_Pos().x, rallyAgent->Get_Pos().y,
		         target_pos.x, target_pos.y,
		         check_dest,
		         rallyAgent->Get_Army()->HasCargo()));
	}

	Assert(found || search_exhausted);

#if defined(_DEBUG) || defined(USE_LOGGING)
	if (!found && !search_exhausted && !s_pathFailureDialogPending)
	{
		// Same reasoning as GotoGoalTaskSolution's identical block above -
		// halt immediately and offer to inspect the stuck army/situation
		// before the moment passes.
		s_pathFailureDialogPending = true;
		g_gevManager->SetNeedUserInput();
		MessageBoxDialog::Query
		(
		    "MoveToTarget: FindPath failed - see log for details.",
		    "MoveToTargetFindPathFailed",
		    &PathFailure_InspectOrContinue,
		    new PathFailure_InspectContext(m_playerId, rallyAgent->Get_Army()),
		    "str_ldl_MB_Inspect",
		    "str_ldl_MB_Continue"
		);
	}
#endif

	if(!found)
	{
		return rallyAgent->Get_Pos();
	}

//	MapPoint rallyPos = found_path.SnipEndUntilCannotEnter(rallyAgent->Get_Army());
	MapPoint rallyPos = found_path.SnipEndUntilCargoCanEnter(rallyAgent->Get_Army());

	FollowPathToTask(rallyAgent, NULL, rallyPos, found_path);

	return rallyPos;
}

MapPoint Goal::MoveAwayFromTargetCity(Agent_ptr rallyAgent)
{
	// Same reasoning as MoveToTarget's own guard above - called
	// unconditionally every RallyTroops() call, with no regard for
	// whether rallyAgent already got its decision this pass.
	if(!rallyAgent->Get_Can_Be_Executed())
	{
		return rallyAgent->Get_Pos();
	}

	MapPoint  rallyPos = rallyAgent->Get_Pos();
	MapPoint targetPos = Get_Target_Pos();

	if(m_target_city.IsValid() && rallyPos.IsNextTo(targetPos))
	{
		MapPoint tempPos;
		for(sint32 i = 0; i < NOWHERE; i++)
		{
			if(rallyPos.GetNeighborPosition(WORLD_DIRECTION(i), tempPos))
			{
				// IsNextTo excludes tiles adjacent to the target, but not the
				// target's own tile - if the target city currently has no
				// army on it, it would otherwise pass every check below and
				// get picked as a "move away from target" destination, which
				// is backwards, and GotoGoalTaskSolution then (correctly)
				// fails to path a plain move order onto an enemy-owned city.
				if(tempPos == targetPos)
					continue;

				if(targetPos.IsNextTo(tempPos))
					continue;

				if(!g_theWorld->IsOnSameContinent(targetPos, tempPos))
					continue;

				if(!g_theWorld->GetArmyPtr(tempPos)
				   && (    ( rallyAgent->Get_Army()->HasCargo()
				        &&   rallyAgent->Get_Army()->CargoCanEnter(tempPos))
				        || (!rallyAgent->Get_Army()->HasCargo()
				        &&   rallyAgent->Get_Army()->CanEnter(tempPos))
				      )
				  )
				{
					// Search for a cell without an army
					rallyPos = tempPos;
					if(!GotoGoalTaskSolution(rallyAgent, rallyPos))
					{
						// tempPos already passed every check this function
						// itself makes (empty, same continent, enterable) -
						// so a GotoGoalTaskSolution failure here means the
						// pathfind itself couldn't reach it. Log what we
						// know to see why on the next playtest, rather than
						// assume blind - this is a rare (1 hit/800 turns),
						// not-yet-explained failure.
						const Unit & first_unit = rallyAgent->Get_Army()->Get(0);
						DPRINTF(k_DBG_SCHEDULER,
						    ("GOAL %x (%s): MoveAwayFromTargetCity: GotoGoalTaskSolution failed for army 0x%lx, unit type %d (%s), from (x=%d,y=%d) to (x=%d,y=%d), target (x=%d,y=%d), HasCargo %d\n",
						     this,
						     g_theGoalDB->Get(m_goal_type)->GetNameText(),
						     rallyAgent->Get_Army().m_id,
						     first_unit.GetType(),
						     g_theUnitDB->GetNameStr(first_unit.GetType()),
						     rallyAgent->Get_Pos().x, rallyAgent->Get_Pos().y,
						     tempPos.x, tempPos.y,
						     targetPos.x, targetPos.y,
						     rallyAgent->Get_Army()->HasCargo()));
						Assert(false);
					}

					break;
				}
			}
		}
	}

	return rallyPos;
}

MapPoint Goal::MoveOutOfCity(Agent_ptr rallyAgent)
{
	// Same reasoning as MoveToTarget's own guard above.
	if(!rallyAgent->Get_Can_Be_Executed())
	{
		return rallyAgent->Get_Pos();
	}

	MapPoint rallyPos = rallyAgent->Get_Pos();
	if(g_theWorld->GetCity(rallyPos).IsValid())
	{
		MapPoint const startPos = rallyPos;
		MapPoint tempPos;
		for(sint32 i = 0 ; i < NOWHERE; i++)
		{
			if(rallyPos.GetNeighborPosition(WORLD_DIRECTION(i), tempPos))
			{
				if(!g_theWorld->GetArmyPtr(tempPos)
				&& rallyAgent->Get_Army()->CanEnter(tempPos)
				){
					// Search for a cell without an army
					rallyPos = tempPos;
					break;
				}
			}
		}

		if(!GotoGoalTaskSolution(rallyAgent, rallyPos)
		&& !Agent::WasLastFindPathZocBlocked())
		{
			// Same pathfind-failure class as the sibling MoveAwayFromTargetCity/
			// MoveToTarget call sites - log what we know to see why on the
			// next playtest, rather than assume blind. rallyPos == startPos
			// means the neighbor search above never found an empty,
			// enterable cell at all (every neighbor blocked/occupied), as
			// opposed to finding one but still failing to path there.
			//
			// Skipped above when the failure was specifically "every
			// approach to this neighbor is ZOC-blocked right now" (hit
			// 2026-10-31, turn 465, GOAL_ATTACK) - that's the same
			// already-understood, deferred pathfind-failure class as
			// GotoGoalTaskSolution's own Assert(found) bucket (see
			// gototaskgoal_findpath_transport_assert), not a
			// MoveOutOfCity-specific bug, so it doesn't need its own
			// assert or log entry every time it recurs.
			const Unit & first_unit = rallyAgent->Get_Army()->Get(0);
			DPRINTF(k_DBG_SCHEDULER,
			    ("GOAL %x (%s): MoveOutOfCity: GotoGoalTaskSolution failed for army 0x%lx, unit type %d (%s), from (x=%d,y=%d) to (x=%d,y=%d), foundEmptyNeighbor %d, HasCargo %d\n",
			     this,
			     g_theGoalDB->Get(m_goal_type)->GetNameText(),
			     rallyAgent->Get_Army().m_id,
			     first_unit.GetType(),
			     g_theUnitDB->GetNameStr(first_unit.GetType()),
			     startPos.x, startPos.y,
			     rallyPos.x, rallyPos.y,
			     (rallyPos != startPos),
			     rallyAgent->Get_Army()->HasCargo()));
			Assert(false);
		}
	}

	return rallyPos;
}

MapPoint Goal::MoveTransportOutOfCity(Agent_ptr transport, Agent_ptr cargo)
{
	sint32 minDistance = 0x7fffffff;

	MapPoint transportPos = transport->Get_Pos();
	if(g_theWorld->GetCity(transportPos).IsValid())
	{
		MapPoint tempPos;
		for(sint32 i = 0; i < NOWHERE; i++)
		{
			if(transportPos.GetNeighborPosition(WORLD_DIRECTION(i), tempPos))
			{
				if(!g_theWorld->GetArmyPtr(tempPos)
				   && transport->Get_Army()->CanEnter(tempPos)
				   )
				{
					sint32 distance = MapPoint::GetSquaredDistance(transport->Get_Pos(), tempPos);

					if(distance < minDistance)
					{
						minDistance = distance;
						transportPos = tempPos;
					}
				}
			}
		}

		if(!GotoGoalTaskSolution(transport, transportPos))
			Assert(false);
	}

	return transportPos;
}

Agent_ptr Goal::GetRallyAgent() const
{
	MapPoint targetPos              = Get_Target_Pos();
	Agent_ptr rallyAgent            = NULL;
	sint32 minDistance              = 0x7fffffff;
	uint32 combinedMovementType     = GetMovementType();

	for
	(
	    Agent_List::const_iterator agent_iter  = m_agents.begin();
	                               agent_iter != m_agents.end();
	                             ++agent_iter
	)
	{
		Agent_ptr agent_ptr = (Agent_ptr) *agent_iter;

		// A garrison-needed agent must stay put, not get walked outside its
		// city as a rally anchor - RallyTroops()'s MoveOutOfCity() would try
		// exactly that, which Goal::FollowPathToTask already refuses
		// (Assert(false), hit once in a 2026-10-31 playtest) since the
		// agent is needed for garrison. Never offer it as a candidate here
		// in the first place, instead of relying on that later refusal.
		//
		// This is a symptom fix, not the root cause: Commit_Agent
		// (Goal.cpp:280) is only supposed to let an agent this goal commits
		// be garrison-needed when the goal's own target is exactly where
		// the agent already sits (dest_pos == curr_pos - "defend in
		// place", no move required). Mark_For_Garrison is also supposed to
		// skip ever flagging an agent already owned by a different,
		// unrelated goal (Goal.cpp:730-734). Both guards together should
		// make it impossible for this goal to hold a committed agent that
		// is garrison-needed AND whose current position differs from this
		// goal's target - yet the 2026-10-31 hit had exactly that (agent
		// owned by this GOAL_CHOKEPOINT instance, target a fixed field
		// position nowhere near the agent's city). Assert on that specific
		// combination so a recurrence is caught at its actual mechanism
		// instead of silently absorbed here.
		if(agent_ptr->IsNeededForGarrison())
		{
			if(agent_ptr->Get_Pos() != targetPos)
			{
				// Unconditional (not AI_DPRINTF's player/goal/army-gated
				// channel) - the 2026-10-31 hit's own explanatory DPRINTF
				// never printed because the gate didn't happen to match
				// that player/goal, leaving no record of the goal type,
				// owning goal, or army involved to actually diagnose the
				// mechanism. This is rare enough (one hit so far) that an
				// always-on trace here costs nothing and guarantees the
				// next occurrence is actually readable.
				Goal_ptr owningGoal = agent_ptr->Get_Goal();
				DPRINTF(k_DBG_SCHEDULER,
				    ("GOAL %x (%s): GetRallyAgent: skipping garrison-needed army 0x%lx at (x=%d,y=%d) - owned by goal %x (%s), this goal's target (x=%d,y=%d)\n",
				     this, g_theGoalDB->Get(m_goal_type)->GetNameText(),
				     agent_ptr->Get_Army().m_id,
				     agent_ptr->Get_Pos().x, agent_ptr->Get_Pos().y,
				     owningGoal,
				     owningGoal ? g_theGoalDB->Get(owningGoal->Get_Goal_Type())->GetNameText() : "none",
				     targetPos.x, targetPos.y));
			}
			Assert(agent_ptr->Get_Pos() == targetPos);
			continue;
		}

		if(agent_ptr->GetUnitsAtPos() >= k_MAX_ARMY_SIZE)
		{
			if(rallyAgent == NULL)
			{
				// If every possible agent is in a full city
				rallyAgent = agent_ptr;
			}
			continue;
		}

		sint32 distance = MapPoint::GetSquaredDistance(agent_ptr->Get_Pos(), targetPos);

		if(distance < minDistance)
		{
			Cell *cell = g_theWorld->GetCell(agent_ptr->Get_Pos());
			if(cell->CanEnter(combinedMovementType))
			{
				minDistance = distance;
				rallyAgent = agent_ptr;
			}
			else if(rallyAgent == NULL)
			{
				// Just put an rally agent in, just in case we won't get anything better
				rallyAgent = agent_ptr;
			}
		}
	}

	// rallyAgent can legitimately be NULL here now: every committed agent
	// may be garrison-needed (skipped above). RallyTroops() already treats
	// a NULL rally agent as "nothing to rally" and returns.

	return rallyAgent;
}

MapPoint Goal::GetFreeNeighborPos(MapPoint pos) const
{
	MapPoint nextPos(-1, -1);
	MapPoint tempPos;
	for(sint32 i = 0 ; i < NOWHERE; i++)
	{
		bool result = pos.GetNeighborPosition(WORLD_DIRECTION(i), tempPos);
		if(result)
		{
			CellUnitList *the_army = g_theWorld->GetArmyPtr(tempPos);
			if(!the_army)
			{	//search for cell without army
				nextPos = tempPos;
				break;
			}
		}
	}

	// Could happen in that case we have to find something else
	// Assert(nextPos.IsValid());

	return nextPos;
}

bool Goal::Handle_Rally_Agent_Move_Failure(const Agent_ptr & agent_ptr, Squad_Strength & strength)
{
	// HasEnough() doesn't look at Get_Transport() at all (see
	// Squad_Strength::HasEnough()), so losing this agent could
	// silently drop the goal's transport capacity to zero without
	// ever being caught here. Since partial transport is now
	// accepted (Scheduler::Commit_Transporters_For_Goal only
	// requires at least one transporter, not full capacity - see
	// scheduler_process_cycles_replacement_idea memory), the bar
	// here is the same: only abort over transport if the goal
	// actually needs one AND losing this agent would drop the
	// count to zero, not merely below what was originally needed.
	strength -= agent_ptr->Get_Squad_Strength();

	// No reason to abort the whole rally over losing this one
	// agent if some other already-committed agent qualifies to
	// go without grouping (e.g. a unit got bombed away last
	// turn, but the rest of the stack is already at the city) -
	// same helper Execute_Task()'s own hastogowithoutgrouping
	// check uses, just not gated behind GetNeverSatisfied()
	// here: being next to the target with enough strength on
	// its own makes the overall shortfall moot regardless of
	// goal type.
	bool canGoWithoutGrouping = false;
	for
	(
	    Agent_List::const_iterator check_iter  = m_agents.begin();
	                               check_iter != m_agents.end();
	                             ++check_iter
	)
	{
		Agent_ptr check_ptr = (Agent_ptr) *check_iter;

		if(!check_ptr->Get_Is_Dead() && CanGoWithoutGrouping(check_ptr))
		{
			canGoWithoutGrouping = true;
			break;
		}
	}

	return canGoWithoutGrouping
	    || (strength.HasEnough(m_current_needed_strength)
	     && (m_current_needed_strength.Get_Transport() <= 0 || strength.Get_Transport() >= 1));
}

bool Goal::RallyTroops()
{
	Set_Sub_Task(SUB_TASK_RALLY);

	// Same army/city validity check Commit_Agent and
	// Rollback_Emptied_Transporters already needed before calling
	// Get_Target_Pos() - this function calls it too (via
	// Get_Target_Pos(rallyAgent->Get_Army()) further down), with no
	// guard of its own. Execute_Task() checks IsTotallyComplete() before
	// ever calling RallyTroops(), but a playtest still hit the assert
	// inside Get_Target_Pos() from right here (confirmed via its own
	// stack trace's one reliable frame), meaning the target died too
	// late for that earlier check to catch - treat it the same as
	// GetRallyAgent() returning NULL below: nothing useful to do this
	// pass, not a failure. See transport_cargo_pingpong_fix memory.
	if((Get_Target_Army().m_id != 0 && !Get_Target_Army().IsValid())
	|| (Get_Target_City().m_id != 0 && !Get_Target_City().IsValid()))
	{
		// TEMP DIAGNOSTIC (2026-11-26) - RALLYLOOPDIAG (per-agent loop
		// below) never fires at all for the goal 7ed6b110/519c6440 hang,
		// meaning RallyTroops() returns before reaching it every single
		// retry. This is the first of its two early "return true" sites -
		// if this is the one firing, the per-agent canExec/move-points
		// state Has_Agent_Still_Rallying() reads afterward is stale
		// (nothing here ever updates it), explaining the forever-retry.
		DPRINTF(k_DBG_GAMESTATE, ("RALLYEARLYDIAG goal %x target_invalid\n", this));
		return true;
	}

// A new rally algorithm, but actually the old one is better in principle
// but unfortunately less complete
#if 1
	// Group armies first
	GroupTroops();
	Agent_ptr rallyAgent = GetRallyAgent();

	if(rallyAgent == NULL)
	{
		// TEMP DIAGNOSTIC (2026-11-26) - see the sibling diagnostic above.
		DPRINTF(k_DBG_GAMESTATE, ("RALLYEARLYDIAG goal %x no_rally_agent\n", this));
		return true;
	}

	// A genuine attempt, not just "the function ran" - see
	// Get_Rally_Attempted()'s own comment.
	m_rally_attempted = true;

	MapPoint     rallyPos = rallyAgent->Get_Army()->HasCargo() ? MoveToTarget(rallyAgent) : MoveOutOfCity(rallyAgent);
	             rallyPos = MoveAwayFromTargetCity(rallyAgent);

	// Cargo that boarded its transport this same turn genuinely cannot
	// be unloaded again this same turn (confirmed by the user - a real
	// game rule) - ExecuteUnloadOrder's own checks then silently refuse
	// every single call, consuming nothing, and (same as every other
	// case this session) Set_Can_Be_Executed(false) alone doesn't stop
	// the retry since Process_Goal_Match resets it every pass. Compare
	// GetCargoNum() against its own value as of the last check, same
	// idiom as the move-points comparison above/below - see
	// Get_Last_Cargo_Num()'s own comment.
	sint32 const cargoNum = rallyAgent->Get_Army()->GetCargoNum();
	bool const cargoNoProgressSinceLastCheck =
	    rallyAgent->Get_Last_Cargo_Num() >= 0
	 && rallyAgent->Get_Last_Cargo_Num() == cargoNum;
	rallyAgent->Set_Last_Cargo_Num(cargoNum);

	if(rallyPos == rallyAgent->Get_Pos()
	&& rallyAgent->Get_Army()->HasCargo()
	&& rallyAgent->CargoCanEnter()
	&& rallyAgent->Get_Can_Be_Executed()
	&& !cargoNoProgressSinceLastCheck
	){
		rallyAgent->UnloadCargo();
	}

	Squad_Strength strength = m_current_attacking_strength;

	// This whole block - like MoveToTarget/MoveOutOfCity/MoveAwayFrom
	// TargetCity above - only has anything useful to do for rallyAgent
	// once per pass; without this guard, its own else branch's
	// GotoGoalTaskSolution call would re-fire every single retry
	// regardless of whether rallyAgent already got its decision earlier
	// in this very call (via one of those three helpers) or on an
	// earlier retry.
	if(rallyAgent->Get_Can_Be_Executed())
	{
		// GetRallyAgent() only falls back to an already-full stack as the
		// anchor when every candidate is in a full city - let it go straight
		// to the goal instead of sitting here as an anchor for nobody.
		if(rallyAgent->Get_Army()->Num() >= k_MAX_ARMY_SIZE)
		{
			MapPoint rallyAgentGoalPos = Get_Target_Pos(rallyAgent->Get_Army());

			if(rallyAgent->Get_Pos() == rallyAgentGoalPos)
			{
				// Same idiom as the WaitHere branch below - also posts the
				// "waiting" text on the map. WaitHere() already disables
				// Get_Can_Be_Executed() internally (gated on it currently
				// being true), so nothing more is needed here.
				rallyAgent->WaitHere(rallyAgentGoalPos);
			}
			else
			{
				// Was: return value silently discarded - same gap as the
				// per-agent loop's own full-stack branch (see Handle_Rally_
				// Agent_Move_Failure's own callers), just never fixed here
				// for the rallyAgent itself.
				if(!GotoGoalTaskSolution(rallyAgent, rallyAgentGoalPos)
				&& !Handle_Rally_Agent_Move_Failure(rallyAgent, strength))
				{
					return false;
				}
			}
		}
		else
		{
			rallyAgent->WaitHere(Get_Target_Pos(rallyAgent->Get_Army()));
		}
	}

//	Assert(rallyPos != Get_Target_Pos(rallyAgent->Get_Army())); // Actually a valid situation, for choke points

	sint32 unitsAtRallyPos = (rallyPos == rallyAgent->Get_Pos()) ? rallyAgent->GetUnitsAtPos() : rallyAgent->Get_Army()->Num();

	for
	(
	    Agent_List::iterator agent_iter  = m_agents.begin();
	                         agent_iter != m_agents.end();
	                       ++agent_iter
	)
	{
		Agent_ptr agent_ptr = (Agent_ptr) *agent_iter;
		Assert(agent_ptr);

		if( agent_ptr->Get_Is_Dead()
		|| !agent_ptr->Get_Can_Be_Executed()
		){
			continue;
		}

		// CanMove() alone isn't enough to tell "nothing left to do this
		// turn" - it reflects whether the unit TYPE/army is capable of
		// moving at all, not whether any movement points actually remain
		// right now. GotoGoalTaskSolution below still happily re-gives a
		// fresh (no-op) move order every single call regardless of
		// remaining points, which would otherwise leave this agent
		// looking "executable" forever within one cycle's chain.
		double curMovePoints;
		agent_ptr->Get_Army()->CurMinMovementPoints(curMovePoints);

		// An agent already sitting at rallyPos never spends a single
		// movement point on GotoGoalTaskSolution's no-op re-order
		// (nothing to cross), so curMovePoints alone never catches this
		// case - it would stay "executable" every single retry pass of
		// a goal still in progress because some other agent isn't at
		// rallyPos yet (same idiom as Has_Agent_Still_Rallying()'s own
		// Get_Pos() == Get_Target_Pos() check). Observed as an infinite
		// loop: the same no-op ORDER_MOVE logged forever, same turn.
		//
		// Separately: curMovePoints > 0 doesn't mean this agent can
		// actually afford the specific next step of its own path - a
		// unit that already moved once this turn and is now short of
		// the exact terrain cost ahead (road vs. no road, say 50 vs.
		// 200) gets a real, non-trivial GotoGoalTaskSolution order every
		// pass that silently fails (ArmyMoveEvent's own
		// IsMovePointsEnough(newPos) check refuses it) without spending
		// anything - curMovePoints stays pinned forever. Observed as the
		// exact same infinite loop even with the rallyPos check above in
		// place (army 0xd0000069, turn 50, rallyPos 4 tiles away).
		// Can't inspect the failed order itself after the fact (its own
		// companion GEV_ClearOrders always beats the next retry pass to
		// it - confirmed via a playtest diagnostic), so compare this
		// reading against its own value as of the last check instead -
		// unchanged while not yet arrived means that last attempt
		// demonstrably achieved nothing. One pass of lag the first time
		// this starts (sentinel/first reading can't be "unchanged" yet),
		// not an infinite one.
		bool const noProgressSinceLastCheck =
		    agent_ptr->Get_Last_Move_Points() >= 0.0
		 && agent_ptr->Get_Last_Move_Points() == curMovePoints;
		agent_ptr->Set_Last_Move_Points(curMovePoints);

		// HasCargo() alone exempted a transport from ever being judged
		// stuck, on the assumption it might still have cargo-related
		// business (unloading) left even with 0 move points - but that
		// exemption is only actually earned while it's somewhere its
		// cargo could disembark right now; otherwise it's just dead
		// weight. Observed as an infinite loop in its own right (army
		// 0xd0000065, turn 63, 10000+ retries, both curMovePoints<=0.0
		// and noProgressSinceLastCheck correctly true throughout) - the
		// blanket HasCargo() exemption was the only thing still saving
		// it from the disable below.
		// noProgressSinceLastCheck already proves this agent's last
		// attempt achieved nothing, regardless of cargo status - a
		// stuck-mid-transit carrier (e.g. ZOC/terrain-blocked, nowhere
		// near rallyPos yet) was getting exempted here just because
		// CargoCanEnter() happened to be true for its CURRENT (wrong,
		// not-yet-arrived) position, even though nothing about its
		// cargo is actually being acted on. Confirmed via a playtest
		// diagnostic: army 0xd00003fa, pos (54,86) vs. rallyPos
		// (61,77), cur/last both 300.0000, noProgress correctly true,
		// yet hasCargo+cargoCanEnter kept exempting it forever. The
		// exemption's real intent (a transport genuinely out of its
		// own points but with cargo that could still disembark) is
		// unaffected - that case never sets noProgressSinceLastCheck
		// in the first place unless it's ALSO stuck, in which case it
		// shouldn't be exempt either.
		bool const stillHasCargoBusiness =
		    agent_ptr->Get_Army()->HasCargo() && agent_ptr->CargoCanEnter() && !noProgressSinceLastCheck;

		// TEMP DIAGNOSTIC (2026-11-26) - army 0xd0000749/goal 7ed6b110 sits
		// at canMove 1/cur 100.0 forever per RALLYSTILLDIAG, which should
		// be caught by noProgressSinceLastCheck above on the very next
		// retry - but never gets disabled. Print every input to that
		// disable decision for every agent this loop actually reaches, to
		// find out whether this agent is even getting here at all, and if
		// so, which of the three disjuncts is failing to fire.
		DPRINTF(k_DBG_GAMESTATE,
		    ("RALLYLOOPDIAG goal %x army 0x%lx pos (%d,%d) rallyPos (%d,%d) canMove %d cur %.4f noProgress %d stillCargo %d canExec %d\n",
		     this, agent_ptr->Get_Army().m_id, agent_ptr->Get_Pos().x, agent_ptr->Get_Pos().y,
		     rallyPos.x, rallyPos.y, agent_ptr->CanMove(), curMovePoints, noProgressSinceLastCheck,
		     stillHasCargoBusiness, agent_ptr->Get_Can_Be_Executed()));

		if(agent_ptr->Get_Pos() == rallyPos
		|| (!agent_ptr->CanMove() || curMovePoints <= 0.0 || noProgressSinceLastCheck)
		&& !stillHasCargoBusiness
		||  agent_ptr == rallyAgent
		){
			agent_ptr->Set_Can_Be_Executed(false);
			continue;
		}

		if(agent_ptr->Get_Army()->Num() >= k_MAX_ARMY_SIZE)
		{
			// This stack is already complete on its own - send it
			// straight to the goal instead of detouring via the rally
			// point. Just this army's own size, not IsArmyPosFilled()/
			// IsOneArmyAtPos() - see GotoGoalTaskSolution's comment.
			MapPoint agentGoalPos = Get_Target_Pos(agent_ptr->Get_Army());

			// agentGoalPos, not rallyPos - the "already there" check
			// above doesn't catch this agent once it's reached ITS OWN
			// goal rather than the rally point. Same zero-distance
			// no-op hazard as the rallyAgent full-stack branch above:
			// once arrived, GotoGoalTaskSolution's no-op re-order never
			// spends a movement point, so without this check it would
			// repeat every single retry pass forever. An agent still
			// actually travelling (real move, real points spent) is
			// left alone - the movement-points valve above is what
			// correctly disables it once those run out.
			if(agent_ptr->Get_Pos() == agentGoalPos)
			{
				// Same idiom as rallyAgent's own WaitHere branch above -
				// also posts the "waiting" text on the map. WaitHere()
				// already disables Get_Can_Be_Executed() internally
				// (gated on it currently being true), so nothing more
				// is needed here.
				agent_ptr->WaitHere(agentGoalPos);
			}
			else
			{
				// Was: return value silently discarded - a genuine,
				// permanent move failure here (e.g. a destination with
				// no adjacent free land) never got a chance to drop
				// this agent from the rally's own strength accounting
				// or to fail the goal properly, unlike the identical
				// failure handled a few lines down for the rallyPos
				// case. Left this agent executable forever with
				// nothing to actually do, retried every GOAL_IN_PROGRESS
				// pass with no event yield in between - observed as
				// an endless loop of GotoGoalTaskSolution's own
				// Assert(found) and its MessageBoxDialog. See
				// gototaskgoal_endless_dialog_loop memory.
				if(!GotoGoalTaskSolution(agent_ptr, agentGoalPos)
				&& !Handle_Rally_Agent_Move_Failure(agent_ptr, strength))
				{
					return false;
				}
			}
			continue;
		}

		// Send units to rally position
		if(!GotoGoalTaskSolution(agent_ptr, rallyPos))
		{
			if(!Handle_Rally_Agent_Move_Failure(agent_ptr, strength))
			{
				return false;
			}

			continue;
		}

		// A successful order here means Get_Can_Be_Executed() is now
		// false (GotoGoalTaskSolution's own tail), which would hide this
		// agent from a same-turn retry even once the order above has
		// actually landed it at rallyPos - force one anyway, so
		// GroupTroops() (RallyTroops()' own top) gets a chance to merge
		// it with whoever else is waiting there, same turn instead of
		// next. Harmless if the order doesn't fully reach rallyPos this
		// pass - the retry's GroupTroops() just finds nothing new yet.
		m_group_retry_needed = true;

		if(unitsAtRallyPos + agent_ptr->Get_Army()->Num() > k_MAX_ARMY_SIZE
		&& agent_ptr->Get_Pos().IsNextTo(rallyPos))
		{

			// Change target
			if(agent_ptr->Get_Army()->Num() < k_MAX_ARMY_SIZE)
			{
				rallyPos = agent_ptr->Get_Pos();

				// Outgroup the units over the limit
				// Outgrouping is done before the army is send to their target
				agent_ptr->Get_Army()->Split(agent_ptr->Get_Army()->Num() - unitsAtRallyPos);
				agent_ptr->Set_Can_Be_Executed(false);

				unitsAtRallyPos = agent_ptr->Get_Army()->Num() - unitsAtRallyPos;

				uint8 magnitude = 220;
				MBCHAR * myString = new MBCHAR[256];
				MapPoint goal_pos = Get_Target_Pos(agent_ptr->Get_Army());
				MapPoint curr_pos = agent_ptr->Get_Pos();
				sprintf(myString, "Split at (%d,%d) to GO %s (%d,%d)", curr_pos.x, curr_pos.y, GetTargetName(), goal_pos.x, goal_pos.y);
				g_graphicsOptions->AddTextToArmy(agent_ptr->Get_Army(), myString, magnitude, m_goal_type, this);
				delete[] myString;
			}
		}
	}
#else
	Agent_List tmp_agents            = m_agents;
	Agent_List::iterator agent1_iter = tmp_agents.begin();

	/// @ToDo: Check whether this sqaure design is necessary
	while (agent1_iter != tmp_agents.end())
	{
		Agent_ptr agent1_ptr = (Agent_ptr) *agent1_iter;
		Assert(agent1_ptr);

		if( agent1_ptr->Get_Is_Dead()
		|| !agent1_ptr->Get_Can_Be_Executed()
		){
			++agent1_iter;
			continue;
		}

		bool agent1_is_partial = (agent1_ptr->Get_Army().Num() < k_MAX_ARMY_SIZE );

		sint32 min_distance = (g_mp_size.x + g_mp_size.y);
		min_distance *= min_distance;
		Agent_List::iterator closest_agent_iter = tmp_agents.end();
		bool partiality_found = false;

		for
		(
		    Agent_List::iterator agent2_iter  = tmp_agents.begin();
		                         agent2_iter != tmp_agents.end();
		                       ++agent2_iter
		)
		{
			Agent_ptr agent2_ptr = (Agent_ptr) *agent2_iter;

			if(agent1_ptr == agent2_ptr)
				continue;

			if(agent2_ptr->Get_Is_Dead())
				continue;
			bool agent2_is_partial = (agent2_ptr->Get_Army().Num() < k_MAX_ARMY_SIZE);
			if( (partiality_found) &&
				(agent2_is_partial != agent1_is_partial) )
				continue;

			sint32 const distance =
			    MapPoint::GetSquaredDistance(agent1_ptr->Get_Pos(), agent2_ptr->Get_Pos());

			if(distance < min_distance)
			{
				min_distance        = distance;
				closest_agent_iter  = agent2_iter;
			}

			if( agent1_is_partial == agent2_is_partial &&
				!partiality_found)
			{
				partiality_found = true;
				min_distance = distance;
				closest_agent_iter = agent2_iter;
			}
		}

		if(min_distance < 1)
		{
			agent1_ptr->Group_With((Agent_ptr) *closest_agent_iter);
		}
		else if( closest_agent_iter != tmp_agents.end() )
		{
			MapPoint closest_agent_pos;

			Agent_ptr closest_agent_ptr = (Agent_ptr) *closest_agent_iter;

			MapPoint closest_agent_pos;
			if(closest_agent_ptr->Get_Can_Be_Executed())
			{
				closest_agent_pos = closest_agent_ptr->Get_Pos();
			}
			else
			{
				closest_agent_pos = closest_agent_ptr->Get_Target_Pos();
			}

			// To avoid Groups to be blocked when an unit is in a city
			// (problem with garrison -> not enough room)
			sint32 cells;
			if(!g_theWorld->GetCity(closest_agent_pos).IsValid()
			||  agent1_ptr->GetRounds(closest_agent_pos, cells) > 2
			){
				// Should be superflous
				Set_Sub_Task(SUB_TASK_RALLY);
				if (!GotoGoalTaskSolution(agent1_ptr, closest_agent_pos))
					return false;
			}
			else
			{
				uint8 magnitude = 220;
				MBCHAR * myString = new MBCHAR[256];
				MapPoint goal_pos;
				goal_pos = Get_Target_Pos(agent1_ptr->Get_Army());
				sprintf(myString, "Waiting GROUP to %s GO (%d,%d)", GetTargetName(), goal_pos.x, goal_pos.y);
				g_graphicsOptions->AddTextToArmy(agent1_ptr->Get_Army(), myString, magnitude, m_goal_type, this);
				delete[] myString;
			}

			MapPoint agent1_pos = agent1_ptr->Get_Pos();
			if( g_theWorld->GetCity(closest_agent_pos).IsValid() || closest_agent_ptr->GetRounds(agent1_pos, cells) > 2)
			{
				if (g_theWorld->GetCity(agent1_pos).IsValid() && g_theWorld->GetCity(closest_agent_pos).IsValid()) //two units are in another town
				{
					MapPoint tempPos;
					for(sint32 i = 0 ; i < NOWHERE; i++)
					{
						if(closest_agent_pos.GetNeighborPosition(WORLD_DIRECTION(i),tempPos))
						{
							CellUnitList *the_army = g_theWorld->GetArmyPtr(tempPos);
							if(!the_army)
							{	//search for cell without army
								agent1_pos = tempPos;
								break;
							}
						}
					}
				}

				// Should be superflous
				Set_Sub_Task(SUB_TASK_RALLY);
				if(!GotoGoalTaskSolution(closest_agent_ptr, agent1_pos))
					return false;
			}
			else
			{
				CellUnitList *the_army = g_theWorld->GetArmyPtr(closest_agent_pos);
				if(static_cast<uint32>(the_army->Num()) >= m_agents.size() && m_agents.size() > k_MAX_ARMY_SIZE/2)
				{
					MapPoint tempPos;
					for(sint32 i = 0 ; i < NOWHERE; i++)
					{
						if(closest_agent_pos.GetNeighborPosition(WORLD_DIRECTION(i),tempPos))
						{
							CellUnitList *the_army = g_theWorld->GetArmyPtr(tempPos);
							if(!the_army)
							{	//search for cell without army
								// Should be superflous
								Set_Sub_Task(SUB_TASK_RALLY);
								if(!GotoGoalTaskSolution(closest_agent_ptr, tempPos))
									return false;
								break;
							}
						}
					}
				}
			}

			/// @ToDo: Check whether this is necessary, and what does it do
			tmp_agents.insert(tmp_agents.begin(), *closest_agent_iter);
			tmp_agents.erase(closest_agent_iter);
		}
		else
		{
			Assert(false);
		}

		++agent1_iter;
	}
#endif

	return true;
}

bool Goal::UnGroupTroops()
{
	bool            breturn     = false;

	for
	(
	    Agent_List::iterator agent1_iter  = m_agents.begin();
	                         agent1_iter != m_agents.end();
	                       ++agent1_iter
	)
	{
		Agent_ptr    agent1_ptr   = (Agent_ptr) *agent1_iter;
		Assert(agent1_ptr);

		if (!agent1_ptr->Get_Is_Dead())
		{
			// Agent::Ungroup_Order() asserts Get_Can_Be_Executed() as a
			// precondition, same as every other order-giving primitive -
			// GroupTroops()'s own calls to UnloadCargo()/Group_With()
			// already guard it this way, this call site was missing it.
			//
			// Deliberately NOT clearing Get_Can_Be_Executed() for an
			// agent with nothing to ungroup (Num() <= 1): that flag is
			// also what Execute_Task()'s own main order-giving loop
			// checks right after this sub-task finishes, in the very
			// same call, once UnGroupComplete() goes true - clearing it
			// here left every already-single-unit agent (the common
			// case) skipped by that loop too, never receiving its real
			// order (e.g. move into garrison) at all. A previous attempt
			// at the hard-freeze fix below did exactly that and caused
			// units to sit idle instead of garrisoning - see
			// ungrouptroops_hard_freeze memory. The freeze itself is
			// fixed in Has_Executable_Agent() instead, which is the only
			// thing actually reading this flag for this sub-task.
			if (agent1_ptr->Get_Army().Num() > 1 && agent1_ptr->Get_Can_Be_Executed())
			{
				agent1_ptr->Ungroup_Order();
			}

			breturn = true;
		}
	}

	return breturn;
}

bool Goal::UnGroupComplete() const
{
	for
	(
	    Agent_List::const_iterator agent_iter  = m_agents.begin();
	                               agent_iter != m_agents.end();
	                             ++agent_iter
	)
	{
		Agent_ptr agent_ptr = (Agent_ptr) *agent_iter;
		Assert(agent_ptr);

		if (!agent_ptr->Get_Is_Dead() &&
		    (agent_ptr->Get_Army().Num() > 1)
		   )
		{
			return false;
		}
	}

	return true;
}

bool Goal::TryTransport(Agent_ptr agent_ptr, const MapPoint & goal_pos)
{
	if (g_theGoalDB->Get(m_goal_type)->GetNoTransport())
		return false;

	return LoadTransporters(agent_ptr);
}

bool Goal::FindTransporters(const Agent_ptr & agent_ptr, std::list< std::pair<Utility, Agent_ptr> > & transporter_list)
{
	std::pair<Utility, Agent_ptr> transporter;

	// A target city that's on water with no adjacent land or tunnel tile
	// can't be reached by a regular transport at all - CanThisCargoUnloadAt
	// rejects a non-submarine transport trying to unload directly into
	// such a city (see issue civctp2/civctp2#334). Only consider
	// submarine-class transports (e.g. the Crawler) for it.
	MapPoint const targetPos = Get_Target_Pos();
	bool const needsSubmarineTransport =
	    g_theWorld->HasCity(targetPos)
	 && g_theWorld->IsWater(targetPos)
	 && !g_theWorld->HasAdjacentFreeLand(targetPos, m_playerId);

	for
	(
	    Agent_List::iterator agent_iter  = m_agents.begin();
	                         agent_iter != m_agents.end();
	                       ++agent_iter
	)
	{
		Agent_ptr    possible_transport  = (Agent_ptr) *agent_iter;

		// Same contradiction GetRallyAgent() already guards against
		// (see its own comment, Goal.cpp): Commit_Agent only lets a
		// garrison-needed agent join this goal when it doesn't need to
		// move (dest_pos == curr_pos), so this should be unreachable -
		// yet GotoTransportTaskSolution's SUB_TASK_TRANSPORT_TO_BOARD
		// branch calls FollowPathToTask(the_transport, ...) further down
		// this same call chain (LoadTransporters -> GotoTransportTaskSolution
		// -> FollowPathToTask), which correctly refuses to move a
		// garrison-needed army (Assert(false)) once it's too late to
		// just skip the candidate instead. Hit 21x in a 2026-12-04
		// playtest, via this exact path - AI_DPRINTF's own player/goal
		// filter meant none of those hits left a readable trace, unlike
		// the rally-anchor sibling case. Skip it here instead of relying
		// on that downstream refusal, same as GetRallyAgent().
		if(possible_transport->IsNeededForGarrison())
		{
			if(possible_transport->Get_Pos() != targetPos)
			{
				DPRINTF(k_DBG_SCHEDULER,
				    ("GOAL %x (%s): FindTransporters: skipping garrison-needed army 0x%lx at (x=%d,y=%d) - this goal's target (x=%d,y=%d)\n",
				     this, g_theGoalDB->Get(m_goal_type)->GetNameText(),
				     possible_transport->Get_Army().m_id,
				     possible_transport->Get_Pos().x, possible_transport->Get_Pos().y,
				     targetPos.x, targetPos.y));
			}
			Assert(possible_transport->Get_Pos() == targetPos);
			continue;
		}

		sint32          transports          = 0;
		sint32          max_slots           = 0;
		sint32          empty_slots         = 0;
		possible_transport->Get_Army()->GetCargo(transports, max_slots, empty_slots);

		AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, m_goal_type, possible_transport->Get_Army().m_id,
			("GOAL %x Agent %x (%d): transports: %d, max_slots: %d, empty_slots %d, Army Name:\t%16s\n",
			 this, possible_transport, m_goal_type, transports, max_slots, empty_slots, possible_transport->Get_Army()->GetName()));

		if(max_slots <= 0)
			continue;

		if(empty_slots <= 0)
			continue;

		if(possible_transport == agent_ptr)
			continue;

		SQUAD_CLASS goal_squad_class = g_theGoalDB->Get(m_goal_type)->GetSquadClass();

		if(max_slots != empty_slots && ((goal_squad_class & possible_transport->Get_Squad_Class()) != goal_squad_class))
			continue;

		if(!possible_transport->CanReachTargetContinent(Get_Target_Pos()))
		{
			continue;
		}

		if(needsSubmarineTransport)
		{
			bool hasSubmarine = false;
			Army const & transportArmy = possible_transport->Get_Army();
			for(sint32 i = 0; i < transportArmy.Num(); ++i)
			{
				if(transportArmy.Get(i).IsSubmarine())
				{
					hasSubmarine = true;
					break;
				}
			}

			if(!hasSubmarine)
				continue;
		}

		Utility  utility         = Goal::BAD_UTILITY;
		if(agent_ptr->EstimateTransportUtility(possible_transport, utility))
		{
			transporter.first  = utility;
			transporter.second = possible_transport;

			transporter_list.push_back(transporter);
		}
	}

	// Probably more stuff needs to be done here
	m_current_needed_strength.Set_Transport(static_cast<sint8>(agent_ptr->Get_Army()->Num()));

	transporter_list.sort(Greater_Utility());
	return transporter_list.size() > 0;
}

bool Goal::LoadTransporters(Agent_ptr agent_ptr)
{
	std::list< std::pair<Utility, Agent_ptr> > transporter_list;

	if(!FindTransporters(agent_ptr, transporter_list))
		return false;

	bool success = false;
	sint32 foundSlots = 0;

	MapPoint pos(-1,-1);

	/// @ToDo: Add transport escorts
	for
	(
	    std::list< std::pair<Utility, Agent_ptr> >::iterator
	        transporter  = transporter_list.begin();
	        transporter != transporter_list.end();
	      ++transporter
	)
	{
		Agent_ptr transport_ptr = transporter->second;

		transport_ptr->Log_Debug_Info(k_DBG_SCHEDULER, this);

		if(transport_ptr->Get_Army()->GetMovementTypeAir()
		&& transport_ptr->Get_Army()->CanSpaceLaunch()
		){
			// @ToDo: Check whether this really works
			Set_Sub_Task(SUB_TASK_AIRLIFT);
		}
		else
		{
			Set_Sub_Task(SUB_TASK_TRANSPORT_TO_BOARD);
		}

		if(!GotoTransportTaskSolution(agent_ptr, transport_ptr, pos))
			continue;

		success = true;

		Assert(pos.IsValid());

		sint32 transporters = 0;
		sint32 max          = 0;
		sint32 empty        = 0;

		transport_ptr->Get_Army()->GetCargo(transporters, max, empty);

		foundSlots += empty;

		if(agent_ptr->Get_Army()->Num() <= foundSlots)
			break;
	}

	if (success)
	{
		Assert(foundSlots != 0);

		if(foundSlots == 0)
		{
			return false;
		}

		Agent_ptr transport_ptr = transporter_list.begin()->second;
		Set_Sub_Task(SUB_TASK_CARGO_TO_BOARD);
		success = GotoTransportTaskSolution(agent_ptr, transport_ptr, pos);

		g_player[m_playerId]->
			AddCargoCapacity(static_cast<sint16>(-1 * agent_ptr->Get_Army().Num()));

		// Once boarding actually completed this same call (not just a
		// move-toward-the-rendezvous order for a future retry) and the
		// transport is now full, flag it so Dispatch_Goal_Result retries
		// this goal once more THIS SAME pass instead of advancing - the
		// retry's own fresh Execute_Task() call lets the normal per-agent
		// loop give transport_ptr its real departure order through
		// GotoGoalTaskSolution's own cargo-carrying branch, the same path
		// every other transport uses, rather than reaching into it
		// directly from here. Only once full, not after every single
		// unit boards: a still-partially-empty transport may still be
		// the best ride for other cargo this same pass, and departing
		// early would strand it. See transport_departure_one_turn_late
		// memory.
		if(success)
		{
			sint32 transports = 0;
			sint32 max        = 0;
			sint32 empty      = 0;
			transport_ptr->Get_Army()->GetCargo(transports, max, empty);

			if(empty == 0)
			{
				m_transport_just_filled = true;
			}
		}
	}
	else
	{
		Set_Sub_Task(SUB_TASK_GOAL);
	}

	return success;
}

bool Goal::CanReachTargetContinent(Agent_ptr agent_ptr) const
{
	return agent_ptr->CanReachTargetContinent(Get_Target_Pos());
}

bool Goal::ArmiesAtGoal() const
{
	MapPoint pos = Get_Target_Pos();

	for
	(
	    Agent_List::const_iterator agent_iter  = m_agents.begin();
	                               agent_iter != m_agents.end();
	                             ++agent_iter
	)
	{
		Agent_ptr agent_ptr = (Agent_ptr) *agent_iter;

		if (agent_ptr->Get_Pos() != pos)
			return false;
	}

	return true;
}

sint32 Goal::GetThreatenBonus() const
{
	const GoalRecord *goal_record = g_theGoalDB->Get(m_goal_type);

	if (goal_record->GetThreatenTypeNone())
		return 0;

	switch (goal_record->GetThreatenType())
	{
		case k_Goal_ThreatenType_DestroyCity_Bit:
		{
			Threat           tmp_threat;
			const Diplomat & diplomat    = Diplomat::GetDiplomat(m_playerId);

			if (diplomat.HasThreat(Get_Target_Owner(), THREAT_DESTROY_CITY, tmp_threat))
			{
				if (tmp_threat.detail.arg.cityId == m_target_city.m_id)
					return goal_record->GetThreatenBonus();
			}
			break;
		}
	}

	return 0;
}

bool Goal::Goal_Too_Expensive() const
{
#if defined(_DEBUG) || defined(USE_LOGGING)
	if(    (g_theGoalDB->Get(m_goal_type)->GetTargetOwnerSelf()
	    &&  g_theGoalDB->Get(m_goal_type)->GetTargetTypeCity()
	    &&  m_current_attacking_strength.Get_Unit_Count() > k_MAX_ARMY_SIZE)
	    && (m_current_attacking_strength.Get_Value() >
	            m_current_needed_strength.Get_Value() * 3
	       )
	  )
	{
		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, m_goal_type, -1,
			("\t\tGOAL (goal: %x of %s) too expensive, agent count %d, current value %f, needed value %f\n",
			 this, g_theGoalDB->Get(m_goal_type)->GetNameText(), m_current_attacking_strength.Get_Unit_Count(), m_current_attacking_strength.Get_Value(), m_current_needed_strength.Get_Value()));
	}
#endif

	return (g_theGoalDB->Get(m_goal_type)->GetTargetOwnerSelf()
	    &&  g_theGoalDB->Get(m_goal_type)->GetTargetTypeCity()
	    &&  m_current_attacking_strength.Get_Unit_Count() > k_MAX_ARMY_SIZE)
	    && (m_current_attacking_strength.Get_Value() >
	            m_current_needed_strength.Get_Value() * 3
	       );
}

MapPoint Goal::GetClosestTransporterPos(const Agent_ptr agent_ptr) const
{
	sint32            best_squared_dist = 0x7fffffff;
	MapPoint          best_target_pos   = MapPoint(-1, -1);

	for
	(
	    Plan_List::const_iterator match_iter  = m_matches.begin();
	                              match_iter != m_matches.end();
	                            ++match_iter
	)
	{
		if(!match_iter->Get_Agent()->Get_Is_Dead() && match_iter->Get_Needs_Cargo())
		{
			sint32 tmp_squared_dist = MapPoint::GetSquaredDistance(match_iter->Get_Agent()->Get_Pos(), agent_ptr->Get_Pos());
			if (tmp_squared_dist < best_squared_dist)
			{
				best_squared_dist = tmp_squared_dist;
				best_target_pos = match_iter->Get_Agent()->Get_Pos();
			}
		}
	}

	return best_target_pos;
}

MapPoint Goal::GetClosestCargoPos(const Agent_ptr agent_ptr) const
{
	sint32            best_squared_dist = 0x7fffffff;
	MapPoint          best_target_pos   = MapPoint(-1, -1);

	for
	(
	    Plan_List::const_iterator match_iter  = m_matches.begin();
	                              match_iter != m_matches.end();
	                            ++match_iter
	)
	{
		if(!match_iter->Get_Agent()->Get_Is_Dead() && match_iter->Get_Needs_Transporter())
		{
			sint32 tmp_squared_dist = MapPoint::GetSquaredDistance(match_iter->Get_Agent()->Get_Pos(), agent_ptr->Get_Pos());
			if (tmp_squared_dist < best_squared_dist)
			{
				best_squared_dist = tmp_squared_dist;
				best_target_pos = match_iter->Get_Agent()->Get_Pos();
			}
		}
	}

	return best_target_pos;
}

void Goal::ResetNeededTransport()
{
	m_current_needed_strength.Set_Transport(0);
}

uint32 Goal::GetMovementType() const
{
	uint32 tmp = 0xffffffffu;

	for
	(
	    Agent_List::const_iterator agent_iter  = m_agents.begin();
	                               agent_iter != m_agents.end();
	                             ++agent_iter
	)
	{
		Agent_ptr agent_ptr = (Agent_ptr) *agent_iter;
		Assert(agent_ptr);

		if(agent_ptr->Get_Is_Dead())
		{
			continue;
		}

		tmp &= agent_ptr->Get_Army()->GetMovementType();
	}

	return tmp;
}
