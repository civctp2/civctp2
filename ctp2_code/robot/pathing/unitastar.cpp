//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : A* algorithm for units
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
//
// PRINT_COSTS
//
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - Corrected movement rate of ships above tunnels.
// - m_queue_index used.
// - Straight line corrected for worlds that do not have X-wrapping.
// - Standardised min/max usage.
// - Added method to check if there is a danger along the path (for civilian
//   units). so units don't go near enemy cities (and can't be bombarded).
//   If no alternate path found, go on the first founded path. The method
//   considers a danger if the owner is less than neutral - Calvitix
// - Disabled Calvitix check for danger. If an army encounter something on
//   its way the goal should be reconsidered. - Feb. 21st 2005 Martin Gühmann
// - Updated for wrap correction.
// - Made Government modified for units work here. (July 29th 2006 Martin Gühmann)
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "UnitAstar.h"
#include "World.h"

#include "Path.h"

// Added by Calvitix
// Had to include those files to determine if the army encounters a possible
// danger on its way. Of course the is only danger if an enemy army is
// encountered and not an ally.
#include "Diplomat.h"
#include "AgreementMatrix.h"
#include "ArmyData.h"

#include "TerrainRecord.h"
#include "UnitData.h"
#include "ConstRecord.h"        // g_theConstDB

#include "UnseenCell.h"
#include "wonderutil.h"

#define MARK_UNUSED     0xcdcdcdcd

namespace
{
#if defined(_MSC_VER)
#pragma warning(disable:4309)
#endif
	// Will generate a truncation warning, but only once.
	sint16 const    MARK_UNUSED16   = static_cast<sint16>(MARK_UNUSED);
	sint32 const    MARK_UNUSED32   = static_cast<sint32>(MARK_UNUSED);
#if defined(_MSC_VER)
#pragma warning(default:4309)
#endif
}

UnitAstar::UnitAstar()
	: m_lastPretestZocBlocked(false)
	, m_lastSearchExhausted(false)
{
	ClearMem();
}

bool UnitAstar::IsMoveZOC(const MapPoint & start, const MapPoint & dest) const
{
	return g_theWorld->IsMoveZOC(m_owner, start, dest, true);
}

//----------------------------------------------------------------------------
//
// Name       : UnitAstar::StraightLine
//
// Description: Compute a straight path from start to destination.
//
// Parameters : start           : start
//              dest            : destination
//
// Globals    : -
//
// Returns    : bool            : a_path has meaning (i.e. we are not at the
//                                destination already).
//              a_path          : the computed straight line path
//
// Remark(s)  : Does not handle vertical (UP/DOWN) movements.
//
//----------------------------------------------------------------------------
bool UnitAstar::StraightLine
(
    const MapPoint &		start,
    const MapPoint &		dest,
    Path &					a_path
) const
{
	if(start == dest)
	{
		a_path.Clear();
		return false;
	}

	a_path.SetStart(start);

	// Shortest distance vector from start to dest, using XY coordinates, and
	// taking world wrap properties into account.
	MapPointData const		diff        = start.NormalizedSubtract(dest);
	WORLD_DIRECTION	const	dirX		= (diff.x > 0) ? EAST  : WEST;
	WORLD_DIRECTION const	dirY		= (diff.y > 0) ? SOUTH : NORTH;
	WORLD_DIRECTION	const	dirDiagonal	=
		(EAST == dirX) ? ((SOUTH == dirY) ? SOUTHEAST : NORTHEAST)
					   : ((SOUTH == dirY) ? SOUTHWEST : NORTHWEST);

	sint32					absdx		= abs(diff.x);
	sint32					absdy		= abs(diff.y);

	// Start with diagonal moves to make the path straight.
	for ( ;	(absdx > 0) && (absdy > 0); --absdx, --absdy)
	{
		a_path.AddDir(dirDiagonal);
	}

	// Pure X leftover - if any.
	for ( ; absdx > 0 ; absdx -=2)
	{
		a_path.AddDir(dirX);
	}

	// Pure Y leftover - if any.
	for ( ; absdy > 0 ; absdy -=2)
	{
		a_path.AddDir(dirY);
	}

	return true;
}

float UnitAstar::ComputeValidMoveCost(const MapPoint & pos, const Cell & cell) const
{
	if (m_move_intersection & k_Unit_MovementType_Air_Bit) {
		return static_cast<float>(g_theConstDB->Get(0)->GetMoveAirCost());
	}

	bool const is_tunnel_and_boat = g_theWorld->IsTunnel(pos) &&
			((m_move_intersection & k_Unit_MovementType_Sea_Bit) ||
			(m_move_intersection & k_Unit_MovementType_ShallowWater_Bit));
	if (is_tunnel_and_boat)
	{
		// The cost the boat would pay for this terrain if it ignored the
		// tunnel improvement, i.e. the terrain's base movement cost.
		sint32 const icost_without_tunnel = g_theWorld->GetCell(pos)->GetBaseMoveCosts();
		return std::min(m_army_minmax_move, static_cast<float>(icost_without_tunnel));
	}

	return std::min(m_army_minmax_move, static_cast<float>(cell.GetMoveCost()));
}

bool UnitAstar::CanMoveIntoTransports(const MapPoint & dest)
{
	static CellUnitList tmp_transports;
	if (m_army.m_id == (0))
	{
		return false;
	}
	else
	{
		return m_army.CanMoveIntoTransport(dest, tmp_transports);
	}
}

bool UnitAstar::CanSpaceLaunch() const
{
	return (m_army.m_id != 0) && m_army->CanSpaceLaunch();
}

bool UnitAstar::CanSpaceLand() const
{
	return (m_army.m_id != 0) && m_army->CanSpaceLand();
}

