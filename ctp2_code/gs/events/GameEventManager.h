//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C/C++ header
// Description  : Game event handler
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
// - Enable logging when set.
//
// HAVE_PRAGMA_ONCE
//
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - Improved slic event debugging. (7-Nov-2007 Martin Gühmann)
//
//----------------------------------------------------------------------------

#if defined(HAVE_PRAGMA_ONCE)
#pragma once
#endif

#ifndef __GAME_EVENT_MANAGER_H__
#define __GAME_EVENT_MANAGER_H__

//----------------------------------------------------------------------------
// Library dependencies
//----------------------------------------------------------------------------

#include <list>

//----------------------------------------------------------------------------
// Export overview
//----------------------------------------------------------------------------

class GameEventManager;

#ifdef _DEBUG
#define EVENTLOG(x) g_gevManager->Log x
#else
#define EVENTLOG(x)
#endif

//----------------------------------------------------------------------------
// Project dependencies
//----------------------------------------------------------------------------

#include "GameEventTypes.h"
#include "GameEventDescription.h"
#include "GameEventArgument.h"
#include "pointerlist.h"

class GameEvent;
class GameEventHookCallback;
class GameEventArgList;
class GameEventHook;
class Path;

//----------------------------------------------------------------------------
// General declarations
//----------------------------------------------------------------------------

void gameEventManager_Initialize();
void gameEventManager_Cleanup();

extern GameEventManager *   g_gevManager;

//----------------------------------------------------------------------------
// Class declarations
//----------------------------------------------------------------------------

class GameEventManager
{
public:
	GameEventManager();
	~GameEventManager();

private:
	GAME_EVENT_ERR AddEvent(GAME_EVENT_INSERT insert, GAME_EVENT type,
				const GAME_EVENT_ARGUMENT* argTypes, const void** args);
public:
	GAME_EVENT_ERR AddEvent(GAME_EVENT_INSERT insert, GAME_EVENT type,
		GAME_EVENT_ARGUMENT);
	GAME_EVENT_ERR AddEvent(GAME_EVENT_INSERT insert, GAME_EVENT type,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT);
	GAME_EVENT_ERR AddEvent(GAME_EVENT_INSERT insert, GAME_EVENT type,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT);
	GAME_EVENT_ERR AddEvent(GAME_EVENT_INSERT insert, GAME_EVENT type,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT);
	GAME_EVENT_ERR AddEvent(GAME_EVENT_INSERT insert, GAME_EVENT type,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT);
	GAME_EVENT_ERR AddEvent(GAME_EVENT_INSERT insert, GAME_EVENT type,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT);
	GAME_EVENT_ERR AddEvent(GAME_EVENT_INSERT insert, GAME_EVENT type,
		GAME_EVENT_ARGUMENT, const MapPoint&,
		GAME_EVENT_ARGUMENT);
	GAME_EVENT_ERR AddEvent(GAME_EVENT_INSERT insert, GAME_EVENT type,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT, const MapPoint&,
		GAME_EVENT_ARGUMENT);
	GAME_EVENT_ERR AddEvent(GAME_EVENT_INSERT insert, GAME_EVENT type,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT, const MapPoint&,
		GAME_EVENT_ARGUMENT);
	GAME_EVENT_ERR AddEvent(GAME_EVENT_INSERT insert, GAME_EVENT type,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT, const MapPoint&,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT);
	GAME_EVENT_ERR AddEvent(GAME_EVENT_INSERT insert, GAME_EVENT type,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT, const MapPoint&,
		GAME_EVENT_ARGUMENT, const MapPoint&,
		GAME_EVENT_ARGUMENT);
	GAME_EVENT_ERR AddEvent(GAME_EVENT_INSERT insert, GAME_EVENT type,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT, const MapPoint&,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT);
	GAME_EVENT_ERR AddEvent(GAME_EVENT_INSERT insert, GAME_EVENT type,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT, const MapPoint&,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT);
	GAME_EVENT_ERR AddEvent(GAME_EVENT_INSERT insert, GAME_EVENT type,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT, Path*,
		GAME_EVENT_ARGUMENT, const MapPoint&,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT);
	GAME_EVENT_ERR AddEvent(GAME_EVENT_INSERT insert, GAME_EVENT type,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT, const MapPoint&,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT);
	GAME_EVENT_ERR AddEvent(GAME_EVENT_INSERT insert, GAME_EVENT type,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT, const MapPoint&,
		GAME_EVENT_ARGUMENT);
	GAME_EVENT_ERR AddEvent(GAME_EVENT_INSERT insert, GAME_EVENT type,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT, const MapPoint&,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT, int,
		GAME_EVENT_ARGUMENT);

