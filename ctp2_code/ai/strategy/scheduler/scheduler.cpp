//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Scheduler for AI goals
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
// _DEBUG_SCHEDULER
//
// USE_LOGGING
// - Enable logging when set, even when not a debug version. This is not
//   original Activision code.
//
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - Do not consider invalid goals (e.g. threatened city that has been
//   destroyed already).
// - Marked MS version specific code.
// - Added CanMatchesBeReevaluated() check -> to reevaluate the goals each turn
//   (not only first turn of war...)
// - Activated the double Goal check for all goals (not only settle goals)
// - Added Peter's Comments
// - Repaired crash when a goal type has not been defined (GOAL_SEIGE in CTC)
// - Removed double warning disable pragma.
// - Standardised list import.
// - Removed unused memory reservation.
// - New matches are now always added if a new army has been created. (30-Jun-2008 Martin Gühmann)
// - USE_LOGGING now works in a final version. (30-Jun-2008 Martin Gühmann)
// - Redesigned AI, so that the matching algorithm is now a greedy algorithm. (13-Aug-2008 Martin Gühmann)
// - Now the goals are used for the matching process, the goal match value
//   is the avarage match value of the matches needed for the goal.
// - Simplified the design the number of committed agents and number of
//   agents are now calculated inside the Match_Resources method. (21-Aug-2008 Martin Gühmann)
// - Fixed unit garrison assignment. (23-Jan-2009 Martin Gühmann)
// - Fixed a crash in Remove_Goal. The goal is also removed from m_goals
//   before deleted. (31-Dec-2018 Martin Gühmann)
// - New goals are only added if the AI can achieve them. (08-Jan-2018 Martin Gühmann)
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "Scheduler.h"

#include "profileai.h"

#include <algorithm>
#include <list>

#include "Goal.h"
#include "Plan.h"
#include "agent.h"

#include "c3errors.h"

#include "player.h"
#include "Diplomat.h"
#include "CTPDatabase.h"
#include "GoalRecord.h"
#include "ctpaidebug.h"
#include "AgreementMatrix.h"
#include "gfx_options.h"
#include "Army.h"
#include "ArmyData.h"
#include "citydata.h"
#include "World.h"
#include "GameEventUser.h"

namespace
{

//----------------------------------------------------------------------------
//
// Name       : IsValid
//
// Description: Determine whether a goal is valid in a given context
//
// Parameters : a_Goal          : the goal (type)
//              a_Context       : the context
//
// Globals    : -
//
// Returns    : bool            : the goal is valid in the context
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
	bool IsValid
	(
	    GOAL_TYPE const &                               a_Goal,
	    Scheduler::Sorted_Goal_List_Vector  const &     a_Context
	)
	{
		return static_cast<size_t>(a_Goal) < a_Context.size();
	};

} // namespace

sint32 Scheduler::s_max_match_list_cycles = 6;

Scheduler::Scheduler_Vector Scheduler::s_theSchedulers;

sint32 Scheduler::m_contactCachedPlayer       = -1;
uint32 Scheduler::m_contactCache              =  0;
sint32 Scheduler::m_neutralRegardCachedPlayer = -1;
uint32 Scheduler::m_neutralRegardCache        =  0;
sint32 Scheduler::m_allyRegardCachedPlayer    = -1;
uint32 Scheduler::m_allyRegardCache           =  0;

void Scheduler::ResizeAll(const PLAYER_INDEX & newMaxPlayerId)
{
	s_theSchedulers.resize(newMaxPlayerId);

	for(sint32 i = 0; i < newMaxPlayerId; ++i)
	{
		s_theSchedulers[i].SetPlayerId(i);
	}
}

//////////////////////////////
//
// used mainly in ctpai to get the player's scheduler
//
// also in Governor::ComputeDesiredUnits
//         Governor::GetTacticalAdvice
//         ThreatenedCity_MotivationEvent
//
//////////////////////////////
Scheduler & Scheduler::GetScheduler(const sint32 & playerId)
{
	Assert(playerId >= 0);
	Assert(static_cast<size_t>(playerId) < s_theSchedulers.size());

	return s_theSchedulers[playerId];
}

void Scheduler::CleanupAll(void)
{
	Scheduler_Vector().swap(s_theSchedulers);
}

Scheduler::Scheduler()
:
    m_goals_of_type         (),
    m_agents                (),
    m_playerId              (-1),
    m_neededAgentStrength   (),
    m_goals                 (),
    m_generic_goals         (),
    m_committed_agents      (0),
    m_total_agents          (0),
    m_out_of_transports     (false)
#if defined(_DEBUG) || defined(USE_LOGGING)
    , m_count               (0)
#endif
#if defined(_DEBUG)
    , m_loopCount           (0)
    , m_loopCountBadUtility (-1)
#endif
{
	m_goals_of_type.resize  (g_theGoalDB->NumRecords());
	m_generic_goals.reserve (g_theGoalDB->NumRecords());

	for(int i = 0; i < g_theGoalDB->NumRecords(); ++i)
	{
		Goal_ptr generic_goal = new Goal();

		generic_goal->Set_Type(i);

		m_generic_goals.push_back(generic_goal);
	}
}

Scheduler::Scheduler(const Scheduler &scheduler)
:
    m_goals_of_type         (), // Pointers point to objects that will be deleted, so the objects themselves must be copied
    m_agents                (), // Pointers point to objects that will be deleted, so the objects themselves must be copied
    m_playerId              (scheduler.m_playerId),
    m_neededAgentStrength   (scheduler.m_neededAgentStrength),
    m_goals                 (),
    m_generic_goals         (),
    // Match_Resources' own transient per-pass state - never meaningfully
    // copyable between two Scheduler instances, reset at the top of every
    // Match_Resources call regardless.
    m_committed_agents      (0),
    m_total_agents          (0),
    m_out_of_transports     (false)
#if defined(_DEBUG) || defined(USE_LOGGING)
    , m_count               (0)
#endif
#if defined(_DEBUG)
    , m_loopCount           (0)
    , m_loopCountBadUtility (-1)
#endif
{
	m_goals_of_type.resize  (g_theGoalDB->NumRecords());
	m_generic_goals.reserve (g_theGoalDB->NumRecords());

	Agent_List::const_iterator agent_ptr_iter = scheduler.m_agents.begin();
	while(agent_ptr_iter != scheduler.m_agents.end())
	{
		m_agents.push_back(new Agent(**agent_ptr_iter));
		++agent_ptr_iter;
	}

	Goal_Vector::const_iterator generic_goals_iter = scheduler.m_generic_goals.begin();

	Sorted_Goal_Const_Iter sorted_goal_iter;

	for(size_t    goal_type = 0;
	              goal_type < scheduler.m_goals_of_type.size();
	              goal_type++
	){
		m_generic_goals.push_back(new Goal(**generic_goals_iter));
		Assert(generic_goals_iter != scheduler.m_generic_goals.end());
		++generic_goals_iter;

		sorted_goal_iter = scheduler.m_goals_of_type[goal_type].begin();

		while(sorted_goal_iter != scheduler.m_goals_of_type[goal_type].end() )
		{
			m_goals_of_type[goal_type].push_back(Sorted_Goal_ptr(Goal::BAD_UTILITY, new Goal(*sorted_goal_iter->second)));
			++sorted_goal_iter;
		}
	}

	Associate_Goals_With_Sub_Goals();
}

Scheduler::~Scheduler()
{
	Cleanup();
}

Scheduler& Scheduler::operator= (const Scheduler &scheduler)
{
	Assert(false); // Hopefully not used
	Assert(scheduler.m_playerId == -1);

	Initialize();

	return *this;
}

void Scheduler::Cleanup()
{
#if defined(_DEBUG_SCHEDULER)
	// Maybe removed again
	agent_ptr_iter = m_agents.begin();
	while(agent_ptr_iter != m_agents.end())
	{
		Agent_List::iterator agent2_ptr_iter = agent_ptr_iter;
		++agent2_ptr_iter;

		while(agent2_ptr_iter != m_agents.end())
		{
			Agent* agent1 = (*agent_ptr_iter);
			Agent* agent2 = (*agent2_ptr_iter);

			Assert(agent1 != agent2);

			++agent2_ptr_iter;
		}
		++agent_ptr_iter;
	}
#endif

	Agent_List::iterator agent_ptr_iter = m_agents.begin();
	while(agent_ptr_iter != m_agents.end())
	{
		// No need to delete agent references in goals, they will be deleted anyway.
		delete *agent_ptr_iter;
		agent_ptr_iter = m_agents.erase(agent_ptr_iter);
	}

	Sorted_Goal_Iter sorted_goal_iter;
	for(size_t    goal_type = 0;
	              goal_type < m_goals_of_type.size();
	              goal_type++
	){
		sorted_goal_iter = m_goals_of_type[goal_type].begin();
		while (sorted_goal_iter != m_goals_of_type[goal_type].end() )
		{
			delete sorted_goal_iter->second;
			sorted_goal_iter++;
		}
		m_goals_of_type[goal_type].clear();
	}

	m_goals_of_type.clear();
	m_goals.clear();

	for(size_t i = 0; i < m_generic_goals.size(); ++i)
	{
		delete m_generic_goals[i];
	}

	m_generic_goals.clear();
}

#if 0
/// No longer used "Reason: should be able to regenerate state from game objects."
void Scheduler::Load(CivArchive & archive)
{
	// Nice reason but that could be more difficult than thought.
}

/// No longer used "Reason: should be able to regenerate state from game objects."
void Scheduler::Save(CivArchive & archive)
{
	// Nice reason but that could be more difficult than thought.
}
#endif

void Scheduler::Initialize()
{
	if(g_theGoalDB == NULL)
		return;

	Cleanup();

	m_generic_goals.reserve(g_theGoalDB->NumRecords());

	for(int i = 0; i < g_theGoalDB->NumRecords(); ++i)
	{
		Goal_ptr generic_goal = new Goal();

		generic_goal->Set_Type(i);

		m_generic_goals.push_back(generic_goal);
	}

	m_goals_of_type.resize(g_theGoalDB->NumRecords());
}

void Scheduler::SetPlayerId(const PLAYER_INDEX &player_index)
{
	m_playerId = player_index;

	for(size_t i = 0; i < m_generic_goals.size(); ++i)
	{
		m_generic_goals[i]->Set_Player_Index(player_index);
	}
}

//////////////////////////////////////////////////////////////////////////
//
//  Process_Agent_Changes
//
//  When: Agents Change
//
//  Iterate: m_agents
//
//  1. Remove any empty agents and any matches that reference them.
//
//  2. Recompute agent class for all agents with changed/killed agents.
//
//  3. If agent class of agent changes, Add_New_Matches_For_Agent
//
//
//  4. Create new agents from new agents, add to agents_of_class
//     list and create new matches from pruned_goals_list.
//
//  5. Count up total number of agents available to match
//
//////////////////////////////////////////////////////////////////////////
void Scheduler::Process_Agent_Changes()
{
	AI_DPRINTF(k_DBG_AI, m_playerId, -1, -1, ("//       Change agent matches\n"));
	time_t t1 = GetTickCount();

	Agent_List::iterator agent_ptr_iter = m_agents.begin();
	while(agent_ptr_iter != m_agents.end())
	{
		Agent* theAgent = (*agent_ptr_iter);

		if(theAgent->Get_Is_Dead())
		{
			// Remove_Matches_For_Agent only walks each goal's m_matches
			// (Goal::Remove_Match's own Rollback_Agent call only fires
			// for a goal that still has this agent as a *candidate*
			// match). An agent already fully committed to a goal - no
			// longer in any m_matches, living purely in that goal's
			// m_agents - was never detached here, so 'delete theAgent'
			// below left that goal holding a dangling Agent* until its
			// next Rollback_All_Agents walked it and read freed memory
			// (observed: "army 0x21, owner -1" feeding Goal.cpp:422's
			// Get_Unit_Count() >= Get_Agent_Count() assert). Detach from
			// its own committed goal first, same idiom used at
			// Goal.cpp:722.
			if(theAgent->Get_Goal() != NULL)
			{
				theAgent->Get_Goal()->Rollback_Agent(theAgent);
			}
			Remove_Matches_For_Agent(theAgent);

			// Remove_Matches_For_Agent only walks m_goals_of_type (the real,
			// per-type goal lists) - the generic goals (one per goal type,
			// standing in for goals without their own, see m_generic_goals)
			// hold a plan for nearly every agent too, and only get fresh
			// ones once a turn in Raw_Prioritize_Goals. Left alone, a
			// deleted agent's plan would sit in those until the next
			// rebuild, pointing at freed memory in the meantime (PR #466).
			for (size_t i = 0; i < m_generic_goals.size(); ++i)
			{
				m_generic_goals[i]->Remove_Match(theAgent);
			}

			delete theAgent;
			agent_ptr_iter = m_agents.erase(agent_ptr_iter);
			continue;
		}

		SQUAD_CLASS old_class       = theAgent->Get_Squad_Class();
		SQUAD_CLASS new_class       = theAgent->Compute_Squad_Class();

		if(old_class != new_class)
		{
			AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, -1, -1,("Squad Class for agent %9x (%9x) change, replace matches\n", theAgent, theAgent->Get_Army().m_id));

			// A squad-class change can be the direct, expected result of
			// this agent fulfilling its OWN current goal (e.g. a
			// transport boarding cargo - see Agent::Compute_Squad_Class(),
			// which characterizes a loaded army by its cargo's stats
			// instead of its own) - save which goal that was before
			// Remove_Matches_For_Agent() evicts it, so Add_New_Matches_
			// For_Agent() can still offer it back to that same goal even
			// if that goal's own match list happens to be empty right
			// now (its Get_Matches_Num()==0 skip exists to avoid
			// reconsidering a dormant goal, which this one isn't).
			Goal_ptr previousGoal = theAgent->Get_Goal();
			Remove_Matches_For_Agent(theAgent);
			Add_New_Matches_For_Agent(theAgent, previousGoal);
		}
		else
		{
			AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, -1, -1,("Remove invalid matches for agent %9x (%9x) change\n", theAgent, theAgent->Get_Army().m_id));
			Remove_Invalid_Matches_For_Agent(theAgent);
		}

		theAgent->Get_Army()->SetAICanAddOrders();

		agent_ptr_iter++;
	}

	AI_DPRINTF(k_DBG_AI, m_playerId, -1, -1, ("//       elapsed time = %d ms\n", (GetTickCount() - t1)));
}

