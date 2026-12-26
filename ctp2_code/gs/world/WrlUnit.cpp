//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Handling of impact of units on the world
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
// - Wrap computation corrected.
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "World.h"

#include "Cell.h"
#include "ObjPool.h"
#include "QuadTree.h"
#include "Unit.h"
#include "player.h"
#include "SelItem.h"
#include "installationtree.h"
#include "UnitData.h"
#include "cellunitlist.h"
#include "network.h"
#include "WonderRecord.h"
#include "net_info.h"
#include "UnitPool.h"
#include "CityInfluenceIterator.h"

#include "wonderutil.h"

extern QuadTree<Unit> *g_theUnitTree;

extern bool player_isEnemy(PLAYER_INDEX me, PLAYER_INDEX him);
extern UnitPool *g_theUnitPool;

bool World::InsertUnit (const MapPoint &pos, Unit &id, UnitDynamicArray *revealedUnits)
{
	Assert(!id.IsCity());
	g_theUnitTree->Insert(id);
	id.DoVision(revealedUnits);

	bool result;
	if(id.IsCity()) {
		GetCell(pos)->SetCity(id);
		result = true;
	} else {
		result = GetCell(pos)->InsertUnit(id);
	}

	// Paired with the RemoveUnitReference log below so the two can be
	// grepped by pos to reconstruct the add/remove sequence for a cell
	// when Unit::RemoveAllReferences's RemoveUnitReference failure fires.
	DPRINTF(k_DBG_GAMESTATE, ("World::InsertUnit: id: 0x%lx pos (%d,%d) result %d\n",
							  id.m_id, pos.x, pos.y, result));

	return result;
}

sint32 World::RemoveUnitReference (const MapPoint &pos, const Unit &id)
{
	g_theUnitTree->Remove(id);

	sint32 result = GetCell(pos)->RemoveUnitReference(id);

	// Paired with the InsertUnit log above so the two can be grepped by
	// pos to reconstruct the add/remove sequence for a cell when
	// Unit::RemoveAllReferences's RemoveUnitReference failure fires.
	DPRINTF(k_DBG_GAMESTATE, ("World::RemoveUnitReference: id: 0x%lx pos (%d,%d) result %d\n",
							  id.m_id, pos.x, pos.y, result));

	return result;
}

sint32 World::GetEmptyTransports(const MapPoint pos, CellUnitList &transports, const PLAYER_INDEX &owner)
{
	Cell *ptr = GetCell(pos);

	transports.Clear();

	sint32 n = ptr->GetNumUnits();
	for (sint32 i=0; i<n; i++)
	{
		// AccessUnit(i) is a raw CellUnitList array read, not a pool lookup -
		// a unit killed earlier this same event-processing step can still be
		// sitting there even though its UnitData was already freed (same
		// class as CellUnitList::GetOwner's stale defender). GetOwner()
		// below has no guard of its own and null-derefs on a freed unit.
		if (!ptr->AccessUnit(i).IsValid())
			continue;

		// Owner check added: a tile can momentarily hold a foreign unit
		// invisible to us (fog of war doesn't block a zero-attack mover
		// from sharing a tile with an unseen foreign unit - see
		// UnitAstar::PretestDest_HasRoom's IsVisible() gate). Without this
		// check a foreign unit sharing the tile could get silently
		// auto-boarded onto our transport by CanCarry()'s pure type check -
		// see army_list_desync_boardtransport memory.
		//
		// Validity check added: this cell's m_unit_army (same underlying
		// CellUnitList Happy::CalcMartialLaw hit) can carry a stale id for
		// a unit already removed from the pool - see
		// github_issue_480_unitdead_trigger_revalidate memory. GetOwner()
		// -> GetData()->GetOwner() dereferences NULL for such an id.
		if (!ptr->AccessUnit(i).IsValid())
		{
			continue;
		}

		if (ptr->AccessUnit(i).GetOwner() == owner &&
		    0 < ptr->AccessUnit(i).GetCargoCapacity())
		{
			transports.Insert(ptr->AccessUnit(i));
		}
	}

	return transports.Num();
}

void World::GetArmy(const MapPoint &pos, CellUnitList &al)

