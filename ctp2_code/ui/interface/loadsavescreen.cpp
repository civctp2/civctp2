//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Load/save screen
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
// you_want_ai_civs_from_singleplayer_saved_game_showing_up_in_netshell
//
// USE_SDL
// - Compile with sdl support instead of mss (define: civsound.h)
//
//
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - Repaired memory leaks.
// - Updated tribe index check.
// - Replaced the old civilisation database by a new one. (Aug 21st 2005 Martin G�hmann)
// - Standardized code (May 21st 2006 Martin G�hmann)
//
//----------------------------------------------------------------------------
//
// Remarks
//
// - This is the only file with some Activision comments left.
// - Fixed scenarios so that the from the civ choser selected civ is used. (2-Jan-2008 Martin G�hmann)
//
//----------------------------------------------------------------------------

#include "c3.h"
#include <algorithm>

#include "aui.h"
#include "aui_ldl.h"
#include "aui_stringtable.h"
#include "aui_textfield.h"
#include "aui_uniqueid.h"
#include "c3_button.h"
#include "c3_dropdown.h"
#include "c3_listbox.h"
#include "c3_listitem.h"
#include "c3_static.h"
#include "c3_utilitydialogbox.h"
#include "c3ui.h"
#include "c3window.h"
#include "civ3_main.h"
#include "civapp.h"
#include "Civilisation.h"
#include "CivilisationRecord.h"
#include "civscenarios.h"               // g_civScenarios
#include "ctp2_button.h"
#ifdef WIN32
#include <direct.h>
#endif // WIN32
#include "gamefile.h"
#include "gameinit.h"
#include "GameSettings.h"
#include "network.h"
#include "TurnCnt.h"
#include "Globals.h"                    // allocated::reassign
#include "hotseatlist.h"
#include "initialplaywindow.h"
#ifdef WIN32
#include <io.h>
#endif // WIN32
#include "keypress.h"
#include "loadsavewindow.h"
#include "MessageBoxDialog.h"
#include "netshell.h"                   // g_gamesetup
#include "network.h"
#include "ns_gamesetup.h"
#include "optionswindow.h"
#include "player.h"                     // g_player
#include "profileDB.h"                  // g_theProfileDB
#include "spnewgamediffscreen.h"
#include "spnewgameplayersscreen.h"
#include "spnewgametribescreen.h"
#include "StrDB.h"                      // g_theStringDB
#include "TurnYearStatus.h"

#ifndef WIN32
#include <sys/types.h>
#include <sys/stat.h>
#include <dirent.h>
#endif // !WIN32
#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif // HAVE_UNISTD_H

extern C3UI					*g_c3ui;
extern CivApp				*g_civApp;
extern sint32				g_scenarioUsePlayerNumber;
extern BOOL					g_setDifficultyUponLaunch;
extern sint32				g_difficultyToSetUponLaunch;
extern BOOL					g_setBarbarianRiskUponLaunch;
extern sint32				g_barbarianRiskUponLaunch;

SaveInfo *                  g_savedGameRequest  = NULL;
LoadSaveWindow	*           g_loadsaveWindow    = NULL;

static uint32               s_type              = LSS_TOTAL;
static c3_Static *          s_name				= NULL;
static aui_StringTable *    s_nameString		= NULL;




namespace
{
	// A confirmation callback must let the current dialog release its
	// layout before posting another message.
	class SaveFailureAction : public aui_Action
	{
	public:
		explicit SaveFailureAction(const char *id = "SAVE_DELETE_FAILED") : m_id(id) {}
		void Execute(aui_Control *, uint32, uint32) override
		{
			MessageBoxDialog::Information(m_id, nullptr);
		}
	private:
		const char *m_id;
	};

	void *DeleteSelection()
	{
		if (SaveInfo *info = g_loadsaveWindow->GetSaveInfo()) return info;
		return g_loadsaveWindow->GetGameInfo();
	}
}

void loadsavescreen_deleteDialog( bool response, Cookie data )
{
	if ( !response ) return;

	if (data.m_voidPtr == DeleteSelection())
		loadsavescreen_delete();
	else
		g_c3ui->AddAction(new SaveFailureAction("SAVE_FILE_CHANGED"));
}




static bool CanExportHotseat()
{
	if (g_turn && g_network.IsActive() && g_network.IsHost() && g_network.IsMyTurn()
	    && !g_turn->SimultaneousMode())
	{
		sint32 humans = 0;
		for (PLAYER_INDEX p = 1; p < k_MAX_PLAYERS; ++p)
		{
			Player *player = g_player[p];
			if (player && !player->m_isDead && (player->IsHuman() || player->IsNetwork()))
				++humans;
		}
		if (humans >= 2) return true;
	}
	MessageBoxDialog::Information("str_ldl_lan_hotseat_requirements", "HotseatCopyRequirements");
	return false;
}