//////////////////////////////////////////////////////////////////////////
//
//  Reset_Agent_Execution
//
//  When: After agents Change
//
//  Iterate: m_agents
//
//  make agents available for goals
//
//////////////////////////////////////////////////////////////////////////
void Scheduler::Reset_Agent_Execution()
{
	Agent_List::iterator agent_ptr_iter = m_agents.begin();
	while(agent_ptr_iter != m_agents.end())
	{
		(*agent_ptr_iter)->Set_Can_Be_Executed(true);

		// Get_Last_Move_Points() is meant to catch "my last attempt
		// THIS SAME retry chain achieved nothing" (see its own comment
		// in agent.h) - but it's never reset anywhere else, so it can
		// just as easily still hold a value from many cycles ago. A
		// healthy agent gets checked at the same point every time
		// (before this call's own order), which for most units reads
		// as the same constant (full per-turn movement) almost every
		// time - so a stale cross-cycle value routinely coincides with
		// a fresh reading and falsely fires RallyTroops()'s
		// noProgressSinceLastCheck on what should be a brand new
		// attempt. Confirmed via two playtest diagnostics: army
		// 0xd0001a91 (goal 1b58ab50) and ships 0xd0001709/0xd0001922
		// (goal 1b58a810) all moved for real between two logged checks,
		// yet both checks read the identical movement-point value and
		// got disabled on what was actually their first real retry in
		// a while. Resetting the sentinel here, once per outer cycle
		// alongside Set_Can_Be_Executed(true), confines the comparison
		// to one cycle's own retry chain, matching what the comment at
		// Goal.cpp's noProgressSinceLastCheck already assumes.
		(*agent_ptr_iter)->Set_Last_Move_Points(-1.0);

		// Same idiom, same gap (see agent.h's own comment on
		// Get_Last_Cargo_Num() explicitly calling out this exact
		// pairing): GotoGoalTaskSolution's air-cargo-unload branch
		// compares an army's current cargo count against its value as
		// of the last check to avoid retrying UnloadCargo() every pass
		// once it's already known to achieve nothing this same turn.
		// Never reset elsewhere either, so a stale cross-cycle reading
		// can just as easily coincide with a fresh one - cargo sitting
		// unchanged across many turns (the common case for an army
		// that genuinely can't unload yet) would otherwise keep
		// matching forever and never get a fresh UnloadCargo() attempt
		// again, even once conditions change (e.g. the target city's
		// population drops and frees up room).
		(*agent_ptr_iter)->Set_Last_Cargo_Num(-1);

		// Group_With()'s merge is queued, not synchronous (see its own
		// comment) - this agent stays excluded from GroupTroops()'s
		// candidate pool for the rest of the cycle its merge was queued
		// in, same as every other per-cycle flag here. By next cycle
		// the merge has long since landed (or this agent is simply
		// dead, absorbed), so it's always safe to clear.
		(*agent_ptr_iter)->Set_Group_Order_Pending(false);

		// Same per-turn cadence as the flags above - see
		// Agent::Get_Order_Given()'s own comment.
		(*agent_ptr_iter)->Set_Order_Given(false);

		agent_ptr_iter++;
	}

	for
	(
	    Goal_List::iterator goal_iter  = m_goals.begin();
	                        goal_iter != m_goals.end();
	                      ++goal_iter
	)
	{
		(*goal_iter)->Set_Needs_Transporter(false);
	}
}

//////////////////////////////////////////////////////////////////////////
//
//  Process_Goal_Changes
//
//  When: Goals Change
//
//  Iterate: sorted_goals_of_class, pruned_goals_of_class
//
//  1. Prioritize_Goals
//
//  2. Prune_Goals
//
//////////////////////////////////////////////////////////////////////////
void Scheduler::Process_Goal_Changes()
{
	time_t  t1 = GetTickCount();

	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1, ("\n"));
	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1, ("\t//\n"));
	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1, ("\t// PRIORITIZE GOALS\n"));
	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1, ("\t//\n"));
	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1, ("\n"));

	SetContactCache(m_playerId);
	SetIsNeutralRegardCache(m_playerId);
	SetIsAllyRegardCache(m_playerId);
	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1, ("//  Process goal changes:     Elapsed time = %d ms\n", (GetTickCount() - t1)));

	Raw_Prioritize_Goals(); // Computes raw priorities
	Assign_Garrison();      // For the new garrison asignment, we need the rew priorities
	Prioritize_Goals();     // Computes combined priorities
	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1, ("//  Prioritize goal changes:  Elapsed time = %d ms\n", (GetTickCount() - t1)));

	SetContactCache(-1);
	SetIsNeutralRegardCache(-1);
	SetIsAllyRegardCache(-1);

	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1, ("\n"));
	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1, ("\t//\n"));
	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1, ("\t// PRUNE GOALS\n"));
	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1, ("\t//\n"));
	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1, ("\n"));

	Prune_Goals();
	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1, ("//  Prune goals:              Elapsed time = %d ms\n", (GetTickCount() - t1)));

	m_neededAgentStrength       = Squad_Strength(0);
}

//////////////////////////////////////////////////////////////////////////
//
//  Sort_Goals
//
//  When: Matches Change
//
//  Iterate: m_gaols Goal_List
//
//  1. For each gaol, compute the utility value between the
//     goal and each component agent in the agent.
//
//  2. Compute average match value from agent utility values and
//     goal raw priority.
//
//  3. Sort gaols list.
//
//////////////////////////////////////////////////////////////////////////
void Scheduler::Sort_Goals()
{
	Goal_List::iterator goal_iter;

	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1, ("\n"));
	time_t t1 = GetTickCount();

#if defined(_DEBUG)
	size_t size = m_goals.size();
#endif // _DEBUG

	m_goals.sort(std::greater<Goal_ptr>());

#if defined(_DEBUG)
	Assert(m_goals.size() == size);
	if(m_goals.size() != size)
	{
		c3errors_ErrorDialog("List Sort Error", "You compiled the game on MSVC++ 6.0 with the \ndefault standart library, please used the fixed version in your include directories from \n\\ctp2_code\\compiler\\msvc6\\stlfixes");
	}
#endif // _DEBUG

	time_t t2 = GetTickCount();
	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1,
		("//  %d goals sorted = %d ms, Player %d\n\n\n", m_goals.size(), (t2 - t1), m_playerId));

#if defined(_DEBUG) || defined(USE_LOGGING)

#ifdef _DEBUG_SCHEDULER

	// Looks like something Calvitix added
	for
	(
	    Agent_List::iterator agent_iter  = m_agents.begin();
	                         agent_iter != m_agents.end();
	                       ++agent_iter
	)
	{
		const Agent_List & agent_list = (*agent_iter)->Get_Agent_List();
		for
		(
		    Agent_List::const_iterator agent_iter  = agent_list.begin();
		                               agent_iter != agent_list.end();
		                             ++agent_iter
		)
		{
			if ((*agent_iter)->Get_Is_Used())
			{
				bool NOT_ALL_AGENTS_ROLLED_BACK = false;
				Assert(NOT_ALL_AGENTS_ROLLED_BACK);
			}
		}
	}
#endif // _DEBUG_SCHEDULER

	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1, ("\n"));
	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1, ("\n"));
	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1, ("//\n"));
	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1, ("// REPORT SORTED GOALS\n"));
	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1, ("//\n"));
	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1, ("\n"));

	sint32 count = 0;
	for
	(
	      goal_iter  = m_goals.begin();
	      goal_iter != m_goals.end();
	    ++goal_iter
	)
	{
		Goal_ptr goal = static_cast<Goal_ptr>(*goal_iter);

		Utility value = goal->Get_Matching_Value();

		if (value > Goal::BAD_UTILITY)
		{
			GOAL_TYPE goal_type = goal->Get_Goal_Type();
			AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_type, -1, ("\n"));
			AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_type, -1,
				("\t[%d] goal_prioriry=%d %s\n",
					count++, value, g_theGoalDB->Get(goal_type)->GetNameText()));

			// Match and agent go inside goal log
			goal->Log_Debug_Info(k_DBG_SCHEDULER_DETAIL);
		}
		else
		{
			GOAL_TYPE goal_type = goal->Get_Goal_Type();
			AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_type, -1, ("\n"));
			AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_type, -1,
				("\t[%d] goal_bad_prioriry=%d %s, %d\n",
					count++, value, g_theGoalDB->Get(goal_type)->GetNameText(), Goal::BAD_UTILITY));

			// Match and agent go inside goal log
			goal->Log_Debug_Info(k_DBG_SCHEDULER_DETAIL);
		}
	}

	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1, ("\n"));
	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1, ("//\n"));
	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1, ("// REPORT SORTED GOALS END\n"));
	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1, ("//\n"));
	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1, ("\n"));
	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1, ("\n"));

#endif
}

namespace
{
	// Re-matching recomputes every goal's value each cycle purely from
	// which agents are still free, so two near-tied goals sharing the same
	// one or two agents can otherwise evict each other's already-committed
	// agent over noise-level score changes (observed: two
	// GOAL_ESTABLISH_EMBASSY goals endlessly swapping the same two
	// diplomats back and forth on <0.2% deltas, with neither unit ever
	// actually moving). Require a decisive lead before a competing goal is
	// allowed to bump an already-committed agent.
	double const k_MatchValueReprioritizeMargin = 0.02;
}

//////////////////////////////////////////////////////////////////////////
//
//  Erase_Goal_If_Bad_Utility
//
//  Part of Process_Goal_Match's own per-goal body, factored out
//  separately (see scheduler_process_cycles_replacement_idea memory).
//  newMatchValue is the goal's own Compute_Matching_Value(false) result,
//  passed in rather than recomputed here - unlike the other per-goal
//  helpers, this one doesn't call back into the goal itself to get it,
//  since Process_Goal_Match still needs the same value afterward for
//  Reprioritize_Goal_If_Outranked.
//
//  Returns true when the goal had bad utility and was erased from
//  m_goals (m_goal_iter already repositioned by the erase) - caller
//  must return true immediately. Returns false otherwise, when the
//  goal should keep being processed.
//
//////////////////////////////////////////////////////////////////////////
bool Scheduler::Erase_Goal_If_Bad_Utility(const Goal_ptr & goal_ptr, const Utility newMatchValue)
{
	if(newMatchValue != Goal::BAD_UTILITY)
	{
		return false;
	}

	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_ptr->Get_Goal_Type(), -1,
		("\t\tGOAL (goal: %x)(agent count: %d) -- Goal with bad utility, removing goal from queue, maybe next turn.\n",
				goal_ptr, goal_ptr->Get_Agent_Count()));

	// City garrison problem
	goal_ptr->Rollback_All_Agents(); // Just roll back but don't report to the build list

	// Actually should be checked in the next cycle, but there still seems to be something wrong.
	m_goal_iter = m_goals.erase(m_goal_iter);

	return true;
}

//////////////////////////////////////////////////////////////////////////
//
//  Reprioritize_Goal_If_Outranked
//
//  Part of Process_Goal_Match's own per-goal body, factored out
//  separately (see scheduler_process_cycles_replacement_idea memory).
//  oldMatchValue/newMatchValue are passed in rather than recomputed,
//  same reasoning as Erase_Goal_If_Bad_Utility above. Whenever the two
//  differ, the goal's own Matching_Value is updated unconditionally
//  (regardless of what follows) - only the reprioritize-and-stop outcome
//  is conditional on there being a next goal that's since pulled decisively
//  ahead (by more than k_MatchValueReprioritizeMargin).
//
//  Returns true when the goal's agents were rolled back and the goal
//  reprioritized (m_goal_iter repositioned by Reprioritize_Goal) -
//  caller must return true immediately. Returns false otherwise, when
//  the goal should keep being processed (including when its Matching_Value
//  was still updated along the way).
//
//////////////////////////////////////////////////////////////////////////
bool Scheduler::Reprioritize_Goal_If_Outranked(const Goal_ptr & goal_ptr, const Utility oldMatchValue, const Utility newMatchValue)
{
	if(newMatchValue == oldMatchValue)
	{
		return false;
	}

	goal_ptr->Set_Matching_Value(newMatchValue);

	Goal_List::iterator tmp_goal_iter = m_goal_iter;
	++tmp_goal_iter;

	if(tmp_goal_iter == m_goals.end())
	{
		return false;
	}

	Utility nextMatchValue = static_cast<Goal_ptr>(*tmp_goal_iter)->Get_Matching_Value();
	Utility const oldMatchValueAbs = (oldMatchValue < 0) ? -oldMatchValue : oldMatchValue;
	Utility const margin =
	    static_cast<Utility>(oldMatchValueAbs * k_MatchValueReprioritizeMargin);
	if(newMatchValue >= nextMatchValue - margin)
	{
		return false;
	}

	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_ptr->Get_Goal_Type(), -1,
	    ("\t\tGOAL (goal: %x)(agent count: %d) -- Match value change (old: %d, new: %d): Rollback agents and reprioritize goal.\n",
	        goal_ptr, goal_ptr->Get_Agent_Count(),
	        oldMatchValue, newMatchValue));
	// http://www.cplusplus.com/reference/stl/list/splice.html
	//or use a decrement
	// Sort the goal list, move iterator increment herein back
	goal_ptr->Rollback_All_Agents(); // Just roll back but don't report to the build list
	m_goal_iter = Reprioritize_Goal(m_goal_iter);
	return true;
}

//////////////////////////////////////////////////////////////////////////
//
//  Commit_Transporters_For_Goal
//
//  Needs to be reconsidered (pre-existing TODO, carried over from
//  Process_Goal_Match). Part of that function's own per-goal body,
//  factored out separately for the same reason (see
//  scheduler_process_cycles_replacement_idea memory) - a goal that needs
//  a transporter either gets one committed here, or fails (rolled back,
//  m_goal_iter advanced) right away, before Process_Goal_Match goes on
//  to count this goal's committed agents or dispatch its task.
//
//  Returns true when the goal failed for lack of transporters - caller
//  (Process_Goal_Match) must return true immediately in that case,
//  m_goal_iter/m_loopCount are already advanced. Returns false when the
//  goal didn't need a transporter at all, or got one committed
//  successfully - caller should keep going with this same goal.
//
//////////////////////////////////////////////////////////////////////////
bool Scheduler::Commit_Transporters_For_Goal(const Goal_ptr & goal_ptr)
{
	if(!goal_ptr->Needs_Transporter())
	{
		return false;
	}

	goal_ptr->Commit_Transport_Agents();

	// Used to also fail (and Rollback_Matches_For_Goal -> Rollback_All_
	// Agents()) whenever this call didn't add a NEW transporter
	// (transNum == Get_Transporters_Num()), even when the goal already
	// had nonzero transport capacity committed from an earlier retry -
	// e.g. a transporter that already has this goal's own cargo boarded.
	// That unconditionally discarded the existing, perfectly good
	// commitment just because no ADDITIONAL transporter was found this
	// round, stranding its cargo once the now-"free" transporter got
	// picked up by an unrelated goal. Only truly fail when the goal ends
	// this call with no transport capacity at all - this is the "partial
	// transport" case the old "Has to be modified" comment already
	// flagged as unhandled; now partial is the kept case, not discarded.
	if(goal_ptr->Get_Transporters_Num() < 1)
	{
		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_ptr->Get_Goal_Type(), -1,
			("\t\tGOAL_FAILED Not enough transporters (goal: %x)\n", goal_ptr));

		// WRONG FIX, REVERTED (2026-11-23): this runs before
		// Process_Goal_Match's own m_committed_agents += line, so
		// whatever Get_Agent_Count() reads here was either never added
		// to the counter this visit, or already correctly zeroed out by
		// an earlier GOAL_IN_PROGRESS retry's own subtract on a prior
		// visit. Subtracting it again here double-counts the decrement -
		// confirmed via COMMITDIAG tracing to underflow m_committed_agents
		// (size_t wraparound to ~2^64) when the prior visit had already
		// brought the running total to 0 for this goal. See
		// scheduler_committed_agents_overcount memory.
		Rollback_Matches_For_Goal(goal_ptr);
		m_goal_iter++;
#if defined(_DEBUG)
		m_loopCount++;
#endif
		return true;
	}

	return false;
}

