//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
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
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - Improved slic event debugging. (7-Nov-2007 Martin Gühmann)
// - Events that should go into the event queue are only added if all their
//   arguments are valid. (7-Nov-2007 Martin Gühmann)
// - Events whose arguments became invalid between call and execution are not
//   executed and an error message is given. (7-Nov-2007 Martin Gühmann)
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "GameEventManager.h"

#include "c3errors.h"
#include "c3debug.h"

#include "GameEventHook.h"
#include "GameEventDescription.h"
#include "GameEventArgList.h"
#include "GameEventArgument.h"
#include "GameEvent.h"

#include "Army.h"
#include "Unit.h"

#include "message.h"
#include "MessagePool.h"
#include "SlicButton.h"
#include "SlicEngine.h"
#include "TerrImprove.h"
#include "TradeRoute.h"

#include "director.h"
#include "network.h"
#include "SelItem.h"                // g_selected_item

GameEventManager *g_gevManager = NULL;

extern BOOL g_eventLog;

#define EVENTLOGNAME "logs" FILE_SEP "eventlog.txt"

#define k_MAX_EVENT_HISTORY 10

void gameEventManager_Initialize()
{
	delete g_gevManager;
	g_gevManager = new GameEventManager();
}

void gameEventManager_Cleanup()
{
	delete g_gevManager;
	g_gevManager = NULL;
}

GameEventManager::GameEventManager()
:
    m_eventList         (new PointerList<GameEvent>),
#if defined(_DEBUG)
    m_eventHistory      (),
#endif
    // 	GameEventHook *m_hooks[GEV_MAX];
    m_processing        (false),
    m_processingEvent   (GEV_MAX),
    m_serial            (0),
    m_needUserInput     (false),
    m_pauseCount        (0),
	m_lastTurnProcessed (-1),
	m_endTurnRequested  (false)
{
#ifdef _DEBUG
	m_eventLogFile = fopen(EVENTLOGNAME, "w");

	if(g_eventLog == FALSE)
	{
		fclose(m_eventLogFile);
		m_eventLogFile = NULL;
	}
#endif

	std::fill(m_hooks, m_hooks + GEV_MAX, (GameEventHook *) NULL);
}

GameEventManager::~GameEventManager()
{
	m_deferredEndTurnEvents.DeleteAll();
	if (m_eventList)
	{
		m_eventList->DeleteAll();
		delete m_eventList;
	}

#ifdef _DEBUG
	for
	(
	    std::list<GameEvent *>::iterator    p = m_eventHistory.begin();
	    p != m_eventHistory.end();
	    ++p
	)
	{
		delete *p;
	}
	std::list<GameEvent *>().swap(m_eventHistory);
#endif

	for (size_t i = 0; i < GEV_MAX; ++i)
	{
		delete m_hooks[i];
	}

#ifdef _DEBUG
	if(m_eventLogFile != NULL)
	{
		fclose(m_eventLogFile);
	}
#endif
}

GAME_EVENT_ERR GameEventManager::AddEvent(GAME_EVENT_INSERT insert, GAME_EVENT type,
	GAME_EVENT_ARGUMENT t1)
{
const GAME_EVENT_ARGUMENT argTypes[] = { t1 };
const void* args[] = { NULL };
return AddEvent(insert, type, argTypes, args);
}
	 
GAME_EVENT_ERR GameEventManager::AddEvent(GAME_EVENT_INSERT insert, GAME_EVENT type,
	GAME_EVENT_ARGUMENT t1, int a1,
	GAME_EVENT_ARGUMENT t2)
{
const GAME_EVENT_ARGUMENT argTypes[] = { t1, t2 };
const void* args[] = { &a1 };
return AddEvent(insert, type, argTypes, args);
}
	 
GAME_EVENT_ERR GameEventManager::AddEvent(GAME_EVENT_INSERT insert, GAME_EVENT type,
	GAME_EVENT_ARGUMENT t1, int a1,
	GAME_EVENT_ARGUMENT t2, int a2,
	GAME_EVENT_ARGUMENT t3)
{
const GAME_EVENT_ARGUMENT argTypes[] = { t1, t2, t3 };
const void* args[] = { &a1, &a2 };
return AddEvent(insert, type, argTypes, args);
}
	 
GAME_EVENT_ERR GameEventManager::AddEvent(GAME_EVENT_INSERT insert, GAME_EVENT type,
	GAME_EVENT_ARGUMENT t1, int a1,
	GAME_EVENT_ARGUMENT t2, int a2,
	GAME_EVENT_ARGUMENT t3, int a3,
	GAME_EVENT_ARGUMENT t4)
{
const GAME_EVENT_ARGUMENT argTypes[] = { t1, t2, t3, t4 };
const void* args[] = { &a1, &a2, &a3 };
return AddEvent(insert, type, argTypes, args);
}
	 