sint32	loadsavescreen_displayMyWindow(uint32 type, bool exportAsHotseat)
{
	if (exportAsHotseat && (type != LSS_SAVE_GAME || !CanExportHotseat()))
		return AUI_ERRCODE_INVALIDPARAM;
	if (type == LSS_SAVE_MP && g_turn && g_turn->IsHotSeat() && !g_network.IsActive())
	{
		sint32 civilizations = 0;
		sint32 humans = 0;
		for (PLAYER_INDEX p = 1; p < k_MAX_PLAYERS; ++p)
		{
			if (!g_player[p] || g_player[p]->m_isDead) continue;
			++civilizations;
			if (g_player[p]->IsHuman()) ++humans;
		}
		if (humans < 2 || humans > k_NS_MAX_HUMANS || civilizations > k_NS_MAX_PLAYERS)
		{
			MessageBoxDialog::Information("str_ldl_HotseatNetworkSize", "HotseatNetworkSize");
			return AUI_ERRCODE_INVALIDPARAM;
		}
	}
    AUI_ERRCODE retval = g_loadsaveWindow ? AUI_ERRCODE_OK : loadsavescreen_Initialize();

	g_loadsaveWindow->CleanUpSaveInfo();

	if (retval == AUI_ERRCODE_OK)
    {
		g_loadsaveWindow->SetType(type);
		if (exportAsHotseat)
			g_loadsaveWindow->GetSaveInfoToSave()->exportMode = SaveInfo::ExportMode::Hotseat;
		g_c3ui->AddWindow(g_loadsaveWindow);
		keypress_RegisterHandler(g_loadsaveWindow);
	}

	return retval;
}

sint32 loadsavescreen_removeMyWindow(uint32 action)
{
	if ( action != (uint32)AUI_BUTTON_ACTION_EXECUTE ) return 0;

	AUI_ERRCODE auiErr = g_c3ui->RemoveWindow( g_loadsaveWindow->Id() );
	Assert( auiErr == AUI_ERRCODE_OK );
	keypress_RemoveHandler(g_loadsaveWindow);

	return 1;
}


AUI_ERRCODE loadsavescreen_Initialize( aui_Control::ControlActionCallback *callback )
{
	if ( g_loadsaveWindow ) return AUI_ERRCODE_OK;

	MBCHAR		windowBlock[ k_AUI_LDL_MAXBLOCK + 1 ];
	strcpy(windowBlock, "LoadSaveWindow");

	AUI_ERRCODE errcode = AUI_ERRCODE_OK;
	// Use the same layer as the map dialog. Otherwise an open chat window
	// stays above the active field and its shortcuts reach the game.
	g_loadsaveWindow = new LoadSaveWindow(&errcode, aui_UniqueId(), windowBlock, 16, AUI_WINDOW_TYPE_FLOATING);
	Assert( AUI_NEWOK(g_loadsaveWindow, errcode) );
	if ( !AUI_NEWOK(g_loadsaveWindow, errcode) ) return errcode;

	errcode = aui_Ldl::SetupHeirarchyFromRoot( windowBlock );
	Assert( AUI_SUCCESS(errcode) );

	switch ( g_loadsaveWindow->GetType() )
	{
	case LSS_LOAD_GAME:
	case LSS_LOAD_MP:
	case LSS_LOAD_SCEN:
	case LSS_LOAD_SCEN_MP:
		g_loadsaveWindow->GetOkButton()->Enable( FALSE );
		break;

	default:
		g_loadsaveWindow->GetOkButton()->Enable( TRUE );
		break;
	}

	g_loadsaveWindow->GetDeleteButton()->Enable( FALSE );




	g_loadsaveWindow->GetListOne()->GetHeader()->Enable( FALSE );
	g_loadsaveWindow->GetListTwo()->GetHeader()->Enable( FALSE );

	if ( callback )
		g_loadsaveWindow->GetOkButton()->SetActionFuncAndCookie(
			callback, nullptr );

	return AUI_ERRCODE_OK;
}




void loadsavescreen_Cleanup()
{
	if (g_loadsaveWindow)
	{
		if (g_c3ui)
		{
			g_c3ui->RemoveWindow(g_loadsaveWindow->Id());
		}
		keypress_RemoveHandler(g_loadsaveWindow);

		allocated::clear(g_loadsaveWindow);
	}
}

void loadsavescreen_PostCleanupAction(void)
{
	g_c3ui->AddAction(new LSCleanupAction);
}

void LSCleanupAction::Execute(aui_Control *control, uint32 action, uint32 data)
{
	loadsavescreen_Cleanup();
}




static SavePath s_tempPath;
static SaveInfo	*s_tempSaveInfo = NULL;





void loadsavescreen_HotseatCallback(sint32 launch, sint32 player,
									 sint32 civ, BOOL human,
									 const MBCHAR *name, const MBCHAR *email)
{
	if(launch) {
		g_civApp->PostLoadSaveGameAction(s_tempPath);
	} else {

		g_hsPlayerSetup[player].civ = civ;
		g_hsPlayerSetup[player].isHuman = human;
		delete [] g_hsPlayerSetup[player].name;
		delete [] g_hsPlayerSetup[player].email;
		g_hsPlayerSetup[player].name = new MBCHAR[strlen(name) + 1];
		strcpy(g_hsPlayerSetup[player].name, name);
		g_hsPlayerSetup[player].email = new MBCHAR[strlen(email) + 1];
		strcpy(g_hsPlayerSetup[player].email, email);
	}
}





void loadsavescreen_SetupHotseatOrEmail(void)
{
	memset(g_hsPlayerSetup, 0, sizeof(g_hsPlayerSetup));

	if(!g_hotseatList) {
		g_hotseatList = new HotseatList((HotseatListCallback *)loadsavescreen_HotseatCallback);
	}
	g_hotseatList->DisplayWindow();
}




void loadsavescreen_DifficultyScreenActionCallback(aui_Control *control, uint32 action, uint32 data, Cookie cookie)
{
	if ( action != (uint32)AUI_BUTTON_ACTION_EXECUTE ) return;

	if (spnewgamediffscreen_removeMyWindow(action)) {
		sint32 diff = spnewgamediffscreen_getDifficulty1();
		sint32 risk = spnewgamediffscreen_getDifficulty2();

		g_setDifficultyUponLaunch = TRUE;
		g_difficultyToSetUponLaunch = diff;

		g_setBarbarianRiskUponLaunch = TRUE;
		g_barbarianRiskUponLaunch = risk;

		g_civApp->PostLoadSaveGameAction(s_tempPath);
	}
}