//////////////////////////////////////////////////////////////////////////
//
//  Process_Goal_Match
//
//  The per-goal body of Match_Resources' own loop - processes exactly one
//  goal's resource matching/execution step. Factored out of that loop so
//  it can later become the body of a per-goal scheduler event instead of
//  an inline loop iteration (see scheduler_process_cycles_replacement_idea
//  memory); for now Match_Resources still calls it from a plain while
//  loop, with behavior unchanged.
//
//  Advances/erases/repositions goal_iter itself, matching the original
//  loop's own continue/goal_iter++ control flow exactly - returns false
//  only for the "first BAD_UTILITY goal in the sorted list, stop matching
//  entirely" case; every other outcome returns true with goal_iter left
//  correctly positioned for the caller's next iteration (including
//  unchanged, when the original code would have retried the same goal
//  without advancing - the GOAL_NEEDS_TRANSPORT branch below, once a
//  transporter was actually found).
//
//////////////////////////////////////////////////////////////////////////
bool Scheduler::Process_Goal_Match()
{
	Goal_ptr goal_ptr        = static_cast<Goal_ptr>(*m_goal_iter);

	// No event runs during Process_Goal_Match()/Execute_Task() itself -
	// it's plain synchronous C++ - but whatever ran in between this
	// goal's previous GEV_ProcessGoal dispatch and this one (e.g. some
	// other goal's cargo finishing MoveIntoTransport) can leave an
	// agent THIS goal still holds pointing at an Army that's gone
	// (Agent::Get_Is_Dead()). Scoped to just this one goal's own
	// m_agents/m_matches, not Scheduler::Process_Agent_Changes()'s
	// scheduler-wide, once-per-outer-cycle sweep.
	goal_ptr->Remove_Dead_Agents();

	Utility     oldMatchValue   = goal_ptr->Get_Matching_Value();

#if defined(_DEBUG) || defined(USE_LOGGING)
	// Guards against a dead *army* target, but a city-targeting goal
	// (e.g. GOAL_BOMBARD/GOAL_PILLAGE) has m_target_army.m_id == 0 and
	// so passed this check unconditionally even with its city already
	// destroyed - Get_Target_Pos() then hit its own Assert(pos.IsValid())
	// once the city died. Add the equivalent check for the city target.
	bool const hasValidTarget =
	        (goal_ptr->Get_Target_Army().m_id == 0 || goal_ptr->Get_Target_Army().IsValid()) &&
	        (goal_ptr->Get_Target_City().m_id == 0 || goal_ptr->Get_Target_City().IsValid());
	MapPoint pos = hasValidTarget ? goal_ptr->Get_Target_Pos() : MapPoint(-1, -1);
	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_ptr->Get_Goal_Type(), -1, ("\n"));
	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_ptr->Get_Goal_Type(), -1, ("\n"));
	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_ptr->Get_Goal_Type(), -1,
			("[%d] Starting to match resources to %s: %x (x=%d,y=%d), match %d, %s\n",
				m_count, g_theGoalDB->Get(goal_ptr->Get_Goal_Type())->GetNameText(), goal_ptr, pos.x, pos.y, oldMatchValue, Goal::GetTargetName(pos)));
	m_count++;
#endif

	if(oldMatchValue == Goal::BAD_UTILITY)
	{
		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_ptr->Get_Goal_Type(), -1,
				("\t\tGOAL (goal: %x) -- First goal with bad utility - stop matching\n",
					goal_ptr));

		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_ptr->Get_Goal_Type(), -1, ("\n"));
		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_ptr->Get_Goal_Type(), -1, ("\n"));
#if defined(_DEBUG)
		m_loopCountBadUtility = m_loopCount;
#endif
		// Assuming that the list is still sorted,
		// and the following has only Goal::BAD_UTILITY
		return false;
	}

	Utility newMatchValue = goal_ptr->Compute_Matching_Value(false);

	if (Erase_Goal_If_Bad_Utility(goal_ptr, newMatchValue))
	{
		return true;
	}

	if (Reprioritize_Goal_If_Outranked(goal_ptr, oldMatchValue, newMatchValue))
	{
		return true;
	}

	// Unconditional, every call (first visit and every retry alike) -
	// an agent disabled while deciding one sub-task (the rally anchor,
	// a move already given, an ungroup order) only ever meant "nothing
	// more to decide for THAT sub-task", not "done for the rest of this
	// cycle". Resetting here, before Execute_Task() runs, is what lets
	// an agent whose sub-task just completed this same chain (rally/
	// transport/ungroup -> SUB_TASK_GOAL) actually be reconsidered for
	// its real order, instead of staying skipped by every
	// Get_Can_Be_Executed() check until next cycle's
	// Reset_Agent_Execution(). Safe to do unconditionally: the cheap,
	// already-correct per-agent checks (movement points, rally anchor
	// identity, GotoGoalTaskSolution's own CheckValidDestination early-
	// out for an agent already on a valid path) immediately re-disable
	// anyone with genuinely nothing left, before any real pathfinding
	// work happens - this doesn't reintroduce the wasted-recomputation
	// problem those checks exist to avoid. Has_Agent_Still_Rallying()/
	// Has_Agent_Still_Boarding() don't rely on this flag at all (they
	// read live position/movement state directly), so resetting it
	// here doesn't affect their own termination safety either.
	goal_ptr->Set_Can_Be_Executed(true);

	goal_ptr->Commit_Agents();

	if (Commit_Transporters_For_Goal(goal_ptr))
	{
		return true;
	}

	// Captured once, right alongside the += it mirrors, and threaded
	// through to Dispatch_Goal_Result instead of letting every subtract
	// there re-read Get_Agent_Count() fresh - Execute_Goal_Orders() (via
	// Execute_Task(), e.g. its own "no transporter reachable, release
	// this agent" path - see transport_cargo_pingpong_fix memory) can
	// change this goal's agent count directly with no scheduler-level
	// accounting of its own. A subtract that re-reads the (now smaller)
	// current count only undoes part of what was actually added,
	// leaking the difference into m_committed_agents permanently -
	// confirmed via COMMITDIAG tracing: a goal committing 1 agent that
	// then got released this same call left a +1 with no matching -1
	// anywhere, every time, since its sub_task (SUB_TASK_GOAL) never
	// matches any of Dispatch_Goal_Result's own retry conditions.
	size_t const preCommitCount = goal_ptr->Get_Agent_Count();
	m_committed_agents += preCommitCount;

	if(goal_ptr->Get_Agent_Count() == 0)
	{
		if(goal_ptr->GetSubGoalCount() == 0)
		{
			AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_ptr->Get_Goal_Type(), -1,
					("\t\tGOAL (goal: %x) -- No agents were committed, maybe next time. Continuing...\n",
						goal_ptr));
		}
		else
		{
			AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_ptr->Get_Goal_Type(), -1,
					("\t\tGOAL (goal: %x) -- Only agents for subgoal were committed, nothing more to do here. Continuing...\n",
						goal_ptr));
		}

		m_goal_iter++;
#if defined(_DEBUG)
		m_loopCount++;
#endif
		return true;
	}

	GOAL_RESULT result = Execute_Goal_Orders(goal_ptr);

	return Dispatch_Goal_Result(goal_ptr, result, preCommitCount);
}

//////////////////////////////////////////////////////////////////////////
//
//  Execute_Goal_Orders
//
//  See its own declaration comment in Scheduler.h. g_player[m_playerId]->
//  IsRobot() is a trivial inline accessor - cheap enough to just re-derive
//  here instead of threading a move_armies parameter/member through from
//  Match_Resources.
//
//////////////////////////////////////////////////////////////////////////
GOAL_RESULT Scheduler::Execute_Goal_Orders(const Goal_ptr & goal_ptr)
{
	bool const isRobot = g_player[m_playerId]->IsRobot();
	GOAL_RESULT result = isRobot ? goal_ptr->Execute_Task() : GOAL_IN_PROGRESS;

	if (isRobot)
	{
		Queue_Execute_Orders_For_Goal(goal_ptr);
	}

	return result;
}

//////////////////////////////////////////////////////////////////////////
//
//  Reconsider_Goal
//
//  See its own declaration comment in Scheduler.h.
//
//////////////////////////////////////////////////////////////////////////
void Scheduler::Reconsider_Goal(const Goal_ptr & goal_ptr)
{
	goal_ptr->Remove_Dead_Agents();

	if (goal_ptr->Get_Agent_Count() == 0)
	{
		return;
	}

	goal_ptr->Set_Can_Be_Executed(true);
	Execute_Goal_Orders(goal_ptr);
}

//////////////////////////////////////////////////////////////////////////
//
//  Queue_Execute_Orders_For_Goal
//
//  See Scheduler.h for why this exists. GEV_INSERT_Tail here always
//  lands after every order-giving event Execute_Task() just queued for
//  this goal's agents (whether those used Tail or AfterCurrent) and
//  before the next GEV_ProcessGoal, which CtpAi_ProcessGoalEvent only
//  queues once this whole call returns.
//
//////////////////////////////////////////////////////////////////////////
void Scheduler::Queue_Execute_Orders_For_Goal(const Goal_ptr & goal_ptr)
{
	const Agent_List & agents = goal_ptr->Get_Agents();
	for(Agent_List::const_iterator agent_iter = agents.begin(); agent_iter != agents.end(); ++agent_iter)
	{
		// Execute_Task() may already have destroyed this agent's Army as
		// part of giving its order (e.g. a settler's GOAL_SETTLE finishes
		// synchronously and the army becomes a city) - queuing the event
		// anyway just means GameEventArgument::NotifyArgIsInvalid logs a
		// "Missing object id" line for every such agent, and pops a
		// blocking messagebox when Debug SLIC Events is on.
		if ((*agent_iter)->Get_Army().IsValid())
		{
			g_gevManager->AddEvent(GEV_INSERT_Tail, GEV_BeginTurnExecute,
			                       GEA_Army, (*agent_iter)->Get_Army().m_id,
			                       GEA_End);
		}

		// See Agent::Get_Order_Given()'s own comment: this call is what
		// now defeats NumOrders() > 0 as a disband-safety check for
		// every agent passing through here.
		(*agent_iter)->Set_Order_Given(true);
	}
}

//////////////////////////////////////////////////////////////////////////
//
//  Dispatch_Goal_Result
//
//  The switch over Execute_Task()'s result - the last part of
//  Process_Goal_Match's own per-goal body, factored out separately (see
//  scheduler_process_cycles_replacement_idea memory). Every case either
//  falls through to the shared m_goal_iter/m_loopCount advance at the
//  bottom, or - GOAL_NEEDS_TRANSPORT's "transporters found, retry this
//  same goal" sub-case - returns early without advancing, same as
//  Commit_Transporters_For_Goal's own early-return shape.
//
//  Always returns true (never signals "stop the whole Match_Resources
//  loop") - kept as a bool return anyway so Process_Goal_Match can just
//  forward it, matching the calling convention every other per-goal
//  helper already uses.
//
//  preCommitCount is Process_Goal_Match's own Get_Agent_Count() snapshot
//  from right before Execute_Goal_Orders() ran - every subtract below
//  uses it instead of a fresh Get_Agent_Count() read, so it always
//  undoes exactly what that += actually added, regardless of what
//  Execute_Task() did to this goal's agent count in between (e.g. its
//  own direct Rollback_Agent() calls, which have no scheduler-level
//  accounting of their own - see transport_cargo_pingpong_fix memory).
//  A case that lets the goal advance while keeping whatever agents it
//  currently holds (rather than retrying, or being fully rolled back)
//  must also add the current count back after subtracting
//  preCommitCount, or that difference leaks into m_committed_agents
//  permanently.
//
//////////////////////////////////////////////////////////////////////////
bool Scheduler::Dispatch_Goal_Result(const Goal_ptr & goal_ptr, const GOAL_RESULT result, const size_t preCommitCount)
{
	switch (result)
	{
		case GOAL_ALREADY_MOVED:
		{

			AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_ptr->Get_Goal_Type(), -1,
				("\t\tGOAL_ALREADY_MOVED (goal: %x)\n", goal_ptr));

			// Keeps whatever it currently holds - reconcile to that,
			// since Execute_Task() could have changed it. See this
			// function's own header comment.
			m_committed_agents -= preCommitCount;
			m_committed_agents += goal_ptr->Get_Agent_Count();

			break;
		}
		case GOAL_IN_PROGRESS:
		{
			AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_ptr->Get_Goal_Type(), -1,
				("\t\tGOAL_IN_PROGRESS (goal: %x)\n", goal_ptr));

			// Still rallying, still rendezvousing a transport with its
			// cargo, or still ungrouping (all the same shape - at least
			// one committed agent has something left to do before this
			// goal can move on) - retry this same goal right away
			// instead of advancing to the next one. The
			// Queue_Execute_Orders_For_Goal call just above has already
			// run this goal's just-given orders, so the retry sees real,
			// post-move/post-ungroup state and can make further progress
			// itself, rather than waiting for a whole new scheduler cycle.
			//
			// SUB_TASK_RALLY uses Has_Agent_Still_Rallying(),
			// TRANSPORT_TO_BOARD/CARGO_TO_BOARD use Has_Agent_Still_Boarding() -
			// both computed fresh each call from each agent's own live
			// position vs. its own Agent::Get_Target_Pos(), plus
			// movement points, not from Get_Can_Be_Executed(). That flag
			// only means
			// "already given a decision this pass" and doesn't reset at
			// sub-task boundaries, so it isn't the right tool for this
			// question (see scheduler_process_cycles_replacement_idea
			// memory).
			//
			// SUB_TASK_UNGROUP still uses Has_Executable_Agent() for
			// now, not yet converted to the same live-state approach
			// (ungrouping isn't about position, so the same pattern
			// doesn't directly apply - UnGroupComplete() already
			// resolves within one retry regardless). That flag keeps
			// this from looping forever: Set_Can_Be_Executed(false)
			// only ever gets cleared again once per outer cycle
			// (Reset_Agent_Execution), so the set of agents it can see
			// true for only shrinks within one cycle's chain.
			// Has_Agent_Still_Rallying() alone would miss one case too:
			// it requires Get_Can_Be_Executed(), which goes false the
			// instant an agent is given a successful move order - even
			// though that order hasn't actually landed yet. Also retry
			// when Get_Group_Retry_Needed() is true, so GroupTroops()
			// (RallyTroops()'s own first step) gets a chance to merge a
			// just-arrived agent with whoever else is at the rally point,
			// same turn instead of next - see rally_unnecessary_delay
			// memory.
			bool const stillRallying = goal_ptr->Get_Sub_Task() == SUB_TASK_RALLY &&
			     (goal_ptr->Has_Agent_Still_Rallying() || goal_ptr->Get_Group_Retry_Needed());
			// Has_Agent_Still_Boarding() alone would miss one case: it
			// goes false the instant every agent reaches its rendezvous
			// tile, which is also exactly the moment a transport that
			// just became full still needs one more retry to actually
			// get dispatched toward the goal (see
			// transport_departure_one_turn_late memory) - so also retry
			// when Get_Transport_Just_Filled() is true, even though
			// boarding itself is done.
			bool const stillBoarding = (goal_ptr->Get_Sub_Task() == SUB_TASK_TRANSPORT_TO_BOARD ||
			      goal_ptr->Get_Sub_Task() == SUB_TASK_CARGO_TO_BOARD) &&
			     (goal_ptr->Has_Agent_Still_Boarding() || goal_ptr->Get_Transport_Just_Filled());
			bool const stillUngrouping = goal_ptr->Get_Sub_Task() == SUB_TASK_UNGROUP &&
			     goal_ptr->Has_Executable_Agent();

			// TEMP DIAGNOSTIC (2026-11-18) - a goal can now loop forever
			// with no outer cycle cap to ever interrupt it. Find out
			// which sub_task/check is keeping this one "in progress"
			// forever with zero order-giving activity logged.
			DPRINTF(k_DBG_GAMESTATE,
			    ("NOCAPDIAG goal %x sub_task %d rallying %d boarding %d ungrouping %d agents %zu\n",
			     goal_ptr, (int)goal_ptr->Get_Sub_Task(), stillRallying, stillBoarding, stillUngrouping,
			     goal_ptr->Get_Agent_Count()));

			if (stillRallying || stillBoarding || stillUngrouping)
			{
				// Undo the m_committed_agents += goal_ptr->Get_Agent_Count()
				// this same call already did back in Process_Goal_Match -
				// the retry's own Commit_Agents()/+= will count this
				// goal's agents again from scratch (same agents, or more
				// if the goal can now take on additional ones), so without
				// this the goal's already-committed agents would get
				// counted again on top of themselves on every retry,
				// inflating m_committed_agents past m_total_agents within
				// a few iterations. Unlike GOAL_NEEDS_TRANSPORT's own
				// identical-looking subtraction just below, deliberately
				// NOT paired with Rollback_All_Agents() here - these
				// agents are legitimately still committed and mid-task,
				// not being released back to the general pool.
				m_committed_agents -= preCommitCount;
				return true;
			}

			// Not retrying (none of the sub_task-specific checks above
			// applied, most commonly plain SUB_TASK_GOAL) - but
			// Execute_Task() can still have changed this goal's agent
			// count directly (e.g. its own "no transporter reachable"
			// Rollback_Agent() call), with no retry to naturally
			// reconcile it the way the branch above does. Confirmed via
			// COMMITDIAG tracing: a goal that committed 1 agent, had it
			// released this same call, and returned GOAL_IN_PROGRESS
			// with sub_task 0 left a permanent +1 ghost with no matching
			// subtract anywhere - this is that fix. See this function's
			// own header comment.
			m_committed_agents -= preCommitCount;
			m_committed_agents += goal_ptr->Get_Agent_Count();

			break;
		}

		case GOAL_COMPLETE:
		{
			AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_ptr->Get_Goal_Type(), -1,
				("\t\tGOAL_COMPLETE (goal: %x agent: %x)\n", goal_ptr));

			// Both branches below (Remove_/Rollback_Matches_For_Goal)
			// fully release this goal's agents regardless, so undoing
			// the original add in full (preCommitCount, not a fresh
			// Get_Agent_Count() re-read) is exactly right - post-rollback
			// truth is 0 contribution either way.
			m_committed_agents -= preCommitCount;