GAME_EVENT_ERR GameEventManager::AddEvent(GAME_EVENT_INSERT insert, GAME_EVENT type,
	GAME_EVENT_ARGUMENT t1, int a1,
	GAME_EVENT_ARGUMENT t2, int a2,
	GAME_EVENT_ARGUMENT t3, int a3,
	GAME_EVENT_ARGUMENT t4, int a4,
	GAME_EVENT_ARGUMENT t5)
{
const GAME_EVENT_ARGUMENT argTypes[] = { t1, t2, t3, t4, t5 };
const void* args[] = { &a1, &a2, &a3, &a4 };
return AddEvent(insert, type, argTypes, args);
}

GAME_EVENT_ERR GameEventManager::AddEvent(GAME_EVENT_INSERT insert, GAME_EVENT type,
	GAME_EVENT_ARGUMENT t1, int a1,
	GAME_EVENT_ARGUMENT t2, int a2,
	GAME_EVENT_ARGUMENT t3, int a3,
	GAME_EVENT_ARGUMENT t4, int a4,
	GAME_EVENT_ARGUMENT t5, int a5,
	GAME_EVENT_ARGUMENT t6)
	 {
const GAME_EVENT_ARGUMENT argTypes[] = { t1, t2, t3, t4, t5, t6 };
const void* args[] = { &a1, &a2, &a3, &a4, &a5 };
return AddEvent(insert, type, argTypes, args);
}

GAME_EVENT_ERR GameEventManager::AddEvent(GAME_EVENT_INSERT insert, GAME_EVENT type,
	GAME_EVENT_ARGUMENT t1, const MapPoint& a1,
	GAME_EVENT_ARGUMENT t2)
{
const GAME_EVENT_ARGUMENT argTypes[] = { t1, t2 };
const void* args[] = { &a1 };
return AddEvent(insert, type, argTypes, args);
}

GAME_EVENT_ERR GameEventManager::AddEvent(GAME_EVENT_INSERT insert, GAME_EVENT type,
	GAME_EVENT_ARGUMENT t1, int a1,
	GAME_EVENT_ARGUMENT t2, const MapPoint& a2,
	GAME_EVENT_ARGUMENT t3)
{
const GAME_EVENT_ARGUMENT argTypes[] = { t1, t2, t3 };
const void* args[] = { &a1, &a2 };
return AddEvent(insert, type, argTypes, args);
}

GAME_EVENT_ERR GameEventManager::AddEvent(GAME_EVENT_INSERT insert, GAME_EVENT type,
	GAME_EVENT_ARGUMENT t1, int a1,
	GAME_EVENT_ARGUMENT t2, int a2,
	GAME_EVENT_ARGUMENT t3, const MapPoint& a3,
	GAME_EVENT_ARGUMENT t4)
{
const GAME_EVENT_ARGUMENT argTypes[] = { t1, t2, t3, t4 };
const void* args[] = { &a1, &a2, &a3 };
return AddEvent(insert, type, argTypes, args);
}

GAME_EVENT_ERR GameEventManager::AddEvent(GAME_EVENT_INSERT insert, GAME_EVENT type,
	GAME_EVENT_ARGUMENT t1, int a1,
	GAME_EVENT_ARGUMENT t2, const MapPoint& a2,
	GAME_EVENT_ARGUMENT t3, int a3,
	GAME_EVENT_ARGUMENT t4)
{
const GAME_EVENT_ARGUMENT argTypes[] = { t1, t2, t3, t4 };
const void* args[] = { &a1, &a2, &a3 };
return AddEvent(insert, type, argTypes, args);
}

GAME_EVENT_ERR GameEventManager::AddEvent(GAME_EVENT_INSERT insert, GAME_EVENT type,
	GAME_EVENT_ARGUMENT t1, int a1,
	GAME_EVENT_ARGUMENT t2, const MapPoint& a2,
	GAME_EVENT_ARGUMENT t3, const MapPoint& a3,
	GAME_EVENT_ARGUMENT t4)
{
const GAME_EVENT_ARGUMENT argTypes[] = { t1, t2, t3, t4 };
const void* args[] = { &a1, &a2, &a3 };
return AddEvent(insert, type, argTypes, args);
}

