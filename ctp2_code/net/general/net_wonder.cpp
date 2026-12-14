#include "c3.h"
#include "net_wonder.h"
#include "WonderTracker.h"
#include "net_util.h"
#include "infowindow.h"
#include "WonderRecord.h"
#include "dbtypes.h"

#include <cstring>
#include <vector>

namespace
{
	constexpr sint32 kWonderSlots = 64;
	constexpr sint32 kTrackerBytes = 2 + sizeof(uint64) + sizeof(uint32);
	constexpr sint32 kWonderEventBytes = 2 * sizeof(uint8) + sizeof(sint32);
	// Older history readers reject this record count after reading the tracker fields.
	constexpr uint8 kBuilderNameRecord = 255;

	std::vector<const EventData *> WonderHistory()
	{
		std::vector<const EventData *> history;
		uint64 sent = 0;
		for (PointerList<EventData>::Walker walk(g_eventTracker->m_dataList); walk.IsValid(); walk.Next())
		{
			const EventData *event = walk.GetObj();
			if (event->m_type != EVENT_TYPE_WONDER ||
			    event->m_dbIndex < 0 || event->m_dbIndex >= kWonderSlots ||
			    event->m_playerNum < 0 || event->m_playerNum >= k_MAX_PLAYERS)
				continue;

			const uint64 bit = uint64(1) << event->m_dbIndex;
			if (!(sent & bit))
			{
				sent |= bit;
				history.push_back(event);
			}
		}
		return history;
	}
}

void NetWonderTracker::AppendSnapshot(PointerList<Packetizer> &packets)
{
	packets.AddTail(new NetWonderTracker());
	for (const EventData *event : WonderHistory())
		packets.AddTail(new NetWonderTracker(*event));
}

void NetWonderTracker::Packetize(uint8 *buf, uint16 &size)
{
	size = 0;
	PUSHID(k_PACKET_WONDER_TRACKER_ID);
	PUSHLONG64(g_theWonderTracker->GetBuiltWonders());
	PUSHLONG(g_theWonderTracker->GlobeSatFlags());

	if (m_builder.m_type == EVENT_TYPE_WONDER)
	{
		// Keep each name within the packet buffer even with long custom names.
		const std::string &name = m_builder.m_builderName;
		PUSHBYTE(kBuilderNameRecord);
		PUSHBYTE(m_builder.m_dbIndex);
		PUSHBYTE(m_builder.m_playerNum);
		PUSHLONG(m_builder.m_turn);
		PUSHSHORT(name.size());
		std::memcpy(&buf[size], name.data(), name.size());
		size += static_cast<uint16>(name.size());
		return;
	}

	const auto history = WonderHistory();
	PUSHBYTE(history.size());
	for (const EventData *event : history)
	{
		PUSHBYTE(event->m_dbIndex);
		PUSHBYTE(event->m_playerNum);
		PUSHLONG(event->m_turn);
	}
}

void NetWonderTracker::Unpacketize(uint16 id, uint8 *buf, uint16 size)
{
	if (size < kTrackerBytes)
		return;

	sint32 pos = 0;
	uint16 packid;
	PULLID(packid);
	Assert(packid == k_PACKET_WONDER_TRACKER_ID);

	uint64 built;
	PULLLONG64(built);
	g_theWonderTracker->SetBuiltWonders(built);

	uint32 globeSatFlags;
	PULLLONG(globeSatFlags);
	g_theWonderTracker->SetGlobeSatFlags(globeSatFlags);

	// Older hosts send only the tracker fields.
	if (pos == size)
		return;

	uint8 count;
	PULLBYTE(count);
	if (count == kBuilderNameRecord)
	{
		if (size - pos < kWonderEventBytes + static_cast<sint32>(sizeof(uint16)))
			return;

		uint8 wonder, player;
		sint32 turn;
		uint16 length;
		PULLBYTE(wonder);
		PULLBYTE(player);
		PULLLONG(turn);
		PULLSHORT(length);
		if (length >= k_MAX_NAME_LEN || size - pos != length || std::memchr(&buf[pos], 0, length))
			return;

		EventData *event = g_eventTracker->FindWonderEvent(wonder, player, turn);
		const std::string name(reinterpret_cast<const char *>(&buf[pos]), length);
		if (event && event->m_builderName != name)
		{
			event->m_builderName = name;
			InfoWindow::UpdateWonders();
		}
		return;
	}

	if (count > kWonderSlots || size - pos != count * kWonderEventBytes)
		return;

	EventData events[kWonderSlots];
	for (sint32 i = 0; i < count; ++i)
	{
		uint8 wonder, player;
		sint32 turn;
		PULLBYTE(wonder);
		PULLBYTE(player);
		PULLLONG(turn);
		if (wonder >= g_theWonderDB->NumRecords() || player >= k_MAX_PLAYERS)
			return;
		const EventData *existing = g_eventTracker->FindWonderEvent(wonder, player, turn);
		events[i] = { EVENT_TYPE_WONDER, player, turn, wonder,
		              existing ? existing->m_builderName : EventTracker::LegacyWonderBuilderName(player) };
	}

	g_eventTracker->ClearWonderEvents();
	for (sint32 i = 0; i < count; ++i)
	{
		const EventData &event = events[i];
		g_eventTracker->AddEvent(event.m_type, event.m_playerNum, event.m_turn, event.m_dbIndex,
		                         event.m_builderName);
	}
	InfoWindow::UpdateWonders();
}
