//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Plan object (association Goal <-> agent)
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
//  Set when generating the debug version.
//
// _DEBUG_SCHEDULER
//  Perform some extra consistency checks.
//
// USE_LOGGING
// - Enable logging when set, even when not a debug version. This is not
//   original Activision code.
//
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - Changed the > and < operator  (to change the Sort method see Sort_Matches) - Calvitix
//   instead of only looking for the matching value, the new operator first
//   compare the Goal Raw-priority. If it is equal, then compare matching
//   value. It has the advantage to give the possibility for high priority
//   goal that demands many units to be considered.
//   For example :  3 units available,
//                  3 Goals :
//                  GOAL1  priority 50000, demands 2 units to be satisfied
//                  GOAL2  priority 40000, demands 1 unit to be satisfied
//                  GOAL3  priority 30000, demands 1 unit to be satisfied
//
//      the matches are :
//
//                  GOAL1 <-> UNIT1   52000
//                  GOAL1 <-> UNIT2   49000
//                  GOAL1 <-> UNIT3   47000
//                  GOAL2 <-> UNIT1   54000
//                  GOAL2 <-> UNIT2   53000
//                  GOAL2 <-> UNIT3   52000
//                  GOAL3 <-> UNIT1   52000
//                  GOAL3 <-> UNIT2   53000
//                  GOAL3 <-> UNIT3   55000
//
//      Original Sort_matches and agent committing :
//
//              GOAL3  ->  UNIT3   --> OK
//              GOAL2  ->  UNIT1   --> OK
//              GOAL1  ->  FAILED to Satisfy, and it has the greatest priority !!!!
//
//
//      with new sort_matches (implied with thos operator changes)
//
//              GOAL1  -> UNIT1
//                     -> UNIT2    --> OK
//              GOAL2  -> UNIT3    --> OK
//              GOAL3  -> FAILED to Satisfy
//
// - Added an method that determines if the matches can be reevaluated)
//   (ie the agent can be rollbacked and eventually be used for another goal)
//   depending on NoRollback flag.
// - Prevented crashes, and cleaned up the code somewhat.
// - Deferred some derefences until used (hopefully preventing crashes).
// - Restored old plan sorting and added a bonus for goals which may need many
//   units. (25-Jan-2008 Martin Gühmann)
// - USE_LOGGING now works in a final version. (30-Jun-2008 Martin Gühmann)
// - Redesigned AI, so that the matching algorithm is now a greedy algorithm. (13-Aug-2008 Martin Gühmann)
// - Simplified the class design: m_matches replaced, since it just contained
//   pne agent pointer. (27-Aug-2008 Martin Gühmann)
//
//----------------------------------------------------------------------------
//
/// @todo Check what happens when the m_the_agent references
///       become invalid through delete.

#include "c3.h"
#include "Plan.h"

#include "profileai.h"
#include "debugassert.h"
#include "Goal.h"
#include "Scheduler.h"
#include "agent.h"
#include "ArmyData.h"
#include "agent.h"
#include "squad_Strength.h"
#include "ctpaidebug.h"

#include "GoalRecord.h"

//----------------------------------------------------------------------------
//
// Name       : Plan::Plan()
//
// Description: Constructor
//
// Parameters : -
//
// Globals    : -
//
// Returns    : -
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
Plan::Plan()
:
    m_the_agent         (NULL),
    m_matching_value    (Goal::BAD_UTILITY),
    m_needs_cargo       (false),
    m_needs_transporter (false),
    m_cannot_be_used    (false),
    m_added_by          (NULL)
{
}

//----------------------------------------------------------------------------
//
// Name       : Plan::Plan()
//
// Description: Constructor
//
// Parameters : -
//
// Globals    : -
//
// Returns    : -
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
Plan::Plan(Agent_ptr agent, bool needsCargo, char const * addedBy)
:
    m_the_agent         (agent),
    m_matching_value    (Goal::BAD_UTILITY),
    m_needs_cargo       (needsCargo),
    m_needs_transporter (false),
    m_cannot_be_used    (false),
    m_added_by          (addedBy)
{
}

