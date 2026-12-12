#ifndef EVENT_TRACKER_H
#define EVENT_TRACKER_H

#include <string>

#include "pointerlist.h"

void trackerevent_Initialize();
void trackerevent_Cleanup();

class CivArchive;

enum EVENT_TYPE
{
	EVENT_TYPE_NONE = -1,
	EVENT_TYPE_WONDER,
	EVENT_TYPE_FEAT,
	EVENT_TYPE_AGES,
	EVENT_TYPE_MAX,
};

struct EventData
{
	EVENT_TYPE m_type;
	sint32 m_playerNum;
	sint32 m_turn;
	sint32 m_dbIndex;
	std::string m_builderName;
};

class EventTracker
{
public:
	EventTracker();
	EventTracker(CivArchive &archive);
	~EventTracker();
	EventData &AddEvent(EVENT_TYPE type, sint32 playerNum, sint32 turn, sint32 dbIndex,
	                    const std::string &builderName = {});
	EventData *FindWonderEvent(sint32 wonder, sint32 playerNum, sint32 turn) const;
	static std::string LegacyWonderBuilderName(sint32 playerNum);
	void SaveWonderBuilderNames(CivArchive &archive) const;
	void LoadWonderBuilderNames(CivArchive &archive);
	void ResetList();
	void ClearWonderEvents();
	EventData *GetEvents(BOOL Reset);
	void Serialize(CivArchive &archive);
	int GetEventCount();

private:
	bool ReadWonderBuilderNames(CivArchive &archive);

public:
	PointerList<EventData> *m_dataList;
};

extern EventTracker *g_eventTracker;

#endif