bool UnitAstar::CheckUnexplored(const MapPoint & prev, const MapPoint & pos, const Cell & the_prev_cell,
		const Cell & the_pos_cell, float & cost, bool & is_zoc, ASTAR_ENTRY_TYPE & entry, bool & can_enter) const
{
	if (m_no_bad_path)
		return false;

	if (!m_is_robot)
	{
		if (!g_player[m_owner]->IsExplored(pos))
		{
			const uint32 unlimitedUnitBits = k_Unit_MovementType_Air_Bit | k_Unit_MovementType_Sea_Bit;
			if ((m_move_intersection & unlimitedUnitBits) != 0 || (m_move_union == unlimitedUnitBits)) {
				cost = k_MOVE_UNEXPLORED_UNLIMITED_UNITS_COST;
			} else {
				cost = k_MOVE_UNEXPLORED_COST;
			}
			can_enter = true;
			return true;
		}
	}

	return false;
}

bool UnitAstar::CheckUnits(
		const MapPoint   & prev,
		const MapPoint   & pos,
		const Cell       & the_prev_cell,
		const Cell       & the_pos_cell,
		float            & cost,
		bool             & is_zoc,
		bool             & can_be_zoc,
		ASTAR_ENTRY_TYPE & entry,
		bool             & can_enter
)
{
	if (the_pos_cell.GetCity().m_id != 0)
	{
		if (the_pos_cell.GetCity().GetOwner() != m_owner)
		{
			return false;
		}
	}

	CellUnitList * dest_army = the_pos_cell.UnitArmy();

	if (dest_army && (0 < dest_army->Num()))
	{
		if(m_is_robot || dest_army->IsVisible(m_owner))
		{
			PLAYER_INDEX dest_owner = dest_army->GetOwner();
			// GetOwner() returns PLAYER_UNASSIGNED rather than crashing when
			// the cell's first unit is a stale handle to a unit killed
			// earlier this same event-processing step (see
			// CellUnitList::GetOwner). That sentinel isn't a real foreign
			// owner - treating it as one here fed PLAYER_UNASSIGNED into
			// Diplomat::HasWarOrDesiresPreemptivelyWith()/Player::HasWarWith(),
			// tripping that function's own Assert(0 <= otherPlayer).
			if (dest_owner != m_owner && dest_owner != PLAYER_UNASSIGNED)
			{
				if (m_is_zero_attack)
				{
					cost = k_ASTAR_BIG;
					can_enter = false;
					entry = ASTAR_BLOCKED;

					return true;
				}
				else if (pos != m_dest)
				{
					if(m_is_robot && m_army_can_expel_stealth && dest_army->CanBeExpelled())
					{
						return false;
					}
					else if(m_is_robot && Diplomat::GetDiplomat(m_owner).HasWarOrDesiresPreemptivelyWith(dest_owner) &&
						m_army_strength.HasEnough(Squad_Strength(pos), true))
					{
						can_enter = true;
						can_be_zoc = false;
						return false;
					}
					else
					{
						cost = k_ASTAR_BIG;
						can_enter = false;
						entry = ASTAR_BLOCKED;

						return true;
					}
				}
				else
				{
					can_be_zoc = false;
				}
			}
			else
			{
				can_be_zoc = false;

				if (pos == m_dest)
				{
					if (CanMoveIntoTransports(m_dest))
					{
						cost = static_cast<float>(g_theConstDB->Get(0)->GetMoveEnterTransportCost());
						entry = ASTAR_CAN_ENTER;
						can_enter = true;
						return true;
					}
					else if(m_isTransporter)
					{
						return false;
					}
				}

				if(
				   (     m_check_dest
				    ||
				       (!m_check_dest
				     &&  pos != m_dest
				       )
				   )
				&&  k_MAX_ARMY_SIZE - dest_army->Num() < m_nUnits && pos != m_army->RetPos()
				  )
				{
					cost = k_ASTAR_BIG;
					can_enter = false;
					entry = ASTAR_BLOCKED;
					return true;
				}
			}
		}
	}

	return false;
}

bool UnitAstar::CheckHisCity(const MapPoint & prev, const MapPoint & pos, const Cell & the_prev_cell,
		const Cell & the_pos_cell, CityData * the_pos_city, float & cost, bool & is_zoc, ASTAR_ENTRY_TYPE & entry,
		bool & can_enter)
{
	if (the_pos_city)
	{
		if (the_pos_city->GetOwner() != m_owner)
		{
			if (m_is_robot || the_pos_cell.GetCity().GetVisibility() & (0x01 << m_owner))
			{
				if (pos == m_dest)
				{
					if ((m_move_intersection & k_Unit_MovementType_Air_Bit) ||
						(m_move_intersection & k_Unit_MovementType_Sea_Bit) ||
						(m_move_intersection & k_Unit_MovementType_ShallowWater_Bit))
					{
						cost = ComputeValidMoveCost(pos, the_pos_cell);
						can_enter = true;
						return true;
					}
					else if (m_is_zero_attack)
					{
						cost = k_ASTAR_BIG;
						can_enter = false;
						entry = ASTAR_BLOCKED;
						return true;
					}
					else
					{
						cost = ComputeValidMoveCost(pos, the_pos_cell);
						can_enter = true;
						return true;
					}
				}
				else
				{
					cost = k_ASTAR_BIG;
					can_enter = false;
					entry = ASTAR_BLOCKED;
					return true;
				}
			}
		}
	}

	return false;
}

bool UnitAstar::CheckHeight(const MapPoint & prev, const MapPoint & pos, const Cell & the_prev_cell,
				const Cell & the_pos_cell, float & cost, bool & is_zoc, ASTAR_ENTRY_TYPE & entry, bool & can_enter)
{
	return false;
}