{
	GetCell(pos)->GetArmy(al);
}

BOOL World::IsCellZoc(const PLAYER_INDEX &owner, const MapPoint &pos,
                      const BOOL is_check_only_visible)
{
	CellUnitList *a;
	sint32 i;

	if (is_check_only_visible) {
		if (g_player[owner]->IsVisible(pos) == FALSE) {
			return FALSE;
		}
	}

	a = GetArmyPtr(pos);

	if(!a)
		return FALSE;

	sint32 n = a->Num();
	if (n < 1)
		return FALSE;

	if (!player_isEnemy(owner, a->GetOwner()))
		return FALSE;

	if(is_check_only_visible && !a->IsVisible(owner)) {

		return FALSE;
	}

	for (i=0; i<n; i++) {
		if (!a->Get(i).IsNoZoc()) {
			if(!is_check_only_visible ||
			   a->Get(i).GetVisibility() & (1 << owner)) {
				return TRUE;
			}
		}
	}
	return FALSE;
}

BOOL World::IsMoveZOC(PLAYER_INDEX owner, const MapPoint &start,
                      const MapPoint &dest, const BOOL is_check_only_visible)
{
#if 1
	Cell *toCell = GetCell(dest);
	CellUnitList *toUnits = toCell->UnitArmy();
	const bool checkVisibility = is_check_only_visible &&
	                             (!g_player[owner]->IsRobot() ||
	                              (g_network.IsClient() && g_network.IsLocalPlayer(owner)));
	if(toUnits) {
		if(toUnits->GetOwner() == owner &&
		   toUnits->ExertsZOC()) {

			return FALSE;
		} else if(toUnits->GetOwner() != owner &&
		          (!checkVisibility || (g_player[owner]->IsVisible(dest) && toUnits->IsVisible(owner)))) {

			return FALSE;
		}
	}
	if(toCell->GetCity().m_id != (0)) {

		return FALSE;
	}

	uint32 fromZoc = GetCell(start)->m_zoc;
	uint32 ownerMask = (~(1 << owner)) & (~(g_player[owner]->mask_alliance));
	if(!(fromZoc & ownerMask)) {

		return FALSE;
	}

	uint32 toZoc = GetCell(dest)->m_zoc;
	if(!((toZoc & fromZoc) & ownerMask)) {

		return FALSE;
	}

	if(!checkVisibility) {

		return TRUE;
	}


	UnitDynamicArray startUnits;
	GetAdjacentUnits(startUnits, start);
	sint32 i;
	BOOL canSeeStartUnit = FALSE;
	for(i = 0; i < startUnits.Num(); i++) {
		if(startUnits[i].GetOwner() != owner &&
		   (startUnits[i].GetVisibility() & (1 << owner)) &&
		   !startUnits[i].IsNoZoc()) {
			canSeeStartUnit = TRUE;
			break;
		}
	}

    UnitDynamicArray city_list;
    if (!canSeeStartUnit) {
        city_list.Clear();
        GetAdjacentCities(city_list, start);
	    for(i = 0; i < city_list.Num(); i++) {
		    if(city_list[i].GetOwner() != owner &&
		       (city_list[i].GetVisibility() & (1 << owner))){
			    canSeeStartUnit = TRUE;
			    break;
		    }
	    }
    }

	if(!canSeeStartUnit)
		return FALSE;

	UnitDynamicArray destUnits;
	GetAdjacentUnits(destUnits, dest);
	for(i = 0; i < destUnits.Num(); i++) {
		if(destUnits[i].GetOwner() != owner &&
		   (destUnits[i].GetVisibility() & (1 << owner)) &&
		   !destUnits[i].IsNoZoc())
			return TRUE;
	}

    city_list.Clear();
    GetAdjacentCities(city_list, dest);
	for(i = 0; i < city_list.Num(); i++) {
		if(city_list[i].GetOwner() != owner &&
		   (city_list[i].GetVisibility() & (1 << owner))){
            return TRUE;
		}
	}

	return FALSE;

#else
    if (!start.IsNextTo(dest)) {
        return FALSE;
    }

    WORLD_DIRECTION dir = start.GetNeighborDirection(dest);
    static MapPoint left, right;

    CellUnitList *a = GetArmyPtr(dest);
    if (a && 0 < a->Num()) {
        return FALSE;
    }

    switch (dir) {
    case NORTH:
        if(start.GetNeighborPosition(NORTHWEST, right)) {
			if (IsCellZoc(owner, right, is_check_only_visible))
				return TRUE;
		}
        if(start.GetNeighborPosition(NORTHEAST, left)) {
			if (IsCellZoc(owner, left, is_check_only_visible))
				return TRUE;
		}
        break;
    case NORTHEAST:
        if(start.GetNeighborPosition(NORTH, right)) {
			if (IsCellZoc(owner, right, is_check_only_visible))
				return TRUE;
		}
        if(start.GetNeighborPosition(NORTHWEST, right)) {
			if (IsCellZoc(owner, right, is_check_only_visible))
				return TRUE;
		}

        if(start.GetNeighborPosition(EAST, left)) {
			if (IsCellZoc(owner, left, is_check_only_visible))
				return TRUE;
		}
        if(start.GetNeighborPosition(SOUTHEAST, left)) {
			if (IsCellZoc(owner, left, is_check_only_visible))
				return TRUE;
		}
        break;
    case EAST:
		if(start.GetNeighborPosition(NORTHEAST, right)) {
			if (IsCellZoc(owner, right, is_check_only_visible))
				return TRUE;
		}
        if(start.GetNeighborPosition(SOUTHEAST, left)) {
			if (IsCellZoc(owner, left, is_check_only_visible))
				return TRUE;
		}
        break;
    case SOUTHEAST:
        if(start.GetNeighborPosition(NORTHEAST, right)) {
			if (IsCellZoc(owner, right, is_check_only_visible))
				return TRUE;
		}
        if(start.GetNeighborPosition(EAST, right)) {
			if (IsCellZoc(owner, right, is_check_only_visible))
				return TRUE;
		}

        if(start.GetNeighborPosition(SOUTH, left)) {
			if (IsCellZoc(owner, left, is_check_only_visible))
				return TRUE;
		}
        if(start.GetNeighborPosition(SOUTHWEST, left)) {
			if (IsCellZoc(owner, left, is_check_only_visible))
				return TRUE;
		}
        break;
    case SOUTH:
        if(start.GetNeighborPosition(SOUTHEAST, right)) {
			if (IsCellZoc(owner, right, is_check_only_visible))
				return TRUE;
		}
        if(start.GetNeighborPosition(SOUTHWEST, left)) {
			if (IsCellZoc(owner, left, is_check_only_visible))
				return TRUE;
		}
        break;
    case SOUTHWEST:
        if(start.GetNeighborPosition(SOUTHEAST, right)) {
			if (IsCellZoc(owner, right, is_check_only_visible))
				return TRUE;
		}
        if(start.GetNeighborPosition(SOUTH, right)) {
			if (IsCellZoc(owner, right, is_check_only_visible))
				return TRUE;
		}

        if(start.GetNeighborPosition(WEST, left)) {
			if (IsCellZoc(owner, left, is_check_only_visible))
				return TRUE;
		}
        if(start.GetNeighborPosition(NORTHWEST, left)) {
			if (IsCellZoc(owner, left, is_check_only_visible))
				return TRUE;
		}
        break;
    case WEST:
        if(start.GetNeighborPosition(SOUTHWEST, right)) {
			if (IsCellZoc(owner, right, is_check_only_visible))
				return TRUE;
		}
        if(start.GetNeighborPosition(NORTHWEST, left)) {
			if (IsCellZoc(owner, left, is_check_only_visible))
				return TRUE;
		}
        break;
    case NORTHWEST:
        if(start.GetNeighborPosition(SOUTHWEST, right)) {
			if (IsCellZoc(owner, right, is_check_only_visible))
				return TRUE;
		}
        if(start.GetNeighborPosition(WEST, right)) {
			if (IsCellZoc(owner, right, is_check_only_visible))
				return TRUE;
		}

        if(start.GetNeighborPosition(NORTH, left)) {
			if (IsCellZoc(owner, left, is_check_only_visible))
				return TRUE;
		}
		if(start.GetNeighborPosition(NORTHEAST, left)) {
			if (IsCellZoc(owner, left, is_check_only_visible))
				return TRUE;
		}
        break;
	case UP:
	case DOWN:
		return FALSE;
		break;
    default:
        Assert(0);
    }

    return FALSE;
#endif
}