#if 0
			if(!goal_ptr->Is_Single_Agent())
			{
			}
#endif
			if(goal_ptr->IsTimeToRemove())
			{
				AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_ptr->Get_Goal_Type(), -1,
					("\t\tGOAL_COMPLETE (goal: %x) -- Removing matches for goal.\n",
					goal_ptr));
				Remove_Matches_For_Goal(goal_ptr);
			}
			else
			{
				Rollback_Matches_For_Goal(goal_ptr);
			}

			break;
		}
		case GOAL_NEEDS_TRANSPORT:
		{
			// Optimization: If we have previously failed to get a transport, then skip trying to get a transport now:
			if (!m_out_of_transports)
			{
				AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_ptr->Get_Goal_Type(), -1,
					("\t\tGOAL_NEEDS_TRANSPORT (goal: %x)\n", goal_ptr));

				if(!Add_Transport_Matches_For_Goal(goal_ptr))
				{
					// Was: m_out_of_transports = true; here unconditionally -
					// Add_Transport_Matches_For_Goal's own false return only
					// means "nothing NEW this call" (e.g. this goal already
					// has everything it matched on an earlier call), not
					// "the whole scheduler-wide pool is empty". The callee
					// now sets this scheduler-wide, once-per-pass latch
					// itself, correctly, based on whether it found ANY
					// qualifying candidate at all - setting it here too
					// eagerly starved every later goal's own search this
					// same pass once any one already-satisfied goal came
					// through, confirmed via git bisect + playtest.
					AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_ptr->Get_Goal_Type(), -1,
						("\t\t **NO transporters found. Failing.\n"));
				}
				else
				{
					AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_ptr->Get_Goal_Type(), -1,
						("\t\t Transporters found.\n"));
					// Used to Rollback_All_Agents() here, meant to let the
					// retry's Commit_Agents() re-evaluate which cargo should
					// board now that a transporter exists (e.g. a different,
					// closer cargo candidate) - but nothing actually
					// implements that re-evaluation, so the rollback only
					// ever threw away whatever was already correctly
					// committed, including a transporter that already has
					// this goal's own cargo boarded from an earlier retry -
					// which then got freed into the general agent pool and
					// picked up by an unrelated goal, stranding its cargo.
					// Commit_Agents() already skips any agent that
					// Has_Any_Goal(), so just leaving the existing commitment
					// alone and letting the retry add the new transporter on
					// top of it is enough - still need to undo this pass's
					// own += before the retry's Commit_Agents() repeats it.
					m_committed_agents -= preCommitCount;
					return true;
				}
			} // if m_out_of_transports is true, we just fail like in the original code

			// Reached either because this call's own search just failed,
			// or because an earlier goal already proved the pool empty
			// this pass (m_out_of_transports) and this one's search was
			// skipped entirely. Either way, if this goal already has at
			// least one transporter committed (partial transport,
			// possibly already loaded with cargo from an earlier retry),
			// don't let "couldn't find one MORE" fail the whole goal and
			// roll back what it already has - leave it for a later turn
			// instead, same as if nothing more needed doing this pass.
			if(goal_ptr->Get_Transporters_Num() >= 1)
			{
				// Keeps whatever it currently holds (same shape as
				// GOAL_ALREADY_MOVED/GOAL_IN_PROGRESS's own non-retry
				// path above) - reconcile to that current count rather
				// than leaving preCommitCount's full amount counted.
				m_committed_agents -= preCommitCount;
				m_committed_agents += goal_ptr->Get_Agent_Count();
				break;
			}
		}
		case GOAL_FAILED:
		case GOAL_FAILED_TOO_EXPENSIVE:
		case GOAL_FAILED_UNGROUP:
		case GOAL_FAILED_RALLY:
		case GOAL_FAILED_NEEDS_TRANSPORT:
		{
#if defined(_DEBUG) || defined(USE_LOGGING)
			char buffer[255];
			sprintf(buffer, "\t\tGOAL_FAILED");
			switch(result)
			{
				case GOAL_FAILED:
					break;
				case GOAL_FAILED_TOO_EXPENSIVE:
					strcat(buffer, "_TOO_EXPENSIVE");
					break;
				case GOAL_FAILED_UNGROUP:
					strcat(buffer, "_UNGROUP");
					break;
				case GOAL_FAILED_RALLY:
					strcat(buffer, "_RALLY");
					break;
				case GOAL_FAILED_NEEDS_TRANSPORT:
					strcat(buffer, "_TRANSPORT");
					break;
				default:
					break;
			}

			AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_ptr->Get_Goal_Type(), -1,
				("%s (goal: %x)\n", buffer, goal_ptr));
#endif
			// Rollback_Matches_For_Goal just below fully releases this
			// goal's agents regardless, so undoing the original add in
			// full (preCommitCount) is exactly right.
			m_committed_agents -= preCommitCount;
			Rollback_Matches_For_Goal(goal_ptr);

			break;
		}
	}
	m_goal_iter++;
#if defined(_DEBUG)
	m_loopCount++;
#endif
	return true;
}

//////////////////////////////////////////////////////////////////////////
//
//  All_Agents_Committed
//
//  The other cross-goal check in Match_Resources' own loop (besides
//  dispatching one goal via Process_Goal_Match) - whether every agent is
//  already committed to some goal, in which case there's nothing left to
//  match this pass. Factored out for the same reason as Process_Goal_Match
//  (see scheduler_process_cycles_replacement_idea memory): this also needs
//  to be callable from wherever the eventual ProcessGoal event chain ends
//  up living, not just from one inline loop condition.
//
//  Returns true (stop matching) once m_committed_agents has reached
//  m_total_agents, having first run the overcount diagnostic/Assert if it
//  somehow went over instead of landing exactly on it.
//
//////////////////////////////////////////////////////////////////////////
bool Scheduler::All_Agents_Committed()
{
	if(m_committed_agents < m_total_agents)
	{
		return false;
	}

#if defined(_DEBUG) || defined(USE_LOGGING)
	if(m_committed_agents > m_total_agents)
	{
		// Diagnostic: every agent should appear on at most one
		// goal's m_agents list at a time, so committed_agents
		// (summed from Get_Agent_Count() as each goal is visited
		// this pass) should never exceed total_agents, fixed at
		// the top of this function. When it does, some agent got
		// committed to two goals within this same call - cross-
		// reference every goal's own agent list now to find
		// exactly which one, instead of only ever seeing the
		// already-overcounted total. See
		// scheduler_committed_agents_overcount memory.
		//
		// The O(n^2) search below is only ever useful for reading
		// its DPRINTF output, which the macro itself already
		// compiles out entirely without _DEBUG/USE_LOGGING - guard
		// the whole block, not just the DPRINTF, so a release
		// build never pays for the search either.
		//
		// Walks m_goals_of_type (every goal that exists) rather than
		// m_goals (only this cycle's max_eval/max_exec survivors,
		// rebuilt fresh by Prune_Goals() before this chain even starts -
		// see scheduler_committed_agents_overcount memory). A goal
		// Prune_Goals() dropped this cycle but that still holds
		// previously-committed agents (Remove_Matches_For_Goal only
		// rolls those back when Get_Matches_Num() > 0) would otherwise
		// be invisible to this search on either side of a real
		// double-booking - this scan can't miss it just because one of
		// the two goals involved isn't in m_goals this pass.
		for(size_t goal_type = 0; goal_type < m_goals_of_type.size(); ++goal_type)
		{
			for(Sorted_Goal_Iter outer_iter = m_goals_of_type[goal_type].begin(); outer_iter != m_goals_of_type[goal_type].end(); ++outer_iter)
			{
				Goal_ptr outer_goal = outer_iter->second;
				const Agent_List & outer_agents = outer_goal->Get_Agents();

				for(Agent_List::const_iterator agent_iter = outer_agents.begin(); agent_iter != outer_agents.end(); ++agent_iter)
				{
					sint32 goalsContaining = 0;
					for(size_t inner_type = 0; inner_type < m_goals_of_type.size(); ++inner_type)
					{
						for(Sorted_Goal_Iter inner_iter = m_goals_of_type[inner_type].begin(); inner_iter != m_goals_of_type[inner_type].end(); ++inner_iter)
						{
							const Agent_List & inner_agents = inner_iter->second->Get_Agents();
							goalsContaining += static_cast<sint32>(
								std::count(inner_agents.begin(), inner_agents.end(), *agent_iter));
						}
					}

					if(goalsContaining > 1)
					{
						// k_DBG_SCHEDULER, not k_DBG_SQUAD_STRENGTH - the
						// latter isn't in the live debug mask set at
						// civ3_main.cpp:1507 (confirmed: never printed
						// once across every prior occurrence of this
						// assert), silently dropping this diagnostic's
						// whole purpose. k_DBG_SCHEDULER is.
						DPRINTF(k_DBG_SCHEDULER,
						    ("Scheduler::Match_Resources: OVERCOUNT - player %d army 0x%lx is committed on %d goals' agent lists simultaneously (seen on goal_type %d, goal %x, in m_goals this pass: %d)\n",
						     m_playerId, (*agent_iter)->Get_Army().m_id, goalsContaining,
						     outer_goal->Get_Goal_Type(), outer_goal,
						     static_cast<sint32>(std::count(m_goals.begin(), m_goals.end(), outer_goal))));
					}
				}
			}
		}

		// Second, independent check: every goal is rolled back (m_agents
		// emptied) at the very start of the turn in Raw_Prioritize_Goals()
		// now that NoRollback no longer exempts any goal from it - so
		// m_committed_agents should be a complete, accurate running sum of
		// Get_Agent_Count() summed across every goal actually visited this
		// Match_Resources pass, with nothing left over from before it
		// started. If this fresh re-sum (over every goal that exists, not
		// just this pass's m_goals survivors) still doesn't match
		// m_committed_agents, the bug is arithmetic drift in some +=/-=
		// call site, not a double-booked agent the search above would
		// have already caught. If it does match, the live total simply
		// grew past the stale m_total_agents snapshot - see Add_New_Agent.
		{
			size_t freshSum = 0;
			for(size_t goal_type = 0; goal_type < m_goals_of_type.size(); ++goal_type)
			{
				for(Sorted_Goal_Iter iter = m_goals_of_type[goal_type].begin(); iter != m_goals_of_type[goal_type].end(); ++iter)
				{
					freshSum += iter->second->Get_Agent_Count();
				}
			}

			DPRINTF(k_DBG_SCHEDULER,
			    ("Scheduler::All_Agents_Committed: OVERCOUNT DIAG - player %d m_committed_agents %zu m_total_agents %zu m_agents.size() %zu fresh_resum_all_goals %zu\n",
			     m_playerId, m_committed_agents, m_total_agents, m_agents.size(), freshSum));
		}
	}
#endif

	Assert(m_committed_agents == m_total_agents);

	return true;
}

