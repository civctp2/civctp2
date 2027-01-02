#include "c3.h"
#include "Globals.h"
#include "net_army.h"
#include "NetText.h"
#include "network.h"
#include "net_util.h"
#include "player.h"
#include "UnitPool.h"
#include "ArmyPool.h"
#include "Army.h"
#include "ArmyData.h"
#include "ctpai.h"
#include "net_info.h"

extern Player **g_player;
extern UnitPool *g_theUnitPool;

NetNewArmy::NetNewArmy(PLAYER_INDEX player, const ArmyList &army,
					   sint32 armyIndex, CAUSE_NEW_ARMY cause)
{
#if 0
	m_index = armyIndex;
	m_player = player;
	m_numUnits = (uint8)army.Num();
	m_cause = cause;
	for(sint32 i = 0; i < m_numUnits; i++) {
		m_unitId[i] = uint32(army.Get(i));
	}
#endif
}

void NetNewArmy::Packetize(uint8 *buf, uint16 &size)
{
#if 0
	size = 0;
	PUSHID(k_PACKET_NEW_ARMY_ID);

	PUSHLONG(m_player);
	PUSHLONG(m_index);
	PUSHLONG(m_cause);
	PUSHBYTE(m_numUnits);
	for(sint32 i = 0; i < m_numUnits; i++) {
		PUSHLONG(m_unitId[i]);
	}
#endif
}

void NetNewArmy::Unpacketize(uint16 id, uint8 *buf, uint16 size)
{
#if 0
	sint32 pos = 0;
	uint16 packid;
	sint32 i;
	PULLID(packid);
	Assert(packid == k_PACKET_NEW_ARMY_ID);

	PULLLONG(m_player);
	PULLLONG(m_index);
	PULLLONGTYPE(m_cause, CAUSE_NEW_ARMY);
	PULLBYTE(m_numUnits);

	NET_CHECK(m_numUnits <= k_MAX_ARMY_SIZE);   // ctp2-redux: was only an Assert

	for(i = 0; i < m_numUnits; i++) {
		PULLLONG(m_unitId[i]);
	}

	Assert(pos == size);

	if(g_network.IsHost()) {
		Assert(m_player == g_network.IdToIndex(id));
		if(m_player != g_network.IdToIndex(id))
			return;
	}

	Assert(g_player[NET_PLAYER(m_player)]->m_all_armies->Num() == m_index);
	if(g_player[NET_PLAYER(m_player)]->m_all_armies->Num() != m_index)
		return;

	static ArmyList al;
	al.Clear();
	for(i = 0; i < m_numUnits; i++) {
		Unit unit(m_unitId[i]);
		Assert(g_theUnitPool->IsValid(unit));
		al.Insert(unit);
	}
	g_player[NET_PLAYER(m_player)]->CopyArmyIntoPlayer(al, m_cause,
										   TRUE);
#endif
}

NetRemoveArmy::NetRemoveArmy(PLAYER_INDEX player, const ArmyList &army,
							 sint32 armyIndex, CAUSE_REMOVE_ARMY cause)
{
#if 0
	m_index = armyIndex;
	m_player = player;
	m_numUnits = uint8(army.Num());
	m_cause = cause;
	for(sint32 i = 0; i < m_numUnits; i++) {
		m_unitId[i] = uint32(army.Get(i));
	}
#endif
}

void NetRemoveArmy::Packetize(uint8 *buf, uint16 &size)
{
#if 0
	size = 0;
	PUSHID(k_PACKET_REMOVE_ARMY_ID);

	PUSHLONG(m_player);
	PUSHLONG(m_index);
	PUSHLONG(m_cause);
	PUSHBYTE(m_numUnits);
	for(sint32 i = 0; i < m_numUnits; i++) {
		PUSHLONG(m_unitId[i]);
	}
#endif
}