bool UnitAstar::CheckMyCity(const MapPoint & prev, const MapPoint & pos, const Cell & the_prev_cell,
				const Cell & the_pos_cell, CityData * the_pos_city, float & cost, bool & is_zoc,
				ASTAR_ENTRY_TYPE & entry, bool & can_enter)
{
	if (!the_pos_city)
		return false;

	if (the_pos_city->GetOwner() == m_owner)
	{
		cost = ComputeValidMoveCost(pos, the_pos_cell);
		can_enter = true;
		return true;
	}

	return false;
}

bool UnitAstar::CheckMoveUnion(const MapPoint & prev, const MapPoint & pos, const Cell & the_prev_cell,
				const Cell & the_pos_cell, float & cost, bool & is_zoc, bool can_be_zoc, ASTAR_ENTRY_TYPE & entry,
				bool & can_enter)
{
	if (m_army.m_id != 0)
	{
		if (m_army.CanEnter(pos))
		{
			cost = ComputeValidMoveCost(pos, the_pos_cell);
			can_enter = true;
		}
		else
		{
			cost = k_ASTAR_BIG;
			can_enter = false;
			entry = ASTAR_BLOCKED;
		}
	}
	else
	{
		if( (m_move_union & k_Unit_MovementType_Land_Bit)
		&&  (m_move_union & k_Unit_MovementType_Mountain_Bit)
		){
			if ((!the_pos_cell.CanEnter(k_Unit_MovementType_Land_Bit)) &&
				(!the_pos_cell.CanEnter(k_Unit_MovementType_Mountain_Bit)))
			{
				cost = k_ASTAR_BIG;
				can_enter = false;
				entry = ASTAR_BLOCKED;
				return true;
			}
		}
		else if (m_move_union & k_Unit_MovementType_Land_Bit)
		{
			if (!the_pos_cell.CanEnter(k_Unit_MovementType_Land_Bit))
			{
				cost = k_ASTAR_BIG;
				can_enter = false;
				entry = ASTAR_BLOCKED;
				return true;
			}
		}
		else if (m_move_union & k_Unit_MovementType_Mountain_Bit)
		{
			if (!the_pos_cell.CanEnter(k_Unit_MovementType_Mountain_Bit))
			{
				cost = k_ASTAR_BIG;
				can_enter = false;
				entry = ASTAR_BLOCKED;
				return true;
			}
		}

		if ((m_move_union & k_Unit_MovementType_Sea_Bit) ||
			(m_move_union & k_Unit_MovementType_ShallowWater_Bit))
		{
			if ((!the_pos_cell.CanEnter(k_Unit_MovementType_Sea_Bit)) &&
				(!the_pos_cell.CanEnter(k_Unit_MovementType_ShallowWater_Bit)))
			{
				cost = k_ASTAR_BIG;
				can_enter = false;
				entry = ASTAR_BLOCKED;
				return true;
			}
		}
		else if (m_move_union & k_Unit_MovementType_Sea_Bit)
		{
			if (!the_pos_cell.CanEnter(k_Unit_MovementType_Sea_Bit))
			{
				cost = k_ASTAR_BIG;
				can_enter = false;
				entry = ASTAR_BLOCKED;
				return true;
			}
		}
		else if (m_move_union & k_Unit_MovementType_ShallowWater_Bit)
		{
			if (!the_pos_cell.CanEnter(k_Unit_MovementType_ShallowWater_Bit))
			{
				cost = k_ASTAR_BIG;
				can_enter = false;
				entry = ASTAR_BLOCKED;
				return true;
			}
		}

		if (m_move_union & k_Unit_MovementType_Space_Bit)
		{
			if (!the_pos_cell.CanEnter(k_Unit_MovementType_Space_Bit))
			{
				cost = k_ASTAR_BIG;
				can_enter = false;
				entry = ASTAR_BLOCKED;
				return true;
			}
		}

		if (m_move_union & k_Unit_MovementType_Trade_Bit)
		{
			if (!the_pos_cell.CanEnter(k_Unit_MovementType_Trade_Bit))
			{
				cost = k_ASTAR_BIG;
				can_enter = false;
				entry = ASTAR_BLOCKED;
				return true;
			}
		}

		if (can_be_zoc && IsMoveZOC(prev, pos) &&
		    !IsBeachLanding(prev,pos,m_move_intersection)
		   )
		{
			is_zoc = true;
			cost = k_ASTAR_BIG;
			can_enter = false;
			entry = ASTAR_RETRY_DIRECTION;
		}
		else
		{
			is_zoc = false;
			cost = ComputeValidMoveCost(pos, the_pos_cell);
			can_enter = true;
		}
	}

	return true;
}

bool UnitAstar::CheckMoveIntersection(const MapPoint & prev, const MapPoint & pos, const Cell & the_prev_cell,
		const Cell & the_pos_cell, float & cost, bool & is_zoc, const bool can_be_zoc, ASTAR_ENTRY_TYPE & entry,
		bool & can_enter)
{
	if (m_move_intersection & k_Unit_MovementType_Air_Bit)
	{
		cost = static_cast<float>(g_theConstDB->Get(0)->GetMoveAirCost());
		can_enter = true;
	}
	else if (the_pos_cell.CanEnter(m_move_intersection))
	{
		if (can_be_zoc && IsMoveZOC(prev, pos) &&
			!IsBeachLanding(prev,pos,m_move_intersection))
		{
			is_zoc = true;
			cost = k_ASTAR_BIG;
			can_enter = false;
			entry = ASTAR_RETRY_DIRECTION;
		}
		else
		{
			is_zoc = false;
			cost = ComputeValidMoveCost(pos, the_pos_cell);
			can_enter = true;
		}
	}
	else
	{
		cost = k_ASTAR_BIG;
		can_enter = false;
		entry = ASTAR_BLOCKED;
	}

	return true;
}