GAME_EVENT_ERR GameEventManager::AddEvent(GAME_EVENT_INSERT insert, GAME_EVENT type,
	GAME_EVENT_ARGUMENT t1, int a1,
	GAME_EVENT_ARGUMENT t2, const MapPoint& a2,
	GAME_EVENT_ARGUMENT t3, int a3,
	GAME_EVENT_ARGUMENT t4, int a4,
	GAME_EVENT_ARGUMENT t5)
{
const GAME_EVENT_ARGUMENT argTypes[] = { t1, t2, t3, t4, t5 };
const void* args[] = { &a1, &a2, &a3, &a4 };
return AddEvent(insert, type, argTypes, args);
}

GAME_EVENT_ERR GameEventManager::AddEvent(GAME_EVENT_INSERT insert, GAME_EVENT type,
	GAME_EVENT_ARGUMENT t1, int a1,
	GAME_EVENT_ARGUMENT t2, int a2,
	GAME_EVENT_ARGUMENT t3, const MapPoint& a3,
	GAME_EVENT_ARGUMENT t4, int a4,
	GAME_EVENT_ARGUMENT t5)
{
const GAME_EVENT_ARGUMENT argTypes[] = { t1, t2, t3, t4, t5 };
const void* args[] = { &a1, &a2, &a3, &a4 };
return AddEvent(insert, type, argTypes, args);
}

GAME_EVENT_ERR GameEventManager::AddEvent(GAME_EVENT_INSERT insert, GAME_EVENT type,
	GAME_EVENT_ARGUMENT t1, int a1,
	GAME_EVENT_ARGUMENT t2, Path* a2,
	GAME_EVENT_ARGUMENT t3, const MapPoint& a3,
	GAME_EVENT_ARGUMENT t4, int a4,
	GAME_EVENT_ARGUMENT t5)
{
const GAME_EVENT_ARGUMENT argTypes[] = { t1, t2, t3, t4, t5 };
const void* args[] = { &a1, &a2, &a3, &a4 };
return AddEvent(insert, type, argTypes, args);
}

GAME_EVENT_ERR GameEventManager::AddEvent(GAME_EVENT_INSERT insert, GAME_EVENT type,
	GAME_EVENT_ARGUMENT t1, int a1,
	GAME_EVENT_ARGUMENT t2, const MapPoint& a2,
	GAME_EVENT_ARGUMENT t3, int a3,
	GAME_EVENT_ARGUMENT t4, int a4,
	GAME_EVENT_ARGUMENT t5, int a5,
	GAME_EVENT_ARGUMENT t6)
{
const GAME_EVENT_ARGUMENT argTypes[] = { t1, t2, t3, t4, t5, t6 };
const void* args[] = { &a1, &a2, &a3, &a4, &a5 };
return AddEvent(insert, type, argTypes, args);
}

GAME_EVENT_ERR GameEventManager::AddEvent(GAME_EVENT_INSERT insert, GAME_EVENT type,
	GAME_EVENT_ARGUMENT t1, int a1,
	GAME_EVENT_ARGUMENT t2, int a2,
	GAME_EVENT_ARGUMENT t3, int a3,
	GAME_EVENT_ARGUMENT t4, int a4,
	GAME_EVENT_ARGUMENT t5, const MapPoint& a5,
	GAME_EVENT_ARGUMENT t6)
{
const GAME_EVENT_ARGUMENT argTypes[] = { t1, t2, t3, t4, t5, t6 };
const void* args[] = { &a1, &a2, &a3, &a4, &a5 };
return AddEvent(insert, type, argTypes, args);
}

GAME_EVENT_ERR GameEventManager::AddEvent(GAME_EVENT_INSERT insert, GAME_EVENT type,
	GAME_EVENT_ARGUMENT t1, int a1,
	GAME_EVENT_ARGUMENT t2, const MapPoint& a2,
	GAME_EVENT_ARGUMENT t3, int a3,
	GAME_EVENT_ARGUMENT t4, int a4,
	GAME_EVENT_ARGUMENT t5, int a5,
	GAME_EVENT_ARGUMENT t6, int a6,
	GAME_EVENT_ARGUMENT t7, int a7,
	GAME_EVENT_ARGUMENT t8)
{
const GAME_EVENT_ARGUMENT argTypes[] = { t1, t2, t3, t4, t5, t6, t7, t8 };
const void* args[] = { &a1, &a2, &a3, &a4, &a5, &a6, &a7 };
return AddEvent(insert, type, argTypes, args);
}