void NetRemoveArmy::Unpacketize(uint16 id, uint8 *buf, uint16 size)
{
#if 0
	sint32 pos = 0;
	uint16 packid;
	sint32 i;
	PULLID(packid);
	Assert(packid == k_PACKET_REMOVE_ARMY_ID);

	PULLLONG(m_player);
	PULLLONG(m_index);
	PULLLONGTYPE(m_cause, CAUSE_REMOVE_ARMY);
	PULLBYTE(m_numUnits);

	NET_CHECK(m_numUnits <= k_MAX_ARMY_SIZE);   // ctp2-redux: was only an Assert

	for(i = 0; i < m_numUnits; i++) {
		PULLLONG(m_unitId[i]);
	}

	if(g_network.IsHost()) {
		Assert(m_player == g_network.IdToIndex(id));
		if(m_player != g_network.IdToIndex(id))
			return;
	}

#ifdef _DEBUG
	static ArmyList al;
	al.Clear();
	for(i = 0; i < m_numUnits; i++) {
		Unit unit(m_unitId[i]);
		Assert(g_theUnitPool->IsValid(unit));
		al.Insert(unit);
	}

	ArmyList *realAl = g_player[NET_PLAYER(m_player)]->GetArmy(m_index);
	Assert(m_numUnits == realAl->Num());
	for(i = 0; i < m_numUnits; i++) {
		Assert(al[i] == realAl->Access(i));
	}
#endif

	g_player[NET_PLAYER(m_player)]->RemoveArmyFromPlayer(m_index, m_cause,
											 TRUE, -1);
#endif
}

NetArmy::NetArmy(ArmyData *data)
{
	m_data = data;
}

void NetArmy::Packetize(uint8 *buf, uint16 &size)
{
	size = 0;
	PUSHID(k_PACKET_ARMY_ID);

	PUSHLONG(m_data->m_id);

	uint8 c = (uint8)m_data->m_nElements;
	PUSHBYTE(c);
	sint32 i;
	for(i = 0; i < c; i++) {
		PUSHLONG((uint32)m_data->Access(i));
	}
	PUSHBYTE((uint8)m_data->m_owner);
	PUSHSHORT((uint16)m_data->m_pos.x);
	PUSHSHORT((uint16)m_data->m_pos.y);
	PUSHSHORT((uint16)m_data->m_reentryPos.x);
	PUSHSHORT((uint16)m_data->m_reentryPos.y);
}

void NetArmy::Unpacketize(uint16 id, uint8 *buf, uint16 size)
{
	sint32 pos = 0;
	uint16 packid;
	sint32 i;
	PULLID(packid);
	Assert(packid == k_PACKET_ARMY_ID);

	Army army;
	PULLLONGTYPE(army, Army);

	g_network.CheckReceivedObject((uint32)army);

	if(g_theArmyPool->IsValid(army)) {
		m_data = g_theArmyPool->AccessArmy(army);
	} else {
		m_data = new ArmyData(army);
	}

	// ctp2-redux: the packet is read and checked as a whole before the army
	// changes (the unit list is capped at k_MAX_ARMY_SIZE by Insert)
	uint8 c;
	PULLBYTE(c);
	net_Need(pos, 4 * c, size);
	sint32 const unitsAt = pos;
	pos += 4 * c;

	uint8 owner;
	MapPoint armyPos, reentryPos;
	PULLBYTE(owner);
	PULLSHORT(armyPos.x);
	PULLSHORT(armyPos.y);
	PULLSHORT(reentryPos.x);
	PULLSHORT(reentryPos.y);
	NET_PLAYER(owner);
	NET_POS_OR_NONE(armyPos);
	NET_POS_OR_NONE(reentryPos);

	m_data->Clear();
	for(i = 0; i < c; i++) {
		Unit u(getlong(&buf[unitsAt + 4 * i]));
		if(g_theUnitPool->IsValid(u))
			m_data->Insert(u);
	}
	m_data->m_owner = owner;
	m_data->m_pos = armyPos;
	m_data->m_reentryPos = reentryPos;

	if(!g_theArmyPool->IsValid(army)) {
		g_theArmyPool->HackSetKey(((uint32)m_data->m_id & k_ID_KEY_MASK) + 1);
		g_theArmyPool->Insert(m_data);

		CtpAi::AddAgentForArmy(army);
	}
}

