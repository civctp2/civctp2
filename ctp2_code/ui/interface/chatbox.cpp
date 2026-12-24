//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : user interface for chatbox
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
// - Added toggles for army and cell text graphic options. PFT, 07 Mar 05
// - Added /debugplayer command, to be able to set the log player during
//   execution even in non-debug sessions. (13-Aug-2008 Martin Gühmann)
// - Added feedback for the easter eggs. (30-Dec-2018 Martin Gühmann)
// - Seperated /debugcells on and off. (30-Dec-2018 Martin Gühmann)
// - Added player option to /debugcells easter egg, to look only on the
//   settle cells of one player instead of all players. (30-Dec-2018 Martin Gühmann)
//
//----------------------------------------------------------------------------

#include "c3.h"

#include "aui_surface.h"
#include "aui_bitmapfont.h"
#include "aui_stringtable.h"
#include "aui_uniqueid.h"
#include "pixelutils.h"
#include "primitives.h"
#include "aui_ranger.h"
#include "c3ui.h"
#include "background.h"
#include "c3_hypertextbox.h"
#include "c3textfield.h"
#include "tiledmap.h"               // g_tiledMap
#include "chatbox.h"
#include "network.h"                // g_network
#include "SelItem.h"                // g_selected_item
#include "newturncount.h"
#include "TurnCnt.h"                // g_turn
#include "civapp.h"
#include "controlpanelwindow.h"     // g_controlPanel
#include "director.h"               // g_director
#include "radarmap.h"               // g_radarMap
#include "Civilisation.h"
#include "player.h"                 // g_player
#include "ctpai.h"                  // CtpAi::BeginDiplomacy
#include "SlicEngine.h"
#include "radarwindow.h"
#include "ctp2_Window.h"
#include "colorset.h"               // g_colorSet
#include "gamesounds.h"
#include "soundmanager.h"           // g_soundManager
#include "World.h"                  // g_theWorld;
#include "tiledmap.h"               // g_tiledMap
#include "gfx_options.h"
#include "GameEventManager.h"
#include "pollution.h"


#if defined(__AUI_USE_SDL__)
#include "SDL2/SDL.h"
#include "civ3_main.h"
#endif

#if defined (_DEBUG) || defined(USE_LOGGING)
#include "ctpaidebug.h"
#endif

extern MBCHAR       g_slic_filename[_MAX_PATH];
extern BOOL         g_letUIProcess;
extern C3UI			*g_c3ui;
extern Background	*g_background;
extern CivApp		*g_civApp;
extern HWND			gHwnd;
extern Pollution                *g_thePollution;

ChatBox				*g_chatBox = NULL;

void ChatBox::Initialize(void)
{
	g_chatBox = new ChatBox;
}

void ChatBox::Cleanup(void)
{
	if (g_chatBox)
		delete g_chatBox;

	g_chatBox = NULL;
}

ChatBox::ChatBox()
{
	AUI_ERRCODE		errcode = AUI_ERRCODE_OK;

	m_chatWindow = new ChatWindow(&errcode, aui_UniqueId(), "ChatWindow", 16,
									AUI_WINDOW_TYPE_FLOATING, this);
	Assert(AUI_NEWOK(m_chatWindow, errcode));
	if (!m_chatWindow || errcode != AUI_ERRCODE_OK) return;

	m_active = false;
}

ChatBox::~ChatBox()
{
	if (m_active && m_chatWindow)
	{
		g_c3ui->RemoveWindow(m_chatWindow->Id());
	}

	delete m_chatWindow;
}

void ChatBox::AddText(const MBCHAR *text)
{
	m_chatWindow->GetTextBox()->AppendHyperText(text);

	aui_Ranger *ranger = m_chatWindow->GetTextBox()->GetRanger();
	ranger->SetValue(ranger->GetValueX(), ranger->GetMaximumY());
}

void ChatBox::SetActive(bool active)
{
	if (!m_chatWindow) return;

	if (active)
	{
		g_c3ui->AddWindow(m_chatWindow);
		m_chatWindow->GetTextField()->SetKeyboardFocus();
	}
	else
	{
		g_c3ui->RemoveWindow(m_chatWindow->Id());
	}

	m_active = active;
}

