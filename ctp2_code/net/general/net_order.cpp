#include "c3.h"
#include "Globals.h"
#include "GameEventDescription.h"
#include "net_order.h"
#include "net_util.h"
#include "network.h"
#include "SelItem.h"
#include "TurnCnt.h"
#include "ArmyPool.h"

#include "Path.h"
#include "player.h"
#include "GameEventManager.h"
#include "ArmyData.h"
#include "UnitData.h"
#include "UnitDynArr.h"

#include <algorithm>

extern Player **g_player;

extern TurnCount *g_turn;
extern SelectedItem *g_selected_item;

NetOrder::NetOrder(sint32 owner, const Army &army,
				   UNIT_ORDER_TYPE o, Path *a_path,
				   MapPoint point, sint32 arg, GAME_EVENT event)
{
	m_owner = owner;
	m_army = army;
	m_order = o;
	if(a_path)
		m_path = new Path(a_path);
	else
		m_path = NULL;

	m_point = point;
	m_argument = arg;
	m_event = event;

	// The transport panel selects cargo only on the issuing machine.
	if (m_order == UNIT_ORDER_UNLOAD_SELECTED_STACK)
	{
		for (sint32 i = 0; i < m_army.Num(); ++i)
		{
			const UnitDynamicArray *cargo = m_army[i]->GetCargoList();
			for (sint32 j = 0; cargo && j < cargo->Num(); ++j)
			{
				const Unit passenger = cargo->Get(j);
				if (passenger.Flag(k_UDF_TEMP_TRANSPORT_SELECT))
					m_unloadSelection.push_back(passenger.m_id);
			}
		}
	}
}

NetOrder::NetOrder()
{
	m_path = NULL;
}

NetOrder::~NetOrder()
{
	if(m_path)
		delete m_path;
}

void NetOrder::Packetize(uint8 *buf, uint16 &size)
{
	size = 0;
	PUSHID(k_PACKET_UNIT_ORDER_ID);

	sint32 i;
#ifdef _DEBUG
	MapPoint armyPos;
	m_army.GetPos(armyPos);
	char pathstr[1024];
	pathstr[0] = 0;
	if(m_path) {
		sprintf(pathstr, "(%d,%d) (%d,%d), %d:%d:", m_path->m_start.x, m_path->m_start.y, m_path->m_current.x, m_path->m_current.y, m_path->m_next_dir, m_path->m_next);
		for(i = 0; i < m_path->m_step.Num(); i++) {
			switch(m_path->m_step[i].dir) {
				case NORTH: strcat(pathstr, ":N "); break;
				case SOUTH: strcat(pathstr, ":S "); break;
				case EAST: strcat(pathstr, ":E "); break;
				case WEST: strcat(pathstr, ":W "); break;
				case NORTHWEST: strcat(pathstr, ":NW"); break;
				case NORTHEAST: strcat(pathstr, ":NE"); break;
				case SOUTHWEST: strcat(pathstr, ":SW"); break;
				case SOUTHEAST: strcat(pathstr, ":SE"); break;
				default:
					Assert(FALSE);
					break;
			}
		}
	}

	DPRINTF(k_DBG_NET, ("Packetizing order: type %d, Army %lx, Loc(%d,%d) Army Loc:(%d,%d) Path:%s\n",
						m_order, m_army.m_id,
						(sint32)m_point.x,
						(sint32)m_point.y,
						(sint32)armyPos.x,
						(sint32)armyPos.y,
						pathstr));
#endif

	PUSHBYTE((uint8)m_owner);
	PUSHLONG((uint32)m_army);
	PUSHBYTE((uint8)m_order);

	PUSHSHORT((uint16)m_event);

	PUSHSHORT((uint16)m_point.x);
	PUSHSHORT((uint16)m_point.y);

	uint16 n = m_path ? (uint16)m_path->m_step.Num() : 0;
	if(m_path)
		n |= 0x8000;
	PUSHSHORT(n);

	if(n & 0x8000) {
		PUSHSHORT((sint16)m_path->m_start.x);
		PUSHSHORT((sint16)m_path->m_start.y);
		PUSHSHORT((sint16)m_path->m_current.x);
		PUSHSHORT((sint16)m_path->m_current.y);
		PUSHLONG(m_path->m_next_dir);
		PUSHLONG(m_path->m_next);
		n &= ~(0x8000);
	}

	for(i = 0; i < n; i+=2) {
		uint8 twodirs = (uint8)m_path->m_step[i].dir << 4;
		if(i+1 < n) {
			twodirs |= (uint8)m_path->m_step[i+1].dir;
		}
		PUSHBYTE(twodirs);
	}

	PUSHLONG(m_argument);

	if (m_order == UNIT_ORDER_UNLOAD_SELECTED_STACK)
	{
		PUSHSHORT(m_unloadSelection.size());
		for (uint32 id : m_unloadSelection)
		{
			PUSHLONG(id);
		}
	}
}