bool World::GetTopVisibleUnit (const MapPoint &pos, Unit &top) const
{
	sint32 looking_player = g_selected_item->GetVisiblePlayer();
	return GetTopVisibleUnit (looking_player, pos, top, true);
}

bool World::GetTopVisibleUnit (const sint32 looking_player, const MapPoint &pos, Unit &top, bool includeCities) const
{
	Cell *c;

	top.m_id = (0);
	c = GetCell(pos);

	if(includeCities)
	{
		if (c->GetCity().IsValid())
		{
			top = c->GetCity();
			return true;
		}
	}

	if(c->GetNumUnits() > 0)
	{
		PLAYER_INDEX s_player;
		ID s_item;
		SELECT_TYPE s_state;
		Army selectedArmy;
		g_selected_item->GetTopCurItem(s_player, s_item, s_state);
		if(s_state == SELECT_TYPE_LOCAL_ARMY &&
		   s_player == looking_player )
		{
			selectedArmy = s_item;
			static MapPoint spos;
			selectedArmy.GetPos(spos);
			if(spos == pos)
			{
				top = selectedArmy.GetTopVisibleUnit(looking_player);
				return top.IsValid();
			}
		}

		top = c->UnitArmy()->GetTopVisibleUnit(looking_player);
		return top.IsValid();
	}

	return false;
}

