//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ header
// Description  : Scheduler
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
// _MSC_VER
// - Compiler version (for the Microsoft C++ compiler only)
//
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - Marked MS version specific code.
// - Redesigned AI, so that the matching algorithm is now a greedy algorithm. (13-Aug-2008 Martin Gühmann)
// - Now the goals are used for the matching process, the goal match value
//   is the avarage match value of the matches needed for the goal.
// - Simplified the design the number of committed agents and number of
//   agents are now calculated inside the Match_Resources method. (21-Aug-2008 Martin Gühmann)
// - Fixed unit garrison assignment. (23-Jan-2009 Martin Gühmann)
//
//----------------------------------------------------------------------------

#ifndef __SCHEDULER_H__
#define __SCHEDULER_H__

#include "scheduler_types.h"

#include "squad_Strength.h"
#include "StrategyRecord.h"

#include <vector>
#include <utility>
#include <deque>

#include "c3debugstl.h"

#include "civarchive.h"
#include "Goal.h"               // Needed here to instantiate std::greater<Goal_ptr> correctly

class GoalRecord;
class Scheduler;
class Army;

class Scheduler
{

public:

#ifdef _DEBUG

	typedef std::vector<sint16, dbgallocator<sint16> >                       Count_Vector;
	typedef std::list<GOAL_TYPE, dbgallocator<GOAL_TYPE> >                   Goal_Type_List;
	typedef std::list<Sorted_Goal_ptr, dbgallocator<Sorted_Goal_ptr> >       Sorted_Goal_List;
	typedef Sorted_Goal_List::iterator                                       Sorted_Goal_Iter;
	typedef Sorted_Goal_List::const_iterator                                 Sorted_Goal_Const_Iter;
	typedef std::list<Goal_ptr, dbgallocator<Goal_ptr> >                     Goal_List;
	typedef std::vector<Goal_ptr, dbgallocator<Goal_ptr> >                   Goal_Vector;
	typedef std::list<SQUAD_CLASS, dbgallocator<SQUAD_CLASS> >               Squad_Class_List;
	typedef std::vector<Sorted_Goal_List, dbgallocator<Sorted_Goal_List> >   Sorted_Goal_List_Vector;
	typedef std::vector<Sorted_Goal_List::iterator, dbgallocator<Sorted_Goal_List::iterator> > Sorted_Goal_List_Iter_Vector;
	typedef std::vector<Agent_List, dbgallocator<Agent_List> >               Agent_List_Vector;

	typedef std::list<Sorted_Agent_ptr, dbgallocator<Sorted_Agent_ptr> >     Sorted_Agent_List;
	typedef std::vector<Sorted_Agent_List, dbgallocator<Sorted_Agent_List> > Sorted_Agent_List_Vector;
	typedef Sorted_Agent_List::iterator                                      Sorted_Agent_Iter;

#if defined(_MSC_VER) && (_MSC_VER < 1300)	// does not compile with newer version
	typedef std::deque<Scheduler, dbgallocator<Scheduler> > Scheduler_Vector;
#else
	typedef std::vector<Scheduler, dbgallocator<Scheduler> >                 Scheduler_Vector;
#endif

#else

	typedef std::vector<sint16>                                              Count_Vector;
	typedef std::list<GOAL_TYPE>                                             Goal_Type_List;

	typedef std::list<Sorted_Goal_ptr>                                       Sorted_Goal_List;
	typedef Sorted_Goal_List::iterator                                       Sorted_Goal_Iter;
	typedef Sorted_Goal_List::const_iterator                                 Sorted_Goal_Const_Iter;
	typedef std::list<Goal_ptr>                                              Goal_List;
	typedef std::vector<Goal_ptr>                                            Goal_Vector;
	typedef std::list<SQUAD_CLASS>                                           Squad_Class_List;
	typedef std::vector<Sorted_Goal_List>                                    Sorted_Goal_List_Vector;
	typedef std::vector<Sorted_Goal_List::iterator>                          Sorted_Goal_List_Iter_Vector;
	typedef std::vector<Agent_List>                                          Agent_List_Vector;

	typedef std::list<Sorted_Agent_ptr>                                      Sorted_Agent_List;
	typedef std::vector<Sorted_Agent_List>                                   Sorted_Agent_List_Vector;
	typedef Sorted_Agent_List::iterator                                      Sorted_Agent_Iter;

#if defined(_MSC_VER) && (_MSC_VER < 1300)	// does not compile with newer version
	typedef std::deque<Scheduler>                                            Scheduler_Vector;
#else
	typedef std::vector<Scheduler>                                           Scheduler_Vector;
#endif
#endif