NetArmyName::NetArmyName(const Army &army)
	: m_armyId(army.m_id),
	  m_label(army.GetData()->NameLabel().Tag()),
	  m_text(army.GetData()->NameLabel().Custom())
{
}

void NetArmyName::Packetize(uint8 *buf, uint16 &size)
{
	size = 0;
	PUSHID(k_PACKET_ARMY_NAME_ID);
	PUSHLONG(m_armyId);
	PUSHLONG(m_label);
	if (!m_text.empty()) memcpy(buf + size, m_text.data(), m_text.size());
	size += static_cast<uint16>(m_text.size());
}

void NetArmyName::Unpacketize(uint16 id, uint8 *buf, uint16 size)
{
	if (size < 10) return;
	sint32 pos = 0;
	uint16 type;
	PULLID(type);
	if (type != k_PACKET_ARMY_NAME_ID) return;
	Army army;
	PULLLONGTYPE(army, Army);
	PULLLONG(m_label);
	const size_t length = m_label > 0 ? static_cast<size_t>(m_label) : 0;
	if (!NetText::ValidTail(buf, size, pos, length, ArmyLabel::Capacity) || !army.IsValid())
		return;

	if (g_network.IsHost())
	{
		// An owner may only supply literal text for their own army.
		if (!length || g_network.IdToIndex(id) != army.GetOwner()) return;
	}
	else if (!g_network.IsClient() || !g_network.IsHostId(id) ||
	         !g_network.IsLocalPlayer(army.GetOwner()))
		return;

	army->NameLabel().Assign(m_label, std::string(reinterpret_cast<const char *>(buf + pos), length));
}

NetGroupRequest::NetGroupRequest(const CellUnitList &units, const Army &army)
{
	m_armyId = army.m_id;
	m_units = units;
}

void NetGroupRequest::Packetize(uint8 *buf, uint16 &size)
{
	size  = 0;
	PUSHID(k_PACKET_GROUP_REQUEST_ID);

	PUSHLONG(m_armyId);
	uint8 n;
	n = (uint8)m_units.Num();
	PUSHBYTE(n);
	uint8 i;
	for(i = 0; i < n; i++) {
		PUSHLONG(m_units[i].m_id);
	}
}

