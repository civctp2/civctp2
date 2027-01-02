#include "c3.h"
#include "Utf8.h"
#include "c3errors.h"
#include "GameEventHook.h"
#include "Events.h"
#include "EventTracker.h"
#include "Unit.h"
#include "GameEventArgList.h"
#include "GameEventManager.h"
#include "newturncount.h"
#include "UnitData.h"
#include "network.h"
#include "net_wonder.h"
#include "CivilisationPool.h"
#include "civarchive.h"
#include "infowindow.h"
#include "player.h"

#include <algorithm>
#include <cstring>
#include <vector>

extern PointerList<Player> *g_deadPlayer;

namespace
{
	// The footer is independent of other optional save data.
	constexpr uint32 kWonderNamesTag = 0x4d414e57; // WNAM

	std::string CountryName(const Player *player)
	{
		Civilisation *civilisation = player ? player->GetCivilisation() : nullptr;
		if (!civilisation || !g_theCivilisationPool || !g_theCivilisationPool->IsValid(*civilisation))
			return {};

		MBCHAR name[k_MAX_NAME_LEN];
		civilisation->GetCountryName(name);
		return name;
	}
}

EventTracker::EventTracker()
{
	m_dataList=new PointerList<EventData>;
}

EventTracker::EventTracker(CivArchive &archive)
{
	m_dataList=new PointerList<EventData>;
	Serialize(archive);
}

EventTracker::~EventTracker()
{
	m_dataList->DeleteAll();
	delete m_dataList;
}

EventData &EventTracker::AddEvent(EVENT_TYPE type, sint32 playerNum, sint32 turn, sint32 dbIndex,
                                 const std::string &builderName)
{
	EventData *event = new EventData { type, playerNum, turn, dbIndex, builderName };
	m_dataList->AddTail(event);
	return *event;
}

EventData *EventTracker::FindWonderEvent(sint32 wonder, sint32 playerNum, sint32 turn) const
{
	for (PointerList<EventData>::Walker walk(m_dataList); walk.IsValid(); walk.Next())
	{
		EventData *event = walk.GetObj();
		if (event->m_type == EVENT_TYPE_WONDER && event->m_dbIndex == wonder &&
		    event->m_playerNum == playerNum && event->m_turn == turn)
			return event;
	}
	return nullptr;
}

std::string EventTracker::LegacyWonderBuilderName(sint32 playerNum)
{
	if (playerNum < 0 || playerNum >= k_MAX_PLAYERS)
		return {};

	std::string name = CountryName(g_player[playerNum]);
	for (PointerList<Player>::Walker walk(g_deadPlayer); walk.IsValid(); walk.Next())
	{
		const Player *player = walk.GetObj();
		if (player->GetOwner() != playerNum)
			continue;

		const std::string retiredName = CountryName(player);
		if (retiredName.empty() || (!name.empty() && retiredName != name))
			return {};
		name = retiredName;
	}
	return name;
}

void EventTracker::SaveWonderBuilderNames(CivArchive &archive) const
{
	const uint32 tag = SDL_SwapLE32(kWonderNamesTag);
	const uint8 *tagBytes = reinterpret_cast<const uint8 *>(&tag);
	std::vector<uint8> names(tagBytes, tagBytes + sizeof(tag));
	for (PointerList<EventData>::Walker walk(m_dataList); walk.IsValid(); walk.Next())
	{
		const EventData &event = *walk.GetObj();
		if (event.m_type == EVENT_TYPE_WONDER)
		{
			names.insert(names.end(), event.m_builderName.begin(), event.m_builderName.end());
			names.push_back(0);
		}
	}
	const size_t nameBytes = names.size() - sizeof(tag);
	if (!nameBytes)
		return;

	// Keep a leading tag so optional save readers do not mistake a name for their own tag.
	const uint32 footer[] = { SDL_SwapLE32(static_cast<uint32>(nameBytes)), tag };
	const uint8 *footerBytes = reinterpret_cast<const uint8 *>(footer);
	names.insert(names.end(), footerBytes, footerBytes + sizeof(footer));
	archive.Store(names.data(), names.size());
}