bool UnitAstar::EntryCost(const MapPoint &prev, const MapPoint &pos,
                            float &cost, bool &is_zoc, ASTAR_ENTRY_TYPE &entry)
{
	entry = ASTAR_CAN_ENTER;

	bool can_be_zoc = !m_ignore_zoc;

	if(m_ignore_zoc)
	{
		is_zoc = false;
	}

	if(!g_theWorld->IsXwrap()) {
		sint16 w = (sint16)g_theWorld->GetXWidth();

		sint32 adjX1 = (prev.x + (prev.y / 2)) % w;
		sint32 adjX2 = (pos.x  + (pos.y  / 2)) % w;

		if((adjX1 == 0 && adjX2 == (w - 1)) ||
		   (adjX2 == 0 && adjX1 == (w - 1))) {
			cost = k_ASTAR_BIG;
			entry = ASTAR_BLOCKED;
			return false;
		}
	}

	if (prev.z != pos.z)
	{
		MapPoint pairedPos;
		if (g_theWorld->GetNumPlanes() < 2 ||
		    !CanSpaceLaunch() ||
		    !CanSpaceLand() ||
		    !g_theWorld->IsPairedTower(prev, pairedPos) ||
		    pairedPos != pos)
		{
			cost = k_ASTAR_BIG;
			entry = ASTAR_BLOCKED;
			return false;
		}

		Cell * destCell = g_theWorld->GetCell(pos);
		if (!destCell || destCell->GetNumUnits() > (k_MAX_ARMY_SIZE - m_nUnits))
		{
			cost = k_ASTAR_BIG;
			entry = ASTAR_BLOCKED;
			return false;
		}

		CellUnitList * destArmy = g_theWorld->GetArmyPtr(pos);
		if (destArmy && destArmy->GetOwner() != m_owner)
		{
			cost = k_ASTAR_BIG;
			entry = ASTAR_BLOCKED;
			return false;
		}

		cost = 10;
		is_zoc = false;
		entry = ASTAR_CAN_ENTER;
		return true;
	}

	if (!m_check_dest  &&
		pos == m_dest)
	{
		cost = 10;
		entry = ASTAR_CAN_ENTER;
		return true;
	}

	is_zoc = false;
	bool can_enter = false;
	Cell * cell = g_theWorld->AccessCell(prev);
	Assert(cell);
	Cell & the_prev_cell = *cell;
	cell = g_theWorld->AccessCell(pos);
	Assert(cell);
	Cell & the_pos_cell = *cell;

	uint32 origEnv = the_pos_cell.GetEnv();
	sint16 origMove = sint16(the_pos_cell.GetMoveCost());

	UnseenCellCarton ucell;
	bool restore = false;
	if(!m_is_robot)
	{
		if(g_player[m_owner]->GetLastSeen(pos, ucell))
		{
			// Ugly
			the_pos_cell.SetEnvFast(ucell.m_unseenCell->GetEnv());
			the_pos_cell.SetMoveCost(double(ucell.m_unseenCell->GetMoveCost()));
			restore = true;
		}
	}

#define RESTORE if(restore) {the_pos_cell.SetEnvFast(origEnv); the_pos_cell.SetMoveCost(double(origMove)); }

	if (CheckUnexplored(prev, pos, the_prev_cell, the_pos_cell, cost, is_zoc, entry, can_enter))
	{
		RESTORE;
		return can_enter;
	}

	if (CheckUnits(prev, pos, the_prev_cell, the_pos_cell, cost, is_zoc, can_be_zoc, entry, can_enter))
	{
		RESTORE;
		return can_enter;
	}

	CityData *the_pos_city = NULL;
	if (the_pos_cell.GetCity().m_id !=  0)
	{
		the_pos_city = the_pos_cell.GetCity().GetData()->GetCityData();
	}

	if (CheckHisCity(prev, pos, the_prev_cell, the_pos_cell, the_pos_city,
					 cost, is_zoc, entry, can_enter)) {RESTORE; return can_enter; }

	if (CheckHeight(prev, pos, the_prev_cell, the_pos_cell,
					cost, is_zoc, entry, can_enter)) {RESTORE; return can_enter; }

	if (CheckMyCity(prev, pos, the_prev_cell, the_pos_cell, the_pos_city,
					cost, is_zoc, entry, can_enter)) {RESTORE; return can_enter; }

	if (m_move_union != 0)
	{
		if (CheckMoveUnion(prev, pos, the_prev_cell, the_pos_cell, cost, is_zoc, can_be_zoc, entry,
						   can_enter)) {RESTORE; return can_enter; }
	}
	else
	{
		if (CheckMoveIntersection(prev, pos, the_prev_cell, the_pos_cell, cost, is_zoc, can_be_zoc, entry,
								  can_enter)) {RESTORE; return can_enter; }
	}

	RESTORE;

	cost = k_ASTAR_BIG;
	entry = ASTAR_BLOCKED;
	return false;
}

float UnitAstar::EstimateFutureCost(const MapPoint &pos, const MapPoint &dest)
{
	if (m_move_intersection & k_Unit_MovementType_Air_Bit)
	{
		return static_cast<float>(g_theConstDB->Get(0)->GetMoveAirCost() * pos.NormalizedDistance(dest));
	}

	return Astar::EstimateFutureCost(pos, dest);
}

void UnitAstar::RecalcEntryCost(AstarPoint *parent, AstarPoint *node, float &new_entry_cost,
    bool &new_is_zoc, ASTAR_ENTRY_TYPE &new_entry)
{
	bool can_be_zoc = true;
	bool can_enter;
	Cell *the_prev_cell = g_theWorld->AccessCell(parent->m_pos);
	Cell *the_pos_cell = g_theWorld->AccessCell(node->m_pos);
	if (CheckMoveIntersection(parent->m_pos, node->m_pos,
	    *the_prev_cell, *the_pos_cell, new_entry_cost, new_is_zoc,
	       can_be_zoc, new_entry, can_enter)) return;

	DecayOrtho(parent, node, new_entry_cost);
}

