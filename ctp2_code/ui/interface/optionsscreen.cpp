//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Options popup screen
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
// - When you close the options screen after opening it from the main menu
//   it returns you to the main menu rather than to the SP menu
//   (JJB)
// - Initialized local variables. (Sep 9th 2005 Martin Gühmann)
//
//----------------------------------------------------------------------------

#include "c3.h"

#include "aui.h"
#include "aui_ldl.h"
#include "aui_uniqueid.h"
#include "aui_stringtable.h"
#include "aui_textfield.h"
#include "c3ui.h"
#include "c3_popupwindow.h"
#include "c3_static.h"

#include "ctp2_button.h"
#include "c3_dropdown.h"
#include "c3_listitem.h"
#include "network.h"
#include "netshell.h"

// New includes for the new interface
// because we return to the main menu now, not the SP menu
#include "initialplaywindow.h"

#include "graphicsscreen.h"
#include "soundscreen.h"
#include "gameplayoptions.h"
#include "optionwarningscreen.h"
#include "loadsavewindow.h"
#include "km_screen.h"
#include "musicscreen.h"

#include "screenutils.h"
#include "optionswindow.h"

#include "gamesounds.h"
#include "GameSettings.h"

#include "keypress.h"
#include "TurnCnt.h"

#include "scenarioeditor.h"
#include "scorewarn.h"

#include "MessageBoxDialog.h"
#include "StrDB.h"
#include "profileDB.h"

extern C3UI					*g_c3ui;
extern c3_PopupWindow		*g_scorewarn;
extern GameSettings			*g_theGameSettings;

extern Network				g_network;

extern sint32				g_isCheatModeOn;
extern sint32				g_modalWindow;
extern TurnCount           *g_turn;
extern BOOL g_launchIntoCheatMode;

OptionsWindow				*g_optionsWindow		= NULL;
static sint32			s_return = 0;




bool optionsscreen_allowGameChanges()
{
	// The panel can be built before the network session finishes starting.
	return !(g_netfunc || g_network.IsActive() || g_network.IsNetworkLaunch())
	    || !g_theProfileDB->GetHideButtonForNet();
}

sint32	optionsscreen_displayMyWindow( sint32 from )
{
	sint32 retval = (g_optionsWindow) ? 0 : optionsscreen_Initialize();

	s_return = from;

	g_optionsWindow->UpdateGameIdentity(from != 0);
	g_c3ui->AddWindow(g_optionsWindow);

	if ( !from )
		g_optionsWindow->DisableButtons();
	else
		g_optionsWindow->EnableButtons();


	g_optionsWindow->SaveGameButton()->Enable(
		from &&
		!g_isCheatModeOn );


	const bool hotseat = from && g_turn && g_turn->IsHotSeat() && !g_network.IsActive();
	const bool host = from && g_turn && g_network.IsActive() && g_network.IsHost();
	auto exportButton = g_optionsWindow->ExportNetworkButton();
	if (hotseat || host)
	{
		exportButton->SetText(g_theStringDB->GetNameStr(host
			? "str_ldl_lan_hotseat_copy" : "str_ldl_EXPORT_NETWORK_GAME"));
		exportButton->Show();
	}
	else exportButton->Hide();
	exportButton->Enable((hotseat || host) && !g_isCheatModeOn);

	const bool allowChanges = from && optionsscreen_allowGameChanges();
	g_optionsWindow->LoadGameButton()->Enable(allowChanges);

	const bool standardGame = from && !g_turn->IsHotSeat() && !g_turn->IsEmail();
	g_optionsWindow->RestartButton()->Enable(
		standardGame && allowChanges && !g_theProfileDB->IsScenario() && !g_isScenario);
	g_optionsWindow->MapEditorButton()->Enable(standardGame && allowChanges);
	g_optionsWindow->NewGameButton()->Enable(allowChanges);

	if ( !from )
		g_optionsWindow->RemoveQuitToWindowsButton();
	else
		g_optionsWindow->AddQuitToWindowsButton();

	gamesounds_WindowOpened();

	g_modalWindow++;

	return retval;
}