void loadsavescreen_TribeScreenActionCallback(aui_Control *control, uint32 action, uint32 data, Cookie cookie)
{
	if ( action != (uint32)AUI_BUTTON_ACTION_EXECUTE ) return;

	MBCHAR tempNameStr[k_MAX_NAME_LEN];

	spnewgametribescreen_removeMyWindow(action, tempNameStr );

	sint32	tribeIndex = spnewgametribescreen_getTribeIndex();

	if(tribeIndex < 0 || tribeIndex >= g_theCivilisationDB->NumRecords())
	{
		tribeIndex = 1;
	}

	g_theProfileDB->SetCivIndex(tribeIndex);

	if(s_tempSaveInfo
	&& s_tempSaveInfo->startInfoType == STARTINFOTYPE_NOLOCS
	){
		bool noCivsInList = true;
		for(sint32 i = 0; i < k_MAX_PLAYERS; i++)
		{
			if(s_tempSaveInfo->playerCivIndexList[i] > 0)
			{
				noCivsInList = false;
				break;
			}
		}

		if(noCivsInList)
		{
			bool foundOne = false;

			for(sint32 i = 0; i < k_MAX_PLAYERS; i++)
			{
				const MBCHAR		*civName;
				const MBCHAR		*dbString;

				civName = s_tempSaveInfo->civList[i];
				dbString = g_theStringDB->GetNameStr(g_theCivilisationDB->Get(tribeIndex)->GetPluralCivName());
				if(strlen(civName) > 0)
				{
					if(!stricmp(dbString, civName))
					{
						g_scenarioUsePlayerNumber = i;
						foundOne = true;
						break;
					}
				}
			}

			if (!foundOne)
			{
				g_scenarioUsePlayerNumber = 1;
			}
		}
		else
		{
			for (sint32 i=0; i<k_MAX_PLAYERS; i++)
			{
				if (s_tempSaveInfo->playerCivIndexList[i] == tribeIndex)
				{
					g_scenarioUsePlayerNumber = i;
					break;
				}
			}
		}

		allocated::clear(s_tempSaveInfo);
	}

	spnewgamediffscreen_Initialize(loadsavescreen_DifficultyScreenActionCallback);
	spnewgamediffscreen_displayMyWindow();
}




void loadsavescreen_PlayersScreenActionCallback(aui_Control *control, uint32 action, uint32 data, Cookie cookie)
{
	if ( action != (uint32)AUI_BUTTON_ACTION_EXECUTE ) return;

	spnewgameplayersscreen_removeMyWindow(AUI_BUTTON_ACTION_EXECUTE);

	g_useScenarioCivs = g_theProfileDB->GetNPlayers()-1;

	if (s_tempSaveInfo->startInfoType != STARTINFOTYPE_NOLOCS)
	{
		if (g_useScenarioCivs > s_tempSaveInfo->numPositions)
		{
			g_useScenarioCivs = s_tempSaveInfo->numPositions;

			g_theProfileDB->SetNPlayers(g_useScenarioCivs+1);
		}
	}

	if (s_tempSaveInfo->startInfoType == STARTINFOTYPE_CIVSFIXED)
	{
		if (g_startEmailGame || g_startHotseatGame)
		{
			hotseatlist_ClearOptions();
			for (sint32 i=0; i<g_theProfileDB->GetNPlayers(); i++)
			{
				sint32 civIndex = s_tempSaveInfo->playerCivIndexList[i];
				hotseatlist_SetPlayerCiv(i, civIndex);
			}
			hotseatlist_LockCivs();
			loadsavescreen_SetupHotseatOrEmail();
		}
		else
		{
			spnewgamediffscreen_Initialize(loadsavescreen_DifficultyScreenActionCallback);
			spnewgamediffscreen_displayMyWindow();
		}
	}
	else
	{
		if (g_startEmailGame || g_startHotseatGame)
		{
			if (s_tempSaveInfo->startInfoType == STARTINFOTYPE_POSITIONSFIXED)
			{
				hotseatlist_ClearOptions();
				hotseatlist_EnableAllCivs();
				loadsavescreen_SetupHotseatOrEmail();
			}
			else
			{
				if (s_tempSaveInfo->startInfoType == STARTINFOTYPE_NOLOCS)
				{
					hotseatlist_ClearOptions();
					hotseatlist_LockCivs();

					for (sint32 i=0; i<k_MAX_PLAYERS; i++)
					{
						hotseatlist_EnableCiv(s_tempSaveInfo->playerCivIndexList[i]);
					}
					loadsavescreen_SetupHotseatOrEmail();
				}
				else
				{
					hotseatlist_ClearOptions();
					hotseatlist_DisableAllCivs();
					for (sint32 i=0; i<s_tempSaveInfo->numPositions; i++)
					{
						hotseatlist_EnableCiv(s_tempSaveInfo->positions[i].civIndex);
					}
					loadsavescreen_SetupHotseatOrEmail();
				}
			}
		}
		else
		{
			spnewgametribescreen_Cleanup();
			spnewgametribescreen_Initialize( loadsavescreen_TribeScreenActionCallback );

			if (s_tempSaveInfo->startInfoType == STARTINFOTYPE_POSITIONSFIXED)
			{
				spnewgametribescreen_setTribeIndex(1 + rand() % (g_theCivilisationDB->NumRecords() - 1));
			}
			else
			{
				spnewgametribescreen_clearTribes();

				if (s_tempSaveInfo->startInfoType == STARTINFOTYPE_NOLOCS)
				{

					if (s_tempSaveInfo->startingPlayer != -1)
					{
						// Only one player is enabled
						spnewgametribescreen_addTribe(s_tempSaveInfo->playerCivIndexList[s_tempSaveInfo->startingPlayer]);
					}
					else
					{
						s_tempSaveInfo->startingPlayer = -1;
						s_tempSaveInfo->showLabels=FALSE;

						BOOL noCivsInList = TRUE;
						sint32 i;
						for (i=0; i<k_MAX_PLAYERS; i++) {
							if (s_tempSaveInfo->playerCivIndexList[i] > 0) {
								noCivsInList = FALSE;
								break;
							}
						}

						if (noCivsInList)
						{
							BOOL foundOne = FALSE;

							for (size_t i = 0; i < k_MAX_PLAYERS; ++i)
							{
								const MBCHAR *    civName = s_tempSaveInfo->civList[i];

								if (strlen(civName) > 0)
								{
									for (sint32 j=0; j<g_theCivilisationDB->NumRecords(); j++)
									{
										MBCHAR const *  dbString =
										    g_theStringDB->GetNameStr(g_theCivilisationDB->Get(j)->GetPluralCivName());

										if (!stricmp(dbString, civName))
										{
											spnewgametribescreen_addTribeNoDuplicate(j);
											foundOne = TRUE;
											break;
										}
									}
								}
							}

							if (!foundOne)
							{
								spnewgametribescreen_Cleanup();

								spnewgamediffscreen_Initialize(loadsavescreen_DifficultyScreenActionCallback);
								spnewgamediffscreen_displayMyWindow();

								return;
							}
						}
						else
						{
							for (size_t i = 0; i < k_MAX_PLAYERS; ++i)
							{
								spnewgametribescreen_addTribeNoDuplicate(s_tempSaveInfo->playerCivIndexList[i]);
							}
						}
					}

					spnewgametribescreen_displayMyWindow(nullptr, TRUE);

					return;
				}
				else
				{
					for ( sint32 i = 0; i < s_tempSaveInfo->numPositions; i++ )
					{
						spnewgametribescreen_addTribeNoDuplicate(s_tempSaveInfo->positions[i].civIndex);
					}

					sint32 index = rand() % s_tempSaveInfo->numPositions;
					spnewgametribescreen_setTribeIndex(s_tempSaveInfo->positions[index].civIndex);
				}
			}

			spnewgametribescreen_displayMyWindow(nullptr, TRUE);
		}
	}

	allocated::clear(s_tempSaveInfo);
}