void UnitAstar::InitArmy(const Army &army, sint32 &nUnits,
    uint32 &move_intersection,  uint32 &move_union, float &army_minmax_move)
{
    sint32 i;

    move_intersection = 0xffffffff;
    nUnits = army.Num();

    m_can_space_land = true;
    m_is_zero_attack = true;
    m_army_can_expel_stealth = false;
    const UnitRecord *rec=NULL;
    for (i=0; i<nUnits; i++) {
        move_intersection &= army[i].GetMovementType();

        rec = army[i].GetDBRec();
        if (!rec->GetSpaceLand()) {
            m_can_space_land = false;
        }

        if (rec->GetCanExpel()) {
            m_army_can_expel_stealth = true;
        }

        if (0 < army[i].GetAttack()) {
            m_is_zero_attack = false;
        }

    }

    UnitDynamicArray* cargo_list;
    m_is_cargo_pod = false;
    m_cargo_pod_intersection = 0xffffffff;
    sint32 j;
    sint32 num_carried;
    if (m_can_space_land) {
        for (i=0; i<nUnits; i++) {

            if (army[i].GetDBRec()->GetCargoPod()) {


                m_is_cargo_pod = true;

                num_carried = army[i].GetNumCarried();
                cargo_list = army[i].GetData()->GetCargoList();

                for (j=0; j<num_carried; j++) {
                    m_cargo_pod_intersection &= cargo_list->Get(j).GetMovementType();
                }
            }
        }
    }

    move_union = 0;
    if (move_intersection == 0) {
        for (i=0; i<nUnits; i++) {
            move_union |= army[i].GetMovementType();
        }
		if((move_union & k_Unit_MovementType_ShallowWater_Bit) &&
		   wonderutil_GetAllBoatsDeepWater(g_player[army.GetOwner()]->m_builtWonders)) {
			move_union |= k_Unit_MovementType_Sea_Bit;
		}
    } else {
		if((move_intersection & k_Unit_MovementType_ShallowWater_Bit) &&
		   wonderutil_GetAllBoatsDeepWater(g_player[army.GetOwner()]->m_builtWonders)) {
			move_intersection |= k_Unit_MovementType_Sea_Bit;
		}
	}

    army_minmax_move = 1000000000.;

    for (i = 0; i < nUnits; i++)
    {
        army_minmax_move = std::min<float>
                            (army_minmax_move, static_cast<float>(army[i].GetMaxMovePoints()));
    }

    Assert (move_intersection || move_union);
}

void UnitAstar::InitSearch(const MapPoint &start, const PLAYER_INDEX owner,
    const MapPoint &dest, Path &good_path, bool &is_broken_path, Path &bad_path)
{
	bad_path.Clear();
	good_path.Clear();

	is_broken_path  = false;
	m_owner         = owner;
	m_is_robot      = Player::IsThisPlayerARobot(owner);
	m_dest          = dest;
	m_start         = start;
	m_mask_alliance = g_player[owner]->GetMaskAlliance();
	m_max_dir       = NOWHERE;
}

bool UnitAstar::EnterPathPoints(Path &a_path, MapPoint &old)
{
    static MapPoint pos;
    float cost;
    bool is_zoc;
	ASTAR_ENTRY_TYPE entry;

    a_path.Start(old);
    a_path.Next(pos);
    for ( ; !a_path.IsEnd(); a_path.Next(pos)) {
        if (EntryCost(old, pos, cost, is_zoc, entry)) {
            if (entry!= ASTAR_CAN_ENTER) {
                return false;
            }
           old = pos;
        } else {
           return false;
        }
    }
    if (old != pos) {
        if (EntryCost(old, pos, cost, is_zoc, entry)) {
            if (entry != ASTAR_CAN_ENTER) {
                return false;
            }
           old = pos;
        } else {
            return false;
        }
    }
    return true;
}

bool UnitAstar::FindVisionEdge(Path &a_path, MapPoint &old) const
{
	static MapPoint pos;

    a_path.Start(old);
    a_path.Next(pos);

    sint32 ao;
    CellUnitList *a = NULL;
    for ( ; !a_path.IsEnd(); a_path.Next(pos)) {
        if (g_player[m_owner]->IsExplored(pos)) {
            a = g_theWorld->GetArmyPtr(pos);

            if (a && (0 < a->Num())) {
      			if(a->IsVisible(m_owner)) {
	    			ao = a->GetOwner();
		    		if (ao != m_owner) {
                        continue;
                    }
                }
            }

            old = pos;
        } else {
           return false;
        }
    }
    if (old != pos) {
        if (g_player[m_owner]->IsExplored(pos)) {
            a = g_theWorld->GetArmyPtr(pos);

            if (a && (0 < a->Num())) {
      			if(a->IsVisible(m_owner)) {
	    			ao = a->GetOwner();
		    		if (ao != m_owner) {
                        return true;
                    }
                }
            }

            old = pos;
        } else {
            return false;
        }
    }
    return true;
}

bool UnitAstar::FindBrokenPath(const MapPoint &start, const MapPoint &dest,
    Path &good_path, Path &bad_path, float &total_cost)
{
    StraightLine(start, dest, bad_path);

    Assert(0<bad_path.Num());
    if (bad_path.Num() < 1) {
       return false;
    }

    static MapPoint no_enter_pos;
    if (EnterPathPoints(bad_path, no_enter_pos))
    {
        good_path = bad_path;
        bad_path.Clear();
    }
    else
    {
        sint32 nodes_opened = 0;
        sint32 cutoff       = Astar_MaxSearchNodes();

        if (Astar::FindPath(start, no_enter_pos, good_path, total_cost, false, cutoff, nodes_opened))
        {
            bad_path.ClipStartToCurrent();
        }
        else
        {
            good_path.Clear();
        }
    }

    return true;
}

