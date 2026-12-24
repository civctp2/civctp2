//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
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
// - Resolved ambiguous sqrt call.
// - Added an isStealth parameter in CharacterizeArmy method - Calvitix
// - Changed the rounds calculation method (not based on default mouvement cost (100),
//   but based on the minimum cost between start and destination points) - Calvitix
// - Made FindPath and GetRounds methods more flexible. (25-Jan-2008 Martin Gühmann)
// - Disband army text is also shown in the optimized version. (26-Jan-2008 Martin Gühmann)
// - Changed rounds calculation back to original method. (30-Jan-2008 Martin Gühmann)
// - Agents used in now exclusively set here. (8-Feb-2008 Martin Gühmann)
// - Standartized army strength computation. (30-Apr-2008 Martin Gühmann)
// - Redesigned AI, so that the matching algorithm is now a greedy algorithm. (13-Aug-2008 Martin Gühmann)
// - For boats with cargo the squad class is now computed from the cargo. (06-Sep-2008 Martin Gühmann)
// - Empty transporters cannot defend. (06-Sep-2008 Martin Gühmann)
// - Fixed unit garrison assignment. (23-Jan-2009 Martin Gühmann)
// - Merged in CTPAgent, removed virtual functions, for design and speed
//   improvement. (29-Jan-2009 Martin Gühmann)
// - Merged in Squad, no need for an additional class, just wastes space. (29-Jan-2009 Martin Gühmann)
// - Removed last Squad remainings, no need to allocate all that memory. (14-Feb-2009 Martin Gühmann)
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "agent.h"

#include "gfx_options.h"
#include "robotastar2.h"
#include "CityAstar.h"
#include "Cell.h"
#include "Unit.h"
#include "player.h"
#include "Events.h"
#include "Order.h"
#include "GameEventUser.h"
#include "CTPDatabase.h"
#include "OrderRecord.h"    // g_theOrderDB
#include "ConstRecord.h"    // g_theConstDB
#include "GoalRecord.h"
#include "UnitRecord.h"
#include "mapanalysis.h"
#include "ctpaidebug.h"
#include "ctpai.h"
#include "GoalRecord.h"
#include "Goal.h"

extern MapPoint  g_mp_size;
extern CityAstar g_city_astar;

Agent::Agent()
:
    m_squad_strength    (0),
    m_goal              (NULL),
    m_army              (),
    m_playerId          (PLAYER_UNASSIGNED),
    m_targetOrder       (OrderRecord::INDEX_INVALID),
    m_targetPos         (),
    m_last_move_points  (-1.0),
    m_last_cargo_num    (-1),
    m_group_order_pending (false),
    m_order_given       (false),
    m_squad_class       (SQUAD_CLASS_DEFAULT),
    m_agent_type        (-1),
    m_can_be_executed   (true),
    m_detached          (false),
    m_neededForGarrison (false)
{
}

Agent::Agent(const Army & army)
:
    m_squad_strength    (0),
    m_goal              (NULL),
    m_army              (army),
    m_playerId          (army->GetOwner()),
    m_targetOrder       (OrderRecord::INDEX_INVALID),
    m_targetPos         (),
    m_last_move_points  (-1.0),
    m_last_cargo_num    (-1),
    m_group_order_pending (false),
    m_order_given       (false),
    m_squad_class       (SQUAD_CLASS_DEFAULT),
    m_agent_type        (-1),
    m_can_be_executed   (true),
    m_detached          (false),
    m_neededForGarrison (false)
{
	// Diagnostic: lifecycle trace for Agent<->Army registration, mirroring
	// WrlUnit.cpp's InsertUnit/RemoveUnitReference audit trail - added to
	// help pin down a SIGSEGV where a Plan/Agent for a dead army (0xd0000673,
	// killed as a combat defender) survived in the Scheduler's match list
	// for two turns past its ArmyPool deletion (see
	// Goal::Recompute_Matching_Value's own null-check/Assert). If that
	// recurs, grep this agent/army id here and at ~Agent() below to see
	// whether a duplicate Agent got created for the same army, or whether
	// this one was simply never destroyed.
	DPRINTF(k_DBG_SCHEDULER, ("Agent::Agent: created %x for army %x, player %d\n",
	        this, m_army.m_id, m_playerId));

	Compute_Squad_Strength();

	if (m_army.IsValid())
	{
		ArmyData * armyData = m_army.AccessData();
		armyData->SetAgent(this);

		// Consume the one-shot "commit me to this goal" hint left by
		// e.g. ArmyData::ExecuteUnloadOrder, so cargo debarked from a
		// transport working a goal continues that goal instead of
		// sitting free for the scheduler to send anywhere. Stores the
		// Goal itself (resolved at the moment of delivery) rather than
		// the delivering Agent, whose own Get_Goal() can already be
		// NULL by now - see ExecuteUnloadOrder's own comment.
		Goal_ptr transferGoal = armyData->GetTransferGoalFrom();
		if (transferGoal != NULL)
		{
			armyData->SetTransferGoalFrom(NULL);

			// Add_Match first, Commit_Agent second - same order the
			// normal Add_New_Matches_For_Goal -> Commit_Agents pipeline
			// uses. Commit_Agent alone only pushes onto m_agents (the
			// committed list); it never creates the matching Plan in
			// m_matches (the candidate pool). Every later turn's
			// Rollback_All_Agents() pulls this agent back out of
			// m_agents, and Commit_Agents() then re-walks m_matches to
			// pick who to recommit - Add_New_Matches_For_Goal (which
			// could add it back) only runs when Get_Matches_Num()==0,
			// essentially never true for a goal staying above
			// BAD_UTILITY. Without a Plan here, this agent is committed
			// for exactly one turn and then permanently uncontactable by
			// this same goal, even sitting at zero distance from its own
			// target. Confirmed via playtest log: a settler delivered
			// onto its own GOAL_SETTLE_LAND tile was rolled back the very
			// next turn by the standard per-turn reevaluation and never
			// got back in, falling to GOAL_EXPLORE instead - repeating
			// every time a fresh settler is delivered. See
			// transfergoalfrom_stale_agent_pointer memory.
			transferGoal->Add_Match(this, true, false, "Agent::Agent transfer-hint");
			transferGoal->Commit_Agent(this);

			// Commit_Agent can silently decline (IsNeededForGarrison() not
			// yet at the target, or - more often - this agent's strength
			// type doesn't actually reduce the goal's missing strength,
			// same "wrong unit-type mix" mechanism as the Todos Santos
			// GotoGoalTaskSolution case) without ever calling Set_Goal, so
			// Has_Any_Goal() stays false. Scheduler::Add_New_Agent's own
			// "if goal-less, let it compete freely" guard then runs
			// Add_New_Matches_For_Agent, which re-adds this exact goal as
			// a candidate and collides with the Plan Add_Match just
			// created above (confirmed via playtest: every DUPEMATCHDIAG
			// hit shows "agent has goal 0", i.e. this exact path). Undo
			// the Add_Match so an uncommitted agent is a clean candidate
			// again, matching what that guard already assumes.
			if (!Has_Any_Goal())
			{
				transferGoal->Remove_Match(this);
			}
		}
	}
}