void loadsavescreen_BeginLoadProcess(SaveInfo *saveInfo, const SavePath &directoryPath)
{
	if (!saveInfo->pathName.Matches(saveInfo->stamp))
	{
		MessageBoxDialog::Information("SAVE_FILE_CHANGED", nullptr);
		return;
	}
	if (saveInfo->isScenario && saveInfo->startInfoType != STARTINFOTYPE_NONE)
	{
		if (saveInfo->scenarioName != NULL && strlen(saveInfo->scenarioName) > 0) {

			Scenario		*scen;
			ScenarioPack	*pack;

			if (g_civScenarios->FindScenario(saveInfo->scenarioName, &pack, &scen)) {

				g_civPaths->SetCurScenarioPath(scen->m_path);
				g_civPaths->SetCurScenarioPackPath(pack->m_path);
				g_theProfileDB->SetIsScenario(TRUE);

				strcpy(g_scenarioName, saveInfo->scenarioName);
			} else {

				const std::string text = std::string(g_theStringDB->GetNameStr("str_ERR_CANT_LOCATE_SCEN"))
				                       + saveInfo->scenarioName;
				MessageBoxDialog::Information(text.c_str(),"CantLoadScenario",NULL, nullptr, "str_ldl_MB_OK", false);
				return;
			}
		} else {

			g_civPaths->SetCurScenarioPath(directoryPath.SystemPath().c_str());
			g_theProfileDB->SetIsScenario(TRUE);

			g_isScenario = true;
		}
	}
	// The common saved-game path resolves the catalog key before tearing
	// down the previous world, including for quick loads and -l.

	if (saveInfo->isScenario &&
		(saveInfo->startInfoType == STARTINFOTYPE_CIVS ||
		 saveInfo->startInfoType == STARTINFOTYPE_POSITIONSFIXED ||
		 saveInfo->startInfoType == STARTINFOTYPE_CIVSFIXED ||
		 saveInfo->startInfoType == STARTINFOTYPE_NOLOCS)) {

		s_tempPath = saveInfo->pathName;
		allocated::reassign(s_tempSaveInfo, new SaveInfo(saveInfo));

		if (s_tempSaveInfo->numPositions <= 3 || saveInfo->startInfoType == STARTINFOTYPE_NOLOCS)
		{
			loadsavescreen_PlayersScreenActionCallback(NULL, AUI_BUTTON_ACTION_EXECUTE, 0, nullptr);
		}
		else
		{
			spnewgameplayersscreen_Cleanup();
			spnewgameplayersscreen_Initialize( loadsavescreen_PlayersScreenActionCallback );
			spnewgameplayersscreen_SetMaxPlayers(s_tempSaveInfo->numPositions);
			spnewgameplayersscreen_displayMyWindow();
		}
	} else {

		g_civApp->PostLoadSaveGameAction(saveInfo->pathName);
	}
}