void NetGroupRequest::Unpacketize(uint16 id, uint8 *buf, uint16 size)
{
	sint32 pos = 0;
	uint16 packid;
	sint32 pl = g_network.IdToIndex(id);
	if (pl < 0 || pl >= k_MAX_PLAYERS || !g_player[pl] || g_network.SentResync(pl))
		return;

	PULLID(packid);
	Assert(packid == k_PACKET_GROUP_REQUEST_ID);
	PULLLONG(m_armyId);
	uint8 n;
	PULLBYTE(n);

	// Acknowledge only a group the host can actually form. Validate
	// positions before allocating a new army or moving its first unit.
	Army theArmy(m_armyId);
	if (!n || n > k_MAX_ARMY_SIZE || size - pos != n * sizeof(uint32))
	{
		g_network.Resync(pl, "group-request.size army=%08x count=%d bytes=%d", m_armyId, n, size - pos);
		return;
	}
	if (m_armyId && (!theArmy.IsValid() || theArmy.GetOwner() != pl))
	{
		g_network.Resync(pl, "group-request.invalid-army army=%08x owner=%d",
		                 m_armyId, theArmy.IsValid() ? theArmy.GetOwner() : -1);
		return;
	}

	m_units.Clear();
	for (uint8 i = 0; i < n; ++i)
	{
		uint32 uid;
		PULLLONG(uid);
		Unit unit(uid);
		if (!unit.IsValid() || unit.GetOwner() != pl)
		{
			g_network.Resync(pl, "group-request.invalid-unit army=%08x unit=%08x owner=%d",
			                 m_armyId, uid, unit.IsValid() ? unit.GetOwner() : -1);
			return;
		}
		if ((i && unit.RetPos() != m_units[0].RetPos()) ||
		    (m_armyId && theArmy.Num() && unit.RetPos() != theArmy->RetPos()))
		{
			const MapPoint expected = i ? m_units[0].RetPos() : theArmy->RetPos();
			const MapPoint actual = unit.RetPos();
			g_network.Resync(pl, "group-request.position army=%08x unit=%08x expected=%d,%d actual=%d,%d",
			                 m_armyId, uid, expected.x, expected.y, actual.x, actual.y);
			return;
		}
		m_units.Insert(unit);
	}

	if (!m_armyId)
	{
		theArmy = g_player[pl]->GetNewArmy(CAUSE_NEW_ARMY_REMOTE_GROUPING);
		g_network.Enqueue(new NetInfo(NET_INFO_CODE_ADD_ARMY, pl, CAUSE_NEW_ARMY_REMOTE_GROUPING, theArmy.m_id));
	}

	for (sint32 i = 0; i < m_units.Num(); ++i)
	{
		Unit unit = m_units[i];
		if (unit.GetArmy() != theArmy)
			theArmy->GroupUnit(unit);
		const Army current = unit.GetArmy();
		if (current != theArmy)
		{
			g_network.Resync(pl, "group-request.failed army=%08x unit=%08x current=%08x",
			                 theArmy.m_id, unit.m_id, current.m_id);
			return;
		}
		g_network.QueuePacket(id, new NetInfo(NET_INFO_CODE_REMOTE_GROUP, theArmy, unit.m_id));
	}
}

NetUngroupRequest::NetUngroupRequest(const Army &army, const CellUnitList &units)
{
	m_armyId = army.m_id;
	m_units = units;
}

void NetUngroupRequest::Packetize(uint8 *buf, uint16 &size)
{
	size = 0;
	PUSHID(k_PACKET_UNGROUP_REQUEST_ID);

	PUSHLONG(m_armyId);
	uint8 n = (uint8)m_units.Num();
	PUSHBYTE(n);
	uint8 i;
	for(i = 0; i < n; i++) {
		PUSHLONG(m_units[i].m_id);
	}
}

void NetUngroupRequest::Unpacketize(uint16 id, uint8 *buf, uint16 size)
{
	sint32 pos = 0;
	uint16 packid;
	sint32 pl = g_network.IdToIndex(id);

	PULLID(packid);
	Assert(packid == k_PACKET_UNGROUP_REQUEST_ID);

	PULLLONG(m_armyId);

	Army theArmy(m_armyId);
	Assert(theArmy.IsValid());
	if(!theArmy.IsValid()) {
		g_network.Resync(pl, "ungroup-request.invalid-army army=%08x", m_armyId);
		return;
	}

	uint8 n, i;
	PULLBYTE(n);
	for(i = 0; i < n; i++) {
		Army newArmy = g_player[NET_PLAYER(pl)]->GetNewArmy(CAUSE_NEW_ARMY_REMOTE_UNGROUPING);
		g_network.Enqueue(new NetInfo(NET_INFO_CODE_ADD_ARMY, pl, CAUSE_NEW_ARMY_REMOTE_UNGROUPING, newArmy.m_id));

		uint32 unitId;
		PULLLONG(unitId);
		m_units.Insert(Unit(unitId));
		m_units[i].ChangeArmy(newArmy, CAUSE_NEW_ARMY_REMOTE_UNGROUPING);
	}
	g_network.Enqueue(new NetInfo(NET_INFO_CODE_REMOTE_UNGROUP, theArmy, pl));
}