Agent::Agent(const Agent & an_Original)
:
    m_squad_strength    (an_Original.m_squad_strength),
    m_goal              (NULL),                            // Pointer reference, different after a scheduler copy
    m_army              (an_Original.m_army),
    m_playerId          (an_Original.m_playerId),
    m_targetOrder       (an_Original.m_targetOrder),
    m_targetPos         (an_Original.m_targetPos),
    m_last_move_points  (an_Original.m_last_move_points),
    m_last_cargo_num    (an_Original.m_last_cargo_num),
    m_group_order_pending (an_Original.m_group_order_pending),
    m_order_given       (an_Original.m_order_given),
    m_squad_class       (an_Original.m_squad_class),
    m_agent_type        (an_Original.m_agent_type),
    m_can_be_executed   (true),                            // Bound to a goal, which is just a reference
    m_detached          (an_Original.m_detached),
    m_neededForGarrison (an_Original.m_neededForGarrison)  // Depends on location
{
}

Agent::~Agent()
{
// Nothing to delete, references only

	// Diagnostic: pairs with Agent::Agent(const Army&)'s own creation trace
	// above - m_army.m_id is a plain stored id, safe to read even if the
	// underlying ArmyData is already gone.
	DPRINTF(k_DBG_SCHEDULER, ("Agent::~Agent: destroying %x for army %x, player %d\n",
	        this, m_army.m_id, m_playerId));

	// Only clear it if it's still pointing to this agent - a copy made for
	// scheduler planning/snapshotting never claims the pointer in the first
	// place (see the copy constructor above), so its destructor must not
	// clear a still-live original agent's registration.
	if (m_army.IsValid() && m_army.AccessData()->GetAgent() == this)
	{
		m_army.AccessData()->SetAgent(NULL);
	}
}

Agent & Agent::operator = (const Agent & an_Original)
{
	Assert(false); // Hopefully not used
	if (this != &an_Original)
	{
		m_squad_class       = an_Original.m_squad_class;
		m_agent_type        = an_Original.m_agent_type;
		m_goal              = an_Original.m_goal;
		m_squad_strength    = an_Original.m_squad_strength;
		m_can_be_executed   = an_Original.m_can_be_executed;
		m_detached          = an_Original.m_detached;
		m_neededForGarrison = an_Original.m_neededForGarrison;
		m_army              = an_Original.m_army;
		m_playerId          = an_Original.m_playerId;
		m_targetOrder       = an_Original.m_targetOrder;
		m_targetPos         = an_Original.m_targetPos;
	}

	return *this;
}