GAME_EVENT_ERR GameEventManager::AddEvent(GAME_EVENT_INSERT insert, GAME_EVENT type, 
	const GAME_EVENT_ARGUMENT* argTypes, const void** args)
{
	Assert((type >= (GAME_EVENT) 0) && (type < GEV_MAX));
	if(type < (GAME_EVENT)0 || type >= GEV_MAX)
		return GEV_ERR_BadEvent;

	if(g_slicEngine->AtBreak()) {
		return GEV_ERR_AtBreak;
	}

	if(m_processing) {
		EVENTLOG(("    "));
	}
	EVENTLOG(("AddEvent: %s(", g_eventDescriptions[type].name));

	bool argsOk = VerifyArgs(type, argTypes, args);

	EVENTLOG(("): Serial: %d\n", m_serial));

	Assert(argsOk);
	if(!argsOk) {
		return GEV_ERR_WrongArguments;
	}

	GameEventArgList *argList = new GameEventArgList(argTypes, args, type);

	return ArglistAddEvent(insert, type, argList);
}

GAME_EVENT_ERR GameEventManager::ArglistAddEvent(GAME_EVENT_INSERT insert,
												 GAME_EVENT type,
												 GameEventArgList *argList)
{
	Assert((type >= (GAME_EVENT) 0) && (type < GEV_MAX));
	if(type < (GAME_EVENT)0 || type >= GEV_MAX)
		return GEV_ERR_BadEvent;

	if(!argList->TestArgs(type))
	{
		delete argList;
		return GEV_ERR_ArgsInvalid;
	}

	GameEvent *newEvent = new GameEvent(type, argList, m_serial++, m_processingEvent);

	switch(insert) {
		case GEV_INSERT_Front:
			m_eventList->AddHead(newEvent);
			break;
		case GEV_INSERT_AfterCurrent:
			if(m_processing)
				m_eventList->InsertAt(m_eventList->GetHeadNode(), newEvent);
			else
				m_eventList->AddHead(newEvent);
			break;
		case GEV_INSERT_Tail:
			m_eventList->AddTail(newEvent);
			break;
		default:
			return GEV_ERR_BadInsert;
	}

	return Process();
}

GAME_EVENT_ERR GameEventManager::Process()
{
    if (m_processing)   // busy already?
    {
        return GEV_ERR_OK;
    }

    m_processing        = true;
	GAME_EVENT_ERR  err = GEV_ERR_OK;

    while ((GEV_ERR_OK == err)
            && m_eventList->GetHead()
            && !g_slicEngine->AtBreak()
            && !m_needUserInput
            && !m_pauseCount
          )
    {
        err             = ProcessHead();
    }
	m_processing        = false;

	if (GEV_ERR_NeedUserInput == err)
    {
		m_needUserInput = true;
		return GEV_ERR_OK;
	}

	return err;
}

GAME_EVENT_ERR GameEventManager::ProcessHead()
{
	GameEvent *     event   = m_eventList->GetHead();

    // Processing busy
	m_processingEvent       = event->GetType();

	EVENTLOG(("ProcessEvent: %s Serial: %d\n",
              g_eventDescriptions[m_processingEvent].name,
			  event->GetSerial()
            ));

	GAME_EVENT_ERR  err     = event->Process();

    // Processing ready
	m_processingEvent       = GEV_MAX;

	if (GEV_ERR_NeedUserInput != err)
    {
		Assert(event == m_eventList->GetHead());
		RemoveHead();

#if defined(_DEBUG)
        // Debug version: keep the last k_MAX_EVENT_HISTORY handled events
        // to be able to find out how we got here.
		m_eventHistory.push_back(event);
		if (m_eventHistory.size() > k_MAX_EVENT_HISTORY)
        {
            // delete the oldest
			delete m_eventHistory.front();
            m_eventHistory.pop_front();
        }
#else
        // Release version: delete the handled event immediately
		delete event;
#endif
	}

	return err;
}

GAME_EVENT_ERR GameEventManager::AddCallback(GAME_EVENT type,
											 GAME_EVENT_PRIORITY pri,
											 GameEventHookCallback *cb)
{
	Assert((type >= (GAME_EVENT) 0) && (type < GEV_MAX));
	if(type < (GAME_EVENT)0 || type >= GEV_MAX)
		return GEV_ERR_BadEvent;

	if(!m_hooks[type])
		m_hooks[type] = new GameEventHook(type);

	m_hooks[type]->AddCallback(cb, pri);
	return GEV_ERR_OK;
}

void GameEventManager::RemoveCallback
(
    GAME_EVENT              type,
	GameEventHookCallback * cb
)
{
	Assert((type >= (GAME_EVENT) 0) && (type < GEV_MAX));

	if ((type >= (GAME_EVENT) 0) && (type < GEV_MAX) && m_hooks[type])
    {
		m_hooks[type]->RemoveCallback(cb);
    }
}