	static sint32 s_max_match_list_cycles;

	static void ResizeAll(const PLAYER_INDEX & newMaxPlayerId);

	static Scheduler & GetScheduler(const sint32 & playerId);

	static void CleanupAll(void);

	static void       SetContactCache         (sint32 player);
	static bool CachedHasContactWithExceptSelf(sint32 player1, sint32 player2);

	static void    SetIsNeutralRegardCache(sint32 player);
	static bool CachedIsNeutralRegard     (sint32 player, sint32 opponent);

	static void    SetIsAllyRegardCache(sint32 player);
	static bool CachedIsAllyRegard     (sint32 player, sint32 ally);

	Scheduler();


	Scheduler(const Scheduler &scheduler);


	~Scheduler();

	Scheduler& operator= (const Scheduler &scheduler);

	void Cleanup();

#if 0
	void Load(CivArchive & archive);
	void Save(CivArchive & archive);
#endif

	void Initialize();

	void SetPlayerId(const PLAYER_INDEX &team_index);

	void Process_Agent_Changes();
	void Process_Goal_Changes();

	void Reset_Agent_Execution();

	void Sort_Goals();

	// No longer loops itself - resets the per-pass state and queues the
	// first GEV_ProcessGoal (see scheduler_process_cycles_replacement_idea
	// memory). cycle is only ever forwarded into that event's own args
	// (threaded from one GEV_ProcessGoal to the next by the event layer,
	// same as GEV_ProcessMatches already does) - it's turn/cycle
	// bookkeeping for whoever reacts once the chain ends, not scheduler
	// state, so it isn't stored as a member.
	void Match_Resources(const sint32 cycle);

	// One step of the chain Match_Resources now kicks off instead of
	// looping itself (see scheduler_process_cycles_replacement_idea
	// memory): matches/dispatches a single goal, same as one iteration of
	// the old Match_Resources while-loop body. Returns true when the
	// caller (the GEV_ProcessGoal handler) should queue another
	// GEV_ProcessGoal to continue the chain; false when the match list is
	// exhausted or every agent is already committed, in which case this
	// call has already run the debug-only Verify_Committed_Agents check
	// and the chain has ended - the caller should queue GEV_FinishMatches
	// instead (GEV_INSERT_Tail, so it runs after anything the match pass
	// itself queued) rather than CtpAi_ProcessMatchesEvent continuing
	// straight on after the (now effectively immediate) Match_Resources
	// call.
	bool Process_Goal_Step();

	// Gives one already-committed goal another look outside the main
	// m_goal_iter-driven pass - e.g. via GEV_ReconsiderGoal, queued when
	// one of its own agents reveals something new mid-execution (see
	// scheduler_process_cycles_replacement_idea memory). Does NOT touch
	// m_goal_iter or m_committed_agents - this goal's commitment
	// accounting was already settled by whichever Process_Goal_Match()
	// call originally committed it; this only lets it reconsider the
	// order it already gave, via the same Execute_Goal_Orders() path
	// Process_Goal_Match() itself uses for that part.
	void Reconsider_Goal(const Goal_ptr & goal_ptr);

	void Add_New_Goal(const Goal & new_goal);

	void Associate_Goals_With_Sub_Goals();

	void Add_New_Agent(const Agent_ptr & new_agent);
	Agent_List::iterator Add_Agent(const Agent_ptr & agent);

	Sorted_Goal_Iter Remove_Goal(const Sorted_Goal_Iter & sorted_goal_iter);
	void Remove_Goal(const Goal_ptr & goal);

	void Remove_Goals_Type(const GOAL_TYPE & type);


	Squad_Strength GetMostNeededStrength() const;

	sint32 GetValueUnsatisfiedGoals(const GOAL_TYPE & type) const;

	Goal_ptr GetHighestPriorityGoal(const GOAL_TYPE & type, const bool satisfied) const;

	size_t CountGoalsOfType(const GOAL_TYPE & type) const;

	void DisbandObsoleteArmies(const sint16 max_count);

	void Raw_Prioritize_Goals();
	void Prioritize_Goals();

	bool Prune_Goals();

	void SetArmyDetachState(const Army & army, const bool detach);
	void Recompute_Goal_Strength();
	void Compute_Agent_Strength();
	void Rollback_Emptied_Transporters();
	void Sort_Goal_Matches_If_Necessary();
	void Assign_Garrison();
	void ResetTransport();