void loadsavescreen_LoadGame(void)
{
	GameInfo *  gameInfo = g_loadsaveWindow->GetGameInfo();

	Assert(gameInfo);
	if (!gameInfo) return;

#if !defined(USE_SDL)
	if (!c3files_HasLegalCD()) return;
#endif // USE_SDL

	if (SaveInfo * saveInfo = g_loadsaveWindow->GetSaveInfo())
	{
		loadsavescreen_BeginLoadProcess(saveInfo, gameInfo->path);
	}
	else
	{
		loadsavescreen_displayMyWindow(0);
	}
}

static void SaveGame(SaveInfo *saveInfo)
{
	// The host may have lost a player while the save dialog was open.
	if (saveInfo->exportMode == SaveInfo::ExportMode::Hotseat && !CanExportHotseat()) return;

	saveInfo->isScenario = g_isScenario;

	nf_GameSetup gs;

	sint32 j = 0;
	uint32 i;
	for(i = 0; i < k_MAX_PLAYERS; i++)
	{
		if ( g_player[ i ] )
		{
			TribeSlot ts;

			ts.key = 0;

#if you_want_ai_civs_from_singleplayer_saved_game_showing_up_in_netshell
			ts.isAI = g_player[ i ]->IsRobot();
#else
			ts.isAI = 0;
#endif


			ts.tribe = g_player[ i ]->m_civilisation->GetCivilisation() + 1;

			ts.isFemale = (g_player[i]->m_civilisation->GetGender() == GENDER_FEMALE);


			if ( 1 < ts.tribe )
			{

				if ( j >= k_NS_MAX_PLAYERS ) break;

				gs.GetSavedTribeSlots()[ j++ ] = ts;
			}
		}
	}
	saveInfo->gameSetup = gs;

	// Build a power graph from the UI
	g_loadsaveWindow->GetPowerGraph(saveInfo);
	g_loadsaveWindow->GetRadarMap(saveInfo);

	// SAM021899 changed to make a save request
	allocated::reassign(g_savedGameRequest, new SaveInfo(saveInfo));

}

void loadsavescreen_SaveGame(const MBCHAR *usePath, const MBCHAR *useName)
{
	if (SaveInfo *info = g_loadsaveWindow->PrepareSave(usePath, useName))
		SaveGame(info);
}

/////////////////////////////////////////////////////////////

void loadsavescreen_LoadMPGame(void)
{
	if(!g_loadsaveWindow) {
		Assert(g_netfunc && !g_netfunc->IsHost());
		// HACK FIXME I still don't understand what's going on, but now
		// this happens on the client instead.
		return;
	}

	// SAM042099 check for a valid CD-ROM before allowing a game to be loaded
#if defined(USE_SDL)
	bool legalGame = true;
#else // USE_SDL
	bool legalGame = c3files_HasLegalCD();
#endif // USE_SDL
	if ((!g_netfunc || g_netfunc->IsHost()) && !legalGame)
		return;

	GameInfo *  gameInfo = g_loadsaveWindow->GetGameInfo();

	// HACK FIXME this happens on the client, which probably shouldn't call
	// this function at all, but it wasn't immediately obvious how to tell
	// that this is a client where this is being called.
	//Assert(gameInfo);
	// EAS02161999 - Must also check to see if you're not the host.
	// 'Cause in single player mode, somebody might've already created
	// a ligitimate *single*player gameInfo that's still lying around.
	if (!gameInfo || (g_netfunc && !g_netfunc->IsHost())) {
		g_civApp->PostStartGameAction();
		return;
	}

	SaveInfo *  saveInfo = g_loadsaveWindow->GetSaveInfo();
	Assert(saveInfo);
	if (!saveInfo) return;

	g_civApp->PostLoadSaveGameAction(saveInfo->pathName);
}

/////////////////////////////////////////////////////////////