GAME_EVENT_ERR GameEventManager::ActivateHook
(
    GAME_EVENT          type,
											  GameEventArgList *args,
	sint32              startIndex,
	sint32 &            resumeIndex
)
{
	Assert((type >= (GAME_EVENT) 0) && (type < GEV_MAX));
	if(type < (GAME_EVENT) 0 || (type >= GEV_MAX) || !m_hooks[type])
		return GEV_ERR_OK;

	return m_hooks[type]->Activate(args, 0, resumeIndex);
}

const char *GameEventManager::ArgCharToName(char want)
{
	switch(want) {
		case GEAC_ARMY: return "GEA_Army";
		case GEAC_UNIT: return "GEA_Unit";
		case GEAC_CITY: return "GEA_City";
		case GEAC_POP: return "GEA_Pop";
		case GEAC_GOLD: return "GEA_Gold";
		case GEAC_PATH: return "GEA_Path";
		case GEAC_MAPPOINT: return "GEA_MapPoint";
		case GEAC_PLAYER: return "GEA_Player";
		case GEAC_INT: return "GEA_Int";
		case GEAC_DIRECTION: return "GEA_Direction";
		case GEAC_ADVANCE: return "GEA_Advance";
		case GEAC_WONDER: return "GEA_Wonder";
		case GEAC_IMPROVEMENT: return "GEA_Improvement";
		case GEAC_TRADEROUTE: return "GEA_TradeRoute";
		default: return "GEA_FixArgCharToNameDammit";
	}
}

const char *GameEventManager::ArgToName(GAME_EVENT_ARGUMENT want)
{
	switch(want) {
		case GEA_Army: return "GEA_Army";
		case GEA_Unit: return "GEA_Unit";
		case GEA_City: return "GEA_City";
		case GEA_Pop: return "GEA_Pop";
		case GEA_Gold: return "GEA_Gold";
		case GEA_Path: return "GEA_Path";
		case GEA_MapPoint: return "GEA_MapPoint";
		case GEA_Player: return "GEA_Player";
		case GEA_Int: return "GEA_Int";
		case GEA_Direction: return "GEA_Direction";
		case GEA_Advance: return "GEA_Advance";
		case GEA_Wonder: return "GEA_Wonder";
		case GEA_Improvement: return "GEA_Improvement";
		case GEA_TradeRoute: return "GEA_TradeRoute";
		default: return "GEA_FixArgCharToNameDammit";
	}
}

GAME_EVENT_ARGUMENT GameEventManager::ArgCharToIndex(const char arg)
{
	switch(arg) {
		case GEAC_ARMY: return GEA_Army;
		case GEAC_UNIT: return GEA_Unit;
		case GEAC_CITY: return GEA_City;
		case GEAC_POP: return GEA_Pop;
		case GEAC_GOLD: return GEA_Gold;
		case GEAC_PATH: return GEA_Path;
		case GEAC_MAPPOINT: return GEA_MapPoint;
		case GEAC_PLAYER: return GEA_Player;
		case GEAC_INT: return GEA_Int;
		case GEAC_DIRECTION: return GEA_Direction;
		case GEAC_ADVANCE: return GEA_Advance;
		case GEAC_WONDER:  return GEA_Wonder;
		case GEAC_IMPROVEMENT: return GEA_Improvement;
		case GEAC_TRADEROUTE: return GEA_TradeRoute;

		default: Assert(FALSE); return GEA_Null;
	}
}

const char *GameEventManager::GetArgString(GAME_EVENT ev)
{
	Assert(ev >= (GAME_EVENT)0);
	Assert(ev < GEV_MAX);
	if(ev < (GAME_EVENT)0 || ev >= GEV_MAX) {
		return "";
	}
	return g_eventDescriptions[ev].args;
}

bool GameEventManager::CheckArg(sint32 num, char got, char want)
{
	EVENTLOG(("%s ", ArgCharToName(got)));

	if(got != want) {
#ifdef _DEBUG
#ifdef WIN32
		c3errors_ErrorDialog("GameEventManager", "Argument %d should be of type %s.  Stack: %s", num, ArgCharToName(want), c3debug_StackTrace());
#endif
#endif
		return false;
	}
	return true;
}

char GameEventManager::ArgChar(GAME_EVENT type, size_t index)
{
	Assert(type >= (GAME_EVENT)0);
	Assert(type < GEV_MAX);
	if(type < (GAME_EVENT)0 || type >= GEV_MAX)
		return '\0';

	size_t count = 0;

	for
	(
	    char const * argString = g_eventDescriptions[type].args;
	    *argString;
	    ++argString
	)
	{
		Assert(*argString == '%' || *argString == '&' || *argString == '$');
		if(*argString != '%' && *argString != '&' && *argString != '$')
			return '\0';

		++argString;
		Assert(*argString != '\0');
		if(*argString == '\0')
			return '\0';

		if (count == index)
			return *argString;

		++count;
	}

	Assert(index > count);
	return '\0';
}