//----------------------------------------------------------------------------
//
// Name       : Plan::Plan
//
// Description: Copy constructor
//
// Parameters : a_Original  : the object to copy the data from
//
// Globals    : -
//
// Returns    : -
//
// Remark(s)  : Pointless, since the goals do not copy this
//
//----------------------------------------------------------------------------
Plan::Plan(Plan const & a_Original)
:
    m_the_agent         (a_Original.m_the_agent),
    m_matching_value    (a_Original.m_matching_value),
    m_needs_cargo       (a_Original.m_needs_cargo),
    m_needs_transporter (a_Original.m_needs_transporter),
    m_cannot_be_used    (a_Original.m_cannot_be_used),
    m_added_by          (a_Original.m_added_by)
{
}

//----------------------------------------------------------------------------
//
// Name       : Plan::operator =
//
// Description: Assignment operator
//
// Parameters : plan    : the object to copy the data from
//
// Globals    : -
//
// Returns    : Plan &  : reference to the created object
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
Plan & Plan::operator = (Plan const & a_Original)
{
	if(this != &a_Original)
	{
		m_the_agent         = a_Original.m_the_agent;
		m_matching_value    = a_Original.m_matching_value;
		m_needs_cargo       = a_Original.m_needs_cargo;
		m_needs_transporter = a_Original.m_needs_transporter;
		m_cannot_be_used    = a_Original.m_cannot_be_used;
		m_added_by          = a_Original.m_added_by;
	}

	return *this;
}

//----------------------------------------------------------------------------
//
// Name       : Plan::~Plan
//
// Description: Destructor
//
// Parameters : -
//
// Globals    : -
//
// Returns    : -
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
Plan::~Plan()
{
	// m_the_agent not deleted  : reference only
}

//----------------------------------------------------------------------------
//
// Name       : Plan::operator <
//              Plan::operator >
//
// Description: Compare operators
//
// Parameters : plan    : object to compare against
//
// Globals    : -
//
// Returns    : bool    : This object has lower/higher priority than the object
//                        to compare against.
//
// Remark(s)  : The order is determined by the priority of the goal, with
//              matching value as tie breaker.
//
//----------------------------------------------------------------------------
bool Plan::operator < (Plan const & plan) const
{
	// Matching value is based on the average match value per agent.
	return m_matching_value < plan.m_matching_value;
}

bool Plan::operator > (Plan const & plan) const
{
	// Matching value is based on the average match value per agent.
	return m_matching_value > plan.m_matching_value;
}

//----------------------------------------------------------------------------
//
// Name       : Plan::operator ==
//              Plan::operator !=
//
// Description: Compare operators
//
// Parameters : plan    : object to compare against
//
// Globals    : -
//
// Returns    : bool    : This object is equal to/different from the object
//                        to compare against.
//
// Remark(s)  : Equality is defined is having the same agent and the same
//              matching value.
//              Probably not used
//
//----------------------------------------------------------------------------
bool Plan::operator == (Plan const & plan) const
{
	return (m_the_agent       == plan.m_the_agent) &&
	       (m_matching_value  == plan.m_matching_value);
}

bool Plan::operator!= (Plan const & plan) const
{
	return !(operator == (plan));
}

sint32 Plan::Get_Free_Transport_Capacity() const
{
	sint32 transports = 0;
	sint32 max        = 0;
	sint32 empty      = 0;

	m_the_agent->Get_Army()->GetCargo(transports, max, empty);

	return empty;
}

Utility Plan::Compute_Matching_Value(Goal_ptr goal_ptr)
{
	Assert(m_the_agent);
	if(m_the_agent && !m_cannot_be_used)
	{
		m_matching_value   = goal_ptr->Compute_Agent_Matching_Value(m_the_agent);
	}
	else
	{
		if(!m_the_agent)
		{
			AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, goal_ptr->Get_Player_Index(), goal_ptr->Get_Goal_Type(), -1, ("\t\t Goal::BAD_UTILITY: No agent\n"));
		}
		m_matching_value = Goal::BAD_UTILITY;
	}

	return m_matching_value;
}