void ChatBox::AddLine(sint32 playerNum, const MBCHAR *text)
{
	COLOR		color = g_colorSet->ComputePlayerColor(playerNum);
	COLORREF	colorRef = g_colorSet->GetColorRef(color);

	// ctp2-redux: the text (from a chat packet too) was colored into 260
	// bytes on the stack without a check; now it is cut to the size of the
	// chat line of the network (400) and colored into room for it
	MBCHAR			line[400];
	snprintf(line, sizeof(line), "%s", text);
	MBCHAR			coloredText[sizeof(line) + 64];
	memset(coloredText, 0, sizeof(coloredText));

	m_chatWindow->ColorizeString(coloredText, line, colorRef);

	strcat(coloredText, "\n");

	m_chatWindow->GetTextBox()->AppendHyperText(coloredText);

	aui_Ranger *ranger = m_chatWindow->GetTextBox()->GetRanger();
	ranger->SetValue(ranger->GetValueX(), ranger->GetMaximumY());

	if (g_c3ui->GetWindow(m_chatWindow->Id()) == NULL)
	{
		g_soundManager->AddSound(SOUNDTYPE_SFX, (uint32)0,
									gamesounds_GetGameSoundID(GAMESOUNDS_CHAT_MESSAGE),
									0,
									0);
	}
}

ChatWindow::ChatWindow
(
    AUI_ERRCODE *   retval,
    uint32          id,
    const MBCHAR *  ldlBlock,
    sint32          bpp,
    AUI_WINDOW_TYPE type,
    ChatBox *       parent
)
:
    C3Window        (retval, id, ldlBlock, bpp, type),
    m_textBox       (NULL),
    m_textField     (NULL),
    m_chatBox       (parent)
{
	*retval = InitCommonLdl(ldlBlock);
	Assert( AUI_SUCCESS(*retval) );
}

ChatWindow::~ChatWindow()
{
	delete m_textBox;
	delete m_textField;
	// m_chatBox not deleted: reference only
}

AUI_ERRCODE ChatWindow::InitCommonLdl(const MBCHAR *ldlBlock)
{
	MBCHAR			controlBlock[k_AUI_LDL_MAXBLOCK + 1];
	AUI_ERRCODE		errcode = AUI_ERRCODE_OK;

	sprintf(controlBlock, "%s.%s", ldlBlock, "ChatTextBox");
	m_textBox = new c3_HyperTextBox(&errcode, aui_UniqueId(), controlBlock, NULL, nullptr);
	Assert( AUI_NEWOK(m_textBox, errcode) );
	if ( !AUI_NEWOK(m_textBox, errcode) ) return AUI_ERRCODE_MEMALLOCFAILED;
	AddControl(m_textBox);
	m_textBox->SetHyperTextCodePage(aui_BitmapFont::GetSingleByteAnsiCodePage());

	sprintf(controlBlock, "%s.%s", ldlBlock, "ChatTextField");
	m_textField = new C3TextField(&errcode, aui_UniqueId(), controlBlock,
									ChatWindow::ChatCallback, (void *)this);
	Assert( AUI_NEWOK(m_textField, errcode) );
	if ( !AUI_NEWOK(m_textField, errcode) ) return AUI_ERRCODE_MEMALLOCFAILED;

	m_textField->SetMaxFieldLen(k_CHATBOX_LINE_LENGTH);

	AddControl(m_textField);

	SetDraggable(TRUE);

	m_grabRegion->Move(0, 0);
	m_grabRegion->Resize(m_width, m_height);

	Move(0, g_radarWindow->Y() - m_height);

	return AUI_ERRCODE_OK;
}