//////////////////////////////////////////////////////////////////////////
//
//  Match_Resources
//
//  When: Goals need to be executed (CtpAi_ProcessMatchesEvent)
//
//  Iterate: matches
//
//  1. For each match, move agents from donor agent to goal.
//
//  2. If goal is in progress, execute goal and check status.
//
//  3. If goal is completed, create a new agent from agents that
//     completed the goal.
//
//  4. If goal failed, rollback agents to donor agents.
//     Rollback marks agents in matches as invalid for the goal.
//
//  5. When all agents have been committed, check all goals on
//     pruned_goals_class list.  If under committed, rollback
//     all agents to donor agents. If over committed, rollback
//     excess agents to donor agents.
//
//////////////////////////////////////////////////////////////////////////
void Scheduler::Match_Resources(const sint32 cycle)
{
	// m_goal_iter/m_committed_agents/m_total_agents/m_out_of_transports/
	// m_count/m_loopCount/m_loopCountBadUtility are Scheduler members (not
	// locals) so Process_Goal_Match can be called from a chain of separate
	// ProcessGoal events without losing them between dispatches (see
	// scheduler_process_cycles_replacement_idea memory) - still reset here
	// at the top of every call, same as when they were locals.
	m_out_of_transports = false; // this tells us if we have run out of available transports or not
#if defined(_DEBUG) || defined(USE_LOGGING)
	m_count = 0;
#endif

	m_committed_agents = 0;
	m_total_agents     = m_agents.size();

#if defined(_DEBUG)
	m_loopCount = 0;
	m_loopCountBadUtility = -1;
#endif

	//It is best not to iterate using a for loop, as items may be erased as we go through
	m_goal_iter = m_goals.begin();

	// No longer loops itself - kicks off the chain of GEV_ProcessGoal
	// events instead; CtpAi_ProcessGoalEvent calls Process_Goal_Step once
	// per dispatch and re-queues itself (GEV_INSERT_Tail) until the chain
	// ends on its own.
	g_gevManager->AddEvent(GEV_INSERT_Tail, GEV_ProcessGoal,
	                       GEA_Player, m_playerId,
	                       GEA_Int, cycle,
	                       GEA_End);
}

//////////////////////////////////////////////////////////////////////////
//
//  Process_Goal_Step
//
//  One step of the chain Match_Resources now kicks off instead of
//  looping itself. Mirrors the old Match_Resources while-loop body
//  exactly: stop (return false) when every agent is already committed,
//  or when Process_Goal_Match itself says to stop (first BAD_UTILITY
//  goal reached); otherwise match/dispatch one goal and return true so
//  the caller queues another GEV_ProcessGoal.
//
//////////////////////////////////////////////////////////////////////////
bool Scheduler::Process_Goal_Step()
{
	if (m_goal_iter == m_goals.end() ||
	    All_Agents_Committed()       ||
	    !Process_Goal_Match())
	{
#if defined(_DEBUG)
		Verify_Committed_Agents();
#endif
		return false;
	}

	return true;
}

#if defined(_DEBUG)
//////////////////////////////////////////////////////////////////////////
//
//  Verify_Committed_Agents
//
//  The post-pass debug consistency check that used to be the tail end of
//  Match_Resources itself - re-sums every goal's own Get_Agent_Count()
//  (up to the point the main loop stopped matching, tracked via
//  m_loopCountBadUtility) and Asserts it matches m_committed_agents, the
//  running total Process_Goal_Match maintained along the way. Factored
//  out for the same reason as Process_Goal_Match/All_Agents_Committed
//  (see scheduler_process_cycles_replacement_idea memory): once matching
//  itself runs as a chain of separate ProcessGoal events, whatever
//  recognizes "the chain just reached the end" needs to be able to call
//  this same check, not just a line falling off the bottom of one
//  function.
//
//////////////////////////////////////////////////////////////////////////
void Scheduler::Verify_Committed_Agents()
{
	size_t committed_agents_test = 0;
	m_loopCount = 0;
	Goal_List::iterator goal_iter2 = m_goals.begin();
	for (; goal_iter2 != m_goals.end(); ++goal_iter2)
	{
		Goal_ptr goal_ptr        = static_cast<Goal_ptr>(*goal_iter2);
		committed_agents_test   += goal_ptr->Get_Agent_Count();

		m_loopCount++;
		if (m_loopCount == m_loopCountBadUtility)
			break;
	}

	Assert(committed_agents_test == m_committed_agents);

	if(committed_agents_test == m_committed_agents)
		return;

	size_t committed_agents_not_counted = 0;
	for (; goal_iter2 != m_goals.end(); ++goal_iter2)
	{
		Goal_ptr goal_ptr        = static_cast<Goal_ptr>(*goal_iter2);

		if(goal_ptr->Get_Agent_Count() > 0)
		{
			committed_agents_not_counted += goal_ptr->Get_Agent_Count();
			AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_ptr->Get_Goal_Type(), -1, ("%d agents not counted from goal: %x)\n", goal_ptr->Get_Agent_Count(), goal_ptr));
			goal_ptr->Log_Debug_Info(k_DBG_SCHEDULER_DETAIL);
		}
	}

	Assert(committed_agents_test + committed_agents_not_counted == m_committed_agents);
}
#endif

////////////////////////////////////////////////////////////////////////////////////////////////
//
//    Add_New_Goal
//
//
// Add a new goal to the m_goals_of_type Goal_List
//
// New goals are primarily added in CtpAi:
//
// 1) by AddSettleTargets, AddExploreTargets, and AddMiscMapTargets.
//
// 2) by AddGoalsForArmy, which is called whenever a savegame is loaded or an army is created.
//
// 3) by AddForeignerGoalsForCity and AddOwnerGoalsForCity (when a city is created, changes hands,
//    or a savegame is loaded).
//
//    These add every goal : those that are not gamestate possible are filtered out.
//
// 4) Also called by CtpAi_KillCityEvent, CtpAi_NukeCityUnit, CtpAi_ImprovementComplete.
//
///////////////////////////////////////////////////////////////////////////////////////////////////////
void Scheduler::Add_New_Goal(const Goal & new_goal)
{
	if(new_goal.IsComplete())
	{
		return;
	}

	sint32 goal_type    = new_goal.Get_Goal_Type();

	Sorted_Goal_Iter tmp_goal_iter =
		m_goals_of_type[goal_type].begin();

	while(tmp_goal_iter != m_goals_of_type[goal_type].end())
	{
		Goal_ptr old_goal = tmp_goal_iter->second;
		if(*old_goal == new_goal)
		{
			return;
		}
		tmp_goal_iter++;
	}

	m_goals_of_type[goal_type].
		push_back(Sorted_Goal_ptr(Goal::BAD_UTILITY, new Goal(new_goal)));
}

void Scheduler::Associate_Goals_With_Sub_Goals()
{
	for(sint32 goal_type = 0; goal_type < g_theGoalDB->NumRecords(); goal_type++)
	{
		sint32 sub_goal = -1;
		if(!g_theGoalDB->Get(goal_type)->GetSubGoalIndex(sub_goal))
			continue;

		Assert(m_goals_of_type[goal_type].size() == m_goals_of_type[sub_goal].size());

		if(m_goals_of_type[goal_type].size() != m_goals_of_type[sub_goal].size())
			continue;

		Sorted_Goal_Iter tmp_goal_iter =
			m_goals_of_type[goal_type].begin();

		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_type, -1,
			("\tAcossiate goals of type %s with subgoals of type %s\n", g_theGoalDB->Get(goal_type)->GetNameText(), g_theGoalDB->Get(sub_goal)->GetNameText()));

		while(tmp_goal_iter != m_goals_of_type[goal_type].end())
		{
			Sorted_Goal_Iter sub_goal_iter =
				m_goals_of_type[sub_goal].begin();

			Goal_ptr the_goal = tmp_goal_iter->second;

			// A goal whose target city/army died this turn but hasn't been
			// cleaned up yet would otherwise hit Get_Target_Pos()'s own
			// Assert(pos.IsValid()) below - this function isn't only called
			// once per turn in the normal goal-processing cycle, it also
			// runs from Scheduler's copy constructor whenever the per-player
			// Scheduler vector reallocates (e.g. CtpAi::AddPlayer resizing
			// it for a newly-created civ, such as one born from a slave
			// uprising), which can catch a goal in that dead-target window
			// before its own regular per-turn invalidation pass would have
			// removed it.
			if(the_goal->IsInvalid())
			{
				tmp_goal_iter++;
				continue;
			}

			// Goal and subgoal may not be in the same order
			while(sub_goal_iter != m_goals_of_type[sub_goal].end())
			{
				Goal_ptr sub_goal = sub_goal_iter->second;

				if(sub_goal->IsInvalid())
				{
					sub_goal_iter++;
					continue;
				}

				MapPoint     tagetPos = the_goal->Get_Target_Pos();
				MapPoint subTaregtPos = sub_goal->Get_Target_Pos();

				if(tagetPos == subTaregtPos)
				{
					AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_type, -1,
						("\tAcossiate %x @ %s (%d, %d) with %x @ %s (%d, %d) \n", the_goal, the_goal->GetTargetName(), tagetPos.x, tagetPos.y, sub_goal, sub_goal->GetTargetName(), subTaregtPos.x, subTaregtPos.y));
					the_goal->SetSubGoal(sub_goal);
					break;
				}

				sub_goal_iter++;
			}

			tmp_goal_iter++;
		}
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////
//
//    Add_New_Agent
//
//
// Add a new agent to the m_agents Agent_List
//
// New agents are created by AddGoalsForArmy, which is called whenever a savegame is loaded
// or an army is created.
//
/////////////////////////////////////////////////////////////////////////////////////////////////
void Scheduler::Add_New_Agent(const Agent_ptr & new_agent)
{
	if(new_agent->Get_Is_Dead())
	{
		Assert(false);
		delete new_agent;
	}
	else
	{
		new_agent->Compute_Squad_Class();
		Add_Agent(new_agent);

		// m_total_agents is only ever snapshotted once, at the top of
		// Match_Resources (m_agents.size() at that instant) - but the
		// GEV_ProcessGoal chain it kicks off can run for a while, and a
		// transport delivering cargo mid-chain (GEV_CreatedArmy ->
		// AddAgentForArmy -> here) adds a genuinely new agent to m_agents
		// that stale snapshot never counted. If that new agent then gets
		// committed to a goal this same chain, Process_Goal_Match's own
		// m_committed_agents += goal_ptr->Get_Agent_Count() bookkeeping
		// pushes m_committed_agents past m_total_agents - not because any
		// agent is double-booked on two goals (the overcount diagnostic in
		// All_Agents_Committed() finds nothing, since it only checks for
		// exactly that), but because the total itself was never updated.
		// Keeping it in lockstep here fixes the invariant at its source
		// instead of only ever detecting the symptom. See
		// scheduler_committed_agents_overcount memory.
		++m_total_agents;

		// A brand-new agent can already be hard-committed to a goal here -
		// see Agent::Agent's one-shot "transfer goal" hint, consumed before
		// Add_New_Agent is ever called, for cargo debarked from a transport
		// that was working a goal. Matching it against every other goal
		// below is exactly what let a different, needier goal poach it the
		// same cycle (Commit_Agent_Common only blocks a steal while the
		// agent still has a goal, and matching doesn't check that at all) -
		// its goal already decided its fate, so leave it out of the
		// free-for-all entirely instead of letting it compete.
		if(!new_agent->Has_Any_Goal())
		{
			Add_New_Matches_For_Agent(new_agent);
		}
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////
//
//  Add_Agent
//
//
// Add a new agent to the m_agents Agent_List
//
//
/////////////////////////////////////////////////////////////////////////////////////////////////
Agent_List::iterator Scheduler::Add_Agent(const Agent_ptr & agent)
{
#ifdef _DEBUG_SCHEDULER

	Agent_List::iterator agent_iter = m_agents.begin();
	while (agent_iter != m_agents.end() && !(*agent_iter)->ContainsArmyIn(agent))
	{
		agent_iter++;
	}

	Assert(agent_iter == m_agents.end());
#endif // _DEBUG_SCHEDULER

	return m_agents.insert(m_agents.end(), agent);
}

////////////////////////////////////////////////////////////
//
//  Remove_Goal
//
//  called by CtpAi::AddSettleTargets
//
////////////////////////////////////////////////////////////
void Scheduler::Remove_Goal(const Goal_ptr & goal)
{
	sint32 goal_type = goal->Get_Goal_Type();

	Sorted_Goal_Iter tmp_goal_iter =
		m_goals_of_type[goal_type].begin();

	while (tmp_goal_iter != m_goals_of_type[goal_type].end())
	{
		Goal_ptr old_goal = tmp_goal_iter->second;
		if (*old_goal == *goal)
		{
			Remove_Goal(tmp_goal_iter);
			return;
		}
		tmp_goal_iter++;
	}
}

////////////////////////////////////////////////////////////
//
//  Remove_Goal
//
//  called by Scheduler::Prioritize_Goals() when
//
////////////////////////////////////////////////////////////
Scheduler::Sorted_Goal_Iter Scheduler::Remove_Goal(const Scheduler::Sorted_Goal_Iter & sorted_goal_iter)
{
	GOAL_TYPE goal_type = sorted_goal_iter->second->Get_Goal_Type();

	Remove_Matches_For_Goal(sorted_goal_iter->second);

	for
	(
	    Goal_List::iterator goal_iter  = m_goals.begin();
	                        goal_iter != m_goals.end();
	                      ++goal_iter
	)
	{
		if (*(*goal_iter) == (*sorted_goal_iter->second))
		{
			// m_goal_iter is a Scheduler member now, parked mid-chain across
			// separate GEV_ProcessGoal event dispatches for this same
			// player (see scheduler_process_cycles_replacement_idea
			// memory) - if some other queued event prunes/removes exactly
			// the goal m_goal_iter is sitting on before that chain resumes,
			// a plain erase() here left it dangling at a freed list node,
			// and the next Process_Goal_Match() dereferenced the already-
			// deleted Goal below. Confirmed via a playtest core dump:
			// SIGBUS in Goal::Remove_Dead_Agents with m_matches/m_agents
			// full of unrelated reused-heap garbage.
			if (goal_iter == m_goal_iter)
			{
				m_goal_iter = m_goals.erase(goal_iter);
			}
			else
			{
				m_goals.erase(goal_iter);
			}
			break;
		}
	}

	delete sorted_goal_iter->second;

	return m_goals_of_type[goal_type].erase(sorted_goal_iter);
}

////////////////////////////////////////////////////////////
//
//  Remove_Goals_Type
//
//  called by CtpAi::AddSettleTargets
//
////////////////////////////////////////////////////////////
void Scheduler::Remove_Goals_Type(const GOAL_TYPE & type)
{
	Sorted_Goal_List & goalList = m_goals_of_type[type];
	for
	(
	    Sorted_Goal_Iter sorted_goal_iter  = goalList.begin();
	                     sorted_goal_iter != goalList.end();
	                     sorted_goal_iter = Remove_Goal(sorted_goal_iter)
	)
	{
		// Action in for
	}
}

//----------------------------------------------------------------------------
//
// Name       : Scheduler::GetValueUnsatisfiedGoals
//
// Description: Get the total value of all unsatisfied goals of a given type.
//
// Parameters : type    : type of goal
//
// Globals    : -
//
// Returns    : sint32  : sum of value of the unsatisfied goals of type type.
//
// Remark(s)  : Used in ThreatenedCity_MotivationEvent to trigger MOTIVATION_FEAR_CITY_DEFENSE
//
//----------------------------------------------------------------------------
sint32 Scheduler::GetValueUnsatisfiedGoals(const GOAL_TYPE & type) const
{
	sint32 total_value = 0;

	if(IsValid(type, m_goals_of_type))
	{
		for
		(
		    Sorted_Goal_List::const_iterator
		        sorted_goal_iter  = m_goals_of_type[type].begin();
		        sorted_goal_iter != m_goals_of_type[type].end();
		      ++sorted_goal_iter
		)
		{
			Goal_ptr const goal_ptr =
				static_cast<Goal_ptr const>(sorted_goal_iter->second);

			if(goal_ptr->IsInvalid()
			|| goal_ptr->Is_Satisfied()
			|| goal_ptr->ArmiesAtGoal()
			  )
			{
				// Goal has become invalid or has been satisfied: try next.
			}
			else
			{
				total_value += goal_ptr->Get_Target_Value();
			}
		}
	}

	return total_value;
}

//----------------------------------------------------------------------------
//
// Name       : Scheduler::GetHighestPriorityGoal
//
// Description: Get the highest valued goal of a given type.
//
// Parameters : type        : type of goal
//              satisfied   : consider satisfied/unsatisfied goals only
//
// Globals    : -
//
// Returns    : sint32	: sum of value of the unsatisfied goals of type type.
//
// Remark(s)  : Returns the first found goal that matches the parameters.
//              The list m_goals_of_type[type] is ordered by raw priority.
//
//              Used in governor to give advice on what city to defend
//              and in ThreatenedCity_MotivationEvent to trigger
//              MOTIVATION_FEAR_CITY_DEFENSE
//
//----------------------------------------------------------------------------
Goal_ptr Scheduler::GetHighestPriorityGoal(const GOAL_TYPE & type, const bool satisfied) const
{
	if(IsValid(type, m_goals_of_type))
	{
		for
		(
		    Sorted_Goal_List::const_iterator
		        sorted_goal_iter  = m_goals_of_type[type].begin();
		        sorted_goal_iter != m_goals_of_type[type].end();
		      ++sorted_goal_iter
		)
		{
			Goal_ptr	const	goal_ptr =
				static_cast<Goal_ptr const>(sorted_goal_iter->second);

			if(goal_ptr->IsInvalid()                    ||
			    (satisfied != goal_ptr->Is_Satisfied()) ||
			    goal_ptr->ArmiesAtGoal()
			   )
			{
				// Goal does not match: try next.
			}
			else
			{
				return goal_ptr;
			}
		}
	}

	return NULL; // No matching goal available.
}

//////////////////////////////////////////////////////////////////////////
//
// CountGoalsOfType
//
// Used in ctpai when adding Explore, Settle, and MiscMap targets for goals
//
///////////////////////////////////////////////////////////////////////////
size_t Scheduler::CountGoalsOfType(const GOAL_TYPE & type) const
{
	return IsValid(type, m_goals_of_type)
	       ? m_goals_of_type[type].size()
	       : 0;
}

//////////////////////////////////////////////////////////////////////////
//
//  Raw_Prioritize_Goals
//
//  Called by Process_Goal_Changes
//
//
//  1. Add new_goals into appropriate goals_of_class list.
//
//  2. Remove all invalid/complete goals from goals_of_class list.
//
//  3. Remove old matches and add new matches for generic goals
//
//////////////////////////////////////////////////////////////////////////
void Scheduler::Raw_Prioritize_Goals()
{
	time_t t1 = GetTickCount();

	bool first_turn_of_war = Diplomat::GetDiplomat(m_playerId).FirstTurnOfWar();

	Sorted_Goal_Iter sorted_goal_iter;

	for(sint32 goal_type = 0; goal_type < g_theGoalDB->NumRecords(); goal_type++)
	{
		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_type, -1, ("\n"));
		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_type, -1, ("\n"));
		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_type, -1, ("//\n"));
		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_type, -1, ("// Calculate raw priority for %d goals of %s\n", m_goals_of_type[goal_type].size(), g_theGoalDB->Get(goal_type)->GetNameText()));
		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_type, -1, ("//\n"));
		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_type, -1, ("\n"));
		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_type, -1,
			("\t %9x,\tGOAL,\t\tRAW_PRIORITY,\t\tCOORDS,\t\tINIT_VALUE,\t\tLAST_VALUE,\t\tTHREAT,\t\tENEMYVAL,\tALLIEDVAL,\tMAXPOW,\t\tHOMEDIST\t   (       ),\tENEMYDIST    (       ),\t\tSETTLE,\t\tCHOKE,\t\tUNEXPLORED,\tNOT_VISIBLE,\tIN_HOME_TER,\tIN_ENEMY_TER,\tON_NEUT_TER,\tSLAVERY_PROTECTION,\tSMALL_CITY,\tTHREATEN,\tCONNECTED,\tSMALL_EMP,\tWEAKEST,\tPLACE\n",
				this));

		sorted_goal_iter = m_goals_of_type[goal_type].begin();
		while(sorted_goal_iter != m_goals_of_type[goal_type].end())
		{
			Goal_ptr goal_ptr = sorted_goal_iter->second;
#if 0
			// Get_Totally_Complete also called in Compute_Raw_Priority
			if(goal_ptr->Get_Totally_Complete())
			{
				if(!goal_ptr->Is_Single_Agent())
				{
				}
			}
#endif

			if(goal_ptr->IsTimeToRemove())
			{
				AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_ptr->Get_Goal_Type(), -1,
					("\tRemoving Invalid/Completed Goal: %x,\t%s\n", goal_ptr, g_theGoalDB->Get(goal_ptr->Get_Goal_Type())->GetNameText()));

				sorted_goal_iter = Remove_Goal(sorted_goal_iter);
			}
			else
			{
				goal_ptr->Reset_Unusable_Matches();
				goal_ptr->Set_Can_Be_Executed(true);
				goal_ptr->Set_Needs_Transporter(false);
				sorted_goal_iter->first = goal_ptr->Compute_Raw_Priority();

				if(sorted_goal_iter->first > Goal::BAD_UTILITY)
				{
					goal_ptr->Compute_Needed_Troop_Flow();

					if
						(
							first_turn_of_war
							|| m_playerId == 0
							|| goal_ptr->CanGoalBeReevaluated()
							|| goal_ptr->Commited_Agents_Need_Orders()
							)
					{
						// This goal is still the winning priority - a full,
						// honest per-turn reevaluation, by design (the user's
						// framing: the goal should stay free to pick other
						// units, including a different transporter, and
						// should arrive at the same conclusion most of the
						// time if nothing relevant changed; if it doesn't,
						// that's a separate bug in the matching/scoring
						// itself to chase if actually observed, not
						// something to paper over here by exempting loaded
						// transports from reconsideration).
						goal_ptr->Rollback_All_Agents();
					}
				}
				else
				{
					if(goal_ptr->Get_Matches_Num() > 0)
					{
						AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_ptr->Get_Goal_Type(), -1, ("%x\t,%s,\tGoal::BAD_UTILITY,\tRemoving matches\n", goal_ptr, g_theGoalDB->Get(goal_ptr->Get_Goal_Type())->GetNameText()));
						Remove_Matches_For_Goal(goal_ptr);
					}
					else
					{
						AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_ptr->Get_Goal_Type(), -1, ("%x\t,%s,\tGoal::BAD_UTILITY,\tNo matches to remove\n", goal_ptr, g_theGoalDB->Get(goal_ptr->Get_Goal_Type())->GetNameText()));

						// m_matches (candidate plans) and m_agents (already
						// committed agents) are independent lists - a goal
						// with nothing new to match this turn can still be
						// holding agents committed from an earlier, better-
						// priority turn. The Get_Matches_Num() > 0 branch
						// above rolls those back as a side effect of
						// Remove_Matches_For_Goal() clearing m_matches, but
						// this branch previously left them (and whatever
						// Add_Agent_Strength/Remove_Agent_Strength drift is
						// sitting on the strength tracker) untouched -
						// letting drift accumulate unboundedly on any goal
						// that spends time at BAD_UTILITY with no pending
						// matches. Confirmed: one persistent GOAL_DEFEND
						// instance reached 125 committed agents and
						// m_current_attacking_strength.m_unit_count of -125,
						// a sint8 field near its -128 wraparound floor.
						// Rollback_All_Agents() is safe to call even with an
						// empty m_agents - it early-returns.
						goal_ptr->Rollback_All_Agents();
					}
				}

				sorted_goal_iter++;
			}
		}
	}

	time_t t2 = GetTickCount();

	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1, ("//  Raw goal priorities calculated:\n"));
	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1, ("//  elapsed time = %d ms\n\n", (t2 - t1)));

	t1 = GetTickCount();
	Goal_Vector::iterator generic_goal_iter = m_generic_goals.begin();

	for(sint32 goal_type = 0; goal_type < g_theGoalDB->NumRecords(); goal_type++)
	{
		Remove_Matches_For_Goal(*generic_goal_iter); // Expensive
		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_type, -1, ("//  Remove generic matches:             Elapsed time = %d ms\n", (t2 - t1)));
		t2 = GetTickCount();
		Add_New_Matches_For_Goal(*generic_goal_iter, false);
		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_type, -1, ("//  Add new generic matches:            Elapsed time = %d ms\n\n", (t2 - t1)));
		t2 = GetTickCount();
		++generic_goal_iter;
	}
}