static void SaveMPGame(SaveInfo *saveInfo)
{
	saveInfo->isScenario = g_isScenario;

	if (strlen(saveInfo->gameName) == 0) {
		// Empty game name in the save info, copy it over from the game info
		if (g_loadsaveWindow->GetGameInfo() != NULL) {
			strcpy(saveInfo->gameName, g_loadsaveWindow->GetGameInfo()->name);
		} else {
			g_loadsaveWindow->BuildDefaultSaveName(NULL, saveInfo->gameName);
		}
	}

	if (g_turn && g_turn->IsHotSeat() && !g_network.IsActive())
	{
		saveInfo->exportMode = SaveInfo::ExportMode::Network;
		nf_GameSetup setup;
		setup.Init();
		setup.SetName(saveInfo->gameName);
		setup.SetSavedId(nf_GameSetup::k_HotseatCopySavedId);
		setup.SetPollution(g_theGameSettings->IsPollution());
		setup.SetBloodlust(g_theGameSettings->IsGenocide());
		setup.SetStartAge(static_cast<sint8>(g_theGameSettings->GetStartingAge()));
		setup.SetEndAge(static_cast<sint8>(g_theGameSettings->GetEndingAge()));
		setup.SetMapSize(static_cast<sint8>(g_theProfileDB->GetMapSize()));
		setup.SetWorldShape(static_cast<sint8>(g_theProfileDB->GetWorldShape()));
		setup.SetDifficulty1(static_cast<sint8>(g_theGameSettings->GetDifficulty()));
		setup.SetDifficulty2(static_cast<sint8>(g_theGameSettings->GetRisk()));

		sint32 slot = 0;
		for (PLAYER_INDEX p = 1; p < k_MAX_PLAYERS; ++p)
		{
			Player *player = g_player[p];
			if (!player || player->m_isDead) continue;
			if (slot >= k_NS_MAX_PLAYERS) return;
			setup.SetTribeSlot(slot++, player->m_civilisation->GetGender() == GENDER_FEMALE,
			                   player->IsRobot(), 0, player->m_civilisation->GetCivilisation() + 1);
		}
		saveInfo->gameSetup = setup;
	}
	else
	{
		saveInfo->gameSetup = g_gamesetup;
	}

	memcpy(
		saveInfo->gameSetup.GetSavedTribeSlots(),
		saveInfo->gameSetup.GetTribeSlots(),
		k_NS_MAX_PLAYERS * sizeof( TribeSlot ) );
	memset(
		saveInfo->gameSetup.GetTribeSlots(),
		0,
		k_NS_MAX_PLAYERS * sizeof( TribeSlot ) );

	// Dynamic Join can replace an AI after the lobby has closed. Only
	// change the save copy, and leave open seats available for reconnect.
	if (g_network.IsHost())
	{
		for (sint32 i = 0; i < k_NS_MAX_PLAYERS; ++i)
		{
			TribeSlot &slot = saveInfo->gameSetup.GetSavedTribeSlots()[i];
			if (!slot.isAI || slot.tribe <= 1)
				continue;

			// Lobby order need not match player order. Match by civilisation.
			const Player *owner = NULL;
			for (sint32 p = 1; p < k_MAX_PLAYERS; ++p)
			{
				const Player *player = g_player[p];
				if (!player || player->IsDead() || !player->GetCivilisation() ||
				    player->GetCivilisation()->GetCivilisation() + 1 != slot.tribe)
					continue;

				if (owner)
				{
					owner = NULL; // Ambiguous civilisation.
					break;
				}
				owner = player;
			}

			if (owner && !owner->m_openForNetwork && (owner->IsHuman() || owner->IsNetwork()))
				slot.isAI = 0;
		}
	}

	// Build a power graph from the UI
	g_loadsaveWindow->GetPowerGraph(saveInfo);
	g_loadsaveWindow->GetRadarMap(saveInfo);

	// SAM021899 changed to make a save request
	allocated::reassign(g_savedGameRequest, new SaveInfo(saveInfo));


}

/////////////////////////////////////////////////////////////

void loadsavescreen_LoadSCENGame(void)
{
#if !defined(USE_SDL)
	// SAM042099 check for a valid CD-ROM before allowing a game to be loaded
	if (!c3files_HasLegalCD()) return;
#endif // USE_SDL

	GameInfo	*gameInfo = g_loadsaveWindow->GetGameInfo();

	Assert(gameInfo);
	if (!gameInfo) return;

	SaveInfo	*saveInfo = g_loadsaveWindow->GetSaveInfo();
	Assert(saveInfo);
	if (!saveInfo) return;


	g_civPaths->SetCurScenarioPath(gameInfo->path.SystemPath().c_str());

	g_theProfileDB->SetIsScenario(TRUE);

	g_civApp->PostLoadScenarioGameAction(saveInfo->pathName);
}

/////////////////////////////////////////////////////////////

static void SaveSCENGame(SaveInfo *saveInfo)
{
	// Create a default gamesetup.
	nf_GameSetup gs;

	// Must save which tribes were used.
	sint32 j = 0;
	for ( sint32 i = 0; i < k_NS_MAX_PLAYERS; i++ )
	{
		if ( g_player[ i ] )
		{
			TribeSlot ts;

			// These fields don't matter for the savedtribeslots.
			ts.isAI = 0;
			ts.key  = 0;

			// This is the only important field.
			// +1 because netshell treats zero as "none" w/ barbarians == 1.
			ts.tribe = g_player[ i ]->m_civilisation->GetCivilisation() + 1;

			ts.isFemale = g_player[i]->m_civilisation->GetGender() == GENDER_FEMALE;

			// We don't want to store the barbarians.  The netshell skips them.
			if ( 1 < ts.tribe )
				gs.GetSavedTribeSlots()[ j++ ] = ts;
		}
	}

	saveInfo->gameSetup = gs;

	// Build a power graph from the UI
	g_loadsaveWindow->GetPowerGraph(saveInfo);
	g_loadsaveWindow->GetRadarMap(saveInfo);

	// SAM021899 changed to make a save request
	allocated::reassign(g_savedGameRequest, new SaveInfo(saveInfo));

}

/////////////////////////////////////////////////////////////
// CallBacks
/////////////////////////////////////////////////////////////

static void FinishLoadSave(bool response, Cookie cookie)
{
	if (!response) return;
	SaveInfo *info = static_cast<SaveInfo *>(cookie.m_voidPtr);
	if (info && !info->pathName.Matches(info->stamp))
	{
		g_c3ui->AddAction(new SaveFailureAction("SAVE_FILE_CHANGED"));
		return;
	}
	// remove window and do operation
	if (loadsavescreen_removeMyWindow(AUI_BUTTON_ACTION_EXECUTE)) {
		switch(g_loadsaveWindow->GetType()) {
			case LSS_LOAD_GAME:		loadsavescreen_LoadGame();			break;
			case LSS_SAVE_GAME:		SaveGame(info);						break;

// EAS100698 - we don't want to immediately load when picking a saved game from w/i netshell.
			case LSS_LOAD_MP:
				/*loadsavescreen_LoadMPGame();*/
				break;
			case LSS_SAVE_MP:		SaveMPGame(info);					break;

			case LSS_LOAD_SCEN:		loadsavescreen_LoadSCENGame();		break;
			case LSS_LOAD_SCEN_MP:	break;	// in this case, do nothing here, LoadSCENGame() is called elsewhere
			case LSS_SAVE_SCEN:		SaveSCENGame(info);					break;
			default:
				Assert(0);
				break;
		}
		loadsavescreen_PostCleanupAction();
	}
}