void ChatWindow::ColorizeString(MBCHAR *destString, const MBCHAR *srcString, COLORREF colorRef)
{
	if (!destString) return;
	if (!srcString) return;

	destString[0] = '\0';

	uint32 r = (colorRef & 0x000000FF);
	uint32 g = (colorRef & 0x0000FF00) >> 8;
	uint32 b = (colorRef & 0x00FF0000) >> 16;

	MBCHAR		colorString[20];
	sprintf(colorString, "<c:%u,%u,%u>", r, g, b);
	strcat(destString, colorString);
	strcat(destString, srcString);

	sprintf(colorString, "<e>");
	strcat(destString, colorString);
}

void ChatWindow::ChatCallback(aui_Control *control, uint32 action, uint32 data, Cookie cookie)
{
	if(action != (uint32)AUI_TEXTFIELD_ACTION_EXECUTE)
		return;

	ChatWindow		*chatWindow = (ChatWindow *)cookie.m_voidPtr;

	MBCHAR			str[k_CHATBOX_LINE_LENGTH];

	chatWindow->GetTextField()->GetFieldText(str, k_CHATBOX_LINE_LENGTH);
	chatWindow->GetTextField()->SetFieldText("");

	if (strlen(str) == 0 || !strcmp(str, "\n"))
	{
		chatWindow->GetChatBox()->SetActive(false);
		return;
	}

	if (chatWindow->CheckForEasterEggs(str))
	{
		return;
	}

	g_network.SendChatText(str, strlen(str));
}