sint32 UnitAstar::GetMaxDir(MapPoint &pos) const
{
	if (g_theWorld->GetNumPlanes() >= 2 && CanSpaceLaunch() && CanSpaceLand())
	{
		MapPoint pairedPos;
		if (g_theWorld->IsPairedTower(pos, pairedPos))
		{
			return PLANE_CROSSING;
		}
	}
	return SOUTH;
}

bool UnitAstar::PretestDest_Enterable(const MapPoint &start, const MapPoint &dest)
{
	if (m_move_intersection)
	{
		if(m_check_dest && !g_theWorld->HasCity(dest))
		{
			if(!g_theWorld->CanEnter(dest, m_move_intersection))
			{
				if (m_army.m_id == (0))
				{
					return false;
				}
				else
				{
					CellUnitList tmp_transports;
					return m_army.CanMoveIntoTransport(dest, tmp_transports);
				}
			}
		}
	}

	return true;
}

bool UnitAstar::PretestDest_HasRoom(const MapPoint & start, const MapPoint & dest)
{
	CellUnitList * dest_army = g_theWorld->GetArmyPtr(dest);

	if (dest_army && m_check_dest)
	{
		if (m_owner == dest_army ->GetOwner())
		{
			if (k_MAX_ARMY_SIZE < (m_nUnits + dest_army->Num()))
			{
				if (!CanMoveIntoTransports(dest))
				{
					return false;
				}
			}
		}
		else if (m_is_zero_attack && !g_theWorld->HasCity(dest) && dest_army->IsVisible(m_owner))
		{
			return false;
		}
	}

	return true;
}

bool UnitAstar::PretestDest_SameLandContinent(const MapPoint & start, const MapPoint & dest) const
{
	if (start.z != dest.z && g_theWorld->GetNumPlanes() >= 2 && CanSpaceLaunch() && CanSpaceLand())
	{
		return true;
	}

	const uint32 landBits = k_Unit_MovementType_Land_Bit | k_Unit_MovementType_Mountain_Bit;
	const uint32 nonLandBits = k_Unit_MovementType_Air_Bit | k_Unit_MovementType_Space_Bit
			| k_Unit_MovementType_Sea_Bit | k_Unit_MovementType_ShallowWater_Bit;
	if (((m_move_intersection & landBits) != 0) && ((m_move_intersection & nonLandBits) == 0))
	{
		sint16  start_cont_number;
		bool    start_is_land;
		g_theWorld->GetContinent(start, start_cont_number, start_is_land);

		sint16  dest_cont_number;
		bool    dest_is_land;
		g_theWorld->GetContinent(dest, dest_cont_number, dest_is_land);

		/// @todo More logical to return false when any of the 2 is not land?
		///       How about cities?
		if(start_is_land && dest_is_land)
		{
			if(start_cont_number != dest_cont_number)
			{
				return false;
			}
		}
	}

	return true;
}

bool UnitAstar::PretestDest_SameWaterContinent(const MapPoint & start, const MapPoint & dest) const
{
	if (start.z != dest.z && g_theWorld->GetNumPlanes() >= 2 && CanSpaceLaunch() && CanSpaceLand())
	{
		return true;
	}

	// Was accidentally given a copy of PretestDest_SameLandContinent's
	// land-only gate during a "clean code" refactor (7c16b5ea0), instead
	// of its own water-only one - the original Activision code gated
	// this on the mover being purely naval (Sea/ShallowWater, nothing
	// else), not purely land. That silently disabled this check for
	// every real ship, since a ship's Sea_Bit made the copied gate's
	// nonLandBits-must-be-0 requirement always fail.
	const uint32 waterBits = k_Unit_MovementType_Sea_Bit | k_Unit_MovementType_ShallowWater_Bit;
	const uint32 nonWaterBits = k_Unit_MovementType_Air_Bit | k_Unit_MovementType_Space_Bit
	                           | k_Unit_MovementType_Land_Bit | k_Unit_MovementType_Mountain_Bit;
	if (((m_move_intersection & waterBits) != 0) && ((m_move_intersection & nonWaterBits) == 0))
	{
		bool   start_is_land;
		bool    dest_is_land;
		sint16 start_cont_number;
		sint16  dest_cont_number;

		g_theWorld->GetContinent(start, start_cont_number, start_is_land);
		g_theWorld->GetContinent(dest, dest_cont_number, dest_is_land);

		/// @todo More logical to return false when any of the 2 is not water?
		///       How about cities?
		if(!start_is_land
		&& !dest_is_land
		&& (start_cont_number != dest_cont_number)
		){
			return false;
		}
	}
	return true;
}