bool World::GetTopVisibleUnitNotCity(const MapPoint &pos, Unit &top) const
{
	sint32 player = g_selected_item->GetVisiblePlayer();
	return GetTopVisibleUnit(player, pos, top, false);
}

bool World::GetTopRadarUnit(const MapPoint &pos, Unit &top) const
{
	Cell *c;
	top.m_id = (0);
	c = GetCell(pos);
	bool hasGlobalRadar;
	if(g_player[g_selected_item->GetVisiblePlayer()])
	{
		hasGlobalRadar = wonderutil_GetGlobalRadar(
			g_player[g_selected_item->GetVisiblePlayer()]->m_builtWonders);
	}
	else
	{
		hasGlobalRadar = false;
	}
	uint32 playerMask = 1 << g_selected_item->GetVisiblePlayer();
	if(c->GetCity().IsValid() &&
	   ((c->GetCity().AccessData()->GetRadarVisibility() & playerMask ) ||
		(c->GetCity().AccessData()->GetEverVisible() & playerMask) ||
		hasGlobalRadar))
	{
		top = c->GetCity();
		return true;
	}

	sint32 n = c->GetNumUnits();
	for(sint32 i = 0; i < n; i++)
	{
		if(!c->AccessUnit(i).IsValid())
		{
			if(g_network.IsClient())
			{
				g_network.RequestResync(RESYNC_INVALID_UNIT, "radar.invalid-unit unit=%08x at=%d,%d",
					c->AccessUnit(i).m_id, pos.x, pos.y);
				return false;
			}
			Assert(false);
			return false;
		}

		if((c->AccessUnit(i).GetRadarVisibility() & playerMask) ||
		   (c->AccessUnit(i).GetVisibility() & playerMask) ||
		   hasGlobalRadar)
		{
			top = c->AccessUnit(i);
			return top.m_id != (0);
		}
	}
	return false;
}

bool World::GetSecondUnit (const MapPoint &pos, Unit &second) const
{
	Cell *c = GetCell(pos);

	sint32 n = c->GetNumUnits();
	if (n > 1)
	{
		second = c->AccessUnit(n-2);

		return true;
	}

	return false;
}

CellUnitList * World::GetArmyPtr(const MapPoint &pos)
{
	return (GetCell(pos)->UnitArmy());
}

#ifdef _DEBUG
extern sint32 g_is_debug_map_color;
#endif

void World::AddZOC(const MapPoint &pos, sint32 player)
{
	GetCell(pos)->m_zoc |= (1 << player);
}

