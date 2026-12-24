//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ header
// Description  : Goal handling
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
// - Improved design
// - Made FindPath and GetRounds methods more flexible. (25-Jan-2008 Martin Gühmann)
// - Redesigned AI, so that the matching algorithm is now a greedy algorithm. (13-Aug-2008 Martin Gühmann)
// - Fixed unit garrison assignment. (23-Jan-2009 Martin Gühmann)
// - Merged in CTPAgent, removed virtual functions, for design and speed
//   improvement. (29-Jan-2009 Martin Gühmann)
// - Merged in Squad, no need for an additional class, just wastes space. (29-Jan-2009 Martin Gühmann)
// - Removed last Squad remainings, no need to allocate all that memory. (14-Feb-2009 Martin Gühmann)
//
//----------------------------------------------------------------------------

#ifdef HAVE_PRAGMA_ONCE
#pragma once
#endif

#ifndef __AGENT_H__
#define __AGENT_H__ 1

class Agent;

#include "c3.h"

#include "Goal.h"               // Needed here to instantaite std::greater<Goal_ptr> correctly
#include "scheduler_types.h"
#include "squad_Strength.h"
#include "Army.h"               // Army
#include "MapPoint.h"           // MapPoint
#include "Path.h"
#include "player.h"             // PLAYER_INDEX
#include "scheduler_types.h"    // SQUAD_CLASS, Squad_Strength, etc.
#include "GameEventTypes.h"
#include "c3debugstl.h"
#include "Army.h"
#include "ArmyData.h"
#include "World.h"          // g_theWorld

class Agent
{
public:
#if defined(_DEBUG)
	typedef std::list<Goal_ptr, dbgallocator<Goal_ptr> > Goal_Ref_List;
#else
	typedef std::list<Goal_ptr> Goal_Ref_List;
#endif

private:
	Agent();
public:
	explicit Agent(const Army & army);
	Agent(const Agent & an_Original);
	~Agent();

	Agent& operator= (const Agent & an_Original);

	sint16 Get_Type() const { return m_agent_type; };

	void Set_Type(const sint16 & type) { m_agent_type = type; };

	SQUAD_CLASS Get_Squad_Class() const { return m_squad_class; };

	void     Set_Goal(Goal_ptr goal)                 { m_goal = goal; };
	Goal_ptr Get_Goal()                        const { return m_goal; };
	bool     Has_Any_Goal()                    const { return m_goal != NULL; };
	bool     Has_Goal(const Goal * const goal) const { return m_goal == goal; };
	sint32   Get_Goal_Type()                   const { return Has_Any_Goal() ? m_goal->Get_Goal_Type() : -1; }

	bool Get_Is_Dead() const { return !m_army.IsValid() || m_army->GetOwner() != m_playerId; }
;

	void Set_Squad_Class(const SQUAD_CLASS & squad_class) { m_squad_class = squad_class; };

	SQUAD_CLASS Compute_Squad_Class();

	const Squad_Strength & Get_Squad_Strength() const { return m_squad_strength; };

	const Squad_Strength & Compute_Squad_Strength();

	void Set_Can_Be_Executed(const bool &can_be_executed) { m_can_be_executed = can_be_executed; };

	bool Get_Can_Be_Executed() const { return m_can_be_executed && !m_detached; };

	void Set_Detached(const bool detached) { m_detached = detached; };

	bool Get_Detached() const { return m_detached; };

	void Log_Debug_Info(const int & log, const Goal * const goal) const;

	const Army & Get_Army() const { return m_army; };

	PLAYER_INDEX Get_Player_Number() const { return m_playerId; };

	MapPoint Get_Pos() const { return m_army.IsValid() ? m_army->RetPos() : MapPoint(); };

	sint32 GetUnitsAtPos() const { return g_theWorld->GetCell(Get_Pos())->GetNumUnits(); };
	bool IsArmyPosFilled() const { return g_theWorld->GetCell(Get_Pos())->GetNumUnits() >= k_MAX_ARMY_SIZE; };
	bool IsOneArmyAtPos () const { return g_theWorld->GetCell(Get_Pos())->GetNumUnits() == Get_Army()->Num(); };

	bool CanMove() const { return m_army.IsValid() && m_army->CanMove(); };