bool UnitAstar::PretestDest_ZocEnterable(const MapPoint &start, const MapPoint &dest)
{
	if (m_ignore_zoc) return true;

	MapPoint neighbor;

	for (sint32 i = 0; i <= SOUTH; i++)
	{
		if (!dest.GetNeighborPosition(WORLD_DIRECTION(i), neighbor)) continue;

		if ((start.x == neighbor.x) && (start.y == neighbor.y))
		{
			// This neighbor direction IS the actual start->dest move being
			// evaluated, not just a candidate approach tile to vet - skip
			// the occupancy/ownership checks below (they exist to judge
			// OTHER tiles we'd have to stand on first, not our own current
			// position) and go straight to the real question: is this one
			// specific edge itself ZOC-blocked? Previously this returned
			// true unconditionally, assuming "already adjacent" meant
			// "ZOC can't be a problem" - which missed the classic ZOC
			// corner-cut case (an enemy adjacent to both start and dest
			// blocking the direct move between two otherwise-fine tiles).
			if (!IsMoveZOC(neighbor, dest))
			{
				return true;
			}
			continue;
		}

		if (!PretestDest_Enterable(start, neighbor)) continue;

		CellUnitList * the_army = g_theWorld->GetArmyPtr(neighbor);

		if (the_army)
		{
			if (m_owner !=  the_army->GetOwner())
			{
				if
				  (
				       m_is_robot
				    && Diplomat::GetDiplomat(m_owner).HasWarOrDesiresPreemptivelyWith(the_army->GetOwner())
				    && m_army_strength.HasEnough(Squad_Strength(dest), true)
				  )
				{
					return true;
				}
				else
				{
					continue;
				}
			}

			if ((m_nUnits + the_army->Num()) <= k_MAX_ARMY_SIZE)
			{
				return true;
			}
			else
			{
				continue;
			}
		}

		if(g_theWorld->HasCity(neighbor))
		{
			if (g_theWorld->GetCity(neighbor).GetOwner() == m_owner)
			{
				return true;
			}
			else
			{
				if
				  (
				       m_is_robot
				    && Diplomat::GetDiplomat(m_owner).HasWarOrDesiresPreemptivelyWith(g_theWorld->GetCity(neighbor).GetOwner())
				    && m_army_strength.HasEnough(Squad_Strength(dest), true)
				  )
				{
					return true;
				}
				else
				{
					continue;
				}
			}
		}

		if (!IsMoveZOC(neighbor, dest))
		{
			return true;
		}
	}

	return false;
}

bool UnitAstar::PretestDest(const MapPoint &start, const MapPoint &dest)
{
	m_lastPretestZocBlocked = false;

	if (!m_is_robot)
	{
		if (!g_player[m_owner]->IsExplored(dest))
		{
			DPRINTF(k_DBG_ASTAR, ("PATHFIND_DIAG: PretestDest rejected dest (%d,%d): not explored\n", dest.x, dest.y));
			return false;
		}
	}

	if (!PretestDest_Enterable(start, dest))
	{
		DPRINTF(k_DBG_ASTAR, ("PATHFIND_DIAG: PretestDest rejected dest (%d,%d): not enterable\n", dest.x, dest.y));
		return false;
	}
	if (!PretestDest_HasRoom(start, dest))
	{
		DPRINTF(k_DBG_ASTAR, ("PATHFIND_DIAG: PretestDest rejected dest (%d,%d): no room\n", dest.x, dest.y));
		return false;
	}
	if (!PretestDest_SameLandContinent(start, dest))
	{
		DPRINTF(k_DBG_ASTAR, ("PATHFIND_DIAG: PretestDest rejected dest (%d,%d): different land continent\n", dest.x, dest.y));
		return false;
	}
	if (!PretestDest_SameWaterContinent(start, dest))
	{
		DPRINTF(k_DBG_ASTAR, ("PATHFIND_DIAG: PretestDest rejected dest (%d,%d): different water continent\n", dest.x, dest.y));
		return false;
	}
	if (!PretestDest_ZocEnterable(start, dest))
	{
		DPRINTF(k_DBG_ASTAR, ("PATHFIND_DIAG: PretestDest rejected dest (%d,%d): every approach is zone-of-control blocked\n", dest.x, dest.y));
		m_lastPretestZocBlocked = true;
		return false;
	}

	return true;
}

bool UnitAstar::FindPath(Army &army,  MapPoint const & start,
    const PLAYER_INDEX owner, MapPoint const & dest, Path &good_path,
    bool &is_broken_path, Path &bad_path, float &total_cost)
{
	return FindPath(army, start, owner, dest, good_path, is_broken_path, bad_path, total_cost, false);
}

bool UnitAstar::FindPath(Army &army,  MapPoint const & start,
    const PLAYER_INDEX owner, MapPoint const & dest, Path &good_path,
    bool &is_broken_path, Path &bad_path, float &total_cost,
    const bool no_bad_path)

{
	sint32 nUnits;
	uint32 move_intersection;
	uint32 move_union;

	InitArmy (army, nUnits, move_intersection, move_union, m_army_minmax_move);

	sint32 cutoff       = Astar_MaxSearchNodes();
	sint32 nodes_opened = 0;
	bool result = FindPath(army, nUnits, move_intersection, move_union,
	                       start, owner, dest, good_path, is_broken_path, bad_path,
	                       total_cost, no_bad_path, cutoff, nodes_opened,
	                       true);

	return result;

}