bool EventTracker::ReadWonderBuilderNames(CivArchive &archive)
{
	uint32 footer[2];
	const size_t length = archive.StreamLen();
	const size_t headerSize = sizeof(uint32);
	if (length < headerSize + sizeof(footer))
		return false;

	const uint8 *end = archive.GetStream() + length - sizeof(footer);
	std::memcpy(footer, end, sizeof(footer));
	const size_t nameBytes = SDL_SwapLE32(footer[0]);
	if (SDL_SwapLE32(footer[1]) != kWonderNamesTag ||
	    nameBytes > length - headerSize - sizeof(footer))
		return false;

	const uint8 *name = end - nameBytes;
	if (std::memcmp(name - headerSize, &footer[1], headerSize) != 0)
		return false;

	std::vector<std::string> names;
	for (PointerList<EventData>::Walker walk(m_dataList); walk.IsValid(); walk.Next())
	{
		if (walk.GetObj()->m_type != EVENT_TYPE_WONDER)
			continue;
		const uint8 *next = std::find(name, end, 0);
		if (next == end || next - name >= k_MAX_NAME_LEN)
			return false;
		if (!Utf8::Valid(reinterpret_cast<const char *>(name), next - name))
			archive.StopLoading("Invalid UTF-8 in wonder history.");
		names.emplace_back(reinterpret_cast<const char *>(name), next - name);
		name = next + 1;
	}
	if (name != end)
		return false;

	size_t index = 0;
	for (PointerList<EventData>::Walker walk(m_dataList); walk.IsValid(); walk.Next())
	{
		if (walk.GetObj()->m_type == EVENT_TYPE_WONDER)
			walk.GetObj()->m_builderName = names[index++];
	}
	return true;
}

void EventTracker::LoadWonderBuilderNames(CivArchive &archive)
{
	if (ReadWonderBuilderNames(archive))
		return;

	// Older saves can recover names from surviving civilisation records.
	for (PointerList<EventData>::Walker walk(m_dataList); walk.IsValid(); walk.Next())
	{
		EventData &event = *walk.GetObj();
		if (event.m_type == EVENT_TYPE_WONDER)
			event.m_builderName = LegacyWonderBuilderName(event.m_playerNum);
	}
}

void EventTracker::ResetList()
{
}

void EventTracker::ClearWonderEvents()
{
	for (PointerList<EventData>::Walker walk(m_dataList); walk.IsValid();)
	{
		if (walk.GetObj()->m_type == EVENT_TYPE_WONDER)
			delete walk.Remove();
		else
			walk.Next();
	}
}

EventData *EventTracker::GetEvents(BOOL Reset)
{
	static PointerList<EventData>::PointerListNode *curDataPtr;
	if(Reset)
	{
		curDataPtr=m_dataList->GetHeadNode();
	}
	else if(curDataPtr)
	{
		curDataPtr = curDataPtr->GetNext();
	}

	if(curDataPtr)
	{
		return curDataPtr->GetObj();
	}
	else
	{
		return NULL;
	}
}

void EventTracker::Serialize(CivArchive &archive)
{
	if(archive.IsStoring())
	{
		archive << m_dataList->GetCount();
		PointerList<EventData>::PointerListNode *curDataPtr;
		curDataPtr = m_dataList->GetHeadNode();
		while(curDataPtr)
		{
			archive << (sint32)curDataPtr->GetObj()->m_type;
			archive << curDataPtr->GetObj()->m_playerNum;
			archive << curDataPtr->GetObj()->m_turn;
			archive << curDataPtr->GetObj()->m_dbIndex;
			curDataPtr = curDataPtr->GetNext();
		}
	}
	else
	{
		sint32 Items;
		sint32 type;
		sint32 playerNum;
		sint32 turn;
		sint32 dbIndex;

		archive >> Items;
		for(sint32 i = 0; i < Items; i++)
		{
			archive >> type;
			archive >> playerNum;
			archive >> turn;
			archive >> dbIndex;
			AddEvent((EVENT_TYPE)type, playerNum, turn, dbIndex);
		}
	}
}

int EventTracker::GetEventCount()
{
	return m_dataList->GetCount();
}

STDEHANDLER(TrackCreateWonderEvent)
{
	Unit c;
	sint32 wonder;
	if(!args->GetCity(0, c)) return GEV_HD_Continue;
	if(!args->GetInt(0, wonder)) return GEV_HD_Continue;

	// LAN clients receive the builder and turn from the host's history.
	if (!g_network.IsClient())
	{
		const sint32 player = c.GetOwner();
		const EventData &event = g_eventTracker->AddEvent(EVENT_TYPE_WONDER, player,
			NewTurnCount::GetCurrentRound(), wonder, CountryName(g_player[player]));
		if (g_network.IsHost())
		{
			g_network.QueuePacketToAll(new NetWonderTracker(), true);
			g_network.QueuePacketToAll(new NetWonderTracker(event), true);
		}
		InfoWindow::UpdateWonders();
	}

	return GEV_HD_Continue;
}

void trackerevent_Initialize()
{
	g_gevManager->AddCallback(GEV_CreateWonder, GEV_PRI_Post, &s_TrackCreateWonderEvent);
}

void trackerevent_Cleanup()
{
}