void NetOrder::Unpacketize(uint16 id, uint8 *buf, uint16 size)
{
	if (g_network.IsHost())
	{
		const sint32 playerIndex = g_network.IdToIndex(id);
		// The client will replace its orders with the snapshot already queued by Resync.
		if (playerIndex < 0 || playerIndex >= k_MAX_PLAYERS || g_network.SentResync(playerIndex))
			return;
	}

	sint32 pos = 0;
	uint16 packid;

	PULLID(packid);

	Assert(packid == k_PACKET_UNIT_ORDER_ID);

	PULLBYTE(m_owner);
	PULLLONGTYPE(m_army, Army);
	PULLBYTETYPE(m_order, UNIT_ORDER_TYPE);
	PULLSHORTTYPE(m_event, GAME_EVENT);
	NET_PLAYER(m_owner);
	NET_CHECK(m_order >= 0 && m_order < UNIT_ORDER_MAX);
	// GEV_MAX stands for "no event" (ArmyData::AddOrders)
	NET_CHECK(m_event >= 0 && m_event <= GEV_MAX);

	if(!g_theArmyPool->IsValid(m_army)) {
		DPRINTF(k_DBG_NET, ("Received order for invalid army %lx\n", m_army.m_id));
		if(g_network.IsHost()) {
			g_network.Resync(g_network.IdToIndex(id), "order.invalid-army army=%08x owner=%d order=%d event=%d",
				m_army.m_id, m_owner, static_cast<int>(m_order), static_cast<int>(m_event));
			return;
		} else {
			g_network.RequestResync(RESYNC_INVALID_ARMY_ORDER, "order.invalid-army army=%08x owner=%d order=%d event=%d",
				m_army.m_id, m_owner, static_cast<int>(m_order), static_cast<int>(m_event));
			return;
		}
	}

	PULLSHORT(m_point.x);
	PULLSHORT(m_point.y);
	NET_POS_OR_NONE(m_point);

	sint32 i;
	uint16 n;
	PULLSHORT(n);

	Path *path = NULL;
	// ctp2-redux: a broken path is deleted before the packet is thrown away
	try {
	if(n & 0x8000) {
		path = new Path;
		PULLSHORT(path->m_start.x);
		PULLSHORT(path->m_start.y);
		PULLSHORT(path->m_current.x);
		PULLSHORT(path->m_current.y);
		PULLLONG(path->m_next_dir);
		PULLLONG(path->m_next);
		NET_POS_OR_NONE(path->m_start);
		NET_POS_OR_NONE(path->m_current);
		n &= ~(0x8000);
	}

	// steps without a path head would be written through a NULL path
	NET_CHECK(path || n == 0);
	for(i = 0; i < n; i += 2) {
		uint8 twodirs;
		PULLBYTE(twodirs);
		NET_CHECK((twodirs >> 4) < NOWHERE);
		path->m_step.Insert((WORLD_DIRECTION)(twodirs >> 4));
		if(i + 1 < n) {
			NET_CHECK((twodirs & 0xf) < NOWHERE);
			path->m_step.Insert((WORLD_DIRECTION)(twodirs & 0xf));
		}
	}
	// the step counters index m_step without a check (Path::GetCurrentDir);
	// one behind the end is held at the end, which IsEnd and IsEndDir read
	// the same way (Path::DelUpToIndex leaves m_next_dir as it was)
	if(path) {
		NET_CHECK(path->m_next >= 0 && path->m_next_dir >= 0);
		if(path->m_next > path->m_step.Num())
			path->m_next = path->m_step.Num();
		if(path->m_next_dir > path->m_step.Num())
			path->m_next_dir = path->m_step.Num();
	}

	// A path carries directions relative to its current tile. Replaying
	// them from another tile can move a different stack into combat.
	if (g_network.IsHost() && path && !path->IsEndDir() &&
	    (m_order == UNIT_ORDER_MOVE || m_order == UNIT_ORDER_MOVE_THEN_UNLOAD))
	{
		const MapPoint &actual = m_army->RetPos();
		if (actual.x != path->m_current.x || actual.y != path->m_current.y)
		{
			const MapPoint received = path->m_current;
			delete path;
			g_network.Resync(g_network.IdToIndex(id), "order.origin army=%08x order=%d local=%d,%d received=%d,%d",
			                 m_army.m_id, static_cast<int>(m_order), actual.x, actual.y, received.x, received.y);
			return;
		}
	}

	PULLLONG(m_argument);
	} catch(NetPacketError const &) {
		delete path;
		throw;
	}

	// Older selected unload orders ended after m_argument.
	if (m_order == UNIT_ORDER_UNLOAD_SELECTED_STACK && pos < size)
	{
		uint16 count;
		if (size - pos < sizeof(count))
		{
			delete path;
			return;
		}
		PULLSHORT(count);
		if (size - pos != count * sizeof(uint32))
		{
			delete path;
			return;
		}

		m_unloadSelection.resize(count);
		for (uint32 &unitId : m_unloadSelection)
		{
			PULLLONG(unitId);
		}

		// Apply the exact selection only to cargo of the ordered army.
		for (sint32 i = 0; i < m_army.Num(); ++i)
		{
			const UnitDynamicArray *cargo = m_army[i]->GetCargoList();
			for (sint32 j = 0; cargo && j < cargo->Num(); ++j)
			{
				Unit passenger = cargo->Get(j);
				if (std::find(m_unloadSelection.begin(), m_unloadSelection.end(), passenger.m_id)
				    != m_unloadSelection.end())
				{
					passenger.SetFlag(k_UDF_TEMP_TRANSPORT_SELECT);
				}
				else
				{
					passenger.ClearFlag(k_UDF_TEMP_TRANSPORT_SELECT);
				}
			}
		}
	}

#ifdef _DEBUG
	MapPoint armyPos;
	m_army.GetPos(armyPos);
	char pathstr[1024];
	pathstr[0] = 0;
	if(path) {
		sprintf(pathstr, "(%d,%d) (%d,%d), %d:%d:", path->m_start.x, path->m_start.y, path->m_current.x, path->m_current.y, path->m_next_dir, path->m_next);
		for(i = 0; i < path->m_step.Num(); i++) {
			switch(path->m_step[i].dir) {
				case NORTH: strcat(pathstr, ":N "); break;
				case SOUTH: strcat(pathstr, ":S "); break;
				case EAST: strcat(pathstr, ":E "); break;
				case WEST: strcat(pathstr, ":W "); break;
				case NORTHWEST: strcat(pathstr, ":NW"); break;
				case NORTHEAST: strcat(pathstr, ":NE"); break;
				case SOUTHWEST: strcat(pathstr, ":SW"); break;
				case SOUTHEAST: strcat(pathstr, ":SE"); break;
				default:
					Assert(FALSE);
					break;
			}
		}
	}

	DPRINTF(k_DBG_NET, ("Unpacketized order: type %d, Army %lx, Loc(%d,%d) Army Loc(%d,%d) Path:%s\n",
						m_order, m_army.m_id,
						(sint32)m_point.x,
						(sint32)m_point.y,
						(sint32)armyPos.x,
						(sint32)armyPos.y,
						pathstr));
#endif

	bool needInput = g_gevManager->NeedUserInput();
	g_gevManager->SetNeedUserInput();
	m_army->AddOrders(m_order, path, m_point, m_argument, m_event);
	if(!needInput) {
		g_gevManager->GotUserInput();
	}





	g_network.GetSliceFor(m_owner);
	Assert(size == pos);
}