bool UnitAstar::FindPath(
		const Army         & army,
		sint32               nUnits,
		uint32               move_intersection,
		uint32               move_union,
		const MapPoint     & start,
		const PLAYER_INDEX   owner,
		const MapPoint     & dest,
		Path               & good_path,
		bool               & is_broken_path,
		Path               & bad_path,
		float              & total_cost,
		const bool           no_bad_path,
		const sint32         cutoff,
		sint32             & nodes_opened,
		const bool         & check_dest)
{
	// Reset first: if this search returns before the assignment further
	// down (e.g. start == dest), callers must not read a previous search's
	// result as this one's.
	m_lastSearchExhausted = false;

	if (start == dest) {
		return false;
	}

	m_army_strength.Set_Army_Strength(army, m_isTransporter);
	m_army                = army;
	m_nUnits              = nUnits;
	m_move_intersection   = move_intersection;
	m_move_union          = move_union;
	m_check_dest          = check_dest;
	m_can_be_cargo_podded = false;
	m_no_bad_path         = no_bad_path;
	m_ignore_zoc          = ((m_army.m_id != 0) && m_army.IsIgnoresZOC());

	InitSearch(start, owner, dest, good_path, is_broken_path, bad_path);
	Assert(VerifyMem());

	bool result;
	bool const pretestPassed = PretestDest(start, dest);
	bool const searchSucceeded = pretestPassed &&
			Astar::FindPath(start, dest, good_path, total_cost, false, cutoff, nodes_opened);

	// "Exhausted" covers both a pretest rejection (a definitive no, no
	// search run at all) and a search that explored every reachable node
	// without reaching the destination. Only a run that stopped at the
	// node budget leaves the outcome inconclusive; callers use this to
	// tell an expected "no path right now" apart from a possible
	// pathfinder bug. Left untouched by ClearMem(), same as
	// m_lastPretestZocBlocked.
	m_lastSearchExhausted = !pretestPassed ||
	                        (!searchSucceeded && nodes_opened < cutoff);
	if (searchSucceeded) {
		result = true;
	} else {
		DPRINTF(k_DBG_ASTAR, ("PATHFIND_DIAG: UnitAstar::FindPath failed from (%d,%d) to (%d,%d): %s, army 0x%lx move_union 0x%x move_intersection 0x%x, nodes_opened %d of cutoff %d (%s)\n",
		                                 start.x, start.y, dest.x, dest.y,
		                                 pretestPassed ? "PretestDest passed, full A* search failed"
		                                               : "rejected by PretestDest before searching",
		                                 m_army.m_id, move_union, move_intersection,
		                                 nodes_opened, cutoff,
		                                 nodes_opened >= cutoff ? "hit node budget, search may have been cut short"
		                                                        : "search exhausted the reachable area on its own"));
		if (no_bad_path) {
			result = false;
		} else {
			result = FindBrokenPath(start, dest, good_path, bad_path, total_cost);
			is_broken_path = true; // That should depend on result
		}
	}

	ClearMem();
	return result;
}

bool UnitAstar::IsBeachLanding(const MapPoint &prev,
							   const MapPoint &pos,
							   const uint32 &m_move_intersection)
{
	if (m_move_intersection & k_Unit_MovementType_Air_Bit)
		return false;

	if ((m_move_intersection & k_Unit_MovementType_Sea_Bit ||
		 m_move_intersection & k_Unit_MovementType_ShallowWater_Bit) &&
		(m_move_intersection & k_Unit_MovementType_Land_Bit ||
		 m_move_intersection & k_Unit_MovementType_Mountain_Bit))
	{
		uint32  prev_move   = g_theWorld->GetMovementType(prev);
		uint32  pos_move    = g_theWorld->GetMovementType(pos);

		if ((prev_move & k_Unit_MovementType_Sea_Bit ||
			 prev_move & k_Unit_MovementType_ShallowWater_Bit) &&
			(pos_move & k_Unit_MovementType_Land_Bit ||
			 pos_move & k_Unit_MovementType_Mountain_Bit))
			return true;
	}
	return false;
}

void UnitAstar::ClearMem()
{
	m_move_union                  = MARK_UNUSED;
	m_move_intersection           = MARK_UNUSED;
	m_max_dir                     = MARK_UNUSED;
	m_mask_alliance               = MARK_UNUSED;
	m_dest.x                      = MARK_UNUSED16;
	m_dest.y                      = MARK_UNUSED16;
	m_start.x                     = MARK_UNUSED16;
	m_start.y                     = MARK_UNUSED16;
	m_owner                       = MARK_UNUSED;
	m_nUnits                      = MARK_UNUSED;
	m_army.m_id                   = MARK_UNUSED;
	m_army_minmax_move            = -9999999.0f;
	m_can_space_land              = false;
	m_can_be_cargo_podded         = false;
	m_army_strength               = Squad_Strength();
	m_isTransporter               = false;
}

bool UnitAstar::VerifyMem() const
{
	if (m_move_union          == MARK_UNUSED)   return false;
	if (m_move_intersection   == MARK_UNUSED)   return false;
	if (m_max_dir             == MARK_UNUSED32) return false;
	if (m_mask_alliance       == MARK_UNUSED)   return false;
	if (m_dest.x              == MARK_UNUSED16) return false;
	if (m_dest.y              == MARK_UNUSED16) return false;
	if (m_start.x             == MARK_UNUSED16) return false;
	if (m_start.y             == MARK_UNUSED16) return false;
	if (m_owner               == MARK_UNUSED32) return false;
	if (m_nUnits              == MARK_UNUSED32) return false;
	if (m_army.m_id           == MARK_UNUSED)   return false;
	if (m_army_minmax_move    == -9999999.0f)   return false;

	return true;
}

bool UnitAstar::CheckIsDangerForPos(const MapPoint & pos)
{
	Diplomat & diplomat = Diplomat::GetDiplomat(m_owner);
	const bool isCivilian = m_army->IsCivilian();

	MapPoint neighbor;
	MapPoint start = m_army->RetPos();

	for(sint32 i = 0; i <= SOUTH; i++)
	{
		if (!pos.GetNeighborPosition(WORLD_DIRECTION(i), neighbor)) continue;

		if (neighbor == start || neighbor == m_dest)
		{
			continue;
		}

		//Check for hostile army
		CellUnitList * the_army = g_theWorld->GetArmyPtr(neighbor);

		if (the_army && the_army->CanAttackOrBombard())
		{
			const PLAYER_INDEX owner     = the_army->GetOwner();
			const bool         isVisible = m_army->IsVisible(owner);
			if (m_owner != owner)
			{
				ai::Regard baseRegard = diplomat.GetBaseRegard(owner);
				sint32 turnsatwar = AgreementMatrix::s_agreements.TurnsAtWar(m_owner, owner);
				if (baseRegard <= NEUTRAL_REGARD || turnsatwar >= 0)
				{
					if((isCivilian && isVisible) || (!m_army_strength.HasEnough(Squad_Strength(neighbor)) && isVisible) || the_army->CanBombardTargetType(*m_army.GetData()))
					{
						return true;
					}
				}
			}
		}
	}

	return false;
}
