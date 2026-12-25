#include "c3.h"

#include "EndTurnButton.h"

#include "aui_ldl.h"
#include "ctp2_button.h"
#include "SelItem.h"

#include "AttractWindow.h"
#include "GameEventManager.h"

EndTurnButton::EndTurnButton(const MBCHAR *ldlBlock) :
m_endTurn(static_cast<ctp2_Button*>(aui_Ldl::GetObject(ldlBlock, "TurnButton")))
{
	Assert(m_endTurn);

	for (size_t i = 0; i < m_endTurn->NumChildren(); ++i)
		m_endTurn->GetChildByIndex(i)->IgnoreEvents(TRUE);

	m_endTurn->SetActionFuncAndCookie(EndTurnButtonActionCallback, this);
	m_endTurn->SetRightClickActionFuncAndCookie(EndTurnButtonRightClickCallback, this);

	m_endTurn->Enable(false);
}


void EndTurnButton::UpdatePlayer(PLAYER_INDEX player)
{
	if(g_selected_item->GetVisiblePlayer() == player)
		m_endTurn->Enable(true);
	else
		m_endTurn->Enable(false);

	g_attractWindow->RemoveRegion(m_endTurn);
}

void EndTurnButton::EndTurnButtonActionCallback(aui_Control *control, uint32 action, uint32 data, Cookie cookie)
{
	if(action != static_cast<uint32>(AUI_BUTTON_ACTION_EXECUTE))
		return;

	DPRINTF(k_DBG_GAMESTATE, ("Button end turn, %d\n", g_selected_item->GetCurPlayer()));
	if((g_selected_item->GetCurPlayer() != g_selected_item->GetVisiblePlayer())) {
		DPRINTF(k_DBG_GAMESTATE, ("But not my turn!\n"));
		return;
	}

	g_selected_item->RegisterManualEndTurn();
	g_gevManager->EndTurnRequest();
}

//----------------------------------------------------------------------------
//
// Name       : EndTurnButton::EndTurnButtonRightClickCallback
//
// Description: Right-click navigation without ending the turn: selects the
//              next army that has not moved yet or, when there is none, the
//              next city with an empty build queue, and centres the map on
//              it.
//
//----------------------------------------------------------------------------
void EndTurnButton::EndTurnButtonRightClickCallback(aui_Control *control, uint32 action, uint32 data, Cookie cookie)
{
	if(action != static_cast<uint32>(AUI_BUTTON_ACTION_EXECUTE))
		return;

	if((g_selected_item->GetCurPlayer() != g_selected_item->GetVisiblePlayer())) {
		DPRINTF(k_DBG_GAMESTATE, ("But not my turn!\n"));
		return;
	}

	if(!g_selected_item->NextUnmovedUnitOrEmptyCity())
	{
		DPRINTF(k_DBG_GAMESTATE, ("Right-click End Turn: nothing left to select\n"));
	}
}
