//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : SLIC-driven map tile targeting mode
//
//----------------------------------------------------------------------------
//
// When BeginTargetMode("callback") or BeginTargetModeEx(...) is called from SLIC,
// this enters a crosshair cursor mode. On left-click, validates target kind
// and range, fires the named SLIC segment with player, location, and optional
// unit/city context, then exits targeting mode.
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "ScriptTargetMode.h"

#include <cstring>

#include "Army.h"
#include "Cell.h"
#include "cellunitlist.h"
#include "controlpanelwindow.h"
#include "cursormanager.h"
#include "SlicEngine.h"
#include "SlicObject.h"
#include "World.h"

ScriptTargetMode *g_scriptTargetMode = NULL;

void ScriptTargetMode::Initialize(void)
{
	Cleanup();
	g_scriptTargetMode = new ScriptTargetMode();
}

void ScriptTargetMode::Cleanup(void)
{
	delete g_scriptTargetMode;
	g_scriptTargetMode = NULL;
}

ScriptTargetMode::ScriptTargetMode()
:	m_player(0),
	m_targetKind(SCRIPT_TARGET_ANY),
	m_sourceUnit(),
	m_minRange(-1),
	m_maxRange(-1)
{
	m_callbackName[0] = '\0';
}

void ScriptTargetMode::CopyCallbackName(char *dest, const char *source)
{
	strncpy(dest, source, k_SCRIPT_TARGET_CALLBACK_NAME_SIZE - 1);
	dest[k_SCRIPT_TARGET_CALLBACK_NAME_SIZE - 1] = '\0';
}

void ScriptTargetMode::Begin(sint32 player, const char *callback_name)
{
	BeginEx(player, callback_name, SCRIPT_TARGET_ANY, Unit(), -1, -1);
}

void ScriptTargetMode::BeginEx(sint32 player, const char *callback_name, sint32 target_kind,
                               const Unit &source_unit, sint32 min_range, sint32 max_range)
{
	Assert(callback_name && callback_name[0] != '\0');

	if (!g_controlPanel)
		return;

	m_player     = player;
	m_targetKind = target_kind;
	m_sourceUnit = source_unit;
	m_minRange   = min_range;
	m_maxRange   = max_range;
	CopyCallbackName(m_callbackName, callback_name);

	g_controlPanel->SetScriptTargetingMode();

	if (g_cursorManager)
		g_cursorManager->SetCursor(CURSORINDEX_TARGET);
}

bool ScriptTargetMode::IsValidTarget(const MapPoint &pos) const
{
	if (!g_theWorld)
		return false;

	Cell *cell = g_theWorld->GetCell(pos);
	if (!cell)
		return false;

	if (m_minRange >= 0 || m_maxRange >= 0)
	{
		if (!m_sourceUnit.IsValid())
			return false;
		sint32 dist = m_sourceUnit.RetPos().NormalizedDistance(pos);
		if (m_minRange >= 0 && dist < m_minRange)
			return false;
		if (m_maxRange >= 0 && dist > m_maxRange)
			return false;
	}

	switch (m_targetKind)
	{
	case SCRIPT_TARGET_ANY:
	case SCRIPT_TARGET_TILE:
		return true;

	case SCRIPT_TARGET_UNIT:
		return cell->GetNumUnits() > 0 && cell->UnitArmy() && cell->UnitArmy()->GetTopVisibleUnit(m_player).IsValid();

	case SCRIPT_TARGET_OWN_UNIT:
		return cell->GetNumUnits() > 0 && cell->UnitArmy() && cell->UnitArmy()->GetOwner() == m_player
		    && cell->UnitArmy()->GetTopVisibleUnit(m_player).IsValid();

	case SCRIPT_TARGET_ENEMY_UNIT:
		return cell->GetNumUnits() > 0 && cell->UnitArmy() && cell->UnitArmy()->GetOwner() != m_player
		    && cell->UnitArmy()->GetTopVisibleUnit(m_player).IsValid();

	case SCRIPT_TARGET_CITY:
		return cell->GetCity().IsValid();

	case SCRIPT_TARGET_OWN_CITY:
		return cell->GetCity().IsValid() && cell->GetCity().GetOwner() == m_player;

	case SCRIPT_TARGET_ENEMY_CITY:
		return cell->GetCity().IsValid() && cell->GetCity().GetOwner() != m_player;

	default:
		return false;
	}
}

bool ScriptTargetMode::HandleClick(const MapPoint &pos)
{
	if (!IsActive())
		return false;

	if ((m_minRange >= 0 || m_maxRange >= 0) && !m_sourceUnit.IsValid())
	{
		Cancel();
		return true;
	}

	if (!IsValidTarget(pos))
		return true;

	char callbackName[k_SCRIPT_TARGET_CALLBACK_NAME_SIZE];
	CopyCallbackName(callbackName, m_callbackName);
	const sint32 player = m_player;
	const Unit sourceUnit = m_sourceUnit;
	Cancel();

	if (g_slicEngine) {
		SlicObject *so = new SlicObject(callbackName);
		so->AddPlayer(player);
		so->AddLocation(pos);
		so->AddRecipient(player);

		Cell *cell = g_theWorld ? g_theWorld->GetCell(pos) : NULL;
		if (sourceUnit.IsValid()) {
			so->AddUnit(sourceUnit);
		} else if (cell && cell->GetNumUnits() > 0 && cell->UnitArmy()) {
			Unit topUnit = cell->UnitArmy()->GetTopVisibleUnit(player);
			if (topUnit.IsValid())
				so->AddUnit(topUnit);
		}
		if (cell && cell->GetCity().IsValid()) {
			so->AddCity(cell->GetCity());
		}

		g_slicEngine->Execute(so);
	}

	return true;
}

void ScriptTargetMode::Cancel(void)
{
	if (IsActive())
		g_controlPanel->ClearTargetingMode();
}

bool ScriptTargetMode::IsActive(void) const
{
	return g_controlPanel &&
	       g_controlPanel->GetTargetingMode() == CP_TARGETING_MODE_SCRIPT_PENDING;
}
