#ifdef HAVE_PRAGMA_ONCE
#pragma once
#endif
#ifndef __ORDER_H__
#define __ORDER_H__

class Order;

enum ORDER_RESULT {
	ORDER_RESULT_ILLEGAL,
	ORDER_RESULT_FAILED,
	ORDER_RESULT_SUCCEEDED,
	ORDER_RESULT_INCOMPLETE,
	ORDER_RESULT_SUCCEEDED_INCOMPLETE,
};

// What a move order (UNIT_ORDER_MOVE) does when the moving army reveals
// new units. Stored in the argument (m_argument) of the order, see the
// k_MOVE_ORDER_* constants below.
enum MOVE_STOP_FOR {
	MOVE_STOP_FOR_DEFAULT = 0,	// stop for every unit revealed
	MOVE_STOP_FOR_NOTHING,		// stop for nothing revealed
	MOVE_STOP_FOR_MILITARY,		// stop only for military units revealed
	MOVE_STOP_FOR_CIVILIAN		// stop only for civilian units revealed
};

// The bits of the argument (m_argument) of an order:
//   bit 0        - a move order that includes an attack at the destination
//   bits 4 and 5 - the MOVE_STOP_FOR_* option of a move order
enum {
	k_MOVE_ORDER_ARG_INCLUDES_ATTACK = 0x01,
	k_MOVE_ORDER_STOP_FOR_MASK       = 0x30,
	k_MOVE_ORDER_STOP_FOR_SHIFT      = 4
};

#include "Unit.h"       // UNIT_ORDER_TYPE

struct OrderInfo {
	UNIT_ORDER_TYPE m_type;
	const char *m_name;
	sint32 m_goldCost;
	sint32 m_moveCost;
	sint32 m_failSound;
	sint32 m_workSound;
	void *m_userData;
};

extern OrderInfo g_orderInfo[];
extern sint32 g_numOrderInfo;
extern sint32 g_orderInfoMap[UNIT_ORDER_MAX];

#include "GameEventDescription.h"
#include "cursormanager.h"
#include "MapPoint.h"

class CivArchive;
class GameEventArgList;
class OrderRecord;
class Path;

class Order {
public:
	UNIT_ORDER_TYPE m_order;
	Path *m_path;
	sint32 m_round;
	MapPoint m_point;
	sint32 m_argument;
	sint32 m_index;

	GAME_EVENT m_eventType;
	GameEventArgList *m_gameEventArgs;

	Order(UNIT_ORDER_TYPE order, Path *path, const MapPoint &point,
		  sint32 argument);
	Order(CivArchive &archive);
	Order()
	{
		m_order = UNIT_ORDER_NONE;
		m_path = NULL;
		m_round = -1;
		m_argument = 0;
		m_index = -1;
		m_gameEventArgs = NULL;
	}

#if defined(__GNUC__)
	// GCC optimizes away the NULLing in the destructor
	// Since the Order objects comes from a pool it is
	// effectively deleted, twice. That is the design,
	// whether that is good or bad is another question.
	__attribute__((optimize("-O0"))) ~Order();
#elif defined(_MSC_VER) // This is actually about the compiler
	~Order();
#else
#pragma message(__FILE__ "(" STRING(__LINE__) "): warning: Check whether your compiler makes trouble here")
	~Order();
#endif

	void *operator new(size_t size);
	void operator delete (void *ptr);

	void Serialize(CivArchive &archive);

	static bool IsSpecialAttack(UNIT_ORDER_TYPE order);
	static GAME_EVENT OrderToEvent(UNIT_ORDER_TYPE order);
	static void AssociateEventsWithOrders();

	static CURSORINDEX GetCursor(OrderRecord *order);
	static CURSORINDEX GetInvalidCursor(OrderRecord *order);
};
#endif
