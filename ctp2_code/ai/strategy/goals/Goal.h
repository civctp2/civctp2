//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ header file
// Description  : the Goal motherclass header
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
// - Removed MSVC specific code
// - Set the SUB_TASK_TYPE global - Calvitix
// - Added an SUB_TASK_TYPE attribute (used for armytext display) - Calvitix
// - Added methods to Ungroup armies - Calvitix
// - Changes the const attribute for Compute_Matching_Value (Raw_Priority will
//   be changed on wounded case) - Calvitix
// - Fixed Goal subtask handling. (26-Jan-2008 Martin Gühmann)
// - Use more than one transporter if the goal needs more than one. (8-Feb-2008 Martin Gühmann)
// - Redesigned AI, so that the matching algorithm is now a greedy algorithm. (13-Aug-2008 Martin Gühmann)
// - Now the goals are used for the matching process, the goal match value
//   is the avarage match value of the matches needed for the goal.
// - Merged in CTPGoal, removed virtual functions, for design and speed
//   improvement. (28-Jan-2009 Martin Gühmann)
//
//----------------------------------------------------------------------------

#ifndef __GOAL_H__
#define __GOAL_H__

#include <functional>
#include <list>
#include <string>

class Goal;

#include "scheduler_types.h"
#include "Plan.h"
#include "squad_Strength.h"
#include "MapPoint.h"
#include "Army.h"
#include "Unit.h"

class Agent;

//Now the enum is global and can be accessed by other objects
enum SUB_TASK_TYPE : uint8
{
    SUB_TASK_GOAL,
    SUB_TASK_RALLY,
    SUB_TASK_TRANSPORT_TO_BOARD,
    SUB_TASK_TRANSPORT_TO_GOAL,
    SUB_TASK_CARGO_TO_BOARD,
    SUB_TASK_AIRLIFT,
    SUB_TASK_UNGROUP
};

class Goal
{
public:

//    enum REMOVAL_TIME
//    {
//        REMOVE_WHEN_COMPLETE,
//        DONT_REMOVE,
//    };

    const static Utility BAD_UTILITY;
    const static Utility MAX_UTILITY;

    Goal();
    Goal(const Goal & goal);
    ~Goal();

    Goal & operator = (const Goal & goal);
    bool operator ==  (const Goal & rval) const;
    bool operator <   (const Goal & goal) const { return (m_raw_priority < goal.m_raw_priority); };

    GOAL_TYPE Get_Goal_Type() const { return m_goal_type; };

    void Set_Player_Index(const PLAYER_INDEX & playerId) { m_playerId = playerId; };

    PLAYER_INDEX Get_Player_Index() const { return m_playerId; };

    bool Is_Satisfied() const;

    bool Is_Goal_Undercommitted() const { return (!Is_Satisfied() && m_agents.size() > 0); };

    size_t Get_Agent_Count() const { return m_agents.size(); };
    size_t Get_Agent_Count_All() const { return m_agents.size() + GetSubGoalCount(); };
    const Agent_List & Get_Agents() const { return m_agents; };

    bool Is_Single_Agent() const { return m_agents.size() == 1; };

    void Commit_Agent(const Agent_ptr & agent);

    void Rollback_Agent(Agent_ptr agent_ptr);
    void Rollback_Emptied_Transporters();
    void Remove_Dead_Agents();

    bool Is_Execute_Incrementally() const;

    void Compute_Needed_Troop_Flow();

    Utility Compute_Agent_Matching_Value(const Agent_ptr agent_ptr) const;

    Utility Get_Initial_Priority() const;
    Utility Compute_Raw_Priority();

    Utility Get_Raw_Priority() const { return m_raw_priority; };

    GOAL_RESULT Execute_Task();

    bool IsInvalid() const;

    bool IsTimeToRemove() const;

    bool Can_Be_Executed() const;

    void Set_Can_Be_Executed(const bool & can_be_executed);

    void Set_Type(const GOAL_TYPE & type);

    void Set_Raw_Priority(const Utility & priority);

    bool Get_Is_Appropriate() const;