sint32 optionsscreen_removeMyWindow(uint32 action)
{
	if ( action != (uint32)AUI_BUTTON_ACTION_EXECUTE ) return 0;

	if(!g_optionsWindow || !g_c3ui->GetWindow(g_optionsWindow->Id())) return 0;
	AUI_ERRCODE auiErr;

	if ( g_optionsWindow ) {
		auiErr = g_c3ui->RemoveWindow( g_optionsWindow->Id() );
		Assert( auiErr == AUI_ERRCODE_OK );
	}

	gamesounds_WindowClosed();

	if ( !s_return ) {
		//But we have remove that screen, so just go to the main menu
		initialplayscreen_displayMyWindow();
	}

	g_modalWindow--;

	return 1;
}


AUI_ERRCODE optionsscreen_Initialize( void )
{
	AUI_ERRCODE errcode = AUI_ERRCODE_OK;
	MBCHAR		windowBlock[ k_AUI_LDL_MAXBLOCK + 1 ];
	MBCHAR		controlBlock[ k_AUI_LDL_MAXBLOCK + 1 ];

	if ( !g_scorewarn )
	{
		scorewarn_Initialize();
	}

	if ( g_optionsWindow ) {
		g_optionsWindow->MoveOG();
		return AUI_ERRCODE_OK;
	}

	strcpy(windowBlock, "OptionsWindow");

	g_optionsWindow = new OptionsWindow(&errcode, aui_UniqueId(), windowBlock, 16,AUI_WINDOW_TYPE_FLOATING,false );
	Assert( AUI_NEWOK(g_optionsWindow, errcode) );
	if ( !AUI_NEWOK(g_optionsWindow, errcode) ) return errcode;

	g_optionsWindow->SetStronglyModal(TRUE);


	g_optionsWindow->GrabRegion()->Resize( g_optionsWindow->Width(), 20 );
	g_optionsWindow->SetDraggable( TRUE );

	sprintf( controlBlock, "%s.%s", windowBlock, "Name" );
	g_optionsWindow->AddTitle( controlBlock );
	g_optionsWindow->Title()->SetBlindness( TRUE );

	errcode = aui_Ldl::SetupHeirarchyFromRoot( windowBlock );
	Assert( AUI_SUCCESS(errcode) );

	return AUI_ERRCODE_OK;
}

void optionsscreen_Cleanup()
{
	scorewarn_Cleanup();

	if (g_optionsWindow)
	{
		g_c3ui->RemoveWindow( g_optionsWindow->Id() );
	//	g_optionsWindow->SetSurface(NULL); // Surface is created for the g_optionsWindow only
		allocated::clear(g_optionsWindow);
	}
}





void optionsscreen_graphicsPress(aui_Control *control, uint32 action, uint32 data, Cookie cookie )
{
	if ( action != (uint32)AUI_BUTTON_ACTION_EXECUTE ) return;

	graphicsscreen_displayMyWindow();

}
void optionsscreen_soundPress(aui_Control *control, uint32 action, uint32 data, Cookie cookie )
{
	if ( action != (uint32)AUI_BUTTON_ACTION_EXECUTE ) return;

	soundscreen_displayMyWindow();
}
void optionsscreen_musicPress(aui_Control *control, uint32 action, uint32 data, Cookie cookie )
{
	if ( action != (uint32)AUI_BUTTON_ACTION_EXECUTE ) return;

	musicscreen_displayMyWindow();
}
void optionsscreen_savegamePress(aui_Control *control, uint32 action, uint32 data, Cookie cookie )
{

	if ( action != (uint32)AUI_BUTTON_ACTION_EXECUTE ) return;

	optionsscreen_removeMyWindow(action);

	uint32 type = LSS_SAVE_GAME;

	if ( g_network.IsActive() )
		type = LSS_SAVE_MP;


	g_isScenario = FALSE;

	loadsavescreen_displayMyWindow( type );
}
void optionsscreen_exportNetworkPress(aui_Control *, uint32 action, uint32, Cookie)
{
	if (action != AUI_BUTTON_ACTION_EXECUTE || !g_turn || g_isCheatModeOn)
		return;
	const bool host = g_network.IsActive() && g_network.IsHost();
	if (!host && (g_network.IsActive() || !g_turn->IsHotSeat())) return;

	optionsscreen_removeMyWindow(action);
	g_isScenario = FALSE;
	loadsavescreen_displayMyWindow(host ? LSS_SAVE_GAME : LSS_SAVE_MP, host);
}