//////////////////////////////////////////////////////////////////////////
//
//  Prioritize_Goals
//
//  Called by Process_Goal_Changes
//
//  1. Recompute raw priority of all new/changed goals from
//     sorted_goals_of_class list.
//
//  2. Sort goals_of_class lists.
//
//////////////////////////////////////////////////////////////////////////
void Scheduler::Prioritize_Goals()
{
	Sorted_Goal_Iter sorted_goal_iter;
	time_t t1 = GetTickCount();
	time_t t2 = t1;

	Goal_Vector::iterator generic_goal_iter = m_generic_goals.begin();

	for(sint32 goal_type = 0; goal_type < g_theGoalDB->NumRecords(); goal_type++)
	{
		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_type, -1,("\n"));
		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_type, -1,("\n"));
		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_type, -1,("//\n"));
		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_type, -1,("// Calculate priority for %s (%d)\n", g_theGoalDB->Get(goal_type)->GetNameText(), m_goals_of_type[goal_type].size()));
		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_type, -1,("//\n"));
		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_type, -1,("\n"));
//		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_type, -1,
//		("\t %9x,\tGOAL\t\t,\tRAW_PRIORITY,\tCOORDS\t,\tINIT_VALUE,\tLAST_VALUE,\tTHREAT,\t\tENEMYVAL,\tALLIEDVAL,\tMAXPOW,\t\tHOMEDIST\t(   )\t,\tENEMYDIST (    ),\t\tSETTLE,\t\tCHOKE,\t\tUNEXPLORED,\tNOT_VISIBLE,\tTHREATEN\n",
//		this));

		for
		(
		      sorted_goal_iter  = m_goals_of_type[goal_type].begin();
		      sorted_goal_iter != m_goals_of_type[goal_type].end();
		    ++sorted_goal_iter
		)
		{
			Goal_ptr goal_ptr = sorted_goal_iter->second;

			if(sorted_goal_iter->first > Goal::BAD_UTILITY)
			{
				if(goal_ptr->Get_Matches_Num() > 0)
				{
					sorted_goal_iter->first = goal_ptr->Compute_Matching_Value();

					if(sorted_goal_iter->first <= Goal::BAD_UTILITY)
					{
						if(goal_ptr->Get_Matches_Num() > 0)
						{
							Remove_Matches_For_Goal(goal_ptr);
						}
					}
				}
				else if((*generic_goal_iter)->Get_Matches_Num() > 0)
				{
					sorted_goal_iter->first = goal_ptr->Compute_Matching_With_Generic_Matches(*generic_goal_iter);
				}
				else
				{
					// In this case there is no need to calculate anything
					sorted_goal_iter->first = Goal::BAD_UTILITY;
				}
			}
		}

		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_type, -1, ("//  Before recalculation:       Elapsed time = %d ms\n", (t2 - t1)));
		t2 = GetTickCount();
		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_type, -1, ("//  Recalculate match value:    Elapsed time = %d ms\n", (t2 - t1)));

		m_goals_of_type[goal_type].sort(Greater_Utility());
		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_type, -1, ("//  Sorted goals:               Elapsed time = %d ms\n", (t2 - t1)));
		t2 = GetTickCount();

		++generic_goal_iter;
		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_type, -1, ("\n"));

		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_type, -1, ("\t//\n"));
		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_type, -1, ("\t// SORTED GOALS of %s (%d)\n", g_theGoalDB->Get(goal_type)->GetNameText(), m_goals_of_type[goal_type].size()));
		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_type, -1, ("\t//\n"));
		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_type, -1, ("\n"));
	}

	t2 = GetTickCount();
	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1, ("//  Goals sorted:\n"));
	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1, ("//  elapsed time = %d ms\n\n", (t2 - t1)  ));
}

//////////////////////////////////////////////////////////////////////////
//
//  Prune_Goals
//
//  Called by Process_Goals
//
//  IV. pruned_goals_of_class
//
//  1. Iterate over all (sorted) goals in each goal class
//
//  2. Count out maximum number of each goal type.
//
//  3. If pruned_goals_count for a particular goal exceedes allowed count,
//     or the goal is complete, then remove matches for that goal
//     and splice onto end of list.
//
//  4. Otherwise, if no matches exist for this goal, add them.
//
//////////////////////////////////////////////////////////////////////////
bool Scheduler::Prune_Goals()
{
	time_t t1 = GetTickCount();

	sint16 max_eval;
	sint16 max_exec;

	const StrategyRecord &strategy = Diplomat::GetDiplomat(m_playerId).GetCurrentStrategy();

	m_goals.resize(0); // Empty this earlier or after all the matches, so that the memory is not wasted over the turns

	for(sint32 i = 0; i < strategy.GetNumGoalElement(); i++)
	{
		const StrategyRecord::GoalElement* goal_element_ptr = strategy.GetGoalElement(i);

		GOAL_TYPE goal_type = GetMaxEvalExec(goal_element_ptr, max_eval, max_exec);

		Sorted_Goal_Iter pruned_goal_iter = m_goals_of_type[goal_type].end();
		Sorted_Goal_Iter goal_ptr_iter    = m_goals_of_type[goal_type].begin();

#if defined(_DEBUG) || defined(USE_LOGGING)
		sint32 count = 0;

		char buffer[255];
		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_type, -1, ("\n\n"));
		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_type, -1, ("\t//\n"));
		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_type, -1, ("\t// PRUNED GOALS: %s (type %d, original num %d)\n",
			g_theGoalDB->Get(goal_type)->GetNameText(),
			goal_type,
			m_goals_of_type[goal_type].size()));

		sprintf(buffer, "\t// max_eval = %3.2f, max_exec = %3.2f max_proc_eval = %i, max_proc_exec = %i ", goal_element_ptr->GetMaxEval(), goal_element_ptr->GetMaxExec(), max_eval, max_exec);

		if(goal_element_ptr->GetExecPerCity())
			strcat(buffer, " (ExecPerCity)");
		if(goal_element_ptr->GetEvalPerCity())
			strcat(buffer, " (EvalPerCity)");
		if(goal_element_ptr->GetPerCity())
			strcat(buffer, " (PerCity)");
		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_type, -1, ("%s\n", buffer));
		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_type, -1, ("\t//\n"));
		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_type, -1, ("\n"));