	GAME_EVENT_ERR ArglistAddEvent(GAME_EVENT_INSERT insert, GAME_EVENT type,
								   GameEventArgList *argList);

	GAME_EVENT_ERR Process();

	GAME_EVENT_ERR ProcessHead();

	GameEvent *FindFirstEvent(GAME_EVENT type);

	GameEvent *FindNextEvent(GameEvent *current, GAME_EVENT type);

	GAME_EVENT_ERR AddCallback(GAME_EVENT type, GAME_EVENT_PRIORITY pri,
							   GameEventHookCallback *cb);

	void RemoveCallback(GAME_EVENT type, GameEventHookCallback *cb);

	GAME_EVENT_ERR ActivateHook
	(
	    GAME_EVENT          type,
	    GameEventArgList *  args,
	    sint32              startIndex,
	    sint32 &            resumeIndex
	);

	static GAME_EVENT GetEventIndex(const MBCHAR *name);
	static const char *GetEventName(GAME_EVENT ev);

	static const char *GetArgString(GAME_EVENT ev);
	static GAME_EVENT_ARGUMENT ArgCharToIndex(char want);

	static char ArgChar(GAME_EVENT type, size_t index);
	static size_t GetNumArgs(GAME_EVENT type);

	void GotUserInput();

	void SetNeedUserInput() { m_needUserInput = true; }
	bool NeedUserInput() { return m_needUserInput; }

	void Pause();
	void Resume();

#ifdef _DEBUG
	void Log(const char *fmt, ...);
	void Dump();
#endif


	bool IsProcessing() const { return m_processing; }


	sint32 GetNextSerial() const { return m_serial; }

	bool EventsPending() const;

	static const char* ArgCharToName(char want);
	static const char* ArgToName(GAME_EVENT_ARGUMENT want);

	void NotifyResync();
	GAME_EVENT GetProcessingEvent() const { return m_processingEvent; };

	GameEvent* GetHeadEvent(){ return m_eventList->GetHead(); };
	void EndTurnRequest(bool skipArmyOrders = false);
	void EndTurnOnTimeout();
	void InterruptEndTurn();
	bool EndTurnInterrupted() const;
private:
	bool CheckArg(sint32 num, char got, char want);
	bool VerifyArgs(GAME_EVENT type, const GAME_EVENT_ARGUMENT* argTypes, const void** args);
	void RemoveHead();

	/// Unhandled events
	PointerList<GameEvent> *m_eventList;

#ifdef _DEBUG
	/// History of recently handled events
	std::list<GameEvent*>   m_eventHistory;
	FILE *m_eventLogFile;
#endif

	GameEventHook *m_hooks[GEV_MAX];

	bool m_processing;

	GAME_EVENT m_processingEvent;

	sint32 m_serial;

	bool m_needUserInput;

	sint32 m_pauseCount;

	sint32 m_lastTurnProcessed;
	sint32 m_lastTurnPlayer = -1;
	bool   m_endTurnRequested;
	bool   m_endTurnInterrupted = false;
	sint32 m_firstEndTurnEvent = 0;
	sint32 m_afterEndTurnEvent = 0;
	PointerList<GameEvent> m_deferredEndTurnEvents;
};

#endif