BOOL ChatWindow::CheckForEasterEggs(const MBCHAR *s)
{
	// Does nothing
	if (!strcmp(s, "pacman"))
	{
		return TRUE;
	}

	// Does nothing
	else if (!strcmp(s, "toe"))
	{
		return TRUE;
	}

	// Sets the game on auto-endturn for the given number of turns
	else if (!strncmp(s, "/rnd", 4) && !g_network.IsActive())
	{
		extern BOOL gDone;

#if !defined(__AUI_USE_SDL__)
		MSG	msg;
#endif

		const MBCHAR * temp = s+4;
		while (isspace(*temp))
			temp++;

		sint32 n = atoi(temp);

		if (g_selected_item != NULL)
		{
			char buf[1024];
			sprintf(buf, "The games runs for %d turns automatically.\nPress ESC to stop.", n);
			g_chatBox->AddLine(g_selected_item->GetCurPlayer(), buf);
		}

		for (sint32 i = 0; i < n && !gDone; i++)
		{
			DPRINTF(k_DBG_SCHEDULER_DETAIL, ("PLAYER_SYNC: /rnd iteration %d/%d before StartNextPlayer, curPlayer=%d, visPlayer=%d\n",
			                          i, n, g_selected_item->GetCurPlayer(), g_selected_item->GetVisiblePlayer()));

			NewTurnCount::StartNextPlayer(false);

			DPRINTF(k_DBG_SCHEDULER_DETAIL, ("PLAYER_SYNC: /rnd iteration %d/%d after StartNextPlayer, curPlayer=%d, visPlayer=%d\n",
			                          i, n, g_selected_item->GetCurPlayer(), g_selected_item->GetVisiblePlayer()));

			g_director->NextPlayer();
			do
			{
				g_controlPanel->Idle();
				if (g_civApp)
				{
					DPRINTF(k_DBG_SCHEDULER_DETAIL, ("PLAYER_SYNC: /rnd calling g_civApp->Process(), curPlayer=%d\n",
					                          g_selected_item->GetCurPlayer()));
					g_civApp->Process();
					DPRINTF(k_DBG_SCHEDULER_DETAIL, ("PLAYER_SYNC: /rnd returned from g_civApp->Process(), curPlayer=%d\n",
					                          g_selected_item->GetCurPlayer()));
				}

#if defined(__AUI_USE_SDL__)
				SDL_Event event;
				while(SDL_PollEvent(&event) && !g_letUIProcess)
				{
					if(event.type == SDL_QUIT)
					{
						gDone = TRUE;
					}

					if(event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE)
					{
						i = n;
					}
				}
#else
				// Make it abort if you press for instance the ESC key
				// Windows code start
				while (PeekMessage(&msg, gHwnd, 0, 0, PM_REMOVE) && !g_letUIProcess)
				{
					if (msg.message == WM_QUIT)
						gDone = TRUE;

					TranslateMessage(&msg);

					if (msg.message == WM_CHAR)
					{
						if ((MBCHAR)msg.wParam == 0x1B) // The ESC key
							i = n;
					}

					DispatchMessage(&msg);
				}
				// Windows code end
#endif

				g_letUIProcess = FALSE;
			}
			while
			     (
			          g_selected_item != NULL
			      &&  (   g_selected_item->GetCurPlayer() != g_selected_item->GetVisiblePlayer()
			           // The cursor reaching the visible player doesn't mean the event
			           // queue for that transition (and any earlier one) has actually
			           // drained yet - keep going until it has, so the next iteration's
			           // StartNextPlayer() doesn't advance the cursor out from under
			           // still-queued turn-begin events for the player just reached.
			           ||  g_gevManager->EventsPending()
			           // DirectorImpl's own action queue (e.g. a queued
			           // DQActionBeginScheduler) is a separate queue from
			           // GameEventManager's, and executing an action from it can
			           // itself queue further GEV events (e.g. GEV_BeginScheduler) -
			           // wait for it too, and let repeated Process() calls drain
			           // whatever that refills in either queue.
			           ||  !g_director->CaughtUp()
			          )
			      && !gDone
			     );
		}

		return TRUE;
	}
#if 0
	else if (!strcmp(s, "/A") && !g_network.IsActive())
	{
		if (g_selected_item->GetCurPlayer() != g_selected_item->GetVisiblePlayer())
			return TRUE;

		if(g_network.IsActive())
		{
			g_turn->NetworkEndTurn();
		}
		else
		{
			g_selected_item->Deselect(g_selected_item->GetCurPlayer());
 			g_turn->EndThisTurnBeginNewTurn();
			g_selected_item->SetPlayerOnScreen(g_selected_item->GetCurPlayer());

			NewTurnCount::StartNextPlayer(true);

			g_director->AddCopyVision();

			g_tiledMap->InvalidateMix();
			g_tiledMap->InvalidateMap();
			g_tiledMap->Refresh();
			g_radarMap->Update();
			g_turn->InformMessages();
		}

		return TRUE;
	}
#endif

	// Sets the whole world for all players unexplored
	else if (!strcmp(s, "/resetlos") && !g_network.IsActive())
	{
		for (sint32 i = 0; i < k_MAX_PLAYERS; i++)
		{
			if (g_player[i])
			{
				g_player[i]->m_vision->SetTheWholeWorldUnexplored();
			}
		}
		g_director->AddCopyVision();

		if (g_selected_item != NULL)
		{
			char buf[1024];
			sprintf(buf, "Everybody has explored the whole world");
			g_chatBox->AddLine(g_selected_item->GetCurPlayer(), buf);
		}
	}
#if 0
	else if(!strcmp(s, "/goodmode") && !g_network.IsActive())
	{
		extern sint32 g_placeGoodsMode;
		g_placeGoodsMode = !g_placeGoodsMode;
	}
#endif

	// Removes all the messages of a player and reloads the slic engine
	else if (!strcmp(s, "/reloadslic") && !g_network.IsActive())
	{
		for (sint32 p = 0; p < k_MAX_PLAYERS; p++)
		{
			if (g_player[p])
			{
				g_player[p]->m_messages->KillList();
			}
		}

		SlicEngine::Reload(g_slic_filename);

		if (g_selected_item != NULL)
		{
			char buf[1024];
			sprintf(buf, "Reloaded slic");
			g_chatBox->AddLine(g_selected_item->GetCurPlayer(), buf);
		}
	}

	// Exports the current map to a text file
	else if (!strncmp(s, "/exportmap", 10))
	{
		g_theWorld->ExportMap(s + 11);
		if (g_selected_item != NULL)
		{
			char buf[1024];
			sprintf(buf, "A map has been exported");
			g_chatBox->AddLine(g_selected_item->GetCurPlayer(), buf);
		}
		return TRUE;
	}

	// imports the current map from a text file
	else if (!strncmp(s, "/importmap", 10))
	{
		if (g_theWorld->ImportMap(s + 11))
		{
			g_tiledMap->PostProcessMap();
			g_tiledMap->Refresh();
			if (g_selected_item != NULL)
			{
				char buf[1024];
				sprintf(buf, "A map has been imported");
				g_chatBox->AddLine(g_selected_item->GetCurPlayer(), buf);
			}
		}
		else
		{
			if (g_selected_item != NULL)
			{
				char buf[1024];
				sprintf(buf, "Map import failed");
				g_chatBox->AddLine(g_selected_item->GetCurPlayer(), buf);
			}
		}

		return TRUE;
	}

	// Turns the given player into a robot player
	else if(!strncmp(s, "/attach", 7) && !g_network.IsActive())
	{
		const MBCHAR *arg = s + 7;
		while(isspace(*arg))
			arg++;

		if (isdigit(*arg))
		{
			sint32 player = atoi(arg);
			if(g_network.IsActive()) {
				Assert(g_network.IsLocalPlayer(player));
				if(!g_network.IsLocalPlayer(player))
					return FALSE;

				if(g_network.IsClient() && !g_network.IsMyTurn())
					return FALSE;
			}

			if (player >= 0 && player < k_MAX_PLAYERS && g_player[player])
			{
				g_player[player]->m_playerType = PLAYER_TYPE_ROBOT;
				char buf[1024];
				sprintf(buf, "Player %d is a robot", player);
				g_chatBox->AddLine(player, buf);
			}
			else
			{
				if (g_selected_item != NULL)
				{
					char buf[1024];
					sprintf(buf, "Player %d does not exist", player);
					g_chatBox->AddLine(g_selected_item->GetCurPlayer(), buf);
				}
			}
		}
	}

	// Turns the given player into a human player
	else if(!strncmp(s, "/detach", 7) && !g_network.IsActive())
	{
		const MBCHAR *arg = s + 7;
		while(isspace(*arg))
			arg++;

		if(isdigit(*arg))
		{
			sint32 player = atoi(arg);
			if(g_network.IsActive())
			{
				Assert(g_network.IsLocalPlayer(player));
				if(!g_network.IsLocalPlayer(player))
					return FALSE;

				g_player[player]->m_playerType =
				    g_network.IsHost() ? PLAYER_TYPE_HUMAN : PLAYER_TYPE_NETWORK;
			}
			else
			{
				if (player >= 0 && player < k_MAX_PLAYERS && g_player[player])
				{
					g_player[player]->m_playerType = PLAYER_TYPE_HUMAN;
					char buf[1024];
					sprintf(buf, "Player %d is now human", player);
					g_chatBox->AddLine(player, buf);
				}
				else
				{
					if (g_selected_item != NULL)
					{
						char buf[1024];
						sprintf(buf, "Player %d does not exist", player);
						g_chatBox->AddLine(g_selected_item->GetCurPlayer(), buf);
					}
				}
			}
		}
	}
#if 0
	else if (!strncmp(s, "/demo", 5) && !g_network.IsActive())
	{
		sint32 i, n;
		extern BOOL gDone;
		MSG	msg;

		MBCHAR *temp = s+5;
		while(isspace(*temp))
			temp++;

		n = atoi(temp);

		for (i=0; i<(n) && !gDone; i++)
		{
			g_turn->NextRound();
			do {
				g_controlPanel->Idle();
				if (g_civApp)
					g_civApp->Process();

				while (PeekMessage(&msg, gHwnd, 0, 0, PM_REMOVE) )
				{
					if (msg.message == WM_QUIT)
						gDone = TRUE;

					TranslateMessage(&msg);

					if (msg.message == WM_CHAR)
					{
						if ((MBCHAR)msg.wParam == 0x1B)
							i = n;
					}

					DispatchMessage(&msg);
				}

			} while (g_selected_item && !gDone &&
					 (g_selected_item->GetCurPlayer() != g_selected_item->GetVisiblePlayer()));

		}
		return TRUE;
	}
#endif

	// Sets the names of the leader, the country
	// and the personal discription, to the names from the database
	else if(!strncmp(s, "/resetstrings", 13))
	{
		for (sint32 i = 0; i < k_MAX_PLAYERS; i++)
		{
			if (g_player[i])
			{
				g_player[i]->m_civilisation->AccessData()->ResetStrings();
			}
		}

		if (g_selected_item != NULL)
		{
			char buf[1024];
			sprintf(buf, "Leader and empire names have been reset to the database");
			g_chatBox->AddLine(g_selected_item->GetCurPlayer(), buf);
		}
	}

	// Displays the army names on the map
	else if(!strncmp(s, "/ArmyName", 8)  && !g_network.IsActive())
	{
		if(g_graphicsOptions->IsArmyNameOn())
		{
			g_graphicsOptions->ArmyNameOff();

			if (g_selected_item != NULL)
			{
				char buf[1024];
				sprintf(buf, "Army names are hidden");
				g_chatBox->AddLine(g_selected_item->GetCurPlayer(), buf);
			}
		}
		else
		{
			g_graphicsOptions->ArmyNameOn();

			if (g_selected_item != NULL)
			{
				char buf[1024];
				sprintf(buf, "Army names are shown on the map");
				g_chatBox->AddLine(g_selected_item->GetCurPlayer(), buf);
			}
		}
	}

	// Displays the army goals on the map
	else if(!strncmp(s, "/debugai", 8)  && !g_network.IsActive())
	{
		if(g_graphicsOptions->IsArmyTextOn())
		{
			g_graphicsOptions->ArmyTextOff();

			if (g_selected_item != NULL)
			{
				char buf[1024];
				sprintf(buf, "Army goals are hidden");
				g_chatBox->AddLine(g_selected_item->GetCurPlayer(), buf);
			}
		}
		else
		{
			g_graphicsOptions->ArmyTextOn();

			if (g_selected_item != NULL)
			{
				char buf[1024];
				sprintf(buf, "Army goals are shown on the map (needs a turn)");
				g_chatBox->AddLine(g_selected_item->GetCurPlayer(), buf);
			}
		}
	}

	// Displays the AI settle value of a cell on the map
	else if(!strncmp(s, "/debugcells", 11)  && !g_network.IsActive())
	{
		const MBCHAR *arg = s + 11;
		while (isspace(*arg))
				arg++;

		if (isdigit(*arg))
		{
			PLAYER_INDEX player = atoi(arg);

			g_graphicsOptions->CellTextOn(player);

			if(player >= 0 && player < k_MAX_PLAYERS && g_player[player])
			{
				char buf[1024];
				sprintf(buf, "Settle cell values are shown for player %d on the map", player);
				g_chatBox->AddLine(player, buf);
			}
			else
			{
				if(g_selected_item != NULL)
				{
					char buf[1024];
					sprintf(buf, "Player %d does not exist", player);
					g_chatBox->AddLine(g_selected_item->GetCurPlayer(), buf);
				}
			}
		}
		else
		{
			g_graphicsOptions->CellTextOn(PLAYER_UNASSIGNED);

			if (g_selected_item != NULL)
			{
				char buf[1024];
				sprintf(buf, "Settle cell values are shown for all players on the map");
				g_chatBox->AddLine(g_selected_item->GetCurPlayer(), buf);
			}
		}
	}

	// Displays the AI settle value of a cell on the map
	else if (!strncmp(s, "/debugcellsoff", 14) && !g_network.IsActive())
	{
		g_graphicsOptions->CellTextOff();

		if (g_selected_item != NULL)
		{
			char buf[1024];
			sprintf(buf, "Settle values for cells are hidden");
			g_chatBox->AddLine(g_selected_item->GetCurPlayer(), buf);
		}
	}

	else if (!strncmp(s, "/showconts", 10) && !g_network.IsActive())
	{
		g_graphicsOptions->CellTextOn();

		if (g_selected_item != NULL)
		{
			char buf[1024];
			sprintf(buf, "Showing continent numbers");
			g_chatBox->AddLine(g_selected_item->GetCurPlayer(), buf);

			MapPoint pos;
			for (pos.x = 0; pos.x < g_theWorld->GetWidth(); pos.x++)
			{
				for (pos.y = 0; pos.y < g_theWorld->GetHeight(); pos.y++)
				{
					char buf[30];
					sprintf(buf, "%d / %d", g_theWorld->GetCell(pos)->GetLandContinent(), g_theWorld->GetCell(pos)->GetWaterContinent());
					g_graphicsOptions->AddTextToCell(pos, buf, 255);
				}
			}
		}
	}
	else if(!strncmp(s, "/beginscheduler", 15)  && !g_network.IsActive())
	{
		// Always the current player - this is for reproducing that
		// player's own AI turn as closely as possible after reloading an
		// autosave (which is taken before any AI decisions for the turn,
		// see autosave_before_ai_moves memory), not for poking at an
		// arbitrary other player. Taking a player argument here only
		// ever matched the debug-build sanity Assert in
		// CtpAi_BeginSchedulerEvent (playerId == GetCurPlayer()) by
		// accident when it happened to equal the current player anyway,
		// and otherwise would have hit that Assert for no benefit.
		if (g_selected_item != NULL)
		{
			sint32 player = g_selected_item->GetCurPlayer();

			if (player >= 0 && player < k_MAX_PLAYERS && g_player[player])
			{
				g_player[player]->m_playerType = PLAYER_TYPE_ROBOT;

				// Firing GEV_BeginScheduler directly used to skip the
				// whole earlier AI turn-setup chain that normally
				// precedes it (government/strategy, tile improvements,
				// goal population via AddGoalsForCitiesAndArmies, map
				// analysis, diplomacy) - Player::BeginTurn() (gs/gameobj/
				// PlayerTurn.cpp:238-249) queues GEV_AiBeginMapAnalysis
				// then GEV_FinishBeginTurn (which itself cascades to
				// GEV_AIFinishBeginTurn, "AI goals should be calculated
				// afterwards" per its own comment) before the scheduler
				// is ever reached via GEV_StartNegotiations's own
				// AddBeginScheduler() call. Queuing those same two
				// AI-specific entry points here instead - not the
				// earlier, general per-turn production/movement-reset
				// events in Player::BeginTurn(), which have already run
				// by the time of the autosave this is meant to replay -
				// lets the existing chain carry everything through to
				// GEV_BeginScheduler itself exactly as a real turn does,
				// instead of hand-duplicating each step here.
				//
				// Confirmed via playtest that those two alone aren't
				// enough: CtpAi::BeginTurn() (goal population) returns
				// without queuing anything further on its own - goal
				// population ran, but nothing afterward ever did (no
				// PROCESS GOAL/SQUAD CHANGES, no START NEGOTIATIONS), so
				// no orders were ever given. In the real per-turn flow
				// (TurnCntEvent.cpp's BeginTurnEvent), the actual bridge
				// to the scheduler is CtpAi::BeginDiplomacy(), called
				// directly (not via an event) right alongside
				// Player::BeginTurn() - it queues GEV_ComputeMotivations,
				// which cascades via MotivationEvent -> GEV_StartNegotiations
				// -> CtpAi_StartNegotiationsEvent's own AddBeginScheduler()
				// call. Replicating that same direct call here is what
				// actually reaches GEV_BeginScheduler.
				g_gevManager->Pause();
				g_gevManager->AddEvent(GEV_INSERT_Tail, GEV_AiBeginMapAnalysis,
				                       GEA_Player, player,
				                       GEA_End);
				g_gevManager->AddEvent(GEV_INSERT_Tail, GEV_AIFinishBeginTurn,
				                       GEA_Player, player,
				                       GEA_End);
				g_gevManager->Resume();

				CtpAi::BeginDiplomacy(player, g_player[player]->GetCurRound());

				char buf[1024];
				sprintf(buf, "Begin scheduler for player %d", player);
				g_chatBox->AddLine(player, buf);
			}
		}
	}

	// Causes sea level rising or an ozone depletion, whatever is next
	else if(!strcmp(s, "/gw") && !g_network.IsActive())
	{
		if(g_thePollution->RunNextDesaster())
		{
			if(g_selected_item != NULL)
			{
				char buf[1024];
				sprintf(buf, "Trumpy Bumpy says global warming is bullshit!");
				g_chatBox->AddLine(g_selected_item->GetCurPlayer(), buf);
			}
		}
		else
		{
			if(g_selected_item != NULL)
			{
				char buf[1024];
				sprintf(buf, "No desaster is left");
				g_chatBox->AddLine(g_selected_item->GetCurPlayer(), buf);
			}
		}
	}

#if defined (_DEBUG) || defined(USE_LOGGING)
	// Sets the debug logging player
	else if(!strncmp(s, "/debugplayer", 12) && !g_network.IsActive())
	{
		const MBCHAR *arg = s + 12;
		while(isspace(*arg))
			arg++;

		if (isdigit(*arg))
		{
			sint32 player = atoi(arg);

			CtpAiDebug::SetDebugPlayer(player);

			char buf[1024];
			sprintf(buf, "Player %d is filling the log for debugging", player);
			g_chatBox->AddLine(player, buf);
		}
		else
		{
			if (g_selected_item != NULL)
			{
				char buf[1024];
				sprintf(buf, "This is not a player number");
				g_chatBox->AddLine(g_selected_item->GetCurPlayer(), buf);
			}
		}
	}

	// Sets the debug logging army - either directly to a given army ID
	// (e.g. an invalid one like -1, the same sentinel SetDebugArmy/
	// DebugLogCheck already treat as "no filter", to quiet the log back
	// down without having to select anything) or, with no argument, to
	// whichever army is currently selected
	else if(!strncmp(s, "/debugarmy", 10) && !g_network.IsActive())
	{
		const MBCHAR *arg = s + 10;
		while(isspace(*arg))
			arg++;

		bool hasArmyID = false;
		sint32 armyID = -1;

		if (isdigit(*arg) || (*arg == '-' && isdigit(*(arg + 1))))
		{
			armyID = atoi(arg);
			hasArmyID = true;
		}
		else
		{
			Army army;
			if (g_selected_item != NULL && g_selected_item->GetSelectedArmy(army))
			{
				armyID = army.m_id;
				hasArmyID = true;
			}
		}

		if (hasArmyID)
		{
			CtpAiDebug::SetDebugArmy(armyID);

			if (g_selected_item != NULL)
			{
				char buf[1024];
				sprintf(buf, "Army 0x%x is filling the log for debugging", armyID);
				g_chatBox->AddLine(g_selected_item->GetCurPlayer(), buf);
			}
		}
		else
		{
			if (g_selected_item != NULL)
			{
				char buf[1024];
				sprintf(buf, "No army is selected");
				g_chatBox->AddLine(g_selected_item->GetCurPlayer(), buf);
			}
		}
	}
#endif

#if 0 // Probably a bit to heavy to just leave it in
	// That is a bit crazy just to check whether the thing
	// creates a crash.txt, normally.
	else if (!strcmp(s, "/crash") && !g_network.IsActive())
	{
		Player* invalid = NULL;
		sint32 crash = invalid->GetAverageEventPollution();
		if (crash > 0)
		{
			return FALSE;
		}
	}
#endif

	return FALSE;
}

AUI_ERRCODE ChatWindow::DrawThis(aui_Surface *surface, sint32 x, sint32 y)
{
	if ( IsHidden() ) return AUI_ERRCODE_OK;

	if (surface == NULL)
		surface = m_surface;

	RECT rect = { 0, 0, m_width, m_height };

	if (m_pattern)
		m_pattern->Draw(surface, &rect);

	primitives_FrameRect16(surface, &rect, g_colorSet->GetColor(COLOR_GREEN));

	m_dirtyList->AddRect( &rect );

	return AUI_ERRCODE_OK;
}