#endif

		sint32 goals_evaluated = 0;

		while(goal_ptr_iter != pruned_goal_iter &&
		      goal_ptr_iter != m_goals_of_type[goal_type].end()
		){
			Goal_ptr goal_ptr     = goal_ptr_iter->second;
			Utility  raw_priority = goal_ptr_iter->first;

			bool ok_to_match_goal = (goals_evaluated < max_eval);

			ok_to_match_goal &= (raw_priority != Goal::BAD_UTILITY);

			if(ok_to_match_goal)
			{
				AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, goal_type, -1,
					("\t%3d: [%x] of %s is being evaluated.\n", goals_evaluated, goal_ptr, g_theGoalDB->GetNameStr(goal_type)));
				if(goal_ptr->Get_Matches_Num() == 0)
				{
					Add_New_Matches_For_Goal(goal_ptr); // This consumes the most time, but it seems this cannot be improved.
					goal_ptr->Sort_Matches_If_Necessary();
					goal_ptr->Recompute_Matching_Value();
				}

				AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, goal_type, -1,
					("\t%3d: [%x] of %s has been evaluated.\n", goals_evaluated, goal_ptr, g_theGoalDB->GetNameStr(goal_type)));
				goal_ptr->Log_Debug_Info(k_DBG_SCHEDULER_DETAIL);
				AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, goal_type, -1, ("\n"));

				goals_evaluated++;
				goal_ptr_iter++;
			}
			else
			{
				if(goal_ptr->Get_Matches_Num() > 0)
				{
					Remove_Matches_For_Goal(goal_ptr);
				}

#if defined(_DEBUG) || defined(USE_LOGGING)
				AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, goal_type, -1,
					("\t%3d: [%x] Is removed", count, goal_ptr_iter->second));
				goal_ptr_iter->second->Log_Debug_Info(k_DBG_SCHEDULER_DETAIL);

				count++;
#endif

				goal_ptr_iter++;
			}
		}

		m_goals_of_type[goal_type].sort(Greater_Utility());

		sint32 goals_added = 0;
		goal_ptr_iter = m_goals_of_type[goal_type].begin();
		while(goal_ptr_iter != pruned_goal_iter)
		{
			if(goals_added < max_exec)
			{
				Goal_ptr goal_ptr     = goal_ptr_iter->second;
				m_goals.push_back(goal_ptr);
				AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, goal_type, -1,
					("\t%3d: [%x] of %s has been added.\n", goals_added, goal_ptr, g_theGoalDB->GetNameStr(goal_type)));
//				goal_ptr->Log_Debug_Info(k_DBG_SCHEDULER_DETAIL); // Enable if you really need this
				goal_ptr_iter++;
				goals_added++;

#if defined(_DEBUG) || defined(USE_LOGGING)
				if(goal_ptr_iter == pruned_goal_iter)
				{
					AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, goal_type, -1,
						("\t%3d goals of %s have been added, that were all goals.\n", goals_added, g_theGoalDB->GetNameStr(goal_type)));
				}
#endif
			}
			else
			{
				AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, goal_type, -1,
					("\t%3d goals of %s have been added, the maximum number of goals executed.\n", goals_added, g_theGoalDB->GetNameStr(goal_type)));
				break;
			}
		}
	}

	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1, ("//  PRUNE goals based on max eval and max exec:\n"));
	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1, ("//  elapsed time = %d ms\n\n", GetTickCount() - t1 ));

	return true;
}

/////////////////////////////////////////////////////////////////////////////////////////////////
//
//   Add_New_Matches_For_Goal
//
//   called by Scheduler::Prune_Goals() when iterating through the Sorted_Goal (by raw priority)
//   list m_goals_of_type[goal_type]
//
//   If it's ok to match the goal (because so far there's less than maxeval of them, and
//   it's raw_priority != Goal::BAD_UTILITY), it iterates through the Agent_List m_agents
//   and calls Add_New_Match_For_Goal_And_Agent to try and add a 3-tuple <goal,agent,matching value>,
//   for each agent that qualifies, to the plan
//
///////////////////////////////////////////////////////////////////////////////////////////////
void Scheduler::Add_New_Matches_For_Goal
(
    const Goal_ptr & goal_ptr,
    const bool       update_match_value
)
{
	GOAL_TYPE   type             = goal_ptr->Get_Goal_Type();
	SQUAD_CLASS goal_squad_class = g_theGoalDB->Get(type)->GetSquadClass();
	bool hasInField = g_theGoalDB->Get(type)->GetInField();

	for
	(
	    Agent_List::iterator agent_iter  = m_agents.begin();
	                         agent_iter != m_agents.end();
	                       ++agent_iter
	)
	{
		Agent* agent = (*agent_iter);
		if((goal_squad_class & agent->Get_Squad_Class()) != goal_squad_class)
			continue;

		if(!agent->Get_Army()->TestOrderAny(g_theGoalDB->Get(type)->GetExecute())
		&& !agent->Get_Army()->TestCargoOrderAny(g_theGoalDB->Get(type)->GetExecute()))
			continue;

		if(hasInField && g_theWorld->HasCity(agent->Get_Army()->RetPos()))
			continue;

		if
		  (
		       g_theGoalDB->Get(type)->GetOnlyFortifiable()
		   && !agent->Get_Army()->CanEntrench()
		   && !(agent->Get_Army()->HasCargo() && agent->Get_Army()->CargoCanEntrench())
		  )
			continue;

		goal_ptr->Add_Match(agent, update_match_value, false, "Add_New_Matches_For_Goal");
	}
}

//////////////////////////////////////////////////////////////////////////////////////////////
//
//   Add_New_Matches_For_Agent
//
//   called by Process_Agent_Changes
//
//////////////////////////////////////////////////////////////////////////////////////////////
void Scheduler::Add_New_Matches_For_Agent
(
    const Agent_ptr & agent,
    const Goal_ptr & exemptGoal
)
{
	SQUAD_CLASS squad_class = agent->Get_Squad_Class();

	for(sint32 i = 0; i < g_theGoalDB->NumRecords(); i++)
	{
		Sorted_Goal_List & goal_list = m_goals_of_type[i];

		SQUAD_CLASS goal_squad_class =
				  g_theGoalDB->Get(i)->GetSquadClass();

		if((goal_squad_class & squad_class) != goal_squad_class)
			continue;

		if(g_theGoalDB->Get(i)->GetInField() && g_theWorld->HasCity(agent->Get_Army()->RetPos()))
			continue;

		if
		  (
		       g_theGoalDB->Get(i)->GetOnlyFortifiable()
		   && !agent->Get_Army()->CanEntrench()
		   && !(agent->Get_Army()->HasCargo() && agent->Get_Army()->CargoCanEntrench())
		  )
			continue;

		for
		(
		    Sorted_Goal_Iter goal_iter  = goal_list.begin();
		                     goal_iter != goal_list.end();
		                   ++goal_iter
		){
			if(goal_iter->second->Get_Matches_Num() == 0 && goal_iter->second != exemptGoal)
				continue;

			if(goal_iter->second->IsInvalid())
				continue;

			goal_iter->second->Add_Match(agent, true, false, "Add_New_Matches_For_Agent");
		}
	}
}

void Scheduler::Remove_Matches_For_Goal
(
    const Goal_ptr & goal_ptr
)
{
	goal_ptr->Remove_Matches();
}

void Scheduler::Remove_Matches_For_Agent(const Agent_ptr & agent)
{
	for(sint32 i = 0; i < g_theGoalDB->NumRecords(); i++)
	{
		Sorted_Goal_List & goal_list = m_goals_of_type[i];

		for
		(
		    Sorted_Goal_Iter goal_iter  = goal_list.begin();
		                     goal_iter != goal_list.end();
		                   ++goal_iter
		){
			goal_iter->second->Remove_Match(agent);
		}
	}
}

void Scheduler::Remove_Invalid_Matches_For_Agent
(
    const Agent_ptr & agent
)
{
	for(sint32 i = 0; i < g_theGoalDB->NumRecords(); i++)
	{
		// For retraet goals, once we are in a city, no more retreat is necessary
		if(g_theGoalDB->Get(i)->GetInField() && g_theWorld->HasCity(agent->Get_Army()->RetPos()))
		{
			Sorted_Goal_List & goal_list = m_goals_of_type[i];

			for
			(
			    Sorted_Goal_Iter goal_iter  = goal_list.begin();
			                     goal_iter != goal_list.end();
			                   ++goal_iter
			){
				goal_iter->second->Remove_Match(agent);
			}
		}
	}
}

void Scheduler::Rollback_Matches_For_Goal
(
    const Goal_ptr & goal
)
{
#if defined(_DEBUG) || defined(USE_LOGGING)
	const int log = k_DBG_SCHEDULER;
	GOAL_TYPE goalType = goal->Get_Goal_Type();
	AI_DPRINTF(log, m_playerId, goalType, -1, ("ROLLBACK_MATCHES_FOR_GOAL\n"));
	AI_DPRINTF(log, m_playerId, goalType, -1, ("\t"));
	goal->Log_Debug_Info(log);
	AI_DPRINTF(log, m_playerId, goalType, -1, ("\n"));
#endif

	Squad_Strength needed_strength =
		goal->Get_Strength_Needed();

#if defined(_DEBUG) || defined(USE_LOGGING)
	AI_DPRINTF(log, m_playerId, goalType, -1,
		("\t\tMissing attack = %3.0f\n",needed_strength.Get_Attack()));
	AI_DPRINTF(log, m_playerId, goalType, -1,
		("\t\tMissing transport = %d\n",needed_strength.Get_Transport()));
	AI_DPRINTF(log, m_playerId, goalType, -1,
		("\t\tMissing defense = %3.0f\n",needed_strength.Get_Defense()));
#endif

	m_neededAgentStrength.Set_To_The_Maximum(needed_strength);

#if defined(_DEBUG) || defined(USE_LOGGING)
	AI_DPRINTF(log,  m_playerId, goalType, -1, ("\t%d agents to roll back for Goal %x, %s.\n", goal->Get_Agent_Count(), goal, g_theGoalDB->Get(goalType)->GetNameText()));
#endif

	goal->Rollback_All_Agents();
}

bool Scheduler::Add_Transport_Matches_For_Goal
(
    const Goal_ptr & goal_ptr
)
{
	Assert(goal_ptr->Needs_Transporter());

	bool match_added = false;

	// Separate from match_added (which only means "something NEW this
	// call", the correct signal for whether to retry this goal right
	// away) - this tracks whether the scan found ANY qualifying
	// transporter for this goal at all, new or already matched from an
	// earlier call. m_out_of_transports is a scheduler-wide, once-per-
	// pass latch (reset once in Match_Resources) that makes every LATER
	// goal this pass skip its own search entirely once set - setting it
	// just because THIS goal had nothing new to add (even though it may
	// already have everything it needs) starved every other goal still
	// needing a transporter the rest of this pass. Confirmed via git
	// bisect + playtest: "transport is just not totally broken" after
	// match_added stopped being true for an already-satisfied goal.
	bool any_candidate_found = false;

	AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, -1, -1, ("\t\tNow %d matches, add transport matches.\n", goal_ptr->Get_Matches_Num()));

	for
	(
	    Agent_List::iterator agent_iter  = m_agents.begin();
	                         agent_iter != m_agents.end();
	                       ++agent_iter
	)
	{
		Agent* agent = (*agent_iter);

		// This loop walks Scheduler::m_agents - the scheduler-wide pool,
		// not this goal's own (already Remove_Dead_Agents()-cleaned)
		// m_agents/m_matches - looking for transport candidates. An
		// agent here can die between one GEV_ProcessGoal dispatch and
		// the next (progressive execution) the same way any other
		// candidate scan can; Scheduler::Process_Agent_Changes() only
		// sweeps this list once per outer cycle, not every dispatch.
		// Observed as a SIGSEGV (ArmyData::CanMoveIntoThisTransport,
		// via Can_Transport_Any_Width_Need dereferencing
		// agent->Get_Army() for a just-deleted army, army 0xd00000b7)
		// turn 69.
		if(agent->Get_Is_Dead())
		{
			continue;
		}

		if ( (k_Goal_SquadClass_CanTransport_Bit & agent->Get_Squad_Class()) !=
			  k_Goal_SquadClass_CanTransport_Bit )
			  continue;

		if(goal_ptr->Cannot_Be_Used(agent)) // Failed transporters
		{
			continue;
		}

		// Can Transport
		if(!goal_ptr->Can_Transport_Any_Width_Need(agent))
			continue;

		// Reached here means agent genuinely qualifies as a transporter
		// for this goal - whether it ends up being a brand new match or
		// one already found by an earlier call, the scheduler-wide pool
		// is not empty for this goal's purposes. See any_candidate_found's
		// own declaration above for why this needs tracking separately
		// from match_added.
		any_candidate_found = true;

		// Has_Agent_And_Set_Needs_Cargo() only reports whether this agent
		// is ALREADY a known match from an earlier call - it says nothing
		// about progress this call. OR-ing it into match_added (this
		// function's actual success signal, read by Dispatch_Goal_Result's
		// GOAL_NEEDS_TRANSPORT case to decide whether to retry the whole
		// goal again) meant that once any transporter was ever matched,
		// every later call kept reporting "success" just by re-finding
		// that same old match, even with nothing new added - confirmed
		// via a hard hang (goal retried hundreds of thousands of times,
		// live gdb + k_DBG_ASTAR trace showing the identical 3 already-
		// committed transporters re-logged every single retry) where the
		// goal could never reach m_out_of_transports and genuinely fail,
		// because it never stopped looking like it was succeeding. Only
		// a real, new Add_Transport_Match() below should count as
		// progress; an already-known match just needs skipping.
		if(goal_ptr->Has_Agent_And_Set_Needs_Cargo(agent))
		{
			continue;
		}

		sint32 transports = 0;
		sint32 max        = 0;
		sint32 empty      = 0;

		// A ship already committed to this same goal, still with spare
		// cargo capacity, is heading to the exact same destination as
		// whatever's being ferried for it already - safe to top off with
		// another passenger instead of leaving that capacity unused and
		// making the next waiting agent hunt for its own, separately
		// scarce, fully-empty ship. A ship committed to a DIFFERENT goal
		// is excluded as before (via Has_Any_Goal() below) - it really
		// could go somewhere else, so it's not safe to assume here.
		bool const alreadyOursWithRoom = agent->Get_Goal() == goal_ptr;

		if(!agent->Has_Any_Goal() || alreadyOursWithRoom)
		{
			agent->Get_Army()->GetCargo(transports, max, empty);
		}

		if(empty > 0
		&& (max == empty || alreadyOursWithRoom) // fully empty for a new ship; already ours needs only spare room
		&& goal_ptr->CanReachTargetContinent(agent)
		&& goal_ptr->Add_Transport_Match(agent)
		){
			match_added = true;
		}
	}

	// Add_Transport_Match/Add_Match just push_back'd onto the end of
	// m_matches, unsorted - but Commit_Transport_Agents() (and
	// Commit_Agents()) walk m_matches from the front and break on the
	// first BAD_UTILITY/Cannot_Be_Used entry, which assumes the list is
	// still sorted. Without re-sorting here, a newly-matched transporter
	// sitting past an earlier BAD_UTILITY candidate (routine for a goal
	// whose initial Add_New_Matches_For_Goal seeding pulled in most of
	// the scheduler's whole agent pool) would never be reached, so it
	// never actually gets committed despite being "matched" - leaving it
	// free for the next unrelated goal to match it too, instead of using it.
	goal_ptr->Sort_Matches_If_Necessary();