void World::RemoveZOC(const MapPoint &pos, sint32 player)
{
	GetCell(pos)->m_zoc &= ~(1 << player);
}

void World::AddOtherArmyZOC(const MapPoint &pos, sint32 player, const Army &a,
							const Unit &notThisCity)
{
	Cell *cell = GetCell(pos);

	if(cell->GetCity().m_id != 0 &&
	   cell->GetCity().GetOwner() == player &&
	   cell->GetCity().m_id != notThisCity.m_id) {
		cell->m_zoc |= (1 << player);
		return;
	}

	CellUnitList * cunits = cell->UnitArmy();
	if (cunits && cunits->Access(0).IsValid())
	{
		if (    (cunits->CanEnter(pos))
		     && (cunits->GetOwner() == player)
		   )
		{
			for (sint32 i = cunits->Num() - 1; i >= 0; i--)
			{
				if (    ((*cunits)[i].GetArmy() != a )
				     && !(*cunits)[i].IsNoZoc())
				{
					cell->m_zoc |= (1 << player);
					return;
				}
			}
		}
	}

	if(AdjacentToZOCUnit(pos, player, a, notThisCity)) {
		cell->m_zoc |= (1 << player);
#ifdef _DEBUG


#endif
	}
}

//----------------------------------------------------------------------------
//
// Name       : World::AdjacentToZOCUnit
//
// Description: Check whether a position is restricted by a ZoC
//              (zone of control) of a player.
//
// Parameters : cpos            : position to check
//              player          : player to generate the ZoC
//              notThisArmy     : army to skip when determining ZoC
//              notThisCity     : city to skip when determining ZoC
//
// Globals    : -
//
// Returns    : BOOL            : cpos is under ZoC by player
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
BOOL World::AdjacentToZOCUnit(const MapPoint &cpos, sint32 player, const Army &notThisArmy, const Unit &notThisCity)
{
	for (int dir = 0; dir <= NOWHERE; ++dir)
	{
		OrthogonalPoint	testXY(cpos);
		testXY.Move(WORLD_DIRECTION(dir));
		if (testXY.IsValid())
		{
			MapPoint const	wpos	= testXY.GetRC();
			Unit			city	= GetCell(wpos)->GetCity();

			if (city.m_id == 0)
			{
				CellUnitList * units	= GetCell(wpos)->m_unit_army;
				if (units && units->GetOwner() == player && units->CanEnter(cpos))
				{
					for (sint32 i = units->Num() - 1; i >= 0; i--)
					{
						if (!units->Access(i).IsNoZoc() && units->Access(i).GetArmy() != notThisArmy)
							return TRUE;
					}
				}
			}
			else if (city != notThisCity &&
			         city.GetOwner() == player &&
			         g_theWorld->CanEnter(cpos, city.GetMovementType())
					)
			{
				return TRUE;
			}
		}
	}

	return FALSE;
}

//----------------------------------------------------------------------------
//
// Name       : World::GetAdjacentCities
//
// Description: Create a list of cities that are next to a position.
//
// Parameters : cpos        : position to check
//
// Globals    : -
//
// Returns    : city_list   : list of cities adjacent to cpos
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
void World::GetAdjacentCities(UnitDynamicArray &city_list, const MapPoint &cpos)
{
	city_list.Clear();

	for (int dir = 0; dir <= NOWHERE; ++dir)
	{
		OrthogonalPoint testXY(cpos);
		testXY.Move(WORLD_DIRECTION(dir));
		if (testXY.IsValid())
		{
			MapPoint const	wpos		= testXY.GetRC();
			Cell * 			cell		= GetCell(wpos);
			Unit			nth_city	= cell->GetCity();
			if (nth_city.m_id != 0)
			{
				city_list.Insert(nth_city);
			}
		}
	}
}