	// CanMove()/CurMinMovementPoints() alone can't tell "still has
	// usable points" apart from "has points, but every attempt to use
	// them keeps failing" - e.g. a unit that already moved once this
	// turn and is now short of the exact terrain cost of the one step
	// it actually needs (a road dropping 200 to 50, say). The real move
	// execution (ArmyMoveEvent's own IsMovePointsEnough(newPos) check)
	// then silently refuses it without spending anything, so
	// CurMinMovementPoints() stays pinned forever - the order itself
	// can't be inspected after the fact either, since PerformOrderHere
	// queues its own companion GEV_ClearOrders right behind it, which
	// fires before the next retry pass ever gets to look (confirmed via
	// a playtest diagnostic: GetOrder(0) always NULL by then). Comparing
	// the points reading itself against its own value as of the last
	// check does: unchanged across two passes while not yet arrived
	// means the last attempt demonstrably achieved nothing. Sentinel
	// (negative) means "nothing recorded yet" so the very first check
	// can't false-positive as stuck.
	double Get_Last_Move_Points() const { return m_last_move_points; }
	void Set_Last_Move_Points(const double & points) { m_last_move_points = points; }

	// Same idiom as Get/Set_Last_Move_Points(), for UnloadCargo()'s own
	// retry-in-place hazard: cargo that boarded its transport this same
	// turn genuinely cannot be unloaded again this same turn (confirmed
	// by the user - a real game rule, not a bug), so
	// ExecuteUnloadOrder's own max_debark-style checks silently refuse
	// it every single call, consuming nothing. CargoCanEnter() can't
	// catch this - it's a pure terrain/movement-type compatibility
	// check, unrelated to occupancy or turn timing. Comparing this
	// army's own GetCargoNum() reading against its value as of the
	// last check catches it the same way, regardless of the exact
	// reason the attempt failed. Sentinel (negative) means "nothing
	// recorded yet".
	sint32 Get_Last_Cargo_Num() const { return m_last_cargo_num; }
	void Set_Last_Cargo_Num(const sint32 & cargoNum) { m_last_cargo_num = cargoNum; }

	// True from the moment Group_With() queues THIS ARMY'S OWN
	// absorption into another one (GEV_GroupUnitOrder, one per unit)
	// until Reset_Agent_Execution() clears it next cycle. Only ever
	// set on the absorbed party (Group_With()'s second_army), never on
	// the absorbing survivor - see that function's own comment for why
	// (an army that already absorbed one straggler this turn must stay
	// free to absorb another, rather than being blocked from any
	// further merging for the rest of the turn). Group_With() doesn't
	// execute synchronously, so without this, Goal::GroupTroops() -
	// which deliberately no longer requires Get_Can_Be_Executed()
	// (2026-11-27, so a just-arrived agent can still be grouped) -
	// could re-select the exact same about-to-vanish army on every
	// retry before its first merge has even landed, re-queuing the
	// same per-unit orders over and over. Confirmed via playtest log
	// (army 0xd0001f9c/Truppe #1087, turn 543): several unit ids
	// grouped 2-3 times each. Harmless in practice - UnitData::
	// ChangeArmy() no-ops once a unit is already in the target army -
	// but pure waste, worth gating out directly rather than relying on
	// that coincidence. See rally_unnecessary_delay memory.
	bool Get_Group_Order_Pending() const { return m_group_order_pending; }
	void Set_Group_Order_Pending(const bool & pending) { m_group_order_pending = pending; }

	// True once Scheduler::Queue_Execute_Orders_For_Goal has queued this
	// agent's GEV_BeginTurnExecute for THIS turn, cleared again by
	// Reset_Agent_Execution() next turn. Needed because that queued
	// execution now runs (and drains m_orders back to empty) well before
	// Agent::DisbandObsoleteUnits()'s own NumOrders() > 0 check ever
	// sees it - under the old design that blanket execution pass ran
	// *after* DisbandObsoleteArmies, so NumOrders() > 0 reliably caught
	// anything just ordered this turn; the per-goal execution timing
	// (7f6cee4d2) defeated that for every goal-matched agent, letting
	// e.g. a siege stack that just got its attack order fall straight
	// through to the unit_count > 1 Ungroup_Order()/disband branch.
	// This is a dedicated, correctly-scoped signal instead of trying to
	// repurpose Get_Can_Be_Executed() (which several *other*, unrelated
	// retry-in-place mechanisms also clear this same turn) for the same
	// job - see feedback_propagate_dont_repurpose_flags memory.
	bool Get_Order_Given() const { return m_order_given; }
	void Set_Order_Given(const bool & given) { m_order_given = given; }

	// Shared A* solver (PATH_TYPE_TRANSPORT) behind all transport-related
	// task pathfinding below - it doesn't itself know or care whether the
	// mover is empty, being picked up, or already loaded.
	bool FindPathForTransportTasks( const uint32 & move_intersection, const MapPoint & dest_pos, const bool & check_dest, Path & found_path, sint32 additionalUnits = 0);

	// The three wrappers below exist purely so each call site gets a name
	// that actually describes what it's doing there, since the three
	// scenarios that need this pathing are conceptually different even
	// though they share the same underlying solver.