void Plan::Commit_Agent_Common(Goal_ptr goal_ptr)
{
	if
	  (
	       m_matching_value > Goal::BAD_UTILITY
	   && !m_cannot_be_used
	   &&(!m_the_agent->Has_Any_Goal() || m_the_agent->Has_Goal(goal_ptr->GetSubGoal())) // No worry about the subgoal is NULL, since agent goal cannot be NULL, anymore.
	   &&  m_the_agent->Get_Can_Be_Executed()
	  )
	{
		goal_ptr->Commit_Agent(m_the_agent);
	}
#if defined(_DEBUG) || defined(USE_LOGGING)
	else if
	  (
	       m_matching_value > Goal::BAD_UTILITY
	   &&  m_the_agent->Has_Any_Goal()
	   && !m_the_agent->Has_Goal(goal_ptr)                    // already ours from an earlier retry this turn - not a loss
	   && !m_the_agent->Has_Goal(goal_ptr->GetSubGoal())
	   &&  m_the_agent->Get_Can_Be_Executed()
	  )
	{
		// goal_ptr wanted this agent (positive value, executable) but lost
		// it to whatever already holds it - the "which goal claimed the
		// shared agent first" swing investigation. Recomputing the other
		// goal's own value for the same agent reuses its existing
		// Compute_Agent_Matching_Value logging (full bonus breakdown),
		// so both sides' composed values land next to each other in the
		// log instead of having to be hunted down separately.
		Goal_ptr otherGoal  = m_the_agent->Get_Goal();
		Utility  otherValue = otherGoal->Compute_Agent_Matching_Value(m_the_agent);

		AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_the_agent->Get_Player_Number(), goal_ptr->Get_Goal_Type(), m_the_agent->Get_Army().m_id,
		    ("\t\tCOMMIT LOST: agent %9x (%9x) wanted by %x (%s, value %d) but already held by %x (%s, value %d)\n",
		     m_the_agent, m_the_agent->Get_Army().m_id,
		     goal_ptr, g_theGoalDB->Get(goal_ptr->Get_Goal_Type())->GetNameText(), m_matching_value,
		     otherGoal, g_theGoalDB->Get(otherGoal->Get_Goal_Type())->GetNameText(), otherValue));
	}
#endif

#if defined(_DEBUG) || defined(USE_LOGGING)
	bool debug_plan;
	if (CtpAiDebug::IsDebugGoalTypeSet())
	{
		debug_plan = CtpAiDebug::DebugLogCheck(-1, goal_ptr->Get_Goal_Type(), -1);
	}
	else if (CtpAiDebug::IsDebugArmyIdSet())
	{
		debug_plan = false;

		if(CtpAiDebug::DebugLogCheck(-1, -1, m_the_agent->Get_Army().m_id))
		{
			debug_plan = true;
		}
	}
	else
	{
		debug_plan = CtpAiDebug::DebugLogCheck(goal_ptr->Get_Player_Index(), -1, -1);
	}

	if(debug_plan && m_the_agent->Has_Goal(goal_ptr))
	{
		sint32 mask;
		if(goal_ptr->Is_Satisfied() || goal_ptr->Is_Execute_Incrementally())
			mask = k_DBG_SCHEDULER;
		else
			mask = k_DBG_SCHEDULER_DETAIL;

		AI_DPRINTF(mask, m_the_agent->Get_Player_Number(), goal_ptr->Get_Goal_Type(), -1, ("\t\tEXECUTING GOAL:                (goal: %x agent: %x, id: 0%x)\n", goal_ptr, m_the_agent, m_the_agent->Get_Army().m_id));

		m_the_agent->Log_Debug_Info(mask, goal_ptr);
		AI_DPRINTF(mask, m_the_agent->Get_Player_Number(), goal_ptr->Get_Goal_Type(), -1, ("\t\t\t\n"));
	}
#endif // _DEBUG
}

bool Plan::Has_Cargo() const
{
	return !m_the_agent->Get_Is_Dead() && m_the_agent->Get_Army()->HasCargo();
}

bool Plan::All_Unused_Or_Used_By_This(const Goal_ptr theGoal) const
{
	Goal_ptr goal = m_the_agent->Get_Goal();

	return goal == NULL || goal == theGoal;
}