size_t GameEventManager::GetNumArgs(GAME_EVENT type)
{
    Assert((type >= (GAME_EVENT) 0) && (type < GEV_MAX));
    if ((type < (GAME_EVENT) 0) || (type >= GEV_MAX))
        return 0;

    size_t count = 0;

    for
    (
        char const * argString = g_eventDescriptions[type].args;
        *argString;
        ++argString
    )
    {
        Assert(*argString == '%' || *argString == '&' || *argString == '$');
        if (*argString != '%' && *argString != '$')
        {
            break;
        }

        ++argString;
        Assert(*argString != '\0');
        if (*argString == '\0')
        {
            break;
        }

        ++count;
    }

    return count;
}

bool GameEventManager::VerifyArgs(GAME_EVENT type, const GAME_EVENT_ARGUMENT* argTypes, const void** args)
{
	Assert(type >= (GAME_EVENT)0);
	Assert(type < GEV_MAX);
	if(type < (GAME_EVENT)0 || type >= GEV_MAX)
		return false;

	GameEventDescription *desc = &g_eventDescriptions[type];
	const char *argString = desc->args;

	bool done = false;
	GAME_EVENT_ARGUMENT nextArg;

	sint32 argNum = 0;
	uint32 givenArgNum = 0;
	bool isOptional = false;

	while(!done) {
		nextArg = argTypes[givenArgNum];

		if(nextArg == GEA_End && *argString == 0)
			return true;

		if(!isOptional) {

			Assert(*argString == '%' || *argString == '&' || *argString == '$');
			if(*argString != '%' && *argString != '&' && *argString != '$')
				return false;

			if(*argString == '&')
				isOptional = true;
		} else {
			Assert(*argString == '&');
			if(*argString != '&')
				return false;
		}

		if(isOptional && nextArg == GEA_End) {

			return true;
		}

		argString++;
		argNum++;

		Assert(*argString);
		if(!(*argString))
			return FALSE;


		static Army a;
		static Unit u, c;
		static MapPoint pos;
		static TerrainImprovement imp;
		static TradeRoute route;

		sint32 value;
		Path *path;

#ifdef _DEBUG
#define DG_PRINT(fmt, val) { EVENTLOG((fmt, val)); }
#else
#define DG_PRINT(fmt, val)
#endif

		switch(nextArg) {
			case GEA_Army:
				if(!CheckArg(argNum, *argString, GEAC_ARMY)) return false;
				a = *(Army*)args[givenArgNum];
				DG_PRINT("0x%lx, ", a.m_id);
				break;
			case GEA_Unit:
				if(!CheckArg(argNum, *argString, GEAC_UNIT)) return false;
				u = *(Unit*)args[givenArgNum];
				DG_PRINT("0x%lx, ", u.m_id);
				break;
			case GEA_City:
				if(!CheckArg(argNum, *argString, GEAC_CITY)) return false;
				c = *(Unit*)args[givenArgNum];
				DG_PRINT("0x%lx, ", c.m_id);
				break;
			case GEA_Gold:
				if(!CheckArg(argNum, *argString, GEAC_GOLD)) return false;
				value = *(sint32*)args[givenArgNum];
				DG_PRINT("%d, ", value);
				break;
			case GEA_Path:
				if(!CheckArg(argNum, *argString, GEAC_PATH)) return false;
				path = *(Path**)args[givenArgNum];
				DG_PRINT("0x%lx, ", path);
				break;
			case GEA_MapPoint:
				if(!CheckArg(argNum, *argString, GEAC_MAPPOINT)) return false;
				pos = *(MapPoint*)args[givenArgNum];
				EVENTLOG(("(%d,%d), ", pos.x, pos.y));
				break;
			case GEA_Player:
				if(!CheckArg(argNum, *argString, GEAC_PLAYER)) return false;
				value = *(sint32*)args[givenArgNum];
				DG_PRINT("%d, ", value);
				break;
			case GEA_Int:
				if(!CheckArg(argNum, *argString, GEAC_INT)) return false;
				value = *(sint32*)args[givenArgNum];
				DG_PRINT("%d, ", value);
				break;
			case GEA_Direction:
				if(!CheckArg(argNum, *argString, GEAC_DIRECTION)) return false;
				value = *(sint32*)args[givenArgNum];
				DG_PRINT("%d, ", value);
				break;

			case GEA_Wonder:
				if(!CheckArg(argNum, *argString, GEAC_WONDER)) return false;
				value = *(sint32*)args[givenArgNum];
				DG_PRINT("%d, ", value);
				break;
			case GEA_Advance:
				if(!CheckArg(argNum, *argString, GEAC_ADVANCE)) return false;
				value = *(sint32*)args[givenArgNum];
				DG_PRINT("%d, ", value);
				break;
			case GEA_Improvement:
				if(!CheckArg(argNum, *argString, GEAC_IMPROVEMENT)) return false;
				imp = *(TerrainImprovement*)args[givenArgNum];
				DG_PRINT("0x%lx, ", imp.m_id);
				break;
			case GEA_TradeRoute:
				if(!CheckArg(argNum, *argString, GEAC_TRADEROUTE)) return false;
				route = *(TradeRoute*)args[givenArgNum];
				DG_PRINT("0x%lx, ", route.m_id);
				break;
			case GEA_End:
				if(*(argString) != 0) {
#ifdef _DEBUG
#ifdef WIN32
					c3errors_ErrorDialog("GameEventManager", "Not enough arguments.  Stack: %s", c3debug_StackTrace());
#endif
#endif
					return false;
				}
				return true;
			default:
				Assert(false);
				return false;
		}
		argString++;
		givenArgNum++;
	}
	return false;
}

