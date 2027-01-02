//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Turn display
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
// - None
//
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - Crash prevented.
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "TurnYearStatus.h"

#include <sstream>
#include "aui_ldl.h"
#include "ctp2_button.h"
#include "newturncount.h"
#include "StrDB.h"
#include "ctp2_Static.h"
#include "SelItem.h"
#include "player.h"
#include "primitives.h"
#include "c3errors.h"
#include "ScenarioCalendar.h"
#include "ScenarioDisplay.h"
#include "colorset.h"           // g_colorSet
#include "gamefile.h"           // g_isScenario
#include "CivPaths.h"           // g_civPaths
#include "Diffcly.h"            // diffutil_GetYearFromTurn
#include "GameSettings.h"       // g_theGameSettings

namespace
{
	ScenarioCalendar calendar;
}

const MBCHAR *TurnYearStatus::GetCurrentYear()
{
	sint32 currentYear = NewTurnCount::GetCurrentYear(g_selected_item->GetVisiblePlayer());

	sint32 round       = g_player[g_selected_item->GetVisiblePlayer()] ?
	                     g_player[g_selected_item->GetVisiblePlayer()]->m_current_round :
	                     NewTurnCount::GetCurrentRound();

	return TurnYearStatus::GetYearString(currentYear, round);
}

const MBCHAR *TurnYearStatus::GetPastYearString(sint32 year)
{
	sint32 round = -1;
	if (!calendar.Empty() && g_theGameSettings)
	{
		// Custom years are listed by round: the first round that reached this year
		sint32 const diff = g_theGameSettings->GetDifficulty();
		round = NewTurnCount::GetCurrentRound();
		while (round > 0 && diffutil_GetYearFromTurn(diff, round - 1) >= year)
		{
			--round;
		}
	}

	return GetYearString(year, round);
}

const MBCHAR *TurnYearStatus::GetYearString(sint32 currentYear, sint32 round)
{
	if (!calendar.Empty()) return calendar.Label(round);

	static MBCHAR buf[1024];
	if (currentYear == 0) currentYear = 1;
	AUI_ERRCODE errcode = AUI_ERRCODE_OK;
	aui_StringTable table(&errcode, "YearStrings");
	const std::string text = std::to_string(abs(currentYear)) + table.GetString(currentYear < 0 ? 0 : 1);
	Utf8::Copy(buf, sizeof(buf), text.c_str());
	return buf;
}

const MBCHAR *TurnYearStatus::GetCurrentRound()
{
	static MBCHAR buf[1024];
	sint32 round = g_player[g_selected_item->GetVisiblePlayer()] ?
	                   g_player[g_selected_item->GetVisiblePlayer()]->m_current_round :
	                   NewTurnCount::GetCurrentRound();
	const std::string label = std::to_string(round) + " " + g_theStringDB->GetNameStr("str_ldl_Turns");
	Utf8::Copy(buf, sizeof(buf), label.c_str());
	return buf;
}

void TurnYearStatus::BuildTurnLengthOverride()
{
	calendar.Clear();
	const char *directory = g_civPaths->GetCurScenarioPath();
	if (!directory || !*directory || (!g_isScenario && !*g_scenarioName)) return;

	const SavePath folder(directory);
	const auto source = ScenarioDisplay::Load(folder, g_civPaths->GetLocalizedPath(),
		"turnlength.txt", [](FILE *file) { return calendar.Load(file); });
	if (source == ScenarioDisplay::Source::Invalid)
	{
		const std::string text = "Expected UTF-8 lines of the form turn,label in turnlength.txt under "
		                       + folder.Utf8Path();
		c3errors_Notify("Scenario", text.c_str());
	}
}

void TurnYearStatus::CleanupTurnLengthOverride()
{
	calendar.Clear();
}

TurnYearStatus::TurnYearStatus(const MBCHAR *ldlBlock)
:   m_turnYearStatus (static_cast<ctp2_Button*>(aui_Ldl::GetObject(ldlBlock, "TurnYearStatus"))),
    m_dougsProgress  (static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock, "DougsProgressBar"))),
    m_displayType    (DISPLAY_YEAR)
{
	Assert(m_turnYearStatus);

	m_turnYearStatus->SetActionFuncAndCookie(TurnYearStatusActionCallback, this);

	m_dougsProgress->SetDrawCallbackAndCookie(DrawDougsProgress, this);
}