	Sorted_Goal_List GetGoalsOfType(const GOAL_TYPE & type) { return m_goals_of_type[type]; };

#if defined(_DEBUG) || defined(USE_LOGGING)
	void PrintAllGoals() const;
#endif

	GOAL_TYPE GetMaxEvalExec(const StrategyRecord::GoalElement *goal_element_ptr, sint16 & max_eval, sint16 & max_exec);
	bool HasAgentToExecute(const GOAL_TYPE & type) const;

private:

	void Add_New_Matches_For_Goal
	(
	    const Goal_ptr & goal_iter,
	    const bool       update_match_value = true
	);

	// exemptGoal: skip the Get_Matches_Num()==0 check for this one goal
	// specifically (still added as a match even if its own match list is
	// currently empty) - for the goal the agent was just committed to
	// before a squad-class change evicted it, so it's not permanently
	// excluded from ever being reconsidered for its own ongoing mission
	// just because its match list happened to be empty at that exact
	// moment. See scheduler_process_cycles_replacement_idea memory.
	void Add_New_Matches_For_Agent(const Agent_ptr & agent, const Goal_ptr & exemptGoal = NULL);

	void Remove_Matches_For_Goal( const Goal_ptr & goal );

	void Remove_Matches_For_Agent( const Agent_ptr & agent );
	void Remove_Invalid_Matches_For_Agent(const Agent_ptr & agent);

	void Rollback_Matches_For_Goal(const Goal_ptr & goal_ptr);

	Goal_List::iterator Reprioritize_Goal(Goal_List::iterator &goal_iter);

	// The per-goal body of Match_Resources' own loop, factored out so it
	// can later become the body of a per-goal scheduler event instead of
	// an inline loop iteration (see scheduler_process_cycles_replacement_idea
	// memory). Advances/erases/repositions m_goal_iter itself, matching the
	// original loop's own continue/goal_iter++ control flow exactly -
	// returns false only for the "first BAD_UTILITY goal in the sorted
	// list, stop matching entirely" case; every other outcome returns true
	// with m_goal_iter left correctly positioned for the caller's next
	// iteration (including unchanged, when the original code would have
	// retried the same goal without advancing). m_goal_iter/m_committed_agents/
	// m_out_of_transports/the debug-only counters are members rather than
	// parameters because they need to survive across what will eventually
	// become separate chained ProcessGoal events rather than one
	// Match_Resources call frame. move_armies itself isn't threaded through
	// at all (not a parameter, not a member) - g_player[m_playerId]->IsRobot()
	// is a trivial inline accessor, cheap enough to just re-derive wherever
	// it's needed instead of caching/passing it.
	bool Process_Goal_Match();

	// Part of Process_Goal_Match's own per-goal body, factored out
	// separately (see scheduler_process_cycles_replacement_idea memory).
	// newMatchValue is passed in (Process_Goal_Match's own
	// Compute_Matching_Value(false) result) rather than recomputed, since
	// it's still needed afterward by Reprioritize_Goal_If_Outranked.
	// Returns true when the goal had bad utility and was erased from
	// m_goals - caller must return true immediately. Returns false
	// otherwise.
	bool Erase_Goal_If_Bad_Utility(const Goal_ptr & goal_ptr, const Utility newMatchValue);

	// Part of Process_Goal_Match's own per-goal body, factored out
	// separately (see scheduler_process_cycles_replacement_idea memory).
	// oldMatchValue/newMatchValue passed in, same reasoning as
	// Erase_Goal_If_Bad_Utility above. Returns true when the goal's
	// agents were rolled back and the goal reprioritized - caller must
	// return true immediately. Returns false otherwise (including when
	// the goal's Matching_Value was still updated along the way).
	bool Reprioritize_Goal_If_Outranked(const Goal_ptr & goal_ptr, const Utility oldMatchValue, const Utility newMatchValue);

	// Part of Process_Goal_Match's own per-goal body, factored out
	// separately (see scheduler_process_cycles_replacement_idea memory).
	// Returns true when the goal failed for lack of transporters -
	// m_goal_iter/m_loopCount are already advanced in that case, caller
	// must return true immediately. Returns false when the goal didn't
	// need a transporter, or got one - caller should keep going.
	bool Commit_Transporters_For_Goal(const Goal_ptr & goal_ptr);