#ifdef _DEBUG
void GameEventManager::Log(const char *fmt, ...)
{
	if (g_eventLog == FALSE)
		return;

	char text[1024];
	va_list vl;
	va_start(vl, fmt);
	vsprintf(text, fmt, vl);
	va_end(vl);

	if(m_eventLogFile)
	{
		fprintf(m_eventLogFile, "%s", text);
	}
}

void GameEventManager::Dump()
{
	FILE *f = fopen("logs" FILE_SEP "eventcb.txt", "w");

	GAME_EVENT ev;
	for(ev = (GAME_EVENT)0; ev < GEV_MAX; ev = GAME_EVENT((sint32)ev + 1)) {

		fprintf(f, "%d: GEV_%s(", (sint32)ev, g_eventDescriptions[ev].name);

		const char *argString = g_eventDescriptions[ev].args;
		BOOL first = TRUE;

		while(*argString) {
			Assert(*argString == '%' || *argString == '&' || *argString == '$');

			BOOL  optional= *argString=='&';
			if(optional)
				{
				fprintf(f, " [");
				}

			argString++;
			if(!(*argString)) {
				Assert(FALSE);
				break;
			}
			if(!first) {
				fprintf(f, ", ");
			}
			first = FALSE;
			fprintf(f, "%s", ArgCharToName(*argString));
			argString++;

			if(optional)
			{
				fprintf(f, "]");
			}
		}

		fprintf(f, "): %s\n", g_eventDescriptions[ev].description);

		if(m_hooks[ev]) {
			m_hooks[ev]->Dump(f);
		} else {
			fprintf(f, "  <empty>\n");
		}
		fprintf(f, "\n");
	}
	fclose(f);
}
#endif

GAME_EVENT GameEventManager::GetEventIndex(const MBCHAR *name)
{
	GAME_EVENT e;
	for(e = (GAME_EVENT)0; e < GEV_MAX; e = GAME_EVENT(sint32(e) + 1)) {
		if(!stricmp(g_eventDescriptions[e].name, name))
			return e;
	}
	return GEV_MAX;
}

const char *GameEventManager::GetEventName(GAME_EVENT ev)
{
	if(ev < (GAME_EVENT)0 || ev >= GEV_MAX) {
		return "EventNone";
	}

	return g_eventDescriptions[ev].name;
}

bool GameEventManager::EventsPending() const
{
	return m_eventList->GetCount() > 0;
}

void GameEventManager::GotUserInput()
{
	m_needUserInput = false;
}

void GameEventManager::Pause()
{
	m_pauseCount++;
}

void GameEventManager::Resume()
{
	m_pauseCount--;
	Assert(m_pauseCount >= 0);
}

void GameEventManager::NotifyResync()
{
	m_eventList->DeleteAll();
	m_deferredEndTurnEvents.DeleteAll();
	m_needUserInput = false;
	m_endTurnRequested = false;
	if (m_endTurnInterrupted)
	{
		m_endTurnInterrupted = false;
		m_lastTurnPlayer = -1;
	}
}

bool GameEventManager::EndTurnInterrupted() const
{
	return m_endTurnInterrupted &&
	       m_lastTurnPlayer == g_selected_item->GetCurPlayer() &&
	       g_player[m_lastTurnPlayer] &&
	       g_player[m_lastTurnPlayer]->m_current_round == m_lastTurnProcessed;
}