SQUAD_CLASS Agent::Compute_Squad_Class()
{
	m_squad_class = SQUAD_CLASS_DEFAULT;

	if(Get_Is_Dead())
	{
		return m_squad_class;
	}

	bool   isspecial;
	bool   isstealth;
	sint32 maxattack;
	sint32 maxdefense;
	bool   cancapture;
	bool   haszoc;
	bool   canbombard;
	bool   canthrowparty;
	bool   canestablishembassy;
	sint32 transports;
	sint32 max;
	sint32 empty;

	bool   canTransport = m_army->GetCargo(transports, max, empty);
	bool   isEmpty      = max > 0 && max == empty;

	if(!m_army->HasCargo())
	{
		m_army->CharacterizeArmy(
		    isspecial,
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
		m_army->CharacterizeCargo(
		    isspecial,
		    isstealth,
		    maxattack,
		    maxdefense,
		    cancapture,
		    haszoc,
		    canbombard,
		    canthrowparty,
		    canestablishembassy);
	}

	m_squad_class |= k_Goal_SquadClass_CanExplore_Bit;

	if(isspecial)
		m_squad_class |= k_Goal_SquadClass_Special_Bit;

	if(isstealth)
		m_squad_class |= k_Goal_SquadClass_Stealth_Bit;

	if(maxattack > 0)
		m_squad_class |= k_Goal_SquadClass_CanAttack_Bit;

	if(maxdefense > 0 && !isEmpty && !isspecial)
		m_squad_class |= k_Goal_SquadClass_CanDefend_Bit;

	if(cancapture)
		m_squad_class |= k_Goal_SquadClass_CanCaptureCity_Bit;

	if(haszoc)
		m_squad_class |= k_Goal_SquadClass_HasZoc_Bit;

	if(canbombard)
		m_squad_class |= k_Goal_SquadClass_CanBombard_Bit;

	if(canTransport)
		m_squad_class |= k_Goal_SquadClass_CanTransport_Bit;

	if(canthrowparty)
		m_squad_class |= k_Goal_SquadClass_CanThrowParty_Bit;

	if(canestablishembassy)
		m_squad_class |= k_Goal_SquadClass_CanEstablishEmbassy_Bit;

	return m_squad_class;
}

const Squad_Strength & Agent::Compute_Squad_Strength()
{
	Assert(m_army.IsValid());

	if(!m_army->HasCargo())
	{
		m_squad_strength.Set_Army_Strength(m_army, true);
	}
	else
	{
		m_squad_strength.Set_Cargo_Strength(m_army);
	}

	return m_squad_strength;
}

void Agent::Log_Debug_Info(const int & log, const Goal * const goal) const
{
	if (!m_army.IsValid())
	{
		AI_DPRINTF(log, m_playerId, goal->Get_Goal_Type(), m_army.m_id, ("   Object Destroyed"));
		return;
	}

	MapPoint pos;
	m_army->GetPos(pos);

	AI_DPRINTF(log,
	           m_playerId,
	           goal != NULL ? goal->Get_Goal_Type() : -1,
	           -1,
	           ("\t\t   Agent: handle=%x,\tArmy name: %s,\tclass=%x,\t(x=%3d,y=%3d),\t (is_used=%d) \t (by_this=%d) \t (by_sub=%d) \t (garrison=%d) \t %20s (%2d units, %2d cargo) \t in %s\n",
	            m_army.m_id,
	            m_army->GetName(),
	            m_squad_class,
	            pos.x,
	            pos.y,
	            (m_goal ? 1 : 0),
	            ((m_goal == goal) ? 1 : 0),
	            ((goal != nullptr && m_goal == goal->GetSubGoal()) ? 1 : 0),
	            m_neededForGarrison ? 1 : 0,
	            g_theUnitDB->GetNameStr(m_army->Get(0).GetType()),
	            m_army->Num(),
	            m_army->GetCargoNum(),
	            Goal::GetTargetName(pos)
	           )
	          );

	AI_DPRINTF(log, -99, goal != NULL ? goal->Get_Goal_Type() : -1, m_army.m_id,
		("\t\t   -------\n"));
}

bool Agent::FindPathForTransportTasks(const uint32 & move_intersection, const MapPoint & dest_pos, const bool & check_dest, Path & found_path, sint32 additionalUnits)
{
	MapPoint start_pos;
	m_army->GetPos(start_pos);

	if(start_pos == dest_pos)
	{
		found_path.Clear();
		found_path.JustSetStart( start_pos );
		found_path.Restart( start_pos );
		return true;
	}

	if(m_army->CheckValidDestination(dest_pos))
	{
		found_path = Path(m_army->GetOrder(0)->m_path);
		return true;
	}

	float total_cost;
	double move_points;
	m_army->MinMovementPoints(move_points);

	// Water cost needs to be scaled by how the cargo's own speed compares
	// to the ship's, not just by the ship's speed - it is the cargo, not
	// the ship, that walks the land legs of the route after disembarking.
	// FindPathToPickUpCargo/FindPathToBoard route through here too, and
	// have no cargo to ask about yet; fall back to the ship-only ratio
	// (equivalent to assuming 100 move points of cargo) for those.
	double trans_max_r;
	if (m_army->HasCargo())
	{
		double cargo_move_points;
		m_army->CargoMinMovementPoints(cargo_move_points);
		trans_max_r = cargo_move_points / move_points;
	}
	else
	{
		trans_max_r = g_theConstDB->Get(0)->GetDefaultCargoMovePoints() / move_points;
	}

	if (RobotAstar2::s_aiPathing.FindPath( RobotAstar2::PATH_TYPE_TRANSPORT,
										   m_army,
										   move_intersection,
										   start_pos,
										   dest_pos,
										   check_dest,
										   static_cast<float>(trans_max_r),
										   found_path,
										   total_cost,
										   additionalUnits))
	{
		Assert(0 < found_path.Num());

		found_path.Start(start_pos);
		return true;
	}

	return false;
}

bool Agent::FindPath(const Army & army, const MapPoint & target_pos, const bool & check_dest, Path & found_path)
{
	if(army->CheckValidDestination(target_pos))
	{
		found_path = Path(army->GetOrder(0)->m_path);
		return true;
	}

	float total_cost = 0.0f;
	return FindPath(army, target_pos, check_dest, found_path, total_cost);
}

bool Agent::FindPath(const Army & army, const MapPoint & target_pos, const bool & check_dest, Path & found_path, float & total_cost)
{
	MapPoint start_pos;
	army->GetPos(start_pos);

	if ( start_pos == target_pos)
	{
		found_path.Clear();
		found_path.JustSetStart( start_pos );
		found_path.Restart( start_pos );
		return true;
	}

	double trans_max_r = 0.4;
	bool tmp_check_dest = check_dest;
	RobotAstar2::PathType path_type;
	uint32 move_union;

	if(army->HasCargo())
	{
		uint32 move_intersection1 = army->GetMovementType();
		uint32 move_intersection2 = army->GetCargoMovementType();

		move_union = move_intersection1 | move_intersection2;

		tmp_check_dest = false;
		path_type = !army->GetMovementTypeAir() ? RobotAstar2::PATH_TYPE_TRANSPORT : RobotAstar2::PATH_TYPE_AIRLIFT;
	}
	else
	{
		move_union = 0x0;
		path_type = RobotAstar2::PATH_TYPE_DEFENSIVE;
	}

	if (RobotAstar2::s_aiPathing.FindPath( path_type,
										   army,
										   move_union,
										   start_pos,
										   target_pos,
										   tmp_check_dest,
										   static_cast<float>(trans_max_r),
										   found_path,
										   total_cost ))
	{
		Assert(0 < found_path.Num());

		found_path.Start(start_pos);
		return true;
	}

	return false;
}

bool Agent::WasLastFindPathZocBlocked()
{
	return RobotAstar2::s_aiPathing.WasLastPretestZocBlocked();
}

bool Agent::WasLastFindPathExhausted()
{
	return RobotAstar2::s_aiPathing.WasLastSearchExhausted();
}

double Agent::GetRoundsPrecise(const MapPoint & pos, sint32 & cells) const
{
	double move_point_cost = 0.0;
	double min_move;

	if (Get_Pos() == pos)
	{
		cells = 0;
		return 0.0;
	}

#if 0
	// This would care about shallow water and the like but it is too slow.
	uint32 move_union = m_army->GetMovementType();
	if(m_army->HasCargo()
	&&!m_army->GetMovementTypeAir()
	){
		move_union |= m_army->GetCargoMovementType();
	}

	float cost = 0.0f;
	g_city_astar.FindCantEnterPenaltyDistance(m_playerId, Get_Pos(), pos, cost, cells, move_union);

	move_point_cost = static_cast<double>(cost);
	cells *= cells;
#endif

	if (g_theWorld && g_theWorld->GetNumPlanes() >= 2 && Get_Pos().z != pos.z && !m_army.GetMovementTypeAir())
	{
		MapPoint portal;
		sint32 portalDist = 0;
		if (!FindBestPortalToPlane(pos, portal, portalDist))
		{
			cells = -1;
			return 1.0e9;
		}
		double const movement = g_theConstDB->Get(0)->GetBeeLineMoveCostPerTile();
		double const distTiles = static_cast<double>(portalDist + 1);
		move_point_cost = movement * distTiles;
		cells = static_cast<sint32>(distTiles * distTiles);
	}
	else
	{
		cells = MapPoint::GetSquaredDistance(Get_Pos(), pos);
		if (cells > 0)
		{
			///Improvement of rounds evaluation (based on minimum cost point between
			///start and destination mappoints. - Calvitix
		//	Cell *          myCell      = g_theWorld->GetCell(pos);
		//	Cell *          otherCell   = g_theWorld->GetCell(Get_Pos());
			double const    movement    = g_theConstDB->Get(0)->GetBeeLineMoveCostPerTile();
			// Using just the two endpoint cells' terrain cost (commented out
			// below) is not accurate enough, since it says nothing about the
			// terrain in between them. Averaging every tile along the way
			// would fix that, but is too slow to do here.
			//  std::min(myCell->GetMoveCost(), otherCell->GetMoveCost());

			//ToDo : instead of a flat BeeLineMoveCostPerTile, compute the min of terrain costs (with implementation)
			move_point_cost = movement * sqrt(static_cast<double>(cells));
		}
	}

	m_army->MinMovementPoints(min_move);

	// That are bee line move cost not necessarily the real path cost around an island for a shallow water unit.
	return move_point_cost/min_move;
}

sint32 Agent::GetRounds(const MapPoint & pos, sint32 & cells) const
{
	return static_cast<sint32>(ceil(GetRoundsPrecise(pos, cells)));
}

bool Agent::CanReachContinentPair(const MapPoint & from, const MapPoint & to) const
{
	sint16 target_cont;
	sint16 my_continent;
	bool   origin_is_land;
	bool   target_is_land;

	g_theWorld->GetContinent( from, my_continent, origin_is_land );
	g_theWorld->GetContinent( to, target_cont, target_is_land );

	if(origin_is_land && target_is_land)
	{
		return (my_continent == target_cont) || g_theWorld->LandShareWater(my_continent, target_cont);
	}
	else if(!origin_is_land && !target_is_land)
	{
		return my_continent == target_cont;
	}
	else if(origin_is_land && !target_is_land)
	{
		return g_theWorld->IsLandNextToWater(my_continent, target_cont);
	}
	else
	{
		return g_theWorld->IsLandNextToWater(target_cont, my_continent);
	}
}

bool Agent::FindBestPortalToPlane(const MapPoint & target, MapPoint & outPortal, sint32 & outDist) const
{
	if(!g_theWorld || g_theWorld->GetNumPlanes() < 2)
		return false;

	MapPoint const origin = Get_Pos();
	if(origin.z == target.z)
		return false;

	bool found = false;
	sint32 bestDist = 0x7fffffff;
	sint32 const w = g_theWorld->GetWidth();
	sint32 const h = g_theWorld->GetHeight();

	for(sint32 x = 0; x < w; ++x)
	{
		for(sint32 y = 0; y < h; ++y)
		{
			MapPoint portalPos(x, y, origin.z);
			MapPoint twinPos;
			if(!g_theWorld->IsPairedTower(portalPos, twinPos) || twinPos.z != target.z)
				continue;

			if(!CanReachContinentPair(origin, portalPos))
				continue;
			if(!CanReachContinentPair(twinPos, target))
				continue;

			sint32 d = origin.NormalizedDistance(portalPos) + twinPos.NormalizedDistance(target);
			if(!found || d < bestDist)
			{
				found = true;
				bestDist = d;
				outPortal = portalPos;
			}
		}
	}

	if(found)
		outDist = bestDist;
	return found;
}

bool Agent::CanReachTargetContinent(const MapPoint & pos) const
{
	if(m_army.GetMovementTypeAir())
		return true;

	if(g_theWorld && g_theWorld->GetNumPlanes() >= 2 && Get_Pos().z != pos.z)
	{
		MapPoint portal;
		sint32 dist = 0;
		return FindBestPortalToPlane(pos, portal, dist);
	}

	return CanReachContinentPair(Get_Pos(), pos);
}

bool Agent::EstimateTransportUtility(const Agent_ptr transport, Utility & utility) const
{
	Assert(transport);
	utility = 0;

	sint32 cargoCapacity = m_army->NumUnitsCanMoveIntoThisTransport(*transport->m_army.GetData());
	if (cargoCapacity <= 0)
		return false;

	bool check_continents = !transport->m_army.GetMovementTypeAir();
	bool is_land;

	MapPoint trans_pos = transport->Get_Pos();
	if (check_continents)
	{
		sint16 trans_cont;
		sint16 my_continent;

		g_theWorld->GetContinent( Get_Pos(), my_continent, is_land );
		g_theWorld->GetContinent( trans_pos, trans_cont, is_land );

		if ( is_land )
		{
			if (!g_theWorld->LandShareWater( trans_cont, my_continent ))
				return false;
		}
		else
		{
			if (!g_theWorld->IsLandNextToWater(my_continent, trans_cont))
				return false;
		}
	}

	sint32 tile_count;
	sint32 trans_rounds = GetRounds(trans_pos, tile_count);

	size_t move_type_bonus = transport->m_army->CountMovementTypeSea() * 1000;

	utility = static_cast<sint32>(move_type_bonus + (trans_rounds * -100) - tile_count) /*+ cargoCapacity*100*/; // Could be added, but not needed

	AI_DPRINTF(k_DBG_SCHEDULER_DETAIL, m_army->GetOwner(), Get_Goal_Type(), -1,
	("\t\t%9x (%3d,%3d),\t%9x (%3d,%3d),\t%8d,\t%8d,\t%8d,\t%8d,\t%8d\t%20s\t%20s\n",
	this,                                          // This agent
	this->Get_Pos().x,                             // Agent pos.x
	this->Get_Pos().y,                             // Agent pos.y
	transport,                                     // Found transport
	transport->Get_Pos().x,                        // Transport pos.x
	transport->Get_Pos().y,                        // Transport pos.y
	utility,                                       // Transport utility
	move_type_bonus,                               // Movement bonus of transporter type
	trans_rounds,                                  // Distance to transporter (Square rooted quare distance), not identical with path distance
	tile_count,                                    // Rounds to target
	cargoCapacity,                                 // Empty slots for units
	g_theUnitDB->GetNameStr(m_army->Get(0).GetType()),
	g_theUnitDB->GetNameStr(transport->Get_Army()->Get(0).GetType())));

	return true;
}

#if 0
void Agent::Follow_Path(const Path & found_path, const sint32 & order_type)
{
	Assert(Get_Can_Be_Executed());

	Path *tmpPath = new Path(found_path);
	MapPoint target_pos = tmpPath->GetEnd();

	sint32 range = 0;
	if (order_type >= 0)
	{
		(void) g_theOrderDB->Get(order_type)->GetRange(range);
	}

	Assert(range < 10);

	while (range > 0)
	{
		tmpPath->SnipEnd();
		range--;
	}

	g_gevManager->AddEvent(GEV_INSERT_Tail,
	                       GEV_MoveOrder,
	                       GEA_Army, m_army,
	                       GEA_Path, tmpPath,
	                       GEA_MapPoint, target_pos,
	                       GEA_Int, (order_type == -1),
	                       GEA_End
	                      );

	Set_Target_Pos(target_pos);
	Set_Target_Order(order_type);
	Set_Can_Be_Executed(false);
}
#endif

void Agent::Execute_Order(const sint32 & order_type, const MapPoint & target_pos)
{
	Assert(Get_Can_Be_Executed());

	if (order_type < 0)
	{
		Set_Target_Order(-1);
		return;
	}

	Assert(order_type < g_theOrderDB->NumRecords());

	sint32 game_event = ArmyData::OrderToEvent(order_type);

	sint32 range = 0;
	(void) g_theOrderDB->Get(order_type)->GetRange(range);

	if (range > 0)
	{
		g_gevManager->AddEvent(GEV_INSERT_Tail,
		                       static_cast<GAME_EVENT>(game_event),
		                       GEA_Army, m_army,
		                       GEA_MapPoint, target_pos,
		                       GEA_End
		                      );

		Set_Target_Pos(target_pos);
	}
	else
	{
		g_gevManager->AddEvent(GEV_INSERT_Tail,
		                       static_cast<GAME_EVENT>(game_event),
		                       GEA_Army, m_army,
		                       GEA_End
		                      );

		MapPoint pos;
		m_army->GetPos(pos);
		Set_Target_Pos(pos);
	}

	Set_Target_Order(order_type);
	Set_Can_Be_Executed(false);
}

void Agent::Group_Order()
{
	Assert(Get_Can_Be_Executed());

	g_gevManager->AddEvent(GEV_INSERT_Tail,
	                       GEV_GroupOrder,
	                       GEA_Army, m_army,
	                       GEA_End
	                      );

	MapPoint pos;
	m_army->GetPos(pos);
	Set_Target_Pos(pos);
	Set_Can_Be_Executed(false);
}

void Agent::Group_With( Agent_ptr second_army )
{
	// TEMP DIAGNOSTIC (2026-12-01) - paired with ArmyData::GroupUnit's
	// own upos!=m_pos diagnostic. Confirms this call actually happens
	// for a given same-tile pair before blaming the later position
	// check - see that one's comment, same Semarang investigation.
	DPRINTF(k_DBG_GAMESTATE,
	    ("Agent::Group_With: army 0x%lx absorbing army 0x%lx (%d units)\n",
	     m_army.m_id, second_army->m_army.m_id, second_army->m_army->Num()));

	// Used to assert second_army->Get_Can_Be_Executed() here - valid
	// under the old invariant that Goal::GroupTroops() only ever
	// offered already-executable candidates. That invariant was
	// deliberately dropped (2026-11-27, see rally_unnecessary_delay
	// memory): an agent that was just given a successful move order
	// THIS SAME pass (clearing its own Get_Can_Be_Executed()) needs to
	// still be groupable on the immediate retry, once it's actually
	// arrived at the rally point - that's not a conflicting double-
	// action, just the normal "arrived, now merge" sequence landing in
	// the same turn instead of the next one. Confirmed safe to drop:
	// neither this nor the caller reads second_army's PRIOR
	// Get_Can_Be_Executed() value anywhere - both agents' flags are
	// unconditionally overwritten to false a few lines below regardless.

	Army army = second_army->m_army;

	for (sint32 unit_num = army.Num() - 1; unit_num >= 0; unit_num--)
	{
		const Unit & unit = army.Access(unit_num);

		g_gevManager->AddEvent(GEV_INSERT_Tail,
		                       GEV_GroupUnitOrder,
		                       GEA_Army, m_army,
		                       GEA_Unit, unit,
		                       GEA_End
		                      );
	}

	MapPoint pos;
	m_army->GetPos(pos);

	Set_Target_Pos(pos);
	Set_Can_Be_Executed(false);

	// Only second_army (the absorbed party, whose own identity is
	// going away) needs Get_Group_Order_Pending() - it's the one
	// whose per-unit transfer could get re-queued if re-selected while
	// still mid-merge (see this flag's own comment in agent.h).
	// Deliberately NOT set on "this" (the absorbing survivor, added
	// then removed 2026-11-27): confirmed via playtest that marking
	// both parties blocks the absorber from merging with anyone ELSE
	// later the same turn too, even though nothing about its own
	// identity is in flight - an army that already absorbed one
	// straggler earlier this turn should still be free to merge with
	// a second one, rather than waiting a full extra turn purely
	// because of its own earlier, unrelated merge. See
	// rally_unnecessary_delay memory.
	second_army->Set_Target_Pos(pos);
	second_army->Set_Can_Be_Executed(false);
	second_army->Set_Group_Order_Pending(true);

	const GoalRecord* rec = g_theGoalDB->Get(m_goal->Get_Goal_Type());

	const char * myText = rec->GetNameText();
	MBCHAR * myString   = new MBCHAR[strlen(myText) + 80];
	MBCHAR * goalString = new MBCHAR[strlen(myText) + 40];
	memset(goalString, 0, strlen(myText) + 40);
	memset(myString,   0, strlen(myText) + 80);

	for (uint8 myComp = 0; myComp < strlen(myText) - 5; myComp++)
	{
		goalString[myComp] = myText[myComp + 5];
	}

	MapPoint dest_pos = m_goal->Get_Target_Pos();

	sprintf(myString, "Grouping at (%d,%d) to %s %s (%d,%d)", pos.x, pos.y, goalString, m_goal->GetTargetName(), dest_pos.x, dest_pos.y);
	g_graphicsOptions->AddTextToArmy(m_army, myString, 220, m_goal->Get_Goal_Type(), m_goal);

	delete[] goalString;
	delete[] myString;
}

void Agent::Ungroup_Order()
{
	Assert(Get_Can_Be_Executed());

	g_gevManager->AddEvent(GEV_INSERT_Tail,
	                       GEV_UngroupOrder,
	                       GEA_Army, m_army,
	                       GEA_End
	                      );

	MapPoint pos;
	m_army->GetPos(pos);
	Set_Target_Pos(pos);
	Set_Can_Be_Executed(false);

	MBCHAR * myString = new MBCHAR[256];
	sprintf(myString, "Ungrouping at (%d,%d)", pos.x, pos.y);
	g_graphicsOptions->AddTextToArmy(m_army, myString, 220, Get_Goal_Type(), m_goal);
	delete[] myString;
}

void Agent::MoveIntoTransport()
{
	Assert(Get_Can_Be_Executed());

	g_gevManager->AddEvent(GEV_INSERT_Tail,
	                       GEV_BoardTransportOrder,
	                       GEA_Army, m_army,
	                       GEA_End
	                      );

	MapPoint pos;
	m_army->GetPos(pos);
	Set_Target_Pos(pos);
	Set_Can_Be_Executed(false);
}

void Agent::UnloadCargo()
{
	Assert(Get_Can_Be_Executed());

	MapPoint pos = m_army->RetPos();
	MapPoint pos2;
	sint32 cargoNum = m_army->GetCargoNum();

	if(cargoNum + g_theWorld->GetCell(pos)->GetNumUnits() > k_MAX_ARMY_SIZE)
	{
		for(
		    WORLD_DIRECTION d = NORTH;
		                    d < NOWHERE;
		                    d = (WORLD_DIRECTION)((sint32)d + 1)
		   )
		{
			if
			  (
			       pos.GetNeighborPosition(d, pos2)
			    && m_army->CargoCanEnter(pos2)
			    && cargoNum + g_theWorld->GetCell(pos2)->GetNumUnits() <= k_MAX_ARMY_SIZE
			  )
			{
				pos = pos2;
				break;
			}
		}
	}

	g_gevManager->AddEvent(GEV_INSERT_Tail,
	                       GEV_UnloadOrder,
	                       GEA_Army, m_army,
	                       GEA_MapPoint, pos,
	                       GEA_End
	                      );

	Set_Target_Pos(pos);
	Set_Can_Be_Executed(false);
}

sint32 Agent::DisbandObsoleteArmies()
{
	sint32 count = DisbandObsoleteUnits();

	if (count > 0)
	{
		AI_DPRINTF(k_DBG_SCHEDULER, m_army.GetOwner(), Get_Goal_Type(), -1, ("*** Disbanding Army: %s\n", m_army->GetName()));
		Log_Debug_Info(k_DBG_SCHEDULER, Get_Goal());
	}

	return count;
}

sint32 Agent::DisbandObsoleteUnits()
{
	sint32 unit_count = m_army.IsValid() ? m_army.Num() : 0;

	if (unit_count <= 0)
		return 0;

	if (!Get_Can_Be_Executed())
		return 0;

	if (IsNeededForGarrison())
		return 0;

	if (!m_army->IsObsolete())
		return 0;

	if (m_army->HasCargo())
		return 0;

	if (m_army->CanSettle())
		return 0;

	// This doesn't seem to be needed
//	if(Has_Any_Goal())
//		return 0;

	if(m_army->NumOrders() > 0)
		return 0;

	// NumOrders() alone no longer catches an army that was just given an
	// order THIS turn - Scheduler::Queue_Execute_Orders_For_Goal now
	// executes (and drains) a goal's orders per-goal, well before this
	// function ever runs, instead of the old blanket pass that used to
	// run after disbanding was considered. See Agent::Get_Order_Given()'s
	// own comment.
	if(Get_Order_Given())
		return 0;

	MapPoint    pos         = Get_Pos();
	sint32      power       =
	    MapAnalysis::GetMapAnalysis().GetPower(m_playerId, pos);
	sint32      threat      =
	    MapAnalysis::GetMapAnalysis().GetThreat(m_playerId, pos);

	if ( (power > 0) && ((threat/(double)power) > 1.0))
		return 0;

	if(unit_count > 1)
	{
		AI_DPRINTF(k_DBG_SCHEDULER, m_army.GetOwner(), Get_Goal_Type(), -1, ("*** Ungroup before disbanding Army: %s\n", m_army->GetName()));
		Ungroup_Order();
		return 0;
	}

	Unit        city_unit   = g_theWorld->GetCity(pos);

	if (city_unit.m_id == 0)
	{
		Unit nearestCity;
		MapPoint nearest_city_pos;
		sint32 nearest_distance = g_mp_size.x + g_mp_size.y;
		sint32 distance;
		bool found = false;

		// Get nearest own city
		/// @ToDo move this into its own method
		Assert(g_player[m_playerId]);
		UnitDynamicArray *city_list = g_player[m_playerId]->GetAllCitiesList();
		for (sint16 i = 0; i < city_list->Num(); i++)
		{
			city_unit = city_list->Access(i);

			if(g_theWorld->GetCell(city_unit.RetPos())->GetNumUnits() == k_MAX_ARMY_SIZE)
				continue;

			distance = MapPoint::GetSquaredDistance(city_unit.RetPos(), pos);
			if (distance < nearest_distance)
			{
				nearestCity      = city_unit;
				nearest_city_pos = city_unit.RetPos();
				nearest_distance = distance;
				found = true;
			}
		}

		Path found_path;
		if (found && FindPath(m_army, nearest_city_pos, true, found_path))
		{
			const OrderRecord *order_rec = CtpAi::GetDisbandArmyOrder();

			PerformOrderHere(order_rec, &found_path);
			MBCHAR * myString = new MBCHAR[255];
			sprintf(myString, "Move to DISBAND @ %s", nearestCity.CD()->GetName());
			g_graphicsOptions->AddTextToArmy(m_army, myString, 255, Get_Goal_Type(), m_goal);
		}
		return 0;
	}

	CityData *  city    = city_unit.GetCityData();
	Assert(city);

	CellUnitList city_units;
	g_theWorld->GetArmy(pos, city_units);
	sint32 remaining_defenders = city_units.Num() - unit_count;

	if (remaining_defenders < city->GetNeededGarrison())
		return 0;

	const OrderRecord *order_rec = CtpAi::GetDisbandArmyOrder();
	if(order_rec)
	{
		PerformOrder(order_rec);
		g_graphicsOptions->AddTextToArmy(m_army, "DISBAND", 255, Get_Goal_Type(), m_goal);
	}

	return unit_count;
}

void Agent::PerformOrderHere(const OrderRecord * order_rec, const Path * path, GAME_EVENT_INSERT priority)
{
	Assert(Get_Can_Be_Executed());

	m_army->PerformOrderHere(order_rec, path, priority);
	Set_Target_Order(order_rec->GetIndex());
	Set_Target_Pos(path->GetEnd());
	Set_Can_Be_Executed(false);
}

void Agent::PerformOrder(const OrderRecord * order_rec)
{
	Assert(Get_Can_Be_Executed());

	MapPoint pos;
	m_army->GetPos(pos);
	m_army->PerformOrder(order_rec);
	Set_Target_Order(order_rec->GetIndex());
	Set_Target_Pos(pos);
	Set_Can_Be_Executed(false);
}

void Agent::WaitHere(const MapPoint & goal_pos)
{
	if(Get_Can_Be_Executed())
	{
		Set_Can_Be_Executed(false);
		m_army->ClearOrders();

		MapPoint pos;
		m_army->GetPos(pos);
		MBCHAR * myString = new MBCHAR[255];
		sprintf(myString, "Waiting GROUP @ (%d,%d) to %s GO (%d,%d)", pos.x, pos.y, Goal::GetTargetName(Get_Target_Pos()), goal_pos.x, goal_pos.y);
		g_graphicsOptions->AddTextToArmy(m_army, myString, 220, Get_Goal_Type(), m_goal);
		delete[] myString;
	}
}

void Agent::ClearOrders()
{
	if(Has_Any_Goal())
	{
		m_army->ClearOrders();

		const GoalRecord* rec = g_theGoalDB->Get(m_goal->Get_Goal_Type());

		const char * myText = rec->GetNameText();
		MBCHAR * myString   = new MBCHAR[strlen(myText) + 80];
		MBCHAR * goalString = new MBCHAR[strlen(myText) + 40];
		memset(goalString, 0, strlen(myText) + 40);
		memset(myString,   0, strlen(myText) + 80);

		for(uint8 myComp = 0; myComp < strlen(myText) - 5; myComp++)
		{
			goalString[myComp] = myText[myComp + 5];
		}

		MapPoint pos;
		m_army->GetPos(pos);
		if(!m_goal->IsInvalid())
		{
			MapPoint dest_pos = m_goal->Get_Target_Pos();

			sprintf(myString, "Clearing oders at (%d,%d) for %s (%d,%d)", pos.x, pos.y, goalString, dest_pos.x, dest_pos.y);
		}
		else
		{
			sprintf(myString, "Clearing oders at (%d,%d) for %s (%d,%d)", pos.x, pos.y, goalString, m_targetPos.x, m_targetPos.y);
		}

		g_graphicsOptions->AddTextToArmy(m_army, myString, 220, m_goal->Get_Goal_Type(), m_goal);

		delete[] goalString;
		delete[] myString;
	}
}

bool Agent::HasMovePoints() const
{
	double movePoints;
	m_army->CurMinMovementPoints(movePoints);
	return movePoints >= 1.0;
}