#if defined(_DEBUG) || defined(USE_LOGGING)
	if(match_added)
	{
		AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, -1, -1, ("\t\tNow %d matches. Transport matches were added.\n", goal_ptr->Get_Matches_Num()));
	}
	else
	{
		AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, -1, -1, ("\t\tNow %d matches. No transport matches were added.\n", goal_ptr->Get_Matches_Num()));
	}

	AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_playerId, -1, -1, ("\t\tRecomputing matches for transport\n"));
#endif

	goal_ptr->Compute_Matching_Value(false);

	// The caller only ever calls this while m_out_of_transports is still
	// false (its own guard), so it's never anything but false on entry
	// here - only ever needs setting, never clearing.
	if(!any_candidate_found)
	{
		m_out_of_transports = true;
	}

	return match_added;
}

Scheduler::Goal_List::iterator Scheduler::Reprioritize_Goal(Goal_List::iterator &goal_iter)
{
	Goal_List::iterator goal_ptr_iter = goal_iter, return_iter;
	Utility matchValue = static_cast<Goal_ptr>(*goal_ptr_iter)->Get_Matching_Value();

	++goal_ptr_iter;
	return_iter = goal_ptr_iter;

	Goal_List tmp_list;
	tmp_list.splice(tmp_list.begin(), m_goals, goal_iter);

	while(goal_ptr_iter != m_goals.end())
	{
		Utility tmpValue = static_cast<Goal_ptr>(*goal_ptr_iter)->Get_Matching_Value();
		if(matchValue >= tmpValue)
		{
			m_goals.splice(goal_ptr_iter, tmp_list);
			break;
		}
		else
		{
			++goal_ptr_iter;
			if (goal_ptr_iter == m_goals.end())
			{
				m_goals.splice(goal_ptr_iter, tmp_list);
				break;
			}
		}
	}

	return return_iter;
}

GOAL_TYPE Scheduler::GetMaxEvalExec(const StrategyRecord::GoalElement *goal_element_ptr, sint16 & max_eval, sint16 & max_exec)
{
	GOAL_TYPE goal_type = goal_element_ptr->GetGoalIndex();
	Assert(goal_type >= 0);
	Assert(goal_type < g_theGoalDB->NumRecords());

	double tmp_eval = goal_element_ptr->GetMaxEval();
	double tmp_exec = goal_element_ptr->GetMaxExec();

	if (goal_element_ptr->GetEvalPerCity() ||
		goal_element_ptr->GetPerCity())
		tmp_eval *= g_player[m_playerId]->GetNumCities();

	if (goal_element_ptr->GetExecPerCity() ||
		goal_element_ptr->GetPerCity())
		tmp_exec *= g_player[m_playerId]->GetNumCities();

	max_eval = (sint16) floor(tmp_eval);
	max_exec = (sint16) floor(tmp_exec);

	return goal_type;
}

bool Scheduler::HasAgentToExecute(const GOAL_TYPE & type) const
{
	const OrderRecord *order = g_theGoalDB->Get(type)->GetExecute();

	for
	(
	    Agent_List::const_iterator agent_iter  = m_agents.begin();
	                               agent_iter != m_agents.end();
	                             ++agent_iter
	)
	{
		Agent* agent = (*agent_iter);

		if(agent->Get_Is_Dead()) // We haven't removed those, yet.
			continue;

		if(agent->Get_Army()->TestOrderAny(order) || agent->Get_Army()->TestCargoOrderAny(order))
		{
			return true;
		}
	}

	return false;
}

void Scheduler::DisbandObsoleteArmies(const sint16 max_count)
{
	sint32 count = 0;

	Agent_List::iterator agent_ptr_iter = m_agents.begin();
	while (agent_ptr_iter != m_agents.end() && count < max_count)
	{
		if ((*agent_ptr_iter)->DisbandObsoleteArmies() > 0)
			count++;
		agent_ptr_iter++;
	}
}

Squad_Strength Scheduler::GetMostNeededStrength() const
{
	return m_neededAgentStrength;
}

void Scheduler::SetArmyDetachState(const Army & army, const bool detach)
{
	Agent_List::iterator agent_ptr_iter = m_agents.begin();
	bool found = false;
	while(agent_ptr_iter != m_agents.end() && !found)
	{
		Agent_ptr ctp_agent = (*agent_ptr_iter);
		if(ctp_agent->Get_Army().m_id == army.m_id)
		{
			ctp_agent->Set_Detached(detach);
			found = true;
			break;
		}

		agent_ptr_iter++;
	}
}

bool Scheduler::GetArmyDetachState(const Army & army) const
{
	Agent_List::const_iterator agent_ptr_iter = m_agents.begin();

	while(agent_ptr_iter != m_agents.end())
	{
		const Agent_ptr ctp_agent = (*agent_ptr_iter);
		if (ctp_agent->Get_Army().m_id == army.m_id)
		{
			return ctp_agent->Get_Detached();
		}

		agent_ptr_iter++;
	}
	return false;
}

void Scheduler::SetContactCache(sint32 player)
{
	m_contactCachedPlayer = player;

	if (player < 0) return;

	m_contactCache        = 0;

	for(sint32 i = 0; i < k_MAX_PLAYERS; ++i)
	{
		if(i==player) continue;

		if(g_player[player]->HasContactWith(i))
		{
			m_contactCache |= (1<<i);
		}
	}
}

bool Scheduler::CachedHasContactWithExceptSelf(sint32 player1, sint32 player2)
{
	if (player1 == m_contactCachedPlayer)
	{

#ifdef _DEBUG

	//	int test1 = g_player[player1]->HasContactWith(player2) && (player1!=player2);
	//	int test2 = ((m_contactCache>>player2) & 1) != 0;
	//	Assert(test1==test2);
#endif

		return ((m_contactCache>>player2)&1) != 0;
	}

	if (g_player[player1] == NULL)
		return false;

	if (player1==player2) return false;
	return g_player[player1]->HasContactWith(player2);
}

void Scheduler::SetIsNeutralRegardCache(sint32 player)
{
	m_neutralRegardCachedPlayer = player;

	if (player < 0) return;

	m_neutralRegardCache        = 0;

	Diplomat & diplomat = Diplomat::GetDiplomat(player);

	for(sint32 i = 0; i < AgreementMatrix::s_agreements.GetMaxPlayers(); ++i)
	{
		if(diplomat.TestEffectiveRegard(i, NEUTRAL_REGARD))
		{
			m_neutralRegardCache |= (1<<i);
		}
	}
}

bool Scheduler::CachedIsNeutralRegard(sint32 player, sint32 opponent)
{
	if (player == m_neutralRegardCachedPlayer)
	{

#ifdef _DEBUG

	//	Diplomat & diplomat = Diplomat::GetDiplomat(player);
	//	int test1 = diplomat.TestEffectiveRegard(opponent, NEUTRAL_REGARD);
	//	int test2 = ((m_neutralRegardCache>>opponent) & 1) != 0;
	//	Assert(test1==test2);
#endif
		return ((m_neutralRegardCache>>opponent)&1) != 0;
	}

	Diplomat & diplomat = Diplomat::GetDiplomat(player);
	return diplomat.TestEffectiveRegard(opponent, NEUTRAL_REGARD);
}

void Scheduler::SetIsAllyRegardCache(sint32 player)
{
	m_allyRegardCachedPlayer = player;

	if (player < 0) return;

	m_allyRegardCache        = 0;

	Diplomat & diplomat = Diplomat::GetDiplomat(player);

	for(sint32 i = 0; i < AgreementMatrix::s_agreements.GetMaxPlayers(); ++i)
	{
		if(diplomat.TestAlliedRegard(i))
		{
			m_allyRegardCache |= (1<<i);
		}
	}
}

bool Scheduler::CachedIsAllyRegard(sint32 player, sint32 ally)
{
	if (player == m_allyRegardCachedPlayer)
	{

#ifdef _DEBUG

	//	Diplomat & diplomat = Diplomat::GetDiplomat(player);
	//	int test1 = diplomat.TestAlliedRegard(ally);
	//	int test2 = ((m_allyRegardCache>>ally) & 1) != 0;
	//	Assert(test1==test2);
#endif
		return ((m_allyRegardCache>>ally)&1) != 0;
	}

	Diplomat & diplomat = Diplomat::GetDiplomat(player);
	return diplomat.TestAlliedRegard(ally);
}

void Scheduler::Recompute_Goal_Strength()
{
	for
	(
	    Goal_List::iterator goal_iter  = m_goals.begin();
	                        goal_iter != m_goals.end();
	                      ++goal_iter
	)
	{
		Goal_ptr theGoal = static_cast<Goal_ptr>(*goal_iter);

		theGoal->Recompute_Current_Attacking_Strength();
	}
}

void Scheduler::Compute_Agent_Strength()
{
	for
	(
	    Agent_List::iterator agent_iter  = m_agents.begin();
	                         agent_iter != m_agents.end();
	                       ++agent_iter
	)
	{
		(*agent_iter)->Compute_Squad_Strength();
	}
}

void Scheduler::Rollback_Emptied_Transporters()
{
	for
	(
	    Goal_List::iterator goal_iter  = m_goals.begin();
	                        goal_iter != m_goals.end();
	                      ++goal_iter
	)
	{
		(*goal_iter)->Rollback_Emptied_Transporters();
	}
}

void Scheduler::Sort_Goal_Matches_If_Necessary()
{
	for
	(
	    Goal_List::iterator goal_iter  = m_goals.begin();
	                        goal_iter != m_goals.end();
	                      ++goal_iter
	)
	{
		(*goal_iter)->Sort_Matches_If_Necessary();
	}
}

void Scheduler::ResetTransport()
{
	for
	(
	    Goal_List::iterator goal_iter  = m_goals.begin();
	                        goal_iter != m_goals.end();
	                      ++goal_iter
	)
	{
		(*goal_iter)->ResetNeededTransport();
	}
}

void Scheduler::Assign_Garrison()
{
	sint32 garrisonIndex = -1;
	sint32 forceGarrison = -1;
	sint32 forceDefense = -1;
	for(sint32 i = 0; i < g_theGoalDB->NumRecords(); ++i)
	{
		const GoalRecord* rec = g_theGoalDB->Get(i);

		if(!rec->GetSquadClassCanDefend())
			continue;

		if(!rec->GetTargetOwnerSelf())
			continue;

		if(!rec->GetTargetTypeCity())
			continue;

		if(rec->GetForceMatchDefensive())
		{
			forceDefense = i;
		}
		else if(rec->GetForceMatchGarrison())
		{
			forceGarrison = i;
		}

		if(rec->GetIsGarrison())
		{
			garrisonIndex = i;
			break;
		}
	}

	Assert(garrisonIndex >= 0 || forceGarrison >= 0 || forceDefense >= 0);

	if(garrisonIndex == -1 && forceGarrison >= 0)
	{
		garrisonIndex = forceGarrison;
	}

	if(garrisonIndex == -1 && forceDefense >= 0)
	{
		garrisonIndex = forceDefense;
	}

	// It simply should find a matching goal
	// Of course, you can remove this from goals.txt, but that should also screw up a few other things.
	if(garrisonIndex == -1)
	{
		Assert(garrisonIndex != -1);
		return;
	}

	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1,("//\n"));
	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1,("// Find armies for garrison\n"));
	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1,("//\n"));

	for
	(
	    Agent_List::iterator agent_iter  = m_agents.begin();
	                         agent_iter != m_agents.end();
	                       ++agent_iter
	)
	{
		Agent_ptr agent = (*agent_iter);

		agent->SetIsNeededForGarrison(false);
	}

#if defined(_DEBUG) || defined(USE_LOGGING)
	sint32 count = 0;
#endif
	Goal* generic_goal_ptr = m_generic_goals[garrisonIndex];

	for
	(
	    Sorted_Goal_List::const_iterator
	        sorted_goal_iter  = m_goals_of_type[garrisonIndex].begin();
	        sorted_goal_iter != m_goals_of_type[garrisonIndex].end();
	      ++sorted_goal_iter
	)
	{
		Goal* goal_ptr = sorted_goal_iter->second;

#if defined(_DEBUG) || defined(USE_LOGGING)
		// Guards against a dead *army* target, but a city-targeting goal
		// (e.g. GOAL_BOMBARD/GOAL_PILLAGE) has m_target_army.m_id == 0 and
		// so passed this check unconditionally even with its city already
		// destroyed - Get_Target_Pos() then hit its own Assert(pos.IsValid())
		// once the city died. Add the equivalent check for the city target.
		bool const hasValidTarget =
		        (goal_ptr->Get_Target_Army().m_id == 0 || goal_ptr->Get_Target_Army().IsValid()) &&
		        (goal_ptr->Get_Target_City().m_id == 0 || goal_ptr->Get_Target_City().IsValid());
		MapPoint pos = hasValidTarget ? goal_ptr->Get_Target_Pos() : MapPoint(-1, -1);
		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_ptr->Get_Goal_Type(), -1, ("\n"));
		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_ptr->Get_Goal_Type(), -1, ("\n"));
		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, goal_ptr->Get_Goal_Type(), -1,
			("[%d] Starting to match garrison resources with %s: %x (x=%d,y=%d), match %d, %s\n",
				count, g_theGoalDB->Get(goal_ptr->Get_Goal_Type())->GetNameText(), goal_ptr, pos.x, pos.y, goal_ptr->Get_Matching_Value(), Goal::GetTargetName(pos)));
		count++;
#endif
		if (goal_ptr->Get_Matches_Num() > 0)
		{
			goal_ptr->Compute_Matching_Value(true, true);
		}
		else if (generic_goal_ptr->Get_Matches_Num() > 0)
		{
			goal_ptr->Compute_Matching_With_Generic_Matches(generic_goal_ptr, true);
		}
	}
}

#if defined(_DEBUG) || defined(USE_LOGGING)
void Scheduler::PrintAllGoals() const
{
	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1, ("\n"));
	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1,
	                           ("Number of goals in goal database: %d\n", g_theGoalDB->NumRecords()));
	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1,
	                           ("Current goals for player %d: %d\n", m_playerId, m_goals.size()));
	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1, ("\n"));

	Sorted_Goal_Iter sorted_goal_iter;
	for(size_t    goal_type = 0;
	              goal_type < m_goals_of_type.size();
	              goal_type++
	   )
	{
		AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1,
		                           ("%s: %zu\n", g_theGoalDB->GetNameStr(goal_type), m_goals_of_type[goal_type].size()));
	}

	AI_DPRINTF(k_DBG_SCHEDULER, m_playerId, -1, -1, ("\n"));
}
#endif
