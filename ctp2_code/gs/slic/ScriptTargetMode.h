//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ header
// Description  : SLIC-driven map tile targeting mode
//
//----------------------------------------------------------------------------
//
// Provides a "pick a tile" targeting cursor that fires a named SLIC
// callback segment with (player, location[, unit, city]) when the player clicks.
// Allows SLIC scripts to request point-at-map targeting for any purpose
// (offensive abilities, teleport destinations, terrain effects, etc.).
//
// Whether the mode is active is owned by the control panel: it is active
// exactly when ControlPanelWindow::GetTargetingMode() is
// CP_TARGETING_MODE_SCRIPT_PENDING, like every other targeting mode. This
// class holds the callback, player, optional target kind/range filter, and
// optional source unit.
//
//----------------------------------------------------------------------------

#ifdef HAVE_PRAGMA_ONCE
#pragma once
#endif
#ifndef __SCRIPT_TARGET_MODE_H__
#define __SCRIPT_TARGET_MODE_H__

#include "MapPoint.h"
#include "Unit.h"

// Size of the buffer that holds the callback segment name, terminator included.
#define k_SCRIPT_TARGET_CALLBACK_NAME_SIZE 256

enum ScriptTargetKind
{
	SCRIPT_TARGET_ANY        = 0,
	SCRIPT_TARGET_TILE       = 1,
	SCRIPT_TARGET_UNIT       = 2,
	SCRIPT_TARGET_CITY       = 3,
	SCRIPT_TARGET_OWN_UNIT   = 4,
	SCRIPT_TARGET_ENEMY_UNIT = 5,
	SCRIPT_TARGET_OWN_CITY   = 6,
	SCRIPT_TARGET_ENEMY_CITY = 7
};

class ScriptTargetMode
{
public:
	static void Initialize(void);
	static void Cleanup(void);

	ScriptTargetMode();

	void Begin(sint32 player, const char *callback_name);
	void BeginEx(sint32 player, const char *callback_name, sint32 target_kind,
	             const Unit &source_unit, sint32 min_range, sint32 max_range);
	bool HandleClick(const MapPoint &pos);
	void Cancel(void);
	bool IsActive(void) const;
	bool IsValidTarget(const MapPoint &pos) const;

private:
	static void CopyCallbackName(char *dest, const char *source);

	sint32 m_player;
	sint32 m_targetKind;
	Unit   m_sourceUnit;
	sint32 m_minRange;
	sint32 m_maxRange;
	char   m_callbackName[k_SCRIPT_TARGET_CALLBACK_NAME_SIZE];
};

extern ScriptTargetMode *g_scriptTargetMode;

#endif // __SCRIPT_TARGET_MODE_H__