void GameEventManager::InterruptEndTurn()
{
	if (!m_endTurnRequested || m_lastTurnPlayer != g_selected_item->GetCurPlayer())
		return;

	m_endTurnRequested = false;
	m_endTurnInterrupted = true;

	// Only the events queued together by EndTurnRequest belong to this
	// pass. Leave the current move and unrelated orders in the live queue.
	PointerList<GameEvent>::Walker it(m_eventList);
	while (it.IsValid())
	{
		GameEvent *event = it.GetObj();
		if ((!m_processing || event != GetHeadEvent()) && event->GetType() == GEV_BeginTurnExecute &&
		    event->GetSerial() >= m_firstEndTurnEvent && event->GetSerial() < m_afterEndTurnEvent)
			m_deferredEndTurnEvents.AddTail(it.Remove());
		else
			it.Next();
	}
}

void GameEventManager::EndTurnOnTimeout()
{
	const PLAYER_INDEX owner = g_selected_item->GetCurPlayer();
	Player *player = g_player[owner];
	if (!player)
		return;

	// An alert may still be waiting for the director to display it.
	// Use the same No action as the dialog before handing over the turn.
	DynamicArray<Message> *messages = player->GetMessages();
	const SlicSegment *border = g_slicEngine->GetSegment("13IAEnteringLands");
	for (sint32 i = messages->Num() - 1; border && i >= 0; --i)
	{
		Message message = messages->Access(i);
		if (!g_theMessagePool->IsValid(message) || !message.IsAlertBox())
			continue;

		MessageData *data = message.AccessData();
		if (data->GetSlicSegment() != border)
			continue;

		SlicButton *decline = data->GetButton(0);
		if (decline)
			decline->Callback();

		// Expiry ends this pass. Other armies keep their orders for next turn.
		m_lastTurnPlayer = owner;
		m_lastTurnProcessed = player->m_current_round;
		m_endTurnInterrupted = false;
		m_deferredEndTurnEvents.DeleteAll();
	}

	EndTurnRequest();
}

void GameEventManager::EndTurnRequest(bool skipArmyOrders)
{
	const PLAYER_INDEX currentPlayer = g_selected_item->GetCurPlayer();
	if (currentPlayer == g_selected_item->GetVisiblePlayer())
	{
		Player *player = g_player[currentPlayer];
		if (skipArmyOrders)
		{
			// The LAN timer can expire before the next player takes over.
			// Don't let it restart the orders skipped by Ctrl+Enter.
			if (g_network.IsActive() && g_network.IsSpeedStyle())
			{
				m_lastTurnPlayer = currentPlayer;
				m_lastTurnProcessed = player->m_current_round;
				m_endTurnInterrupted = false;
				m_deferredEndTurnEvents.DeleteAll();
			}
		}
		else if (m_lastTurnPlayer != currentPlayer || m_lastTurnProcessed != player->m_current_round)
		{
			m_lastTurnPlayer = currentPlayer;
			m_lastTurnProcessed = player->m_current_round;
			m_endTurnInterrupted = false;
			m_deferredEndTurnEvents.DeleteAll();

			Pause();
			m_firstEndTurnEvent = m_serial;

			player->m_endingTurn = TRUE;
			for (sint32 i = 0; i < player->m_all_armies->Num(); i++) {
				AddEvent(GEV_INSERT_Tail, GEV_BeginTurnExecute,
									   GEA_Army, player->m_all_armies->Access(i).m_id,
									   GEA_End);
			}
			player->m_endingTurn = FALSE;
			m_afterEndTurnEvent = m_serial;

			Resume();
		}
		else if (m_endTurnInterrupted)
		{
			m_endTurnInterrupted = false;
			while (!m_deferredEndTurnEvents.IsEmpty())
				m_eventList->AddTail(m_deferredEndTurnEvents.RemoveHead());
		}
	}

	if (!m_eventList->IsEmpty() || m_endTurnRequested)
	{
		DPRINTF(k_DBG_GAMESTATE,("GameEventManager::EndTurnRequest, but there are %d pending actions (or it was already requested), not doing it yet.\n", m_eventList->GetCount()));
		m_endTurnRequested = true;
	} else {
		g_director->AddEndTurn();
	}
}

void GameEventManager::RemoveHead()
{
	m_eventList->RemoveHead();

	if (m_eventList->IsEmpty())
	{
		if (m_endTurnRequested)
		{
			Player *player = g_player[g_selected_item->GetCurPlayer()];
			if (player && (!g_network.IsActive() || g_network.IsLocalPlayer(g_selected_item->GetCurPlayer())))
			{
				m_endTurnRequested = false;
				// The initial request already scheduled or deliberately skipped army orders.
				EndTurnRequest(true);
			}
		}
	}
}