    bool Satisfied_By(const Squad_Strength & army_strength) const;

    bool Needs_Transporter() const;

    const Squad_Strength Get_Strength_Needed() const;

    Utility Compute_Matching_With_Generic_Matches(Goal_ptr generic_goal, const bool markGarrison = false) { return Compute_Matching_Value(generic_goal->m_matches, true, markGarrison); };
    Utility Compute_Matching_Value(Plan_List & matches, const bool update = true, const bool markGarrison = false);
    Utility Compute_Matching_Value(const bool update = true, const bool markGarrison = false) { return Compute_Matching_Value(m_matches, update, markGarrison); };
    Utility Recompute_Matching_Value(Plan_List & matches, const bool update = true);
    Utility Recompute_Matching_Value(const bool update = true) { return Recompute_Matching_Value(m_matches, update); };
    Utility Get_Matching_Value() const;
    void    Set_Matching_Value(Utility combinedUtility);
    Utility Mark_For_Garrison(Plan_List & matches);
    // Dumps projected/needed/current-attacking strength plus the target's
    // own pos/enemy-grid/allied-grid strength - factored out of
    // Mark_For_Garrison so the same breakdown can be logged from any other
    // call site (e.g. right where Needs_Transporter() is actually checked)
    // instead of only at Mark_For_Garrison's own projected_strength walk,
    // which skips every Get_Needs_Cargo() match and so never reflects
    // transport capacity/need at all.
    void Log_Strength_Debug_Info(const Squad_Strength & projected_strength) const;
    const char* GetTargetName() const { return GetTargetName(Get_Target_Pos()); }
    static const char* GetTargetName(const MapPoint & pos);

    bool Add_Match(const Agent_ptr & agent, const bool update_match_value = true, const bool needsCargo = false, const char * caller = "unknown");
    bool Add_Transport_Match(const Agent_ptr & agent) { return Add_Match(agent, true, true, "Add_Transport_Match"); };

    bool CanGoalBeReevaluated() const;
    bool Commited_Agents_Need_Orders() const;
    void Rollback_All_Agents();
    void Commit_Agents();
    void Commit_Transport_Agents();
    void Remove_Matches();
    void Remove_Match(const Agent_ptr & agent);
    bool Has_Agent_And_Set_Needs_Cargo(Agent* agent);
    bool Can_Transport_Any_Width_Need(Agent* agent);
    bool Needs_Cargo(Agent* agent);
    bool Cannot_Be_Used(Agent* agent);
    void Set_Cannot_Be_Used(Agent* agent, bool cannotBeUsed);
    void Reset_Unusable_Matches();
    size_t Get_Matches_Num() const { return m_matches.size(); }
    void Set_Needs_Transporter(const bool needs_transporter);
    void Set_Needs_Transporter(Agent_ptr agent_ptr);
    sint16 Get_Transporters_Num() const { return m_current_attacking_strength.Get_Transport(); }
    Squad_Strength GetCurrentAttackStrenght() const { return m_current_attacking_strength; }

    void Recompute_Current_Attacking_Strength();

    void Sort_Matches_If_Necessary();
    void Set_Target_Pos(const MapPoint & pos);

    void Set_Target_Army(const Army & army);

    void Set_Target_City(const Unit & city);

    const MapPoint & Get_Target_Pos() const;
    const MapPoint Get_Target_Pos(const Army & army) const;

    const Army & Get_Target_Army() const;

    const SUB_TASK_TYPE & Get_Sub_Task() const;

    void Set_Sub_Task(const SUB_TASK_TYPE & sub_task);

    // True when at least one non-dead committed agent still has
    // Get_Can_Be_Executed() set - i.e. there is genuinely still
    // something this goal could move or group this pass, as opposed to
    // merely still being mid-rally (Get_Sub_Task() == SUB_TASK_RALLY)
    // with nobody actually able to act (e.g. every committed agent
    // garrison-needed). Set_Can_Be_Executed(false) is only ever cleared
    // again by Scheduler::Reset_Agent_Execution, once per outer
    // GEV_ProcessMatches cycle - so within one cycle's chain, the set of
    // agents this can see true for only shrinks, never grows, which is
    // what makes retrying a still-rallying goal without advancing the
    // scheduler's own iterator safe to terminate.
    bool Has_Executable_Agent() const;