void loadsavescreen_executePress(aui_Control *control, uint32 action, uint32 data, Cookie cookie)
{
	if (action != AUI_BUTTON_ACTION_EXECUTE) return;

	// Resolve once. The overwrite dialog and the queued save must refer to the same file.
	SaveInfo *info = NULL;
	if (!g_loadsaveWindow->IsLoadMode())
	{
		info = g_loadsaveWindow->PrepareSave();
		if (!info) return;
		if (!info->pathName.Observe(info->stamp) || !GameFile::CanSaveAt(info->pathName))
		{
			MessageBoxDialog::Information("SAVE_NAME_UNAVAILABLE", nullptr);
			return;
		}
		if (info->stamp.present)
		{
			MessageBoxDialog::Query(g_theStringDB->GetNameStr("SAVE_OVERWRITE"),
			                        nullptr, FinishLoadSave, info);
			return;
		}
	}
	FinishLoadSave(true, info);
}

/////////////////////////////////////////////////////////////

void loadsavescreen_backPress(aui_Control *control, uint32 action, uint32 data, Cookie cookie )
{
	if ( action != (uint32)AUI_BUTTON_ACTION_EXECUTE ) return;

	// FIXED EMPTY CONTROLLED STATEMENT
	// ILD. 6/2000.
//	if(loadsavescreen_removeMyWindow(action)) ;
	loadsavescreen_removeMyWindow(action) ;

	loadsavescreen_PostCleanupAction();
}

void loadsavescreen_delete( void )
{
	GameInfo	*gameInfo = g_loadsaveWindow->GetGameInfo();

	Assert(gameInfo);
	if (!gameInfo) return;

//	Assert(saveInfo);
//	if (!saveInfo) return;

	SaveInfo	*saveInfo = g_loadsaveWindow->GetSaveInfo();
	if(saveInfo)
	{
		if (!saveInfo->pathName.Matches(saveInfo->stamp))
		{
			g_c3ui->AddAction(new SaveFailureAction("SAVE_FILE_CHANGED"));
			return;
		}
		if (GameFile::CanSaveAt(saveInfo->pathName) && saveInfo->pathName.Remove())
		{
			// FIXME ? Do we want to worry about deleting .gw files?

			c3_ListBox *saves = g_loadsaveWindow->GetListTwo();
			LSSavesListItem *selected = static_cast<LSSavesListItem *>(saves->GetSelectedItem());
			auto *entry = gameInfo->files->Find(saveInfo);
			if (selected && selected->GetSaveInfo() == saveInfo && entry)
			{
				const sint32 row = saves->GetSelectedItemIndex();
				const sint32 neighbor = row + 1 < saves->NumItems() ? row + 1 : row - 1;
				aui_Item *next = neighbor >= 0 ? saves->GetItemByIndex(neighbor) : NULL;

				saves->RemoveItem(selected->Id());
				delete selected;
				gameInfo->files->Remove(entry);

				if (next)
				{
					saves->SelectItem(next);
					aui_Ranger *ranger = saves->GetVerticalRanger();
					const sint32 newRow = saves->GetSelectedItemIndex();
					const sint32 top = ranger->GetValueY();
					const sint32 page = ranger->GetPageY();
					if (newRow < top)
						ranger->SetValue(ranger->GetValueX(), newRow);
					else if (newRow >= top + page)
						ranger->SetValue(ranger->GetValueX(), newRow - page + 1);
					saves->SetKeyboardFocus();
				}
				else
				{
					// Keep the campaign selected and clear the save preview and Load button.
					c3_ListBox *games = g_loadsaveWindow->GetListOne();
					games->SelectItem(games->GetSelectedItemIndex());
				}

				delete saveInfo;
				return;
			}

			// Preserve the refresh path when there is no corresponding list item.
			const sint32 gameRow = g_loadsaveWindow->GetListOne()->GetSelectedItemIndex();
			g_loadsaveWindow->SetType(g_loadsaveWindow->GetType());
			g_loadsaveWindow->GetListOne()->SelectItem(gameRow);
		}
		else
		{
			g_c3ui->AddAction(new SaveFailureAction);
		}
	}
	else
	{
#ifdef WIN32
		// Only the files shown when the player chose this folder are eligible.
		// Never enumerate again to determine what to delete.
		const auto files = gameInfo->path.List(SavePath::Kind::FILES);
		bool safe = files.size() == static_cast<size_t>(gameInfo->files->GetCount())
		         && gameInfo->path.List(SavePath::Kind::FOLDERS).empty();
		for (PointerList<SaveInfo>::Walker it(gameInfo->files); safe && it.IsValid(); it.Next())
		{
			const SavePath &path = it.GetObj()->pathName;
			safe = std::find(files.begin(), files.end(), path) != files.end() && path.Matches(it.GetObj()->stamp) && GameFile::CanSaveAt(path);
		}
		if (!safe)
		{
			g_c3ui->AddAction(new SaveFailureAction);
			return;
		}
		for (PointerList<SaveInfo>::Walker it(gameInfo->files); it.IsValid(); it.Next())
		{
			if (!it.GetObj()->pathName.Matches(it.GetObj()->stamp) || !it.GetObj()->pathName.Remove())
			{
				safe = false;
				break;
			}
		}
		if (!safe || !gameInfo->path.RemoveEmptyDirectory())
			g_c3ui->AddAction(new SaveFailureAction);
		g_loadsaveWindow->FillListTwo(NULL);
		g_loadsaveWindow->SetType(g_loadsaveWindow->GetType());
#endif // WIN32
	}
}