	// An empty transport moving to rendezvous with cargo waiting to be
	// picked up (SUB_TASK_TRANSPORT_TO_BOARD).
	bool FindPathToPickUpCargo( const uint32 & move_intersection, const MapPoint & dest_pos, const bool & check_dest, Path & found_path, sint32 additionalUnits = 0)
	{
		return FindPathForTransportTasks(move_intersection, dest_pos, check_dest, found_path, additionalUnits);
	}

	// A land army moving to rendezvous with a transport in order to board
	// it (SUB_TASK_CARGO_TO_BOARD).
	bool FindPathToBoard( const uint32 & move_intersection, const MapPoint & dest_pos, const bool & check_dest, Path & found_path)
	{
		return FindPathForTransportTasks(move_intersection, dest_pos, check_dest, found_path);
	}

	// An already-loaded transport moving toward its actual destination,
	// cargo staying aboard the whole way (SUB_TASK_TRANSPORT_TO_GOAL).
	bool FindPathToGoalWhileLoaded( const uint32 & move_intersection, const MapPoint & dest_pos, const bool & check_dest, Path & found_path)
	{
		return FindPathForTransportTasks(move_intersection, dest_pos, check_dest, found_path);
	}

	static bool FindPath(const Army & army, const MapPoint & target_pos, const bool & check_dest, Path & found_path );
	static bool FindPath(const Army & army, const MapPoint & target_pos, const bool & check_dest, Path & found_path, float & total_cost);

	// Valid only right after one of the FindPath() overloads above just
	// returned false - tells a caller whether that specific failure was
	// "every approach to the destination is ZOC-blocked right now" (a
	// known, expected pathing outcome) rather than some other reason.
	// Passes through to the single shared pathfinder instance both
	// overloads above always go through (RobotAstar2::s_aiPathing), so
	// there is nothing to pass in - but that also means it is only
	// meaningful before anything else on this thread runs another path
	// search (the AI is single-threaded, so in practice: read it
	// immediately after FindPath() returns false, nothing in between).
	static bool WasLastFindPathZocBlocked();
	static bool WasLastFindPathExhausted();

	sint32 GetRounds(const MapPoint & pos, sint32 & cells) const;
	double GetRoundsPrecise(const MapPoint & pos, sint32 & cells) const;

	bool CanReachTargetContinent(const MapPoint & pos) const;
	bool CanReachContinentPair(const MapPoint & from, const MapPoint & to) const;
	bool FindBestPortalToPlane(const MapPoint & target, MapPoint & outPortal, sint32 & outDist) const;
	bool EstimateTransportUtility(const Agent_ptr transport, Utility & utility) const;

	void Set_Target_Order(const sint32   &target_order) { m_targetOrder = target_order; };
	void Set_Target_Pos  (const MapPoint &target_pos)   { m_targetPos   = target_pos;   };

	sint32           Get_Target_Order() const { return m_targetOrder; };
	const MapPoint & Get_Target_Pos  () const { return m_targetPos;   };

#if 0
	void Follow_Path(const Path & found_path, const sint32 & order_type);
#endif

	void Execute_Order(const sint32 & order_type, const MapPoint & order_pos);

	void Group_Order();

	void Group_With( Agent_ptr second_army );

	void Ungroup_Order();

	sint32 DisbandObsoleteArmies();
	inline sint32 DisbandObsoleteUnits();

	void MoveIntoTransport();
	void UnloadCargo();
	bool CargoCanEnter() const { return CargoCanEnter(Get_Pos()); };
	bool CargoCanEnter(const MapPoint &pos) const { return m_army->CargoCanEnter(pos); };
	void PerformOrderHere(const OrderRecord * order_rec, const Path * path, GAME_EVENT_INSERT priority = GEV_INSERT_AfterCurrent);
	void PerformOrder(const OrderRecord * order_rec);
	void WaitHere(const MapPoint & goal_pos);
	void ClearOrders();
	bool HasMovePoints() const;

	bool IsNeededForGarrison() const { return m_neededForGarrison; };
	void SetIsNeededForGarrison(bool neededForGarrison) { m_neededForGarrison = neededForGarrison; };

#ifdef _DEBUG_SCHEDULER
	bool ContainsArmyIn(const Agent_ptr agent) const { return Get_Army() == agent->Get_Army(); };
#endif

private:

	Squad_Strength m_squad_strength;
	Goal_ptr       m_goal;
	Army           m_army;
	sint32         m_playerId;
	sint32         m_targetOrder;
	MapPoint       m_targetPos;
	double         m_last_move_points;
	sint32         m_last_cargo_num;
	bool           m_group_order_pending;
	bool           m_order_given;
	SQUAD_CLASS    m_squad_class;
	sint16         m_agent_type;
	bool           m_can_be_executed;
	bool           m_detached;
	bool           m_neededForGarrison;
};

#endif // __AGENT_H__