    // True once RallyTroops() has made at least one genuine attempt
    // for the goal's *current* set of committed agents (GetRallyAgent()
    // found someone to work with - not just "the function was called").
    // Reset to false by Rollback_All_Agents(), so a full wipe-and-
    // recommit always starts this honestly at false again. Replaces the
    // old per-agent Num() > 1 || HasCargo() test (Compute_Matching_Value's
    // BAD_UTILITY exemption, Commited_Agents_Need_Orders) - that tested a
    // static property of the army that can already be true the moment
    // it's first committed, with no connection to whether *this* goal's
    // own rallying ever did anything.
    bool Get_Rally_Attempted() const { return m_rally_attempted; }

    // True when at least one non-dead committed agent (other than the
    // current rally anchor, GetRallyAgent() - its own job is to wait or
    // go straight to the goal, never to move toward the rally point
    // itself, so it's excluded the same way RallyTroops' own loop
    // excludes it) is not yet at its own Agent::Get_Target_Pos() and
    // still has movement points left - i.e. there is genuinely still
    // something this goal could move this pass. Get_Target_Pos() is
    // per-agent (set by PerformOrderHere/WaitHere/etc. to the real,
    // reachable endpoint of whatever order was last given - not a
    // single goal-level rally point, since the rally point itself can
    // shift mid-pass as overflow agents split off toward their own new
    // target) rather than Get_Can_Be_Executed() - that flag only means
    // "already given a decision this pass", which doesn't reset at
    // sub-task boundaries and isn't meant to answer this question (see
    // scheduler_process_cycles_replacement_idea memory).
    bool Has_Agent_Still_Rallying() const;

    // Same idea as Has_Agent_Still_Rallying(), for the transport/cargo
    // rendezvous - true when at least one non-dead committed agent with
    // a non-empty army is not yet at its own Agent::Get_Target_Pos() and
    // still has movement points left. Unlike rallying there's no anchor
    // to exclude: both the transport and its cargo are genuine
    // participants converging on their own target. Per-agent
    // Get_Target_Pos() rather than a single goal-level rendezvous point
    // also correctly handles a cargo unit that can't yet occupy a water
    // rendezvous tile until the transport is actually there - its
    // Get_Target_Pos() tracks the real reachable endpoint of its last
    // order (e.g. the coast), not the final boarding tile, so it reads
    // as "arrived" once it's as close as it can currently get, instead
    // of looping forever waiting for an unreachable exact match. The
    // Num() == 0 check covers a just-boarded cargo agent whose own army
    // emptied out but may not show Get_Is_Dead() yet this same instant.
    bool Has_Agent_Still_Boarding() const;

    // True once, for the one Execute_Task() call in which LoadTransporters()
    // boarded the last unit onto a transport that is now completely full.
    // Reset to false at the top of every Execute_Task() call, so it only
    // ever reflects what happened during the single most recent call, not
    // some earlier one. Has_Agent_Still_Boarding() alone can't drive the
    // retry this needs - it goes false the instant the transport reaches
    // its own rendezvous tile, which is exactly the moment this flag needs
    // to force one more look: the normal per-agent loop hasn't necessarily
    // had its own chance yet to dispatch the now-full transport toward the
    // goal this same pass. See transport_departure_one_turn_late memory.
    bool Get_Transport_Just_Filled() const { return m_transport_just_filled; }

    // Same idiom as Get_Transport_Just_Filled() - true once, for the one
    // Execute_Task() call in which RallyTroops() gave a non-anchor agent
    // a fresh move order straight into the rally point. Reset to false
    // at the top of every Execute_Task() call. Has_Agent_Still_Rallying()
    // alone can't drive the retry this needs - it goes false the moment
    // this agent is given a successful order (Get_Can_Be_Executed()
    // cleared), even though the order hasn't actually executed yet; by
    // the time it does (moments later, same turn), nothing is watching
    // this goal any more. Forcing one more retry lets GroupTroops() (at
    // RallyTroops()'s own top) see the now-arrived agent and merge it
    // with whoever else is waiting at the rally point, same turn instead
    // of next. See rally_unnecessary_delay memory.
    bool Get_Group_Retry_Needed() const { return m_group_retry_needed; }