void loadsavescreen_deletePress(aui_Control *control, uint32 action, uint32 data, Cookie cookie )
{
	if ( action != (uint32)AUI_BUTTON_ACTION_EXECUTE ) return;

	if (g_loadsaveWindow->GetGameInfo())
    {
		MessageBoxDialog::Query(g_theStringDB->GetNameStr("DELETE_SAVE_CONFIRM"),
                                nullptr,
                                loadsavescreen_deleteDialog, DeleteSelection());
	}
}

/////////////////////////////////////////////////////////////

void loadsavescreen_ListOneHandler(aui_Control *control, uint32 action, uint32 data, Cookie cookie )
{
	// We only care about select actions
	if ( action != (uint32)AUI_LISTBOX_ACTION_SELECT ) return;

	c3_ListBox	*list = (c3_ListBox *)control;
	if (list == NULL) return;

	// check if there is a selected item in the list box
	LSGamesListItem *item = (LSGamesListItem *)list->GetSelectedItem();
	if (item == NULL)
	{
		g_loadsaveWindow->SetGameInfo(NULL);

		if (!g_loadsaveWindow->IsLoadMode())
			g_loadsaveWindow->SetType( g_loadsaveWindow->GetType() );

		g_loadsaveWindow->GetDeleteButton()->Enable( FALSE );
	}
	else
	{
		// Set the current game info
		g_loadsaveWindow->SetGameInfo(item->GetGameInfo());

		g_loadsaveWindow->GetDeleteButton()->Enable( TRUE );
	}

	if ( !g_loadsaveWindow->GetListTwo()->GetSelectedItem() )
	{
		switch ( g_loadsaveWindow->GetType() )
		{
		case LSS_LOAD_GAME:
		case LSS_LOAD_MP:
		case LSS_LOAD_SCEN:
		case LSS_LOAD_SCEN_MP:
			g_loadsaveWindow->GetOkButton()->Enable( FALSE );
			break;

		default:
			g_loadsaveWindow->GetOkButton()->Enable( TRUE );
			break;
		}

//		g_loadsaveWindow->GetDeleteButton()->Enable( FALSE );
	}
}

/////////////////////////////////////////////////////////////

void loadsavescreen_ListTwoHandler(aui_Control *control, uint32 action, uint32 data, Cookie cookie )
{
	if (action == AUI_LISTBOX_ACTION_DOUBLECLICKSELECT)
	{
		g_loadsaveWindow->QueueFileActivation(static_cast<sint32>(data));
		return;
	}
	if (action != AUI_LISTBOX_ACTION_SELECT) return;

	c3_ListBox	*list = (c3_ListBox *)control;
	if (list == NULL) return;

	// If another list item was previously selected, make sure to dump its
	// extended info
	tech_WLList<sint32> *lastList = list->GetSelectedListLastTime();
	for (uint32 i=0; i<lastList->L(); i++) {
		sint32 index = lastList->GetAtIndex(i);
		LSSavesListItem *oldItem = (LSSavesListItem *)list->GetItemByIndex(index);
		if (oldItem != NULL) {
			SaveInfo *oldSaveInfo = oldItem->GetSaveInfo();
			if (oldSaveInfo) {
				// Dump power graph
				oldSaveInfo->powerGraphWidth = 0;
				oldSaveInfo->powerGraphHeight = 0;
				if (oldSaveInfo->powerGraphData) {
					delete[] oldSaveInfo->powerGraphData;
					oldSaveInfo->powerGraphData = NULL;
				}

				// Dump radar map
				oldSaveInfo->radarMapWidth = 0;
				oldSaveInfo->radarMapHeight = 0;
				if (oldSaveInfo->radarMapData) {
					delete[] oldSaveInfo->radarMapData;
					oldSaveInfo->radarMapData = NULL;
				}

				// Set load type back to basic
				oldSaveInfo->loadType = SAVEINFOLOAD_BASIC;
			}
		}
	}

	// check if there is a selected item in the list box
	LSSavesListItem *item = (LSSavesListItem *)list->GetSelectedItem();
	if (item == NULL)
	{
		const bool loadMode = g_loadsaveWindow->IsLoadMode();
		g_loadsaveWindow->GetOkButton()->Enable(!loadMode);
		g_loadsaveWindow->SetSaveInfo(NULL);

		if (!loadMode)
			g_loadsaveWindow->SetType( g_loadsaveWindow->GetType() );

		g_loadsaveWindow->GetDeleteButton()->Enable( FALSE );
	}
	else
	{
		SaveInfo	*info = item->GetSaveInfo();
		if (info == NULL) return;

		// Set the current save info
		if (info->loadType == SAVEINFOLOAD_BASIC &&
		    !GameFile::FetchExtendedSaveInfo(info->pathName, info))
		{
			g_loadsaveWindow->SetSaveInfo(NULL);
			g_loadsaveWindow->GetOkButton()->Enable(FALSE);
			g_loadsaveWindow->GetDeleteButton()->Enable(FALSE);
			MessageBoxDialog::Information("SAVE_FILE_CHANGED", nullptr);
			return;
		}

		g_loadsaveWindow->SetSaveInfo(info);
		g_loadsaveWindow->GetOkButton()->Enable( TRUE );
		g_loadsaveWindow->GetDeleteButton()->Enable( TRUE );
	}
}

/////////////////////////////////////////////////////////////

void loadsavescreen_CivListHandler(aui_Control *control, uint32 action, uint32 data, Cookie cookie )
{
	if ( action != (uint32)AUI_LISTBOX_ACTION_SELECT )
		return;
}