	// The part of Process_Goal_Match's own per-goal body that's safe to
	// run again for an ALREADY-committed goal, outside the main
	// m_goal_iter-driven pass (see Reconsider_Goal, public above) -
	// gives the goal its decision (Execute_Task()) and queues whatever
	// orders came of it. Caller's responsibility that
	// goal_ptr->Get_Agent_Count() > 0 first (same precondition
	// Execute_Task() itself asserts) - Process_Goal_Match() already
	// guarantees this via its own commitment bookkeeping;
	// Reconsider_Goal() checks it explicitly since it skips that
	// bookkeeping entirely.
	GOAL_RESULT Execute_Goal_Orders(const Goal_ptr & goal_ptr);

	// Once Execute_Task() has given all of this goal's orders, tail-queue
	// a GEV_BeginTurnExecute for each of the goal's committed agents, so
	// those orders actually run (ArmyData::ExecuteOrders, via that
	// event) before the next goal in the ProcessGoal chain is matched -
	// not just once per whole cycle at GEV_FinishMatches. Order-giving
	// events (GEV_MoveOrder etc.) only ever call AddOrders, queuing onto
	// the army's own order list without doing anything - this is what
	// makes them actually happen. GEV_INSERT_Tail always appends to the
	// very end of the event list, so regardless of whether a given
	// order-giving event used Tail or AfterCurrent, it was queued earlier
	// than this call and is guaranteed to be processed first (see
	// scheduler_process_cycles_replacement_idea memory).
	void Queue_Execute_Orders_For_Goal(const Goal_ptr & goal_ptr);

	// The switch over Execute_Task()'s result - the last part of
	// Process_Goal_Match's own per-goal body, factored out separately
	// (see scheduler_process_cycles_replacement_idea memory). Always
	// returns true, except it still advances m_goal_iter/m_loopCount
	// itself (or leaves them unchanged for the GOAL_NEEDS_TRANSPORT
	// retry-same-goal sub-case) before doing so.
	bool Dispatch_Goal_Result(const Goal_ptr & goal_ptr, const GOAL_RESULT result, const size_t preCommitCount);

	// The other cross-goal check in Match_Resources' own loop, factored
	// out for the same reason as Process_Goal_Match above - whether every
	// agent is already committed (nothing left to match this pass), with
	// the overcount diagnostic/Assert as a side effect when checking true.
	bool All_Agents_Committed();

	// The debug-only post-pass consistency check that used to be the tail
	// end of Match_Resources itself, factored out for the same reason -
	// needs to be callable once matching runs as a chain of ProcessGoal
	// events, from whatever recognizes the chain just reached its end.
#if defined(_DEBUG)
	void Verify_Committed_Agents();
#endif

	bool Add_Transport_Matches_For_Goal(const Goal_ptr & goal_ptr);

	bool GetArmyDetachState(const Army & army) const;

	static Scheduler_Vector      s_theSchedulers;

	Sorted_Goal_List_Vector      m_goals_of_type;
	Agent_List                   m_agents;
	PLAYER_INDEX                 m_playerId;
	Squad_Strength               m_neededAgentStrength;
	Goal_List                    m_goals;
	Goal_Vector                  m_generic_goals;

	// Match_Resources' own per-pass state, pulled out of that function's
	// stack frame into members so Process_Goal_Match can be called from a
	// chain of separate ProcessGoal events later without losing them
	// between dispatches (see scheduler_process_cycles_replacement_idea
	// memory). Still reset at the top of every Match_Resources call for
	// now, same as when they were locals - no behavior change yet.
	Goal_List::iterator          m_goal_iter;
	size_t                       m_committed_agents;
	size_t                       m_total_agents;
	bool                         m_out_of_transports;

	// Match_Resources'/Process_Goal_Match's own debug/logging-only
	// counters, same member-ification reasoning as the four above. Using
	// sint32, not int, to match this codebase's convention (int wasn't
	// used anywhere else in this file).
#if defined(_DEBUG) || defined(USE_LOGGING)
	sint32                       m_count;
#endif
#if defined(_DEBUG)
	sint32                       m_loopCount;
	sint32                       m_loopCountBadUtility;
#endif

	static sint32 m_contactCachedPlayer;
	static uint32 m_contactCache;
	static sint32 m_neutralRegardCachedPlayer;
	static uint32 m_neutralRegardCache;
	static sint32 m_allyRegardCachedPlayer;
	static uint32 m_allyRegardCache;
};

#endif