    const Unit & Get_Target_City() const;

    sint32 Get_Target_Value() const;

    PLAYER_INDEX Get_Target_Owner() const;

    bool Pretest_Bid(const Agent_ptr agent_ptr, const MapPoint & target_pos) const;

    bool ArmiesAtGoal() const;

    sint32 GetThreatenBonus() const;

    void Log_Debug_Info(const int & log) const;
    void Log_Debug_Info_Full(const int & log) const;

    bool CanReachTargetContinent(Agent_ptr agent_ptr) const;

    void ResetNeededTransport();

    bool IsTotallyComplete() const;
    bool IsComplete() const;
    bool IsCurrentlyUnavailable() const;
    bool IsTargetImmune() const;
    bool IsInvalidByDiplomacy() const;
    void SetSubGoal(Goal* subGoal) { Assert(this->Get_Target_Pos() == subGoal->Get_Target_Pos());  m_sub_goal = subGoal; }
    Goal* GetSubGoal() const { return m_sub_goal; }
    size_t GetSubGoalCount() const { return m_sub_goal != nullptr ? m_sub_goal->m_agents.size() : 0; }

    void SetBasics(sint8 playerId, GOAL_TYPE type, const Unit & city)    { m_playerId = playerId; m_goal_type = type; m_target_city      = city; m_target_army.m_id = 0;    m_target_pos.Set(0, 0); }
    void SetBasics(sint8 playerId, GOAL_TYPE type, const Army & army)    { m_playerId = playerId; m_goal_type = type; m_target_city.m_id = 0;    m_target_army      = army; m_target_pos.Set(0, 0); }
    void SetBasics(sint8 playerId, GOAL_TYPE type, const MapPoint & pos) { m_playerId = playerId; m_goal_type = type; m_target_city.m_id = 0;    m_target_army      = 0;    m_target_pos = pos;     }

private:

    void Rollback_Agent(Agent_List::iterator & agent_iter);

    bool FollowPathToTask(Agent_ptr first_army,
                          Agent_ptr second_army,
                          MapPoint & dest_pos,
                          Path & path);

    bool GotoTransportTaskSolution(Agent_ptr the_army, Agent_ptr the_transport, MapPoint & pos);

    bool GotoGoalTaskSolution(Agent_ptr the_army, MapPoint & goal_pos);

    bool Ok_To_Rally() const;

    bool RallyComplete() const;

    // True if agent_ptr is already at or next to its own target and
    // carries enough of the goal's strength on its own (more than 2/3 of
    // a full stack, or more than the goal's currently tracked unit count)
    // that it doesn't need to wait for the rest of the goal's agents to
    // group up with it first. Shared by Execute_Task()'s
    // hastogowithoutgrouping check and RallyTroops()'s own abort check.
    bool CanGoWithoutGrouping(const Agent_ptr & agent_ptr) const;

    MapPoint MoveToTarget(Agent_ptr rallyAgent);
    MapPoint MoveOutOfCity(Agent_ptr rallyAgent);
    MapPoint MoveTransportOutOfCity(Agent_ptr transport, Agent_ptr cargo);
    MapPoint MoveAwayFromTargetCity(Agent_ptr rallyAgent);
    Agent_ptr GetRallyAgent() const;
    MapPoint GetFreeNeighborPos(MapPoint pos) const;
    bool RallyTroops();