void TurnYearStatus::UpdatePlayer(PLAYER_INDEX player)
{
	Update();
}

void TurnYearStatus::Update()
{
	switch(m_displayType)
	{
		case DISPLAY_YEAR:
			m_turnYearStatus->SetText(calendar.Empty() ? GetCurrentYear()
			                        : calendar.Label(NewTurnCount::GetCurrentRound()));
			break;
		case DISPLAY_TURN:

			m_turnYearStatus->SetText(GetCurrentRound());
			break;
		default:
			Assert(false);
			break;
	}
	m_dougsProgress->ShouldDraw(TRUE);
}

void TurnYearStatus::TurnYearStatusActionCallback(aui_Control *control, uint32 action,
												  uint32 data, Cookie cookie)
{

	if(action != static_cast<uint32>(AUI_BUTTON_ACTION_EXECUTE))
		return;


	TurnYearStatus *turnYearStatus = static_cast<TurnYearStatus*>(cookie.m_voidPtr);

	turnYearStatus->m_displayType = static_cast<DisplayType>(
		(turnYearStatus->m_displayType + 1) % NUMBER_OF_DISPLAY_TYPES);

	turnYearStatus->Update();
}

AUI_ERRCODE TurnYearStatus::DrawDougsProgress(ctp2_Static *control,
                                              aui_Surface *surface,
                                              RECT &rect,
                                              Cookie cookie)
{
	if(g_selected_item == NULL)
		return AUI_ERRCODE_OK;

	if (NULL == g_player)
	{
		return AUI_ERRCODE_OK;
	}

	if(!g_player[g_selected_item->GetVisiblePlayer()])
	{
		return AUI_ERRCODE_OK;
	}

	primitives_PaintRect16(surface, &rect, g_colorSet->GetColor(COLOR_BLACK));
	if(g_selected_item->GetVisiblePlayer() != g_selected_item->GetCurPlayer())
	{
		sint32 p;

		sint32 alive = 0;
		sint32 progress = 0;

		sint32 startp = g_selected_item->GetVisiblePlayer() + 1;
		if(startp >= k_MAX_PLAYERS)
			startp = 0;

		for(p = startp; p != g_selected_item->GetVisiblePlayer(); p++)
		{
			if(g_player[p])
			{
				alive++;
			}

			if(p == g_selected_item->GetCurPlayer())
			{
				progress = alive;
			}

			if(p == k_MAX_PLAYERS - 1)
			{
				p = -1;
			}
		}

		if(alive > 0)
		{
			RECT tmp = rect;
			sint32 width = tmp.right - tmp.left;
			sint32 displayWidth = (width * progress) / alive;
			if(displayWidth > width)
			{
				displayWidth = width;
			}

			tmp.right = tmp.left + displayWidth;
			primitives_PaintRect16(surface, &tmp, g_colorSet->GetPlayerColor(g_selected_item->GetCurPlayer()));
		}
	}
	else // Use the progress bar to indicate how many units have got their orders for this turn
	{
		RECT tmp = rect;
		sint32 width = tmp.right - tmp.left;
		sint32 displayWidth = static_cast<sint32>(width * g_selected_item->UnitsDoneRatio());

		if(displayWidth > width)
		{
			displayWidth = width;
		}

		tmp.right = tmp.left + displayWidth;
		primitives_PaintRect16(surface, &tmp, g_colorSet->GetPlayerColor(g_selected_item->GetCurPlayer()));

		tmp = rect;
		width = tmp.right - tmp.left;
		displayWidth = static_cast<sint32>(width * g_selected_item->UnitsBusyRatio());

		if(displayWidth > width)
		{
			displayWidth = width;
		}

		tmp.right = tmp.left + displayWidth;
		primitives_PaintRect16(surface, &tmp, g_colorSet->GetDarkPlayerColor(g_selected_item->GetCurPlayer())); // use FOW color for units with continuing orders
	}

	return AUI_ERRCODE_OK;
}