//----------------------------------------------------------------------------
//
// Name       : World::GetAdjacentUnits
//
// Description: Create a list of armies that are next to a position.
//
// Parameters : cpos        : position to check
//
// Globals    : -
//
// Returns    : units       : list of armies adjacent to cpos
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
void World::GetAdjacentUnits(UnitDynamicArray &units, const MapPoint &cpos)
{
	units.Clear();

	for (int dir = 0; dir <= NOWHERE; ++dir)
	{
		OrthogonalPoint testXY(cpos);
		testXY.Move(WORLD_DIRECTION(dir));
		if (testXY.IsValid())
		{
			MapPoint const	wpos		= testXY.GetRC();
			Cell * 			cell		= GetCell(wpos);
			if(cell->UnitArmy())
			{
				for (sint32 i = 0; i < cell->UnitArmy()->Num(); i++)
				{
					units.Insert(cell->UnitArmy()->Access(i));
				}
			}
		}
	}
}

void World::RecalculateZOC()
{

	MapPoint pos, chk;
	sint32 d;
	sint32 i;

	// Every plane (ADR-006, DM-ENG-REQ-023); neighbours keep pos's plane, so a
	// stack or city exerts its zone of control on its own plane only.
	for(pos.z = 0; pos.z < m_numPlanes; pos.z++) {
	for(pos.x = 0; pos.x < m_size.x; pos.x++) {
		for(pos.y = 0; pos.y < m_size.y; pos.y++) {
			Cell *cell = GetCell(pos);
			cell->m_zoc = 0;
		}
	}
	}

	for(pos.z = 0; pos.z < m_numPlanes; pos.z++) {
	for(pos.x = 0; pos.x < m_size.x; pos.x++) {
		for(pos.y = 0; pos.y < m_size.y; pos.y++) {
			Cell *cell = GetCell(pos);

			// Purge unit ids that are no longer in the unit pool from every
			// cell. The purge below only runs for cells without a city, so a
			// stale id in a city cell survived loading and later crashed
			// Unit::UpdateZOCForRemoval through CellUnitList::GetOwner once
			// the city changed hands (civctp2 #480).
			for(i = cell->GetNumUnits() - 1; i >= 0 && cell->UnitArmy(); i--) {
				Unit u = cell->UnitArmy()->Access(i);
				if(!g_theUnitPool->IsValid(u)) {
					cell->RemoveUnitReference(u);
				}
			}

			if(cell->GetCity().m_id != 0) {

				sint32 owner = cell->GetCity().GetOwner();
				AddZOC(pos, owner);
				for(d = 0; d < (sint32)NOWHERE; d++) {
					if(pos.GetNeighborPosition((WORLD_DIRECTION)d, chk)) {
						if(CanEnter(chk, cell->GetCity().GetMovementType())) {
							AddZOC(chk, owner);
						}
					}
				}
			} else if(cell->UnitArmy()) {

				for(i = 0; i < cell->UnitArmy()->Num(); i++) {
					if(!g_theUnitPool->IsValid(cell->UnitArmy()->Access(i))) {
						cell->RemoveUnitReference(cell->UnitArmy()->Access(i));
						i--;
						if(!cell->UnitArmy())
							break;
						else
							continue;
					}

					if(!cell->UnitArmy()->Access(i).IsNoZoc()) {

						sint32 owner = cell->UnitArmy()->GetOwner();
						AddZOC(pos, owner);
						for(d = 0; d < (sint32)NOWHERE; d++) {
							if(pos.GetNeighborPosition((WORLD_DIRECTION)d, chk) &&
							   cell->UnitArmy()->CanEnter(chk)) {
								AddZOC(chk, owner);
							}
						}
					}
				}
			}
		}
	}
	}
}

void World::RecalculateZOC(const MapPoint &p)
{
	SquareIterator it(p, 1);
	Cell *centerCell = GetCell(p);
	for(it.Start(); !it.End(); it.Next()) {
		Cell *cell = GetCell(it.Pos());
		if(cell->UnitArmy() &&
		   cell->UnitArmy()->ExertsZOC() &&
		   cell->UnitArmy()->CanEnter(p)) {
			AddZOC(p, cell->UnitArmy()->GetOwner());
		}
		if(cell->HasCity() &&
		   cell->GetCity().IsValid() &&
		   centerCell->CanEnter(cell->GetCity().GetMovementType())) {
			AddZOC(p, cell->GetCity().GetOwner());
		}
	}
}