    // What RallyTroops() does whenever GotoGoalTaskSolution() fails for
    // one of its agents - lose that agent from this attempt (adjusting
    // strength to match) and decide whether the rally can still
    // genuinely succeed without it. Shared by both of RallyTroops()'s
    // own GotoGoalTaskSolution call sites so a failure can never again
    // be silently discarded by one of them while the other handles it
    // properly - see gototaskgoal_endless_dialog_loop/transporter-load
    // memory. Returns false if the whole rally must now fail
    // (RallyTroops() itself should return false then); true to keep
    // going (continue the per-agent loop).
    bool Handle_Rally_Agent_Move_Failure(const Agent_ptr & agent_ptr, Squad_Strength & strength);
    void GroupTroops();
    uint32 GetMovementType() const;

    bool UnGroupTroops();

    bool UnGroupComplete() const;

    bool Goal_Too_Expensive() const;

    bool TryTransport(Agent_ptr agent_ptr, const MapPoint & goal_pos);

    bool FindTransporters(const Agent_ptr & agent_ptr, std::list< std::pair<Utility, Agent_ptr> > & transporter_list);

    bool LoadTransporters(Agent_ptr agent_ptr);

    MapPoint GetClosestTransporterPos(const Agent_ptr agent_ptr) const;
    MapPoint GetClosestCargoPos      (const Agent_ptr agent_ptr) const;

    inline void Sort_Matches(Plan_List & matches);

    Squad_Strength                    m_current_needed_strength;
    Squad_Strength                    m_current_attacking_strength;
    Plan_List                         m_matches;
    Agent_List                        m_agents;
    Goal*                             m_sub_goal;
    Utility                           m_raw_priority;
    Utility                           m_combinedUtility;
    MapPoint                          m_target_pos;
    Unit                              m_target_city;
    Army                              m_target_army;
    SUB_TASK_TYPE                     m_sub_task;
    GOAL_TYPE                         m_goal_type;
    sint8                             m_playerId;
    bool                              m_needs_sorting;
    bool                              m_rally_attempted;
    bool                              m_transport_just_filled;
    bool                              m_group_retry_needed;

#if 0
public:
	void PrintSizeOfGoalClass()
	{
		DPRINTF(k_DBG_AI, ("\n"));
		DPRINTF(k_DBG_AI, ("Size of Goal class:\n"));
		DPRINTF(k_DBG_AI, ("Goal: %d\n", sizeof(Goal)));
		DPRINTF(k_DBG_AI, ("m_current_needed_strength: %d\n", sizeof(m_current_needed_strength)));
		DPRINTF(k_DBG_AI, ("m_current_attacking_strength: %d\n", sizeof(m_current_attacking_strength)));
		DPRINTF(k_DBG_AI, ("m_matches: %d\n", sizeof(m_matches)));
		DPRINTF(k_DBG_AI, ("m_agents: %d\n", sizeof(m_agents)));
		DPRINTF(k_DBG_AI, ("m_raw_priority: %d\n", sizeof(m_raw_priority)));
		DPRINTF(k_DBG_AI, ("m_combinedUtility: %d\n", sizeof(m_combinedUtility)));
		DPRINTF(k_DBG_AI, ("m_target_pos: %d\n", sizeof(m_target_pos)));
		DPRINTF(k_DBG_AI, ("m_target_city: %d\n", sizeof(m_target_city)));
		DPRINTF(k_DBG_AI, ("m_target_army: %d\n", sizeof(m_target_army)));
		DPRINTF(k_DBG_AI, ("m_sub_task: %d\n", sizeof(m_sub_task)));
		DPRINTF(k_DBG_AI, ("m_goal_type: %d\n", sizeof(m_goal_type)));
		DPRINTF(k_DBG_AI, ("m_playerId: %d\n", sizeof(m_playerId)));
		DPRINTF(k_DBG_AI, ("m_needs_sorting: %d\n", sizeof(m_needs_sorting)));
		DPRINTF(k_DBG_AI, ("\n"));
		m_current_needed_strength.PrintSizeOfSqudStrengthClass();
	}
#endif
};

namespace std {
template<>
struct greater<Goal_ptr> : binary_function<Goal_ptr, Goal_ptr, bool>
{
	bool operator()(const Goal_ptr _X, const Goal_ptr _Y) const
	{
		return _X->Get_Matching_Value() > _Y->Get_Matching_Value();
	}
};
}

#endif