void optionsscreen_savescenarioPress(aui_Control *control, uint32 action, uint32 data, Cookie cookie )
{

	if ( action != (uint32)AUI_BUTTON_ACTION_EXECUTE ) return;

	uint32 type = LSS_SAVE_SCEN;


	g_isScenario = TRUE;

	loadsavescreen_displayMyWindow( type );
}

void optionsscreen_loadgamePress(aui_Control *control, uint32 action, uint32 data, Cookie cookie )
{
	if ( action != (uint32)AUI_BUTTON_ACTION_EXECUTE ) return;

	optionwarningscreen_displayMyWindow(OWS_LOAD);
}
void optionsscreen_newgamePress(aui_Control *control, uint32 action, uint32 data, Cookie cookie )
{
	if ( action != (uint32)AUI_BUTTON_ACTION_EXECUTE ) return;
	optionwarningscreen_displayMyWindow(OWS_NEWGAME);
}
void optionsscreen_restartPress(aui_Control *control, uint32 action, uint32 data, Cookie cookie )
{
	if ( action != (uint32)AUI_BUTTON_ACTION_EXECUTE ) return;
	optionwarningscreen_displayMyWindow(OWS_RESTART);
}
void optionsscreen_quitPress(aui_Control *control, uint32 action, uint32 data, Cookie cookie )
{
	if ( action != (uint32)AUI_BUTTON_ACTION_EXECUTE ) return;
	optionwarningscreen_displayMyWindow(OWS_QUIT);
}
void optionsscreen_quitToShellPress(aui_Control *control, uint32 action, uint32 data, Cookie cookie )
{
	if ( action != (uint32)AUI_BUTTON_ACTION_EXECUTE ) return;
	optionwarningscreen_displayMyWindow(OWS_QUITTOSHELL);
}
void optionsscreen_returnPress(aui_Control *control, uint32 action, uint32 data, Cookie cookie )
{
	optionsscreen_removeMyWindow(action);
}
void optionsscreen_gameplayPress(aui_Control *control, uint32 action, uint32 data, Cookie cookie )
{
	if ( action != (uint32)AUI_BUTTON_ACTION_EXECUTE ) return;

	gameplayoptions_displayMyWindow();
}

void optionsscreen_AcceptWarningCallback(aui_Control *control, uint32 action, uint32 data, Cookie cookie )
{
	if(action != AUI_BUTTON_ACTION_EXECUTE) return;
	g_launchIntoCheatMode = TRUE;
	ScenarioEditor::Display();
}

void optionsscreen_ConfirmScoreWarning(bool confirm, Cookie data)
{
	if(confirm) {
		g_theGameSettings->SetKeepScore(FALSE);
		disclaimer_Initialize(optionsscreen_AcceptWarningCallback);
	}
}

void optionsscreen_mapeditorPress(aui_Control *control, uint32 action, uint32 data, Cookie cookie )
{
	if ( action != (uint32)AUI_BUTTON_ACTION_EXECUTE ) return;

	if (!optionsscreen_allowGameChanges())
		return;

	if (!g_launchIntoCheatMode) {
		optionsscreen_removeMyWindow(action);

		MessageBoxDialog::Query(g_theStringDB->GetNameStr("str_ldl_Scorewarn"),
								"ScoreWarning", optionsscreen_ConfirmScoreWarning);

	} else if (g_launchIntoCheatMode){
		optionsscreen_removeMyWindow(action);

		ScenarioEditor::Display();
	}
}

void optionsscreen_keyboardPress(aui_Control *control, uint32 action, uint32 data, Cookie cookie )
{
	if ( action != (uint32)AUI_BUTTON_ACTION_EXECUTE ) return;

	open_KeyMappingScreen();
}

void optionsscreen_languagePress(aui_Control *control, uint32 action, uint32 data, Cookie cookie )
{
	if ( action != (uint32)AUI_BUTTON_ACTION_EXECUTE ) return;

	open_LanguageScreen();
}
