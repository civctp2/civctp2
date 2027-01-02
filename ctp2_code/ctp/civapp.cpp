//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Main application initialisation, processing, and cleanup.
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
// - Generates debug information when set.
//
// _DEBUG_MEMORY
// _MEMORYLOGGING
// - Generates extra memory debug information when both set, and _DEBUG set.
//
// USE_SDL
// - Use SDL as replacement for DirectX.
//
// HAVE_UNISTD_H
// WIN32
// LINUX
//
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - Keep the user's leader name when the data is consistent.
// - Skip begin turn handling when loading from a file.
// - Fixed a repetitive memory leak in the Great Libary caused by
//   scenario loading, by Martin Gühmann.
// - Removed some redundant code, because it is already done
//   somewhere else, by Martin Gühmann.
//
//----------------------------------------------------------------------------
//
// - Implemented GovernmentsModified subclass (allowing cdb files including
//   a GovernmentsModified record to produce parsers capable of reading and
//   storing subrecords for Government types.)
//   See http://apolyton.net/forums/showthread.php?s=&threadid=107916 for
//   more details  _____ by MrBaggins Jan-04
//
//   * Reordered parsing of CTPDatabase templated classes to ensure that
//     parsing Advances and Governments would occur before other DBs using
//     GovernmentsModified, to ensure that Governments would be able to be
//     inspected by those other database classes.
//
//----------------------------------------------------------------------------
//
// - When quitting to New Game, go to main menu rather than SP screen
// - Removed cleanup code for SP screen (JJB)
// - Removed some of Martin's library cleanup code, after correcting the
//   problem at the root in GreatLibrary.cpp.
// - Used the new ColorSet option to select civilisation colors.
// - Memory leak repaired: clean up the turn counter override information.
// - Hot seat handling improved.
// - Static member of StatusBar is now deleted correctly, by Martin Gühmann.
// - Cleaned up music screen.
// - The civilisation index from the profile is now reset if it is too high.
//   This prevents the game from crashing. - April 12th 2005 Martin Gühmann
// - Added crash prevention during game loading.
// - Added another civilisation index check.
// - Option added to include multiple data directories.
// - Added Slic segment cleanup.
// - Replaced old civilisation database by new one. (Aug 22nd 2005 Martin Gühmann)
// - Made progress bar more fluently. (Aug 22nd 2005 Martin Gühmann)
// - Removed the old endgame and installation databases. (Aug 29th 2005 Martin Gühmann)
// - Removed old sprite state databases, removed olf good's icon
//   database (unused), replaced old risk database by new one. (Aug 29th 2005 Martin Gühmann)
// - The right color set is now selected afterwards the ProfileDB is available. (Aug 29th 2005 Martin Gühmann)
// - Added cleanup of gaia controller and info window. (Sep 13th 2005 Martin Gühmann)
// - Added ArmyData and Network cleanup. (Sep 25th 2005 Martin Gühmann)
// - Added graphicsresscreen_Cleanup. (Sep 25th 2005 Martin Gühmann)
// - Replaced old difficulty database by new one. (April 29th 2006 Martin Gühmann)
// - Replaced old pollution database by new one. (July 15th 2006 Martin Gühmann)
// - Replaced old global warming database by new one. (July 15th 2006 Martin Gühmann)
// - Added new map icon database. (3-Mar-2007 Martin Gühmann)
// - Replaced old map database by new one. (27-Mar-2007 Martin Gühmann)
// - Replaced old concept database by new one. (31-Mar-2007 Martin Gühmann)
// - Replaced old const database by new one. (5-Aug-2007 Martin Gühmann)
// - Fixed PBEM BeginTurn event execution. (27-Oct-2007 Martin Gühmann)
// - Games can now be saved if the visible player is a robot. (30-Jan-2008 Martin Gühmann)
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "TerrImproveData.h"
#include "TerrImprove.h"
#include "civapp.h"

#include "AdvanceBranchRecord.h"
#include "AdvanceListRecord.h"
#include "AdvanceRecord.h"
#include "Advances.h"
#include "advanceutil.h"
#include "AgeCityStyleRecord.h"
#include "AgeRecord.h"
#include <algorithm>                    // std::find
#include "ancientwindows.h"
#include "appstrings.h"
#include "ArmyData.h"                   // ArmyData::Cleanup
#include "armymanagerwindow.h"
#include "AttractWindow.h"
#include "aui_blitter.h"
#include "SpriteGroupList.h"         // spriteexport_Run
#include "background.h"
#include "backgroundwin.h"
#include "battleview.h"
#include "bevellesswindow.h"
#include "BuildingBuildListRecord.h"
#include "BuildingRecord.h"
#include "buildingutil.h"
#include "BuildListSequenceRecord.h"
#include "c3_button.h"
#include "c3_checkbox.h"
#include "c3_dropdown.h"
#include "c3_listbox.h"
#include "c3_listitem.h"
#include "c3_static.h"
#include "c3ui.h"
#include "c3window.h"
#include "c3windows.h"
#include "chatbox.h"
#include "CitySizeRecord.h"
#include "CityStyleRecord.h"
#include "citywindow.h"
#include "civ3_main.h"
#include "civarchive.h"
#include "CivilisationRecord.h"
#include "CivPaths.h"
#include "aui_ldl.h"
#include "civscenarios.h"
#include "ConceptRecord.h"
#include "ConstRecord.h"                    // g_theConstDB
#include "controlpanelwindow.h"
#include "ctpai.h"
#include "ctp_finger.h"
#include "cursormanager.h"
#include "ScriptTargetMode.h"
#include "DB.h"
#include "DBLexer.h"
#include "debugmemory.h"
#include "DifficultyRecord.h"
#include "DiplomacyDetails.h"
#include "DiplomacyProposalRecord.h"
#include "DiplomacyRecord.h"
#include "DiplomacyThreatRecord.h"
#include "diplomacyutil.h"
#include "diplomacywindow.h"
#include "dipwizard.h"
#include "director.h"                   // g_director
#include "display.h"
#include "DomesticManagementDialog.h"
#include "EditQueue.h"
#include "EndGameObjectRecord.h"
#include "EndgameWindow.h"
#include "Events.h"
#include "Exclusions.h"
#include "FeatRecord.h"
#include "filenamedb.h"
#include "GameEventManager.h"
#include "gamefile.h"
#include "c3errors.h"
#include "gameinit.h"
#include "gameplayoptions.h"
#include "GameSettings.h"
#include "GSLogs.h"
#include "gamesounds.h"
#include "gfx_options.h"
#include "Globals.h"                    // allocated::clear, allocated::reassign
#include "GlobalWarmingRecord.h"
#include "GoalRecord.h"
#include "GovernmentRecord.h"
#include "grabitem.h"
#include "graphicsresscreen.h"          // graphicsresscreen_Cleanup
#include "graphicsscreen.h"
#include "greatlibrarywindow.h"
#include "helptile.h"
#include "IconRecord.h"
#include "ImprovementListRecord.h"
#include "InfoBar.h"
#include "infowin.h"
#include "infowindow.h"                 // Info Window cleanup
#include "ReplayWindow.h"                // Replay Window cleanup
#include "GraphWindow.h"                 // Graph Window cleanup
#include "initialplaywindow.h"
#include "intelligencewindow.h"
#include "IntroMovieWin.h"
#include "keymap.h"
#include "keypress.h"
#include "km_screen.h"
#include "LanguageRecord.h"
#include "LanguageScreen.h"
#include "loadsavewindow.h"
#include "MainControlPanel.h"
#include "MapIconRecord.h"
#include "MapRecord.h"
#include "message.h"
#include "MessagePool.h"                // g_theMessagePool
#include "messagewin.h"
#include "moviedb.h"
#include "musicscreen.h"
#include "NationalManagementDialog.h"
#include "netconsole.h"
#include "netshell.h"
#include "netshell_game.h"
#include "network.h"
#include "LobbyData.h"
#include <fstream>
#include <zlib.h>
#include "optionswindow.h"
#include "optionwarningscreen.h"
#include "OrderRecord.h"
#include "PersonalityRecord.h"
#include "player.h"                     // g_player
#include "PlayListDB.h"
#include "PollutionRecord.h"
#include "PopRecord.h"
#include "prjfile.h"
#include "profileDB.h"                  // g_theProfileDB
#include "ProfileEdit.h"
#include "progresswindow.h"
#include "radarmap.h"                   // g_radarMap
#include "radarwindow.h"
#include "RandGen.h"                    // g_rand
#include "ResourceRecord.h"
#include "RiskRecord.h"
#include "RoboInit.h"
#include "scenariowindow.h"
#include "sci_advancescreen.h"
#include "ScienceManagementDialog.h"
#include "sciencevictorydialog.h"       // Gaia controller window cleanup
#include "sciencewin.h"
#include "screenmanager.h"
#include "screenutils.h"
#include "SelItem.h"                    // g_selected_item
#include "SlicEngine.h"
#include "SlicSegment.h"                // SlicSegment::Cleanup
#include "soundmanager.h"               // g_soundManager
#include "SoundRecord.h"
#include "soundscreen.h"
#include "SpecialAttackInfoRecord.h"
#include "SpecialEffectRecord.h"
#include "scenarioeditor.h"
#include "splash.h"						// g_splash_old
#include "spnewgametribescreen.h"
#include "spnewgamewindow.h"
#include "spriteeditor.h"
#include "SpriteRecord.h"
#include "statswindow.h"
#include "statuswindow.h"
#include "StrategyRecord.h"
#include "StrDB.h"
#include <string>                       // std::string
#include <vector>                       // std::vector
#include "thronedb.h"                   // g_theThroneDB
#include "TerrainImprovementRecord.h"
#include "TerrainRecord.h"
#include "terrainutil.h"
#include "tiledmap.h"
#include "trademanager.h"
#include "TurnCnt.h"                    // g_turn
#include "tutorialwin.h"
#include "Unit.h"
#include "UnitBuildListRecord.h"
#include "UnitDynArr.h"
#include "unitmanager.h"
#include "UnitRecord.h"
#include "unitutil.h"
#include "UVDB.h"
#include "victorywin.h"
#include "WonderBuildListRecord.h"
#include "WonderRecord.h"
#include "WonderMovieRecord.h"
#include "workwin.h"

#include <thread>
#include <chrono>
#include "autotest.h"

extern ScreenManager *          g_screenManager;
extern OzoneDatabase            *g_theUVDB;
extern MovieDB                  *g_theVictoryMovieDB;
extern FilenameDB               *g_theMessageIconFileDB;
extern PlayListDB               *g_thePlayListDB;
extern C3UI                 *g_c3ui;
extern Background           *g_background;
extern StatsWindow          *g_statsWindow;
extern StatusWindow         *g_statusWindow;
extern ControlPanelWindow   *g_controlPanel;
extern SpriteEditWindow     *g_spriteEditWindow;
extern aui_Surface          *g_sharedSurface;
extern TiledMap             *g_tiledMap;
extern sint32               g_modalWindow;
extern CivApp               *g_civApp;
extern ChatBox              *g_chatBox;
extern SlicEngine           *g_slicEngine;
extern GameSettings         *g_theGameSettings;
extern TutorialWin          *g_tutorialWin;
extern SaveInfo *           g_savedGameRequest;

// User options
extern sint32               g_fog_toggle;
extern sint32               g_god;
extern sint32               g_isCheatModeOn;
extern BOOL                 g_launchIntoCheatMode;
extern BOOL                 g_launchScenario;
extern BOOL                 g_no_exit_action;
extern BOOL                 g_no_shell;
extern BOOL                 g_no_timeslice;
extern BOOL                 g_runInBackground;
extern MBCHAR               g_spriteExportArg[];
extern sint32               g_scenarioUsePlayerNumber;
extern BOOL                 g_use_profile_process;
extern BOOL                 g_useIntroMovie;

// File names
extern MBCHAR g_improve_filename[_MAX_PATH];
extern MBCHAR g_pollution_filename[_MAX_PATH];
extern MBCHAR g_global_warming_filename[_MAX_PATH];
extern MBCHAR g_ozone_filename[_MAX_PATH];
extern MBCHAR g_terrain_filename[_MAX_PATH];
extern MBCHAR g_installation_filename[_MAX_PATH];
extern MBCHAR g_government_filename[_MAX_PATH];
extern MBCHAR g_governmenticondb_filename[_MAX_PATH]; // Empty slot
extern MBCHAR g_wonder_filename[_MAX_PATH];
extern MBCHAR g_constdb_filename[_MAX_PATH];
extern MBCHAR g_pop_filename[_MAX_PATH];
extern MBCHAR g_civilisation_filename[_MAX_PATH];
extern MBCHAR g_agedb_filename[_MAX_PATH];
extern MBCHAR g_thronedb_filename[_MAX_PATH];
extern MBCHAR g_conceptdb_filename[_MAX_PATH];
extern MBCHAR g_terrainicondb_filename[_MAX_PATH]; // Empty slot
extern MBCHAR g_advanceicondb_filename[_MAX_PATH]; // Empty slot
extern MBCHAR g_advancedb_filename[_MAX_PATH];
extern MBCHAR g_mapicondb_filename[_MAX_PATH]; // New map icon database
extern MBCHAR g_tileimprovementdb_filename[_MAX_PATH];
extern MBCHAR g_spritestatedb_filename[_MAX_PATH];
extern MBCHAR g_specialeffectdb_filename[_MAX_PATH];
extern MBCHAR g_specialattackinfodb_filename[_MAX_PATH];
extern MBCHAR g_goodsspritestatedb_filename[_MAX_PATH];
extern MBCHAR g_cityspritestatedb_filename[_MAX_PATH];
extern MBCHAR g_uniticondb_filename[_MAX_PATH]; // Used by the icon db
extern MBCHAR g_unitsdb_filename[_MAX_PATH];
extern MBCHAR g_wondericondb_filename[_MAX_PATH]; // Empty slot
extern MBCHAR g_improveicondb_filename[_MAX_PATH]; // Empty slot
extern MBCHAR g_difficultydb_filename[_MAX_PATH];
extern MBCHAR g_stringdb_filename[_MAX_PATH];
extern MBCHAR g_slic_filename[_MAX_PATH];
extern MBCHAR g_tutorial_filename[_MAX_PATH];
extern MBCHAR g_unitdb_filename[_MAX_PATH];
extern MBCHAR g_sounddb_filename[_MAX_PATH];
extern MBCHAR g_goods_filename[_MAX_PATH];
extern MBCHAR g_risk_filename[_MAX_PATH];
extern MBCHAR g_wondermoviedb_filename[_MAX_PATH];
extern MBCHAR g_victorymoviedb_filename[_MAX_PATH];
extern MBCHAR g_endgame_filename[_MAX_PATH]; // Free slot
extern MBCHAR g_messageiconfdb_filename[_MAX_PATH];
extern MBCHAR g_goodsicondb_filename[_MAX_PATH]; // Empty slot
extern MBCHAR g_orderdb_filename[_MAX_PATH];
extern MBCHAR g_mapdb_filename[_MAX_PATH];
extern MBCHAR g_playlistdb_filename[_MAX_PATH];
extern MBCHAR g_branchdb_filename[_MAX_PATH];
extern MBCHAR g_endgameicondb_filename[_MAX_PATH]; // Empty slot
extern MBCHAR g_citysize_filename[_MAX_PATH];
extern MBCHAR g_featdb_filename[_MAX_PATH];
extern MBCHAR g_endgameobject_filename[_MAX_PATH];
extern MBCHAR g_city_style_db_filename[_MAX_PATH];
extern MBCHAR g_age_city_style_db_filename[_MAX_PATH];
extern MBCHAR g_goal_db_filename[_MAX_PATH];
extern MBCHAR g_personality_db_filename[_MAX_PATH];
extern MBCHAR g_strategy_db_filename[_MAX_PATH];
extern MBCHAR g_buildlist_sequence_db_filename[_MAX_PATH];
extern MBCHAR g_unit_buildlist_db_filename[_MAX_PATH];
extern MBCHAR g_wonder_buildlist_db_filename[_MAX_PATH];
extern MBCHAR g_building_buildlist_db_filename[_MAX_PATH];
extern MBCHAR g_improvement_list_db_filename[_MAX_PATH];
extern MBCHAR g_diplomacy_db_filename[_MAX_PATH];
extern MBCHAR g_advance_list_db_filename[_MAX_PATH];
extern MBCHAR g_diplomacy_proposal_filename[_MAX_PATH];
extern MBCHAR g_diplomacy_threat_filename[_MAX_PATH];

ProjectFile *g_GreatLibPF = NULL;
ProjectFile *g_ImageMapPF = NULL;
ProjectFile *g_SoundPF = NULL;
/// Image packs replaced by InitializeImageMaps, kept mapped for cached images
static std::vector<ProjectFile *> s_RetiredImageMaps;

sint32 g_logCrashes = 1;

sint32 g_oldRandSeed = FALSE;

ProgressWindow *g_theProgressWindow = NULL;

bool    g_tempLeakCheck = false;

void InitializeGreatLibrary();
void InitializeSoundPF();
void InitializeImageMaps();

namespace
{
#if defined(_DEBUG)
/// Allocated memory at the start
size_t  g_allocatedAtStart  = 0;
#endif

/// Add search directories to a project file
/// @param  a_ProjectFile   Project file to add to
/// @param  a_Type          Type of search items
/// @param  a_PackFileName  Name of a packed (.zfs) file to add to the lookup
/// @remarks Both the directories (for individual files) and the packed files in
///          the directories are added to the search items.
void AddSearchDirectories
(
    ProjectFile *   a_ProjectFile,
    C3DIR const &   a_Type,
    MBCHAR const *  a_PackFileName
)
{
    MBCHAR          path[_MAX_PATH];

    for (int i = 0; g_civPaths->FindPath(a_Type, i++, path); )
    {
        if (path[0])
        {
            // The directory, for looking up "loose" files
            a_ProjectFile->addPath(path);

            // A predefined packed file in the directory
            strcat(path, FILE_SEP);
            strcat(path, a_PackFileName);
            a_ProjectFile->addPath(path);
        }
    }
}

/// Add search "pack files" to a project file
/// @param  a_ProjectFile   Project file to add to
/// @param  a_Type          Type of search path
/// @param  a_PackFileName  Name of a packed (.zfs) file to add to the lookup
/// @remarks Only the packed files are added to the search items.
void AddSearchPacks
(
    ProjectFile *   a_ProjectFile,
    C3DIR const &   a_Type,
    MBCHAR const *  a_PackFileName
)
{
    MBCHAR          path[_MAX_PATH];

    for (int i = 0; g_civPaths->FindPath(a_Type, i++, path); )
    {
        if (path[0])
        {
            // A predefined packed file in the directory
            strcat(path, FILE_SEP);
            strcat(path, a_PackFileName);
            a_ProjectFile->addPath(path, TRUE);
        }
    }
}

//----------------------------------------------------------------------------
//
// Name       : InitDataIncludePath
//
// Description: Add an 'include'-style path to lookup data files.
//
// Parameters : -
//
// Globals    : g_theProfileDB:   user preferences (read)
//              g_civPaths:       (updated)
//
// Returns    : -
//
// Remark(s)  : The top directories (ctp2_data-style) are read from a
//              semicolon-separated string 'Rulesets' in userprofile-utf8.txt.
//
//----------------------------------------------------------------------------
void InitDataIncludePath(void)
{
	MBCHAR                  ruleSets[MAX_PATH];
	strcpy(ruleSets, g_theProfileDB->GetRuleSets());

	std::vector<MBCHAR *>   pathStarts;
	MBCHAR *                nextPath    = ruleSets;
    size_t const            ruleSetSize = strlen(ruleSets);

	for (size_t	toDo = ruleSetSize; toDo > 0; )
	{
		pathStarts.push_back(nextPath);
		nextPath = std::find(nextPath, nextPath + toDo, PATH_SEPC);

		if (nextPath < ruleSets + ruleSetSize)
		{
			*nextPath++	= 0;
			toDo		= strlen(nextPath);
		}
		else
		{
			toDo		= 0;
		}
	}

	for
	(
	    std::vector<MBCHAR *>::reverse_iterator p  = pathStarts.rbegin();
	    p != pathStarts.rend();
	    ++p
	)
	{
		g_civPaths->InsertExtraDataPath(*p);
	}
}

//----------------------------------------------------------------------------
//
// Name       : SelectColorSet
//
// Description: Select which color set (colors##.txt file) to use.
//
// Parameters : -
//
// Globals    : g_theProfileDB  : user preferences (read)
//
// Returns    : -
//
// Remark(s)  : - When the user preference is invalid, color set 0 is used.
//              - The existence of the file is not checked.
//
//----------------------------------------------------------------------------
void SelectColorSet(void)
{
	Assert(g_theProfileDB);
	ColorSet::Initialize(g_theProfileDB->GetValueByName("ColorSet"));
}

} // namespace

//----------------------------------------------------------------------------
//
// Name       : Os
//
// Description: Wrapper for some operating system specific functions
//
// Remark(s)  : TODO: move to a better location
//
//----------------------------------------------------------------------------
namespace Os
{
	uint32 GetTicks(void)
	{
#if defined(USE_SDL)
		return SDL_GetTicks();
#else
		return GetTickCount();
#endif
	}

	void Sleep(uint32 milliSeconds)
	{
		std::this_thread::sleep_for(std::chrono::milliseconds(milliSeconds));
	}
} // namespace Os

void check_leak()
{
#ifdef _DEBUG
	if (g_tempLeakCheck)
	{
#if defined(WIN32)		
		_CrtMemState new_state;
		_CrtMemCheckpoint(&new_state);
		Assert(g_allocatedAtStart == new_state.lSizes[1]);
		g_allocatedAtStart = new_state.lSizes[1];
#endif // WIN32	
	}
#endif // _DEBUG
}

CivApp::CivApp()
:
    m_appLoaded             (false),
    m_dbLoaded              (false),
    m_gameLoaded            (false),
    m_aiFinishedThisTurn    (true),
    m_inBackground          (false),
    m_isKeyboardScrolling   (false),
    m_keyboardScrollingKey  (0)
{
	m_sourceSaveId[0] = '\0';
}

void CivApp::InitializeAppUI(void)
{
	// Set CTP2 specific data for the Anet library (multiplayer only)
	NETFunc::s_GameType	= GAMEID;				// CTP2 game id for Anet
	NETFunc::s_DllPath	= "dll" FILE_SEP "net";	// Anet DLLs are in dll\net (relative to executable)

	// The intro plays unless the command line says nointromovie or the
	// PlayIntroMovie profile option (Graphics options screen) is off. The
	// profile is loaded in CivPaths_InitCivPaths, before this is called.
	if (g_useIntroMovie && !g_no_shell
	    && (!g_theProfileDB || g_theProfileDB->IsPlayIntroMovie()))
	{
		intromoviewin_Initialize();
		intromoviewin_DisplayIntroMovie();
	}
	else
	{
		if (g_soundManager)
		{
			g_soundManager->EnableMusic();
			g_soundManager->PickNextTrack();
			g_soundManager->StartMusic();
		}

		AUI_ERRCODE errcode = initialplayscreen_Initialize();
		Assert(errcode == AUI_ERRCODE_OK);

		if(!g_no_shell && !g_launchScenario)
			initialplayscreen_displayMyWindow();
	}
}

#ifdef _DEBUG
void print_dip_details(FILE *dipFile, const DiplomacyProposalRecord::StrengthStrings *strings1,
					   const DiplomacyProposalRecord *rec2)
{
	const DiplomacyProposalRecord::StrengthStrings *strings2;
	StringId str1, str2;

	if(strings1->GetDetailsEven(str1)) {
		if(rec2->GetDetailsEx0(strings2)) {
			if(strings2->GetDetailsEven(str2)) {
				fprintf(dipFile, "%s %s (%s/%s)\n\n",
						g_theStringDB->GetNameStr(str1), g_theStringDB->GetNameStr(str2),
						g_theStringDB->GetIdStr(str1), g_theStringDB->GetIdStr(str2));
			}
		}
		if(rec2->GetDetailsEx1(strings2)) {
			if(strings2->GetDetailsEven(str2)) {
				fprintf(dipFile, "%s %s (%s/%s)\n\n",
						g_theStringDB->GetNameStr(str1), g_theStringDB->GetNameStr(str2),
						g_theStringDB->GetIdStr(str1), g_theStringDB->GetIdStr(str2));
			}
		}
		if(rec2->GetDetailsEx2(strings2)) {
			if(strings2->GetDetailsEven(str2)) {
				fprintf(dipFile, "%s %s (%s/%s)\n\n",
						g_theStringDB->GetNameStr(str1), g_theStringDB->GetNameStr(str2),
						g_theStringDB->GetIdStr(str1), g_theStringDB->GetIdStr(str2));
			}
		}
		if(rec2->GetDetailsEx3(strings2)) {
			if(strings2->GetDetailsEven(str2)) {
				fprintf(dipFile, "%s %s (%s/%s)\n\n",
						g_theStringDB->GetNameStr(str1), g_theStringDB->GetNameStr(str2),
						g_theStringDB->GetIdStr(str1), g_theStringDB->GetIdStr(str2));
			}
		}
		if(rec2->GetDetailsEx4(strings2)) {
			if(strings2->GetDetailsEven(str2)) {
				fprintf(dipFile, "%s %s (%s/%s)\n\n",
						g_theStringDB->GetNameStr(str1), g_theStringDB->GetNameStr(str2),
						g_theStringDB->GetIdStr(str1), g_theStringDB->GetIdStr(str2));
			}
		}
	}
}
#endif

// Old style interface - parameter not used any more
sint32 CivApp::InitializeAppDB(CivArchive & /* archive */)
{
	return InitializeAppDB() ? TRUE : FALSE;
}

// Hash gameplay sources independently of translated strings, artwork and audio.
// The index is the wire identifier. Always append new entries at the end.
namespace LobbyData
{
namespace
{
	struct Source
	{
		C3DIR directory;
		const char *file;
	};

	template<class Buffer>
	void AppendCRC(Buffer &buffer, uint32 crc)
	{
		for (unsigned i = 0; i < 4; ++i)
			buffer.push_back(static_cast<uint8>(crc >> (8 * i)));
	}

	const Source sources[] = {
		{ C3DIR_GAMEDATA, g_constdb_filename },
		{ C3DIR_GAMEDATA, g_specialattackinfodb_filename },
		{ C3DIR_GAMEDATA, g_branchdb_filename },
		{ C3DIR_GAMEDATA, g_advancedb_filename },
		{ C3DIR_GAMEDATA, g_government_filename },
		{ C3DIR_GAMEDATA, g_unitdb_filename },
		{ C3DIR_GAMEDATA, g_difficultydb_filename },
		{ C3DIR_GAMEDATA, g_agedb_filename },
		{ C3DIR_GAMEDATA, g_tileimprovementdb_filename },
		{ C3DIR_GAMEDATA, g_goods_filename },
		{ C3DIR_GAMEDATA, g_terrain_filename },
		{ C3DIR_GAMEDATA, g_improve_filename },
		{ C3DIR_GAMEDATA, g_pollution_filename },
		{ C3DIR_GAMEDATA, g_global_warming_filename },
		{ C3DIR_GAMEDATA, g_civilisation_filename },
		{ C3DIR_GAMEDATA, g_wonder_filename },
		{ C3DIR_GAMEDATA, g_risk_filename },
		{ C3DIR_GAMEDATA, g_mapdb_filename },
		{ C3DIR_GAMEDATA, g_orderdb_filename },
		{ C3DIR_GAMEDATA, g_featdb_filename },
		{ C3DIR_GAMEDATA, g_endgameobject_filename },
		{ C3DIR_AIDATA, g_goal_db_filename },
		{ C3DIR_AIDATA, g_personality_db_filename },
		{ C3DIR_AIDATA, g_unit_buildlist_db_filename },
		{ C3DIR_AIDATA, g_wonder_buildlist_db_filename },
		{ C3DIR_AIDATA, g_building_buildlist_db_filename },
		{ C3DIR_AIDATA, g_improvement_list_db_filename },
		{ C3DIR_AIDATA, g_strategy_db_filename },
		{ C3DIR_AIDATA, g_buildlist_sequence_db_filename },
		{ C3DIR_AIDATA, g_diplomacy_db_filename },
		{ C3DIR_AIDATA, g_diplomacy_proposal_filename },
		{ C3DIR_AIDATA, g_diplomacy_threat_filename },
		{ C3DIR_AIDATA, g_advance_list_db_filename },
		{ C3DIR_GAMEDATA, g_city_style_db_filename },
		{ C3DIR_GAMEDATA, g_age_city_style_db_filename },
		{ C3DIR_GAMEDATA, g_citysize_filename },
		{ C3DIR_GAMEDATA, g_pop_filename },
		{ C3DIR_GAMEDATA, g_ozone_filename },
		{ C3DIR_GAMEDATA, g_slic_filename },
	};

	std::string PathOrEmpty(const char *p) { return p ? p : ""; }

	// The loading code selects citysize0.txt and permits a direct Const.txt.
	std::string FileName(const Source &source)
	{
		std::string file = source.file;
		if (source.file == g_citysize_filename)
		{
			const size_t dot = file.find_last_of('.');
			file.insert(dot == std::string::npos ? file.size() : dot, "0");
		}
		return file;
	}

	// Ignore comments, indentation and differences between DOS and Unix lines.
	// Keep quoted values intact. SLIC includes use the game's scenario search.
	uint32 FileCRC(C3DIR directory, const std::string &name, bool script, unsigned &remaining)
	{
		MBCHAR path[_MAX_PATH];
		if (remaining == 0 || name.empty() || name.size() >= _MAX_PATH ||
		    !g_civPaths->FindFile(directory, name.c_str(), path, true, false))
			return 0;

		--remaining;
		std::ifstream in(path, std::ios::binary);
		if (!in) return 0;

		std::string line, data;
		while (std::getline(in, line))
		{
			if (script && line.compare(0, 8, "#include") == 0)
			{
				size_t first = line.find('"');
				size_t last = line.find('"', first + 1);
				if (first != std::string::npos && last != std::string::npos)
				{
					const std::string include = line.substr(first + 1, last - first - 1);
					const uint32 child = FileCRC(C3DIR_GAMEDATA, include, true, remaining);
					AppendCRC(data, child);
					continue;
				}
			}

			// Cosmetic references in otherwise gameplay-relevant records.
			const size_t key = line.find_first_not_of(" \t");
			if (!script && key != std::string::npos)
			{
				const size_t end = line.find_first_of(" \t", key);
				const std::string field = line.substr(key, end - key);
				if (field == "DefaultIcon" || field == "DefaultSprite" || field == "Description" ||
				    field == "Icon" || field == "Sound" || field == "Movie" ||
				    (field.compare(0, 5, "Sound") == 0 && line.find("SOUND_", end) != std::string::npos))
					continue;
			}

			bool quoted = false;
			bool space = false;
			for (size_t i = 0; i < line.size(); ++i)
			{
				const char ch = line[i];
				if (!quoted)
				{
					if ((!script && ch == '#') || (ch == '/' && line[i+1] == '/'))
						break;
					if (ch == ' ' || ch == '\t' || ch == '\r')
					{
						space = true;
						continue;
					}
					if (space && !data.empty() && data.back() != '\n')
						data.push_back(' ');
				}
				space = false;
				data.push_back(ch);
				if (quoted && ch == '\\' && i+1 < line.size())
					data.push_back(line[++i]);
				else if (ch == '"')
					quoted = !quoted;
			}
			if (!data.empty() && data.back() != '\n')
				data.push_back('\n');
		}
		return crc32(0, reinterpret_cast<const Bytef *>(data.data()), static_cast<uInt>(data.size()));
	}

	Snapshot cached;
	std::string scenario, pack;

	void Rebuild()
	{
		scenario = PathOrEmpty(g_civPaths->GetCurScenarioPath());
		pack = PathOrEmpty(g_civPaths->GetCurScenarioPackPath());
		cached.files.clear();
		cached.checksums.clear();
		for (const Source &source : sources)
		{
			const std::string file = FileName(source);
			C3DIR dir = source.directory;
			if (source.file == g_constdb_filename && c3files_getfilesize(C3DIR_DIRECT, source.file) > 0)
				dir = C3DIR_DIRECT;

			cached.files.push_back(file);
			unsigned remaining = 128; // Bound work even for cyclic includes.
			AppendCRC(cached.checksums, FileCRC(dir, file, source.file == g_slic_filename, remaining));
		}
		cached.summary = crc32(0, cached.checksums.data(), static_cast<uInt>(cached.checksums.size()));
	}
}

const Snapshot & Current()
{
	if (cached.files.empty() || scenario != PathOrEmpty(g_civPaths->GetCurScenarioPath()) ||
	    pack != PathOrEmpty(g_civPaths->GetCurScenarioPackPath()))
		Rebuild();

	return cached;
}
}

/// Initialize databases
bool CivApp::InitializeAppDB(void)
{
	ProgressWindow::BeginProgress
		(g_theProgressWindow, "InitProgressWindow", 520);

	// Create a set of empty databases
	g_theAdvanceDB              = new CTPDatabase<AdvanceRecord>;
	g_theAdvanceBranchDB        = new CTPDatabase<AdvanceBranchRecord>;
	g_theAdvanceListDB          = new CTPDatabase<AdvanceListRecord>;
	g_theAgeDB                  = new CTPDatabase<AgeRecord>;
	g_theAgeCityStyleDB         = new CTPDatabase<AgeCityStyleRecord>;
	g_theBuildingDB             = new CTPDatabase<BuildingRecord>;
	g_theBuildingBuildListDB    = new CTPDatabase<BuildingBuildListRecord>;
	g_theBuildListSequenceDB    = new CTPDatabase<BuildListSequenceRecord>;
	g_theCitySizeDB             = new CTPDatabase<CitySizeRecord>;
	g_theCityStyleDB            = new CTPDatabase<CityStyleRecord>;
	g_theCivilisationDB         = new CTPDatabase<CivilisationRecord>;
	g_theConceptDB              = new CTPDatabase<ConceptRecord>;
	g_theConstDB                = new CTPDatabase<ConstRecord>;
	g_theDifficultyDB           = new CTPDatabase<DifficultyRecord>;
	g_theDiplomacyDB            = new CTPDatabase<DiplomacyRecord>;
	g_theDiplomacyProposalDB    = new CTPDatabase<DiplomacyProposalRecord>;
	g_theDiplomacyThreatDB      = new CTPDatabase<DiplomacyThreatRecord>;
	g_theEndGameObjectDB        = new CTPDatabase<EndGameObjectRecord>;
	g_theFeatDB                 = new CTPDatabase<FeatRecord>;
	g_theGlobalWarmingDB        = new CTPDatabase<GlobalWarmingRecord>;
	g_theGoalDB                 = new CTPDatabase<GoalRecord>;
	g_theGovernmentDB           = new CTPDatabase<GovernmentRecord>;
	g_theIconDB                 = new CTPDatabase<IconRecord>;
	g_theImprovementListDB      = new CTPDatabase<ImprovementListRecord>;
	g_theMapDB                  = new CTPDatabase<MapRecord>;
	g_theMapIconDB              = new CTPDatabase<MapIconRecord>;
	g_theMessageIconFileDB      = new FilenameDB();
	g_theOrderDB                = new CTPDatabase<OrderRecord>;
	g_thePersonalityDB          = new CTPDatabase<PersonalityRecord>;
	g_thePlayListDB             = new PlayListDB();
	g_thePollutionDB            = new CTPDatabase<PollutionRecord>;
	g_thePopDB                  = new CTPDatabase<PopRecord>;
	g_theResourceDB             = new CTPDatabase<ResourceRecord>;
	g_theRiskDB                 = new CTPDatabase<RiskRecord>;
	g_theSoundDB                = new CTPDatabase<SoundRecord>;
	g_theSpecialAttackInfoDB    = new CTPDatabase<SpecialAttackInfoRecord>;
	g_theSpecialEffectDB        = new CTPDatabase<SpecialEffectRecord>;
	g_theSpriteDB               = new CTPDatabase<SpriteRecord>;
	g_theStrategyDB             = new CTPDatabase<StrategyRecord>;
	g_theStringDB               = new StringDB();
	g_theTerrainDB              = new CTPDatabase<TerrainRecord>;
	g_theTerrainImprovementDB   = new CTPDatabase<TerrainImprovementRecord>;
	g_theThroneDB               = new ThroneDB();
	g_theUVDB                   = new OzoneDatabase();
	g_theUnitBuildListDB        = new CTPDatabase<UnitBuildListRecord>;
	g_theUnitDB                 = new CTPDatabase<UnitRecord>;
	g_theVictoryMovieDB         = new MovieDB();
	g_theWonderDB               = new CTPDatabase<WonderRecord>;
	g_theWonderBuildListDB      = new CTPDatabase<WonderBuildListRecord>;
	g_theWonderMovieDB          = new CTPDatabase<WonderMovieRecord>;

	// Firstly get the string database up and running - so we can display texts
	if (!g_theStringDB->Parse(g_stringdb_filename))
	{
		return false;
	}

	// And now have the entries in the Language DB connected to the String DB
	g_theLanguageDB->UpdateStrings();

	// Has to be done after the initialization of the string database
	g_theProgressWindow->StartCountingTo(10, g_theStringDB->GetNameStr("LOADING"));

	// Fill the databases from file

	if (!g_theSoundDB->Parse(C3DIR_GAMEDATA, g_sounddb_filename))
	{
		return false;
	}

	g_theProgressWindow->StartCountingTo( 20 );

	if (strcmp(g_mapicondb_filename, ""))   // May not exist for mods
	{
		if (!g_theMapIconDB->Parse(C3DIR_GAMEDATA, g_mapicondb_filename))
		{
			return false;
		}
	}

	g_theProgressWindow->StartCountingTo( 30 );

	if (!g_theIconDB->Parse(C3DIR_GAMEDATA, g_uniticondb_filename))
	{
		return false;
	}

	g_theProgressWindow->StartCountingTo( 40 );

	if (c3files_getfilesize(C3DIR_DIRECT, g_constdb_filename) > 0 && // includes FindFile
	    g_theConstDB->Parse(C3DIR_DIRECT, g_constdb_filename))
	{
		fprintf(stderr, "%s L%d: Using Const.txt from user space!\n", __FILE__, __LINE__);
	}
	else if (!g_theConstDB->Parse(C3DIR_GAMEDATA, g_constdb_filename))
	{
		return false;
	}

	g_theProgressWindow->StartCountingTo( 50 );

	if (!g_theWonderMovieDB->Parse(C3DIR_GAMEDATA, g_wondermoviedb_filename))
	{
		return false;
	}

	g_theProgressWindow->StartCountingTo( 60 );

	if (!g_theVictoryMovieDB->Parse(g_victorymoviedb_filename))
	{
		return false;
	}

	g_theProgressWindow->StartCountingTo( 70 );

	if (!g_thePlayListDB->Parse(g_playlistdb_filename))
	{
		return false;
	}

	g_theProgressWindow->StartCountingTo( 80 );

	if (!g_theSpriteDB->Parse(C3DIR_GAMEDATA, "newsprite.txt"))
	{
		return false;
	}

	g_theProgressWindow->StartCountingTo( 90 );

	if (!g_theSpecialEffectDB->Parse(C3DIR_GAMEDATA, g_specialeffectdb_filename))
	{
		return false;
	}

	g_theProgressWindow->StartCountingTo( 100 );

	if (!g_theSpecialAttackInfoDB->Parse(C3DIR_GAMEDATA, g_specialattackinfodb_filename))
	{
		return false;
	}

	g_theProgressWindow->StartCountingTo( 110 );

	if (!g_theAdvanceBranchDB->Parse(C3DIR_GAMEDATA, g_branchdb_filename))
	{
		return false;
	}

	g_theProgressWindow->StartCountingTo( 120 );

	if (!g_theAdvanceDB->Parse(C3DIR_GAMEDATA, g_advancedb_filename))
	{
		return false;
	}

	g_theProgressWindow->StartCountingTo( 130 );

	if (!g_theGovernmentDB->Parse(C3DIR_GAMEDATA, g_government_filename))
	{
		return false;
	}

	g_theProgressWindow->StartCountingTo( 140 );

	if (!g_theUnitDB->Parse(C3DIR_GAMEDATA, g_unitdb_filename))
	{
		return false;
	}

	g_theProgressWindow->StartCountingTo( 150 );

	if (!g_theDifficultyDB->Parse(C3DIR_GAMEDATA, g_difficultydb_filename))
	{
		ExitGame();
		return false;
	}

	g_theProgressWindow->StartCountingTo( 160 );

	if (!g_theAgeDB->Parse(C3DIR_GAMEDATA, g_agedb_filename))
	{
		ExitGame();
		return false;
	}

	g_theProgressWindow->StartCountingTo( 170 );

	g_theThroneDB->Init(g_thronedb_filename );

	g_theProgressWindow->StartCountingTo( 180 );

	if (!g_theConceptDB->Parse(C3DIR_GAMEDATA, g_conceptdb_filename))
	{
		ExitGame();
		return false;
	}

	g_theProgressWindow->StartCountingTo( 190 );

	if (!g_theTerrainImprovementDB->Parse(C3DIR_GAMEDATA, g_tileimprovementdb_filename))
	{
		ExitGame();
		return false;
	}

	g_theProgressWindow->StartCountingTo( 200 );

	if (!g_theResourceDB->Parse(C3DIR_GAMEDATA, g_goods_filename))
	{
		ExitGame();
		return false;
	}

	g_theProgressWindow->StartCountingTo( 210 );

	if (!g_theTerrainDB->Parse(C3DIR_GAMEDATA, g_terrain_filename))
	{
		ExitGame();
		return false;
	}

	g_theProgressWindow->StartCountingTo( 220 );

	if (!g_theBuildingDB->Parse(C3DIR_GAMEDATA, g_improve_filename))
	{
		return false;
	}

	g_theProgressWindow->StartCountingTo( 230 );

	if (!g_thePollutionDB->Parse(C3DIR_GAMEDATA, g_pollution_filename))
	{
		return false;
	}

	g_theProgressWindow->StartCountingTo( 240 );

	if (!g_theGlobalWarmingDB->Parse(C3DIR_GAMEDATA, g_global_warming_filename))
	{
		return false;
	}

	g_theProgressWindow->StartCountingTo( 250 );

	if (!g_theUVDB->Initialise(g_ozone_filename, C3DIR_GAMEDATA))
	{
		ExitGame();
		return false;
	}

	g_theProgressWindow->StartCountingTo( 260 );

	if (!g_theCivilisationDB->Parse(C3DIR_GAMEDATA, g_civilisation_filename))
	{
		return false;
	}

	// Fix the player index if it is out of range:
	if(g_theProfileDB->GetCivIndex() >= g_theCivilisationDB->NumRecords())
		g_theProfileDB->SetCivIndex(1); // Set to first non-Barbarian civ

	g_theProgressWindow->StartCountingTo( 270 );

	if (!g_theWonderDB->Parse(C3DIR_GAMEDATA, g_wonder_filename))
	{
		return false;
	}

	g_theProgressWindow->StartCountingTo( 280 );

	if (!g_theRiskDB->Parse(C3DIR_GAMEDATA, g_risk_filename))
	{
		return false;
	}

	g_theProgressWindow->StartCountingTo( 290 );

	if (!g_theMessageIconFileDB->Parse(g_messageiconfdb_filename))
	{
		ExitGame();
		return false;
	}

	g_theProgressWindow->StartCountingTo( 300 );

	if (!g_theMapDB->Parse(C3DIR_GAMEDATA, g_mapdb_filename))
	{
		return false;
	}

	g_theProgressWindow->StartCountingTo( 310 );

	if (!g_theOrderDB->Parse(C3DIR_GAMEDATA, g_orderdb_filename))
	{
		return false;
	}

	g_theProgressWindow->StartCountingTo( 320 );

	if (!g_theFeatDB->Parse(C3DIR_GAMEDATA, g_featdb_filename))
	{
		return false;
	}

	g_theProgressWindow->StartCountingTo( 330 );

	if (!g_theEndGameObjectDB->Parse(C3DIR_GAMEDATA, g_endgameobject_filename))
	{
		return false;
	}

	g_theProgressWindow->StartCountingTo( 340 );

	if (!g_theGoalDB->Parse(C3DIR_AIDATA, g_goal_db_filename))
	{
		return false;
	}

	g_theProgressWindow->StartCountingTo( 350 );

	if (!g_thePersonalityDB->Parse(C3DIR_AIDATA, g_personality_db_filename))
	{
		return false;
	}

	g_theProgressWindow->StartCountingTo( 360 );

	if (!g_theUnitBuildListDB->Parse(C3DIR_AIDATA, g_unit_buildlist_db_filename))
	{
		return false;
	}

	g_theProgressWindow->StartCountingTo( 370 );

	if (!g_theWonderBuildListDB->Parse(C3DIR_AIDATA, g_wonder_buildlist_db_filename))
	{
		return false;
	}

	g_theProgressWindow->StartCountingTo( 380 );

	if (!g_theBuildingBuildListDB->Parse(C3DIR_AIDATA, g_building_buildlist_db_filename))
	{
		return false;
	}

	g_theProgressWindow->StartCountingTo( 390 );

	if (!g_theImprovementListDB->Parse(C3DIR_AIDATA, g_improvement_list_db_filename))
	{
		return false;
	}

	g_theProgressWindow->StartCountingTo( 400 );

	if (!g_theStrategyDB->Parse(C3DIR_AIDATA, g_strategy_db_filename))
	{
		return false;
	}

	g_theProgressWindow->StartCountingTo( 410 );

	if (!g_theBuildListSequenceDB->Parse(C3DIR_AIDATA, g_buildlist_sequence_db_filename))
	{
		return false;
	}

	g_theProgressWindow->StartCountingTo( 420 );

	if (!g_theDiplomacyDB->Parse(C3DIR_AIDATA, g_diplomacy_db_filename))
	{
		return false;
	}

	g_theProgressWindow->StartCountingTo( 430 );

	if (!g_theDiplomacyProposalDB->Parse(C3DIR_AIDATA, g_diplomacy_proposal_filename))
	{
		return false;
	}

	g_theProgressWindow->StartCountingTo( 440 );

	if (!g_theDiplomacyThreatDB->Parse(C3DIR_AIDATA, g_diplomacy_threat_filename))
	{
		return false;
	}

	g_theProgressWindow->StartCountingTo( 450 );

	if (!g_theAdvanceListDB->Parse(C3DIR_AIDATA, g_advance_list_db_filename))
	{
		return false;
	}

	g_theProgressWindow->StartCountingTo( 460 );

	if (!g_theCityStyleDB->Parse(C3DIR_GAMEDATA, g_city_style_db_filename))
	{
		return false;
	}

	g_theProgressWindow->StartCountingTo( 470 );

	if (!g_theAgeCityStyleDB->Parse(C3DIR_GAMEDATA, g_age_city_style_db_filename))
	{
		return false;
	}

	g_theProgressWindow->StartCountingTo( 480 );

	{
		char *lastdot = strrchr(g_citysize_filename, '.');
		Assert(lastdot);

		if(!lastdot)
			lastdot = g_citysize_filename + strlen(g_citysize_filename);

		sprintf(lastdot, "%d.txt", 0);

		if (!g_theCitySizeDB->Parse(C3DIR_GAMEDATA, g_citysize_filename))
			return false;

		strcpy(lastdot, ".txt");
	}

	g_theProgressWindow->StartCountingTo( 490 );

	if (!g_thePopDB->Parse(C3DIR_GAMEDATA, g_pop_filename))
	{
		return false;
	}

	g_theProgressWindow->StartCountingTo( 500 );

	g_exclusions = new Exclusions();

	g_theUnitDB->ResolveReferences();
	g_theAdvanceDB->ResolveReferences();
	g_theIconDB->ResolveReferences();
	g_theConstDB->ResolveReferences();
	g_theSpriteDB->ResolveReferences();
	g_theSoundDB->ResolveReferences();
	g_theSpecialEffectDB->ResolveReferences();
	g_theSpecialAttackInfoDB->ResolveReferences();
	g_theGovernmentDB->ResolveReferences();
	g_theAdvanceBranchDB->ResolveReferences();
	g_theAgeDB->ResolveReferences();
	g_theTerrainDB->ResolveReferences();
	g_theResourceDB->ResolveReferences();
	g_theTerrainImprovementDB->ResolveReferences();
	g_theMapDB->ResolveReferences();
	g_theOrderDB->ResolveReferences();
	g_theMapIconDB->ResolveReferences();
	g_theCitySizeDB->ResolveReferences();
	g_thePopDB->ResolveReferences();
	g_theBuildingDB->ResolveReferences();
	g_thePollutionDB->ResolveReferences();
	g_theCityStyleDB->ResolveReferences();
	g_theAgeCityStyleDB->ResolveReferences();
	g_theGoalDB->ResolveReferences();
	g_thePersonalityDB->ResolveReferences();
	g_theUnitBuildListDB->ResolveReferences();
	g_theWonderBuildListDB->ResolveReferences();
	g_theBuildingBuildListDB->ResolveReferences();
	g_theConceptDB->ResolveReferences();
	g_theImprovementListDB->ResolveReferences();
	g_theStrategyDB->ResolveReferences();
	g_theBuildListSequenceDB->ResolveReferences();
	g_theDiplomacyDB->ResolveReferences();
	g_theDiplomacyProposalDB->ResolveReferences();
	g_theDiplomacyThreatDB->ResolveReferences();
	g_theAdvanceListDB->ResolveReferences();
	g_theCivilisationDB->ResolveReferences();
	g_theWonderDB->ResolveReferences();
	g_theWonderMovieDB->ResolveReferences();
	g_theFeatDB->ResolveReferences();
	g_theEndGameObjectDB->ResolveReferences();
	g_theRiskDB->ResolveReferences();
	g_theDifficultyDB->ResolveReferences();
	g_theGlobalWarmingDB->ResolveReferences();
	g_theLanguageDB->ResolveReferences();

	g_theProgressWindow->StartCountingTo( 510 );

	unitutil_Initialize();
	advanceutil_Initialize();
	diplomacyutil_Initialize();
	terrainutil_Initialize();
	buildingutil_Initialize();

	g_theProgressWindow->StartCountingTo( 520 );

#ifdef _DEBUG
	FILE *dipFile = fopen("logs" FILE_SEP "dipcombo.txt", "w");
	if(dipFile) {
		sint32 i,j;

		for(i = 1; i < g_theDiplomacyProposalDB->NumRecords(); i++) {
			const DiplomacyProposalRecord *rec1 = g_theDiplomacyProposalDB->Get(i);
			for(j = 1; j < g_theDiplomacyProposalDB->NumRecords(); j++) {
				if(j == i) continue;

				const DiplomacyProposalRecord *rec2 = g_theDiplomacyProposalDB->Get(j);
				if(rec1->GetExcludes() & rec2->GetClass()) continue;

				StringId str1, str2;
				const DiplomacyProposalRecord::StrengthStrings *strings1, *strings2;

				if(rec1->GetDetails0(strings1)) {
					if(strings1->GetDetailsEven(str1)) {
						if(rec2->GetDetailsEx0(strings2)) {
							if(strings2->GetDetailsEven(str2)) {
								fprintf(dipFile, "%s %s (%s/%s)\n\n",
										g_theStringDB->GetNameStr(str1), g_theStringDB->GetNameStr(str2),
										g_theStringDB->GetIdStr(str1), g_theStringDB->GetIdStr(str2));
							}
						}
					}
				}
				if(rec1->GetDetails1(strings1)) {
					if(strings1->GetDetailsEven(str1)) {
						if(rec2->GetDetailsEx1(strings2)) {
							if(strings2->GetDetailsEven(str2)) {
								fprintf(dipFile, "%s %s (%s/%s)\n\n",
										g_theStringDB->GetNameStr(str1), g_theStringDB->GetNameStr(str2),
										g_theStringDB->GetIdStr(str1), g_theStringDB->GetIdStr(str2));
							}
						}
					}
				}
				if(rec1->GetDetails2(strings1)) {
					if(strings1->GetDetailsEven(str1)) {
						if(rec2->GetDetailsEx2(strings2)) {
							if(strings2->GetDetailsEven(str2)) {
								fprintf(dipFile, "%s %s (%s/%s)\n\n",
										g_theStringDB->GetNameStr(str1), g_theStringDB->GetNameStr(str2),
										g_theStringDB->GetIdStr(str1), g_theStringDB->GetIdStr(str2));
							}
						}
					}
				}
				if(rec1->GetDetails3(strings1)) {
					if(strings1->GetDetailsEven(str1)) {
						if(rec2->GetDetailsEx3(strings2)) {
							if(strings2->GetDetailsEven(str2)) {
								fprintf(dipFile, "%s %s (%s/%s)\n\n",
										g_theStringDB->GetNameStr(str1), g_theStringDB->GetNameStr(str2),
										g_theStringDB->GetIdStr(str1), g_theStringDB->GetIdStr(str2));
							}
						}
					}
				}
				if(rec1->GetDetails4(strings1)) {
					if(strings1->GetDetailsEven(str1)) {
						if(rec2->GetDetailsEx4(strings2)) {
							if(strings2->GetDetailsEven(str2)) {
								fprintf(dipFile, "%s %s (%s/%s)\n\n",
										g_theStringDB->GetNameStr(str1), g_theStringDB->GetNameStr(str2),
										g_theStringDB->GetIdStr(str1), g_theStringDB->GetIdStr(str2));
							}
						}
					}
				}
			}
		}
		fclose(dipFile);
	}
#endif
	ProgressWindow::EndProgress( g_theProgressWindow );

	LobbyData::Rebuild();
	m_dbLoaded = true;

	return true;
}

sint32 CivApp::InitializeApp(HINSTANCE hInstance, int iCmdShow)
{
#if defined(__AUI_USE_DIRECTX__)
	// COM needed for DirectX/Movies
	CoInitialize(NULL);
#endif
#ifdef __AUI_USE_SDL__
	Uint32 flags = (SDL_INIT_EVERYTHING | SDL_INIT_EVENTS) & ~SDL_INIT_AUDIO; //why no audio?
#if defined(_DEBUG) || defined(DEBUG)
	flags |= SDL_INIT_NOPARACHUTE;
#endif// _DEBUG || DEBUG
	// SDL keeps the desktop from blanking or idling by default, so an open
	// game left alone counted as someone at the desk. Play is input anyway.
	SDL_SetHint(SDL_HINT_VIDEO_ALLOW_SCREENSAVER, "1");
	// ctp2-redux: real pixels with Windows display scaling (e.g. 200 % on 4K);
	// without it Windows reports a smaller desktop and blurs the picture
	// up, so the sharp scaling (display_ApplyScale) would scale twice.
	// SDL_HINT_WINDOWS_DPI_AWARENESS is SDL3-only; a no-op under SDL2 (Linux).
#ifdef SDL_HINT_WINDOWS_DPI_AWARENESS
	SDL_SetHint(SDL_HINT_WINDOWS_DPI_AWARENESS, "permonitorv2");
#endif
	int rc = SDL_Init(flags);
	if (rc != 0)
	{
		fprintf(stderr, "Could not initialize SDL:\n%s\n", SDL_GetError());
		return -1;
	}
#endif

	Splash::Initialize();

	// Initializes the civ paths theProfileDB and theLanguageDB
	// These must be initialzed in this order not to break anything
	// If you need this initilized earlier, just call this earlier
	CivPaths_InitCivPaths();

	// ctp2-redux: only the sprite export, before any window opens
	if (g_spriteExportArg[0])
	{
		sint32 const files = spriteexport_Run(g_spriteExportArg);
		MBCHAR done[_MAX_PATH];
		snprintf(done, sizeof(done), "%s%s_export.txt", g_spriteExportArg, FILE_SEP);
		if (FILE * file = fopen(done, "w"))
		{
			fprintf(file, "%d\n", (int) files);
			fclose(file);
		}
		exit(0);
	}

	g_logCrashes = g_theProfileDB->GetEnableLogs();
	gslog_Start();

	InitDataIncludePath();
	autotest_Log("data: language %s", g_civPaths->GetLocalizedPath());
#if !defined(USE_SDL)
	c3files_InitializeCD();
	g_civPaths->InitCDPath();
#endif // USE_SDL
	GreatLibrary::Initialize_Great_Library_Data();

	display_Initialize(hInstance, iCmdShow);
	init_keymap();
	(void) ui_Initialize();
	SoundManager::Initialize();

	if ( sharedsurface_Initialize() != AUI_ERRCODE_OK ) {
		c3errors_FatalDialog( "CivApp", "Unable to init shared surface." );
		return -1;
	}

	CursorManager::Initialize();
	ScriptTargetMode::Initialize();

	InitializeImageMaps();

	ProgressWindow::BeginProgress(
		g_theProgressWindow,
		"InitProgressWindow",
		620 );

	g_theProgressWindow->StartCountingTo( 10 );

	if (!gameinit_InitializeGameFiles())
	{
		ExitGame();
		return -1;
	}

	SPLASH_STRING(g_theProfileDB->IsAIOn() ? "AI is ON" : "AI is OFF");

	g_theProgressWindow->StartCountingTo( 20 );

	g_theProgressWindow->StartCountingTo( 540 );

	if (!InitializeAppDB())
	{
		c3errors_FatalDialog("CivApp", "Unable to Init the Databases.");
		return -1;
	}

	g_theProgressWindow->StartCountingTo( 550 );

	InitializeGreatLibrary();

	g_theProgressWindow->StartCountingTo( 560 );

	InitializeSoundPF();

	g_theProgressWindow->StartCountingTo( 570 );

	InitializeAppUI();

	g_theProgressWindow->StartCountingTo( 580 );

	CivScenarios::Initialize();

	{
		const sint32 index = g_theProfileDB->GetCivIndex();
		if (index < 0 || index >= g_theCivilisationDB->NumRecords())
			g_theProfileDB->SetCivIndex(1);
		g_theProfileDB->DefaultSettings();
	}

	g_theProgressWindow->StartCountingTo( 590 );

	StartMessageSystem();

	g_theProgressWindow->StartCountingTo( 600 );

	SPLASH_STRING("Initializing Messaging System...");
	AUI_ERRCODE errcode = messagewin_InitializeMessages();
	Assert(errcode == 0);
	if (errcode != 0) return 7;

	g_theProgressWindow->StartCountingTo( 610 );

	if (g_theProfileDB->IsUseFingerprinting())
		if (!ctpfinger_Check()) {

			c3errors_FatalDialog(appstrings_GetString(APPSTR_INITIALIZE),
									appstrings_GetString(APPSTR_CANTFINDFILE));
		}

	g_theProgressWindow->StartCountingTo( 620 );

	if (g_c3ui->TheMouse())
	{
		double const sensitivity = 0.25 * (1 + g_theProfileDB->GetMouseSpeed());
		g_c3ui->TheMouse()->Sensitivity() = sensitivity;
	}

	SelectColorSet(); // Select the right color set.

	ProgressWindow::EndProgress( g_theProgressWindow );

	m_appLoaded = true;

	return 0;
}

sint32 CivApp::QuickInit(HINSTANCE hInstance, int iCmdShow)
{
	InitializeApp(hInstance, iCmdShow);
	StartGame();

	return 0;
}

void CivApp::CleanupAppUI(void)
{
	NetShell::Leave( k_NS_FLAGS_DESTROY );

	// Clean up any opened screens
	greatlibrary_Cleanup();
	spnewgamescreen_Cleanup();
	spnewgametribescreen_Cleanup();
	initialplayscreen_Cleanup();
	scenarioscreen_Cleanup();
	optionsscreen_Cleanup();
	optionwarningscreen_Cleanup();
	graphicsscreen_Cleanup();
	gameplayoptions_Cleanup();
	soundscreen_Cleanup();
	musicscreen_Cleanup();
	LanguageScreen::Cleanup();
	StatusBar::CleanUp();
	loadsavescreen_Cleanup();
	graphicsresscreen_Cleanup();
	km_screen_Cleanup();

	allocated::clear(g_c3ui);

#if defined(_DEBUG) && !defined(__AUI_USE_SDL__)
	sint32 const cleanBaseRefCount = aui_Base::GetBaseRefCount();
	Assert(0 == cleanBaseRefCount);
#endif

	allocated::clear(g_GreatLibPF);
	allocated::clear(g_ImageMapPF);
	for (size_t i = 0; i < s_RetiredImageMaps.size(); ++i)
	{
		delete s_RetiredImageMaps[i];
	}
	s_RetiredImageMaps.clear();
	allocated::clear(g_SoundPF);
}

void CivApp::CleanupAppDB(void)
{
    allocated::clear(g_theMapDB);
    allocated::clear(g_exclusions);
    allocated::clear(g_theMessageIconFileDB);
    allocated::clear(g_theRiskDB);
    allocated::clear(g_theWonderDB);
    allocated::clear(g_theCivilisationDB);
    allocated::clear(g_thePollutionDB);
    allocated::clear(g_theUVDB);
    allocated::clear(g_theGlobalWarmingDB);
    allocated::clear(g_theBuildingDB);
    allocated::clear(g_theTerrainDB);
    allocated::clear(g_theResourceDB);
    allocated::clear(g_theGovernmentDB);
    allocated::clear(g_theConceptDB);
    allocated::clear(g_theThroneDB);
    allocated::clear(g_theAgeDB);
    allocated::clear(g_theCityStyleDB);
    allocated::clear(g_theAgeCityStyleDB);
    allocated::clear(g_theDifficultyDB);
    allocated::clear(g_theUnitDB);
    allocated::clear(g_theAdvanceDB);
    allocated::clear(g_theAdvanceBranchDB);
    allocated::clear(g_theSpecialEffectDB);
    allocated::clear(g_theSpriteDB);
    allocated::clear(g_theSpecialAttackInfoDB);
    allocated::clear(g_thePlayListDB);
    allocated::clear(g_theVictoryMovieDB);
    allocated::clear(g_theWonderMovieDB);
    allocated::clear(g_theIconDB);
    allocated::clear(g_theSoundDB);
    allocated::clear(g_theStringDB);
    allocated::clear(g_theTerrainImprovementDB);
    allocated::clear(g_theOrderDB);
    allocated::clear(g_theCitySizeDB);
    allocated::clear(g_thePopDB);
    allocated::clear(g_theBuildingDB);
    allocated::clear(g_theFeatDB);
    allocated::clear(g_theEndGameObjectDB);
    allocated::clear(g_theGoalDB);
    allocated::clear(g_thePersonalityDB);
    allocated::clear(g_theUnitBuildListDB);
    allocated::clear(g_theWonderBuildListDB);
    allocated::clear(g_theBuildingBuildListDB);
    allocated::clear(g_theImprovementListDB);
    allocated::clear(g_theStrategyDB);
    allocated::clear(g_theBuildListSequenceDB);
    allocated::clear(g_theDiplomacyDB);
    allocated::clear(g_theAdvanceListDB);
    allocated::clear(g_theDiplomacyProposalDB);
    allocated::clear(g_theDiplomacyThreatDB);
    allocated::clear(g_theMapIconDB);
    allocated::clear(g_theConstDB);

    m_dbLoaded = false;
}

void CivApp::CleanupApp(void)
{
	if (m_appLoaded)
	{
		g_network.Cleanup();
		GreatLibrary::Shutdown_Great_Library_Data();
		Splash::Cleanup();
		messagewin_Cleanup();

		allocated::clear(g_slicEngine);
		allocated::clear(g_theMessagePool);

		CivScenarios::Cleanup();
		SoundManager::Cleanup();

		gslog_Diagnostic("exit");
		allocated::clear(g_theProfileDB);

		gameinit_Cleanup();
		events_Cleanup();
		gameEventManager_Cleanup();
		g_network.Cleanup();
		CursorManager::Cleanup();
		ScriptTargetMode::Cleanup();
		sharedsurface_Cleanup();
		CleanupAppUI();
		cleanup_keymap();
		CleanupAppDB();
		CivPaths_CleanupCivPaths();
		SlicSegment::Cleanup();

#if defined(__AUI_USE_DIRECTX__)
		// COM needed for DirectX Moviestuff
		CoUninitialize();
#endif

		display_Cleanup();
	}

	m_appLoaded = false;
}

sint32 CivApp::InitializeGameUI(void)
{
	SelectColorSet();
	spnewgamescreen_Cleanup();
	spnewgametribescreen_Cleanup();
	initialplayscreen_Cleanup();
	scenarioscreen_Cleanup();

	ProgressWindow::BeginProgress(
		g_theProgressWindow,
		"InitProgressWindow",
		130 );

	g_theProgressWindow->StartCountingTo(10, g_theStringDB->GetNameStr("LOADING"));

	SPLASH_STRING("Creating Main Windows...");
#if defined(_DEBUG)
	g_splash_old = Os::GetTicks();
#endif

	SPLASH_STRING("Creating Status Window...");
	sint32 errcode = c3windows_MakeStatusWindow(TRUE);
	Assert(errcode == 0);
	if (errcode != 0) return 7;
	g_statusWindow->Hide(); // Maybe should be removed entirely

	g_theProgressWindow->StartCountingTo( 20 );

	SPLASH_STRING("Creating Game Window...");
	errcode = backgroundWin_Initialize();
	Assert(errcode == 0);
	if (errcode != 0) return 7;

	g_theProgressWindow->StartCountingTo( 30 );

	SPLASH_STRING("Creating Tile Help Window...");
	errcode = helptile_Initialize();
	Assert(errcode == 0);
	if (errcode != 0) return 7;

	g_theProgressWindow->StartCountingTo( 40 );

	SPLASH_STRING("Creating Debug Window...");
	errcode = c3windows_MakeDebugWindow(TRUE);

	g_theProgressWindow->StartCountingTo( 50 );

	{
		MBCHAR ldlfile[_MAX_PATH];
		if (g_civPaths->FindFile(C3DIR_LAYOUT, "ctp2.ldl", ldlfile))
			aui_Ldl::Reload(ldlfile);
	}

	AncientWindows_PreInitialize();

	g_theProgressWindow->StartCountingTo( 60 );

	SPLASH_STRING("Creating Radar Window...");
	errcode = radarwindow_Initialize();
	Assert(errcode == 0);
	if (errcode != 0) return 7;

	g_theProgressWindow->StartCountingTo( 70 );

	SPLASH_STRING("Creating Info Bar...");
	InfoBar::Initialize();

	g_theProgressWindow->StartCountingTo( 80 );

	SPLASH_STRING("Creating Control Panel Window...");
	errcode = controlpanelwindow_Initialize();

	g_theProgressWindow->StartCountingTo( 90 );

	AUI_ERRCODE auiErr = g_c3ui->AddWindow( g_background );
	Assert(auiErr == AUI_ERRCODE_OK);
	if ( auiErr != AUI_ERRCODE_OK ) return 11;

	g_theProgressWindow->StartCountingTo( 100 );

	auiErr = g_c3ui->AddWindow( g_statusWindow );
	Assert(auiErr == AUI_ERRCODE_OK);
	if ( auiErr != AUI_ERRCODE_OK ) return 11;

	g_theProgressWindow->StartCountingTo( 110 );

	radarwindow_Display();

	g_theProgressWindow->StartCountingTo( 120 );

	errcode = AncientWindows_Initialize();

	g_modalWindow = 0;

	g_theProgressWindow->StartCountingTo( 130 );

	AttractWindow::Initialize();

	ProgressWindow::EndProgress( g_theProgressWindow );

	return 0;
}

sint32 CivApp::InitializeGame(CivArchive *archive)
{
	ProgressWindow::BeginProgress(
		g_theProgressWindow,
		"InitProgressWindow",
		770 );

	g_theProgressWindow->StartCountingTo
	    (10, g_theStringDB->GetNameStr("LOADING"));

	init_keymap();

	g_theProgressWindow->StartCountingTo( 20 );

	SPLASH_STRING("Initializing Sprite Engine...");

	sprite_Initialize();

	g_theProgressWindow->StartCountingTo( 540 );

	if (m_dbLoaded && g_theProfileDB->IsScenario())
	{
		CleanupAppDB();
		InitializeAppDB();

		// The cached patterns of the allocated windows have to be unloaded to
		// be able to reinitialise the image maps safely.
		// InitializeGameUI will take care of this by closing most windows, but
		// the progress window stays open. It has to be handled manually to
		// prevent possible corruption of its background and border patterns.
		g_theProgressWindow->PatternInfoSave();

		InitializeImageMaps();
		InitializeSoundPF();

		// Restore the progress window background
		g_theProgressWindow->PatternInfoRestore();

		InitializeGameUI();
		greatlibrary_Cleanup();
		InitializeGreatLibrary();
		GreatLibrary::Initialize_Great_Library_Data();
	}
	else
	{
		InitializeGameUI();
	}

	g_theProgressWindow->StartCountingTo( 560 );

	ChatBox::Initialize();

	g_theProgressWindow->StartCountingTo( 570 );

	GrabItem::Init();

	g_theProgressWindow->StartCountingTo( 580 );

	if (m_dbLoaded && g_theProfileDB->IsScenario()) {
		if(g_controlPanel)
			g_controlPanel->CreateTileImpBanks();
	}

	g_theProgressWindow->StartCountingTo( 590 );

	gameEventManager_Initialize();

	// Prevent the event handler corrupting the (diplomacy) data in the
	// middle of a file restore operation.
	g_gevManager->Pause();

	events_Initialize();

	g_theProgressWindow->StartCountingTo( 600 );

	g_fog_toggle = FALSE;
	g_god = FALSE;

	bool initialized = false;
	try
	{
		initialized = gameinit_Initialize(-1, -1, archive) != FALSE;
	}
	catch (const CivArchive::LoadError &)
	{
		// The caller still owns the archive and its first error message.
	}
	if (!initialized)
	{
		g_gevManager->Resume();
		ProgressWindow::EndProgress(g_theProgressWindow);
		return FALSE;
	}

	if (archive)
	{
		// Saves written before save format 67 did not store a usable
		// single-player ending age: it was taken from the never-initialised
		// network setup object, so it carries garbage (measured 0). Format 67
		// is the first that stores the real value, so treat older saves as
		// unset and use the last age.
		if (!g_network.IsActive() && !g_network.IsNetworkLaunch() && g_theGameSettings)
		{
			sint32 const maxAge = g_theAgeDB->NumRecords() - 1;

			sint32 const endingAge = g_theGameSettings->GetEndingAge();
			if (endingAge < 0 || endingAge > maxAge || g_saveFileVersion < 67)
			{
				g_theGameSettings->SetEndingAge(maxAge);
			}
		}

		// The can-research list is stored in a save, but it is derived data.
		// Recompute it so that a save written by an older build, or under
		// different rules, cannot leave a player with nothing left to research.
		for (sint32 i = 0; i < k_MAX_PLAYERS; i++)
		{
			if (g_player[i] && g_player[i]->m_advances)
			{
				g_player[i]->m_advances->ResetCanResearch(-1);
			}
		}
	}

	g_theProgressWindow->StartCountingTo( 610 );

	if(g_isScenario && archive &&
	   (g_startInfoType != STARTINFOTYPE_NONE ||
		g_saveFileVersion < gamefile_CurrentVersion())) {

		for(sint32 i = 0; i < k_MAX_PLAYERS; i++) {
			if(g_player[i]) {
				g_player[i]->m_messages->Clear();
			}
		}

		delete g_theMessagePool;
		g_theMessagePool = new MessagePool();

		SlicEngine::Reload(g_slic_filename);

		if(g_scenarioUsePlayerNumber > 0 && g_player[g_scenarioUsePlayerNumber] &&
		   g_player[g_scenarioUsePlayerNumber]->m_civilisation &&
		   g_theCivilisationDB && g_theProfileDB) {
			Player *        p       = g_player[g_scenarioUsePlayerNumber];
			StringId        id      =
			    (p->m_civilisation->GetDBRec())->GetLeaderNameMale();
			const MBCHAR *name = g_theStringDB->GetNameStr(id);
			if(name) {
				p->m_civilisation->AccessData()->SetLeaderName(name);
				g_theProfileDB->SetLeaderName(name);
			}
		}
	}

	g_theProgressWindow->StartCountingTo( 620 );

	if(g_isScenario && !g_oldRandSeed) {

		g_rand->Initialize(static_cast<sint32>(time(0)));
	}

	g_theProgressWindow->StartCountingTo( 630 );

	if (g_isScenario)
	{
		for (size_t p = 0; p < k_MAX_PLAYERS; ++p)
		{
			if (g_player[p])
			{
				g_player[p]->m_civilisation->ResetCiv
					(g_player[p]->m_civilisation->GetCivilisation(),
					 g_player[p]->m_civilisation->GetGender()
					);
			}
		}
	}

	g_theProgressWindow->StartCountingTo( 640 );

#ifdef _DEBUG
	g_gevManager->Dump();
#endif

	g_theProgressWindow->StartCountingTo( 650 );

	GraphicsOptions::Initialize();

	SPLASH_STRING("Initializing Tile Engine...");
	tile_Initialize(archive != NULL);

	g_theProgressWindow->StartCountingTo( 660 );

	if (g_isScenario) {
		g_tiledMap->PostProcessMap();
	}

	if (!archive)
	{
		gameinit_PlaceStartPortals();
	}

	g_theProgressWindow->StartCountingTo( 670 );

	radar_Initialize();

	g_theProgressWindow->StartCountingTo( 680 );

	Splash::Cleanup();

	g_theProgressWindow->StartCountingTo( 690 );

	// Older autosaves can precede completion events queued at the end of the build phase.
	if (archive && !g_network.IsClient())
	{
		for (sint32 player = 0; player < k_MAX_PLAYERS; ++player)
		{
			if (!g_player[player])
				continue;
			DynamicArray<TerrainImprovement> *improvements = g_player[player]->GetAllTileimpsList();
			for (sint32 i = 0; i < improvements->Num(); ++i)
			{
				TerrainImprovement improvement = improvements->Access(i);
				if (improvement.IsValid() && improvement.GetData()->IsBuilding() &&
				    improvement.GetData()->GetCompletion() <= 0)
					g_gevManager->AddEvent(GEV_INSERT_Tail, GEV_ImprovementComplete,
					                       GEA_Improvement, improvement, GEA_End);
			}
		}
	}

	m_gameLoaded = TRUE;
	g_gevManager->Resume();
	g_gevManager->Process();

	g_theProgressWindow->StartCountingTo( 700 );

	g_director->CatchUp();

	g_theProgressWindow->StartCountingTo( 710 );

	if(!g_network.IsActive() && !g_network.IsNetworkLaunch())
	{
		if ((archive == NULL) ||										// launch button
			((g_startInfoType != STARTINFOTYPE_NONE) && g_isScenario)	// scenario start
		   )
		{
			g_gevManager->AddEvent(GEV_INSERT_Tail,
				GEV_BeginTurn,
				GEA_Player, g_selected_item->GetCurPlayer(),
				GEA_Int, g_player[g_selected_item->GetCurPlayer()]->m_current_round,
				GEA_End);
		}
		else if (!g_turn->IsHotSeat() && !g_turn->IsEmail() && g_selected_item)
		{
			// Recover single-player saves captured mid-AI-turn by advancing past robot turns.
			PLAYER_INDEX curPlayer = g_selected_item->GetCurPlayer();
			if (curPlayer >= 0 && curPlayer < k_MAX_PLAYERS &&
				g_player[curPlayer] && g_player[curPlayer]->IsRobot())
			{
				PLAYER_INDEX humanPlayer = -1;
				for (PLAYER_INDEX p = 0; p < k_MAX_PLAYERS; ++p)
				{
					if (g_player[p] && g_player[p]->IsHuman() && !g_player[p]->IsDead())
					{
						humanPlayer = p;
						break;
					}
				}
				if (humanPlayer >= 0)
				{
					// Resume the normal turn chain where the save left off,
					// instead of driving TurnCount::EndThisTurnBeginNewTurn()
					// by hand: that bypasses Player::BeginTurn/EndTurn's own
					// round bookkeeping and instead advances TurnCount's own
					// m_round, which is never restored from a save (always 0
					// on load, see TurnCnt.cpp's deserializer comment) and
					// then gets written back into the human's m_current_round
					// via the GEV_BeginTurn handler, resetting the turn
					// counter. Queuing GEV_BeginTurn for the robot already in
					// progress and letting the usual AI/end-turn machinery
					// run (ai/ctpai.cpp's post-turn handler auto-requests
					// EndTurn for every player except NewTurnCount's stop
					// player) walks forward through the remaining robots
					// exactly as ordinary play would, and NewTurnCount::
					// StartNextPlayer() sets the visible player and copies
					// vision itself once it reaches the stop player.
					NewTurnCount::SetStopPlayer(humanPlayer);
					g_gevManager->AddEvent(GEV_INSERT_Tail,
						GEV_BeginTurn,
						GEA_Player, curPlayer,
						GEA_Int, g_player[curPlayer]->m_current_round,
						GEA_End);
					g_gevManager->Process();
					if (g_selected_item->GetCurPlayer() == humanPlayer)
					{
						if (g_player[humanPlayer]->m_all_units->Num() > 0)
							g_selected_item->SetSelectUnit(g_player[humanPlayer]->m_all_units->Access(0));
						else if (g_player[humanPlayer]->m_all_cities->Num() > 0)
							g_selected_item->SetSelectCity(g_player[humanPlayer]->m_all_cities->Access(0));
						g_selected_item->Refresh();
					}
				}
			}
		}
	}

	g_theProgressWindow->StartCountingTo( 720 );

	if(!g_network.IsActive()) {
		if (NULL == archive ||
			(g_saveFileVersion >= 42 &&
			(g_isScenario && g_startInfoType != STARTINFOTYPE_NOLOCS)))
		{
			if (g_director)
				g_director->AddCopyVision();
		}
	}

	g_theProgressWindow->StartCountingTo( 730 );

	Director::ReloadAllSprites();

	g_theProgressWindow->StartCountingTo( 740 );

	if(g_turn->IsEmail() && archive) {
		g_selected_item->KeyboardSelectFirstUnit();
		if(g_selected_item->GetState() != SELECT_TYPE_LOCAL_ARMY &&
		   (g_player[g_selected_item->GetVisiblePlayer()]->m_all_cities->Num() > 0)) {
			g_selected_item->SetSelectCity(g_player[g_selected_item->GetVisiblePlayer()]->m_all_cities->Access(0));
			g_director->AddCenterMap(g_player[g_selected_item->GetVisiblePlayer()]->m_all_cities->Access(0).RetPos());
		}
		g_director->AddCenterMap(g_selected_item->GetCurSelectPos());

		g_slicEngine->CheckPendingResearch();
	}

	g_theProgressWindow->StartCountingTo( 750 );

	if (!g_turn->IsHotSeat())
	{
		MainControlPanel::UpdateCityList();
	}

	g_scenarioUsePlayerNumber = 0;

	g_theProgressWindow->StartCountingTo( 760 );

	if (g_turn->IsHotSeat())
	{
		// Let the first or resuming player reveal the interface with Ready.
		if (!archive)
		{
			radarwindow_Hide();
		}
		g_turn->SendNextPlayerMessage();
	}
	else if (g_selected_item)
	{
		if (!archive)
		{
			const sint32 visible = g_selected_item->GetVisiblePlayer();
			Player *player = visible >= 0 && visible < k_MAX_PLAYERS ? g_player[visible] : NULL;
			if (player && !g_network.IsActive())
			{
				if (player->m_all_units->Num() > 0)
					g_selected_item->SetSelectUnit(player->m_all_units->Access(0));
				else if (player->m_all_cities->Num() > 0)
					g_selected_item->SetSelectCity(player->m_all_cities->Access(0));
			}
			g_selected_item->Refresh();
		}

		if (g_director && (archive || g_selected_item->GetState() != SELECT_TYPE_NONE))
			g_director->AddCenterMap(g_selected_item->GetCurSelectPos());
	}

	g_theProgressWindow->StartCountingTo( 770 );

	g_oldRandSeed = FALSE;

	if (!g_turn->IsHotSeat())
	{
		MainControlPanel::UpdatePlayer(g_selected_item->GetCurPlayer());
	}

	if (g_launchIntoCheatMode)
	{
		ScenarioEditor::Display();
	}

	if (    g_turn->IsEmail()
	     && g_player[g_selected_item->GetCurPlayer()]->IsTurnOver()
	){
		g_gevManager->AddEvent(GEV_INSERT_Tail,
		                       GEV_BeginTurn,
		                       GEA_Player, g_selected_item->GetCurPlayer(),
		                       GEA_Int,    g_player[g_selected_item->GetCurPlayer()]->GetCurRound() + 1,
		                       GEA_End);
	}

	if (!g_network.IsActive() && !g_network.IsNetworkLaunch())
	{
		// The turn state covers both a new local game and a restored save.
		const char *mode = g_turn->IsHotSeat() ? "hotseat" :
		                   g_turn->IsEmail()   ? "email" : "single";
		gslog_Diagnostic(mode);
	}

	ProgressWindow::EndProgress( g_theProgressWindow );

	return 0;
}

sint32 InitializeSpriteEditorUI(void)
{
	SelectColorSet();

	spnewgamescreen_Cleanup();
	spnewgametribescreen_Cleanup();
	initialplayscreen_Cleanup();
	scenarioscreen_Cleanup();

	ProgressWindow::BeginProgress(
		g_theProgressWindow,
		"InitProgressWindow",
		120 );

	g_theProgressWindow->StartCountingTo(10, g_theStringDB->GetNameStr("LOADING"));

	SPLASH_STRING("Creating Main Windows...");
#if defined(_DEBUG)
	g_splash_old = Os::GetTicks();
#endif

	g_theProgressWindow->StartCountingTo( 20 );

	SPLASH_STRING("Creating Status Window...");
	sint32          errcode;

	errcode = c3windows_MakeStatusWindow(TRUE);
	Assert(errcode == 0);
	if (errcode != 0) return 7;

	g_theProgressWindow->StartCountingTo( 30 );

	SPLASH_STRING("Creating Game Window...");
	errcode = backgroundWin_Initialize(false);
	Assert(errcode == 0);
	if (errcode != 0) return 7;

	g_theProgressWindow->StartCountingTo( 40 );

	SPLASH_STRING("Creating Tile Help Window...");
	errcode = helptile_Initialize();
	Assert(errcode == 0);
	if (errcode != 0) return 7;

	g_theProgressWindow->StartCountingTo( 50 );
	SPLASH_STRING("Creating Debug Window...");
	errcode = c3windows_MakeDebugWindow(TRUE);

	g_theProgressWindow->StartCountingTo( 60 );

	{
		MBCHAR ldlfile[_MAX_PATH];
		if (g_civPaths->FindFile(C3DIR_LAYOUT, "ctp2.ldl", ldlfile))
			aui_Ldl::Reload(ldlfile);
	}

	AncientWindows_PreInitialize();

	g_theProgressWindow->StartCountingTo( 70 );

	SPLASH_STRING("Creating Control Panel Window...");

	errcode = controlpanelwindow_Initialize();

	g_theProgressWindow->StartCountingTo( 80 );

	SPLASH_STRING("Creating Radar Window...");
	errcode = radarwindow_Initialize();
	Assert(errcode == 0);
	if (errcode != 0) return 7;

	g_theProgressWindow->StartCountingTo( 90 );

	AUI_ERRCODE	auiErr = g_c3ui->AddWindow(g_background);
	Assert(auiErr == AUI_ERRCODE_OK);
	if ( auiErr != AUI_ERRCODE_OK ) return 11;

	SPLASH_STRING("Creating Info Bar...");
	InfoBar::Initialize();

	g_theProgressWindow->StartCountingTo( 100 );

	g_modalWindow = 0;
	AttractWindow::Initialize();

	g_theProgressWindow->StartCountingTo( 110 );

	HideControlPanel();
	g_statusWindow->Hide();
	radarwindow_Hide();

	g_theProgressWindow->StartCountingTo( 120 );

	errcode = SpriteEditWindow_Initialize();
	auiErr = g_c3ui->AddWindow( g_spriteEditWindow );
	Assert(auiErr == AUI_ERRCODE_OK);
	if ( auiErr != AUI_ERRCODE_OK ) return 11;

	ProgressWindow::EndProgress( g_theProgressWindow );

	return 0;
}

sint32 CivApp::InitializeSpriteEditor(CivArchive *archive)
{
	ProgressWindow::BeginProgress(
		g_theProgressWindow,
		"InitProgressWindow",
		860 );

	g_theProgressWindow->StartCountingTo(10, g_theStringDB->GetNameStr("LOADING"));

	g_fog_toggle = TRUE;

	init_keymap();

	g_theProgressWindow->StartCountingTo( 20 );

	SPLASH_STRING("Initializing Sprite Engine...");

	sprite_Initialize();

	g_theProgressWindow->StartCountingTo( 140 );

	InitializeSpriteEditorUI();

	g_theProgressWindow->StartCountingTo( 150 );

	ChatBox::Initialize();

	g_theProgressWindow->StartCountingTo( 160 );

	GrabItem::Init();

	g_theProgressWindow->StartCountingTo( 680 );

	if (m_dbLoaded && g_theProfileDB->IsScenario())
	{
		CleanupAppDB();
		InitializeAppDB();
	}

	g_theProgressWindow->StartCountingTo( 690 );

	gameEventManager_Initialize();

	g_theProgressWindow->StartCountingTo( 700 );

	events_Initialize();

	g_theProgressWindow->StartCountingTo( 710 );

	if (!spriteEditor_Initialize(20,15))
		return FALSE;

	g_theProgressWindow->StartCountingTo( 720 );

	if (archive
	     && (g_startInfoType != STARTINFOTYPE_NONE ||
	         g_saveFileVersion < gamefile_CurrentVersion()
	        )
	   )
	{
		SlicEngine::Reload(g_slic_filename);
	}
	g_slicEngine->RunTrigger(TRIGGER_LIST_GAME_LOADED, ST_END);

	g_theProgressWindow->StartCountingTo( 730 );

#ifdef _DEBUG
	g_gevManager->Dump();
#endif

	g_theProgressWindow->StartCountingTo( 740 );

	SPLASH_STRING("Initializing AI...");
	roboinit_Initalize(archive);
	CtpAi::Initialize();

	g_theProgressWindow->StartCountingTo( 750 );

	SPLASH_STRING("Initializing Tile Engine...");
	tile_Initialize(archive != NULL);

	g_theProgressWindow->StartCountingTo( 760 );

	radar_Initialize();

	g_theProgressWindow->StartCountingTo( 770 );

	Splash::Cleanup();

	g_theProgressWindow->StartCountingTo( 780 );

	m_gameLoaded = TRUE;

	g_director->CatchUp();

	g_theProgressWindow->StartCountingTo( 790 );

	g_turn->BeginNewTurn(FALSE);

	if(!g_network.IsActive()) {
		if (NULL == archive ||
			(g_saveFileVersion >= 42 &&
			(g_isScenario && g_startInfoType != STARTINFOTYPE_NOLOCS))) {

			if(g_scenarioUsePlayerNumber == 0 && !g_turn->IsHotSeat() &&
				!g_turn->IsEmail()) {
				g_selected_item->SetPlayerOnScreen(1);
			}
			if (g_director)
				g_director->AddCopyVision();
		}
	}

	g_theProgressWindow->StartCountingTo( 800 );

	if(g_turn->IsEmail() && archive) {
		g_selected_item->KeyboardSelectFirstUnit();
		if(g_selected_item->GetState() != SELECT_TYPE_LOCAL_ARMY &&
		   (g_player[g_selected_item->GetVisiblePlayer()]->m_all_cities->Num() > 0)) {
			g_selected_item->SetSelectCity(g_player[g_selected_item->GetVisiblePlayer()]->m_all_cities->Access(0));
			g_director->AddCenterMap(g_player[g_selected_item->GetVisiblePlayer()]->m_all_cities->Access(0).RetPos());
		}
		g_director->AddCenterMap(g_selected_item->GetCurSelectPos());

		g_slicEngine->CheckPendingResearch();
	}

	g_theProgressWindow->StartCountingTo( 810 );

	g_scenarioUsePlayerNumber = 0;

	if(g_selected_item) {
		g_selected_item->Refresh();
		if(g_director)
			g_director->AddCenterMap(g_selected_item->GetCurSelectPos());
	}

	g_oldRandSeed = FALSE;


	if (g_launchIntoCheatMode) {
		ScenarioEditor::Display();
	}

	ProgressWindow::EndProgress( g_theProgressWindow );

	return 0;
}

void CivApp::CleanupGameUI(void)
{
	AttractWindow::Cleanup();
	GrabItem::Cleanup();
	greatlibrary_Cleanup();
	spnewgamescreen_Cleanup();
	spnewgametribescreen_Cleanup();
	musicscreen_Cleanup();
	initialplayscreen_Cleanup();
	scenarioscreen_Cleanup();
	optionsscreen_Cleanup();
	optionwarningscreen_Cleanup();
	graphicsscreen_Cleanup();
	gameplayoptions_Cleanup();
	soundscreen_Cleanup();
	AncientWindows_Cleanup();
	controlpanelwindow_Cleanup();

	c3windows_MakeDebugWindow(FALSE);

	messagewin_PurgeMessages();

	helptile_Cleanup();
	backgroundWin_Cleanup();
	radarwindow_Cleanup();
	c3windows_MakeStatusWindow(FALSE);

	InfoBar::Cleanup();
	InfoWindow::Cleanup();
	ReplayWindow::Cleanup();
	GraphWindow::Cleanup();
	ScienceVictoryDialog::Cleanup();

	sci_advancescreen_Cleanup();
	infowin_Cleanup();
	infowin_Cleanup_Controls();
	ScienceManagementDialog::Cleanup();

	NationalManagementDialog::Cleanup();
	tutorialwin_Cleanup();

	workwin_Cleanup();

	ScenarioEditor::Cleanup();
	CityWindow::Cleanup();
	DiplomacyWindow::Cleanup();
	ArmyManagerWindow::Cleanup();
	TradeManager::Cleanup();
	IntelligenceWindow::Cleanup();
	UnitManager::Cleanup();
	EditQueue::Cleanup();
	ProfileEdit::Cleanup();

	DipWizard::Cleanup();
	DomesticManagementDialog::Cleanup();
	initialplayscreen_Cleanup();

	DiplomacyDetails::Cleanup();
}

void CivApp::CleanupGame(bool keepScenInfo)
{
	gameinit_CleanupMessages();
	uint32 target_milliseconds = 100000;
	uint32 used_milliseconds;
	if (m_gameLoaded) ProcessUI(target_milliseconds, used_milliseconds);

	g_network.Cleanup();

	radarwindow_Cleanup();

	GraphicsOptions::Cleanup();

	tile_Cleanup();

	ChatBox::Cleanup();

	CleanupGameUI();

	if (m_gameLoaded) ProcessUI(target_milliseconds, used_milliseconds);

	gameinit_Cleanup();

	events_Cleanup();

	gameEventManager_Cleanup();

	sprite_Cleanup();

	if (g_soundManager)
		g_soundManager->DumpAllSounds();

	if(!keepScenInfo) {

		g_theProfileDB->SetIsScenario(FALSE);
		g_civPaths->ClearCurScenarioPath();
		g_civPaths->ClearCurScenarioPackPath();
		memset(g_scenarioName, '\0', k_SCENARIO_NAME_MAX);
		CleanupAppDB();
		g_c3ui->BlackScreen(); // Clears primary
		g_c3ui->ClearSecondary();
		InitializeAppDB();
	}
	else
	{
		g_c3ui->BlackScreen(); // Clears primary
		g_c3ui->ClearSecondary();
	}

#if defined(_DEBUG) && defined(_MEMORYLOGGING) && defined(_DEBUG_MEMORY)
	DebugMemory_LeaksShow(8675209);
#endif

	m_gameLoaded            = false;
	m_loadedGameFolder = SavePath();

	g_launchIntoCheatMode   = FALSE;
	g_god                   = FALSE;
	g_isCheatModeOn         = FALSE;
}

void CivApp::StartMessageSystem()
{
	if (!m_dbLoaded)
	{
		InitializeAppDB();
	}

	delete g_theMessagePool;
	g_theMessagePool = new MessagePool();
	SlicEngine::Reload(g_slic_filename);
}

void CivApp::BeginKeyboardScrolling(sint32 key)
{
	m_keyboardScrollingKey  = key;
	m_isKeyboardScrolling   = true;
}

void CivApp::StopKeyboardScrolling(sint32 key)
{
	m_keyboardScrollingKey  = 0;
	m_isKeyboardScrolling   = false;
}

void CivApp::ProcessGraphicsCallback(void)
{
	static bool s_inCallback = false;

	if (s_inCallback)   return;

	if (!g_tiledMap)    return;
	if (!g_background)  return;
	if (!g_director)    return;
	if (!g_background)  return;
	if (!g_c3ui)        return;

	s_inCallback = true;

	g_tiledMap->CheckMapScale();
	g_tiledMap->RestoreMixFromMap(g_tiledMap->GetMixSurface());
	g_background->Draw();
	g_c3ui->Process();

	if (!g_network.IsActive() || g_network.ReadyToStart())
	{
		g_director->Process();
	}

	s_inCallback = false;
}

sint32 CivApp::ProcessUI(const uint32 target_milliseconds, uint32 &used_milliseconds)
{
	uint32          start_time_ms   = Os::GetTicks();
	uint32          curTicks        = Os::GetTicks();
//	static uint32	lastTicks       = curTicks;

	if (g_c3ui->TheMouse()) {
		if (g_c3ui->TheMouse()->IsSuspended() && IsInBackground())
		{
			used_milliseconds = Os::GetTicks() - start_time_ms;

			return 0;
		}

		bool netGameLoading = (g_network.IsNetworkLaunch() || g_network.IsActive())
			                  && !g_network.ReadyToStart();

		if (m_gameLoaded && !g_modalWindow) {
			if (!netGameLoading && ui_CheckForScroll()) {
				do {

					g_tiledMap->CopyMixDirtyRects(g_background->GetDirtyList());

					g_c3ui->Process();

					uint32 target_milliseconds=30;
					uint32 used_milliseconds;

					ProcessNet(target_milliseconds, used_milliseconds);
				} while (ui_CheckForScroll());

				g_tiledMap->RetargetTileSurface(NULL);
				g_tiledMap->Refresh();
				g_tiledMap->InvalidateMap();
				g_tiledMap->ValidateMix();
			}
			else
			{
				if(g_tiledMap) {
					g_tiledMap->CheckMapScale();
					g_tiledMap->RestoreMixFromMap(g_tiledMap->GetMixSurface());
				}
				if(g_background)
					g_background->Draw();

			}

//			lastTicks = curTicks;
		}
	}

	if (m_appLoaded) {
		g_c3ui->Process();
	}

	if (m_gameLoaded && !g_modalWindow && g_tiledMap) {

		if (g_director)
			g_director->Process();
	}

	return 0;
}

sint32 CivApp::ProcessAI()
{
	if((g_network.IsActive() || g_network.IsNetworkLaunch()) &&
		!g_network.ReadyToStart())
		return 0;

	if(victorywin_IsOnScreen())
		return 0;

	if (g_c3ui->TheMouse()) {
		if( g_c3ui->TheMouse()->IsSuspended()
		&& IsInBackground()
		){
			return 0;
		}
	}
	return 1;
}

sint32 CivApp::ProcessRobot(const uint32 target_milliseconds, uint32 &used_milliseconds)
{
	if((g_network.IsActive() || g_network.IsNetworkLaunch()) &&
		!g_network.ReadyToStart())
		return 0;

	if(victorywin_IsOnScreen())
		return 0;

	uint32 const    start_time_ms = Os::GetTicks();

	if (g_c3ui->TheMouse())
	{
		if (g_c3ui->TheMouse()->IsSuspended() && IsInBackground())
		{
			// Probably there was something here.
		}
	}

	used_milliseconds = Os::GetTicks() - start_time_ms;
	return 0;
}

sint32 CivApp::ProcessNet(const uint32 target_milliseconds, uint32 &used_milliseconds)
{
	uint32 const        start_time = Os::GetTicks();

	if (m_gameLoaded)
	{
		g_network.Process();
	}

	used_milliseconds   = Os::GetTicks() - start_time;
	return 0;
}

sint32 CivApp::ProcessSLIC(void)
{
	if (!g_slicEngine)
		return 0;

	g_slicEngine->ProcessUITriggers();

	static time_t   lastRanSlicTimers   = 0;
	time_t          now                 = time(0);
	if (now > lastRanSlicTimers + g_slicEngine->GetTimerGranularity())
	{
		g_slicEngine->RunTimerTriggers();
		/// @todo Check lastRanSlicTimers = now;
	}

	if (g_slicEngine->WaitingForLoad())
	{
		main_RestoreGame(g_slicEngine->GetLoadName());
	}

	return 0;
}

sint32 CivApp::ProcessProfile(void)
{
    uint32 target_milliseconds = (g_no_timeslice) ? 10000000 : 30;
	uint32 used_milliseconds;

	ProcessNet(target_milliseconds, used_milliseconds);

	ProcessUI(target_milliseconds, used_milliseconds);


	ProcessSLIC();

	ProcessRobot(target_milliseconds, used_milliseconds);

	if (g_soundManager)
		g_soundManager->Process(target_milliseconds, used_milliseconds);

	return 0;
}

bool CivApp::IsInBackground(void) const
{
	// The network shell services its connection through the UI idle loop.
	if (!m_gameLoaded && g_netshell && g_netfunc && g_netfunc->Connected())
		return false;

	return m_inBackground && !g_theProfileDB->IsRunInBackground() && !g_runInBackground;
}

sint32 CivApp::Process(void)
{
#ifdef _DEBUG
	if(g_tempLeakCheck) {
#if defined(WIN32)	
		_CrtMemState new_state;
		_CrtMemCheckpoint(&new_state);

		g_allocatedAtStart = new_state.lSizes[1];
#endif // WIN32
	}
#endif // _DEBUG

	if(g_netConsole)
	{
		static uint32 last_tick = 0;

		if (Os::GetTicks() > last_tick + 250)
		{
			g_netConsole->Idle();
			last_tick = Os::GetTicks();
		}
	}

	if (IsInBackground())
	{
		Os::Sleep(50);
		return 0;
	}

	if (g_use_profile_process)
	{
		ProcessProfile();
		return 0;
	}

	uint32 target_milliseconds = (g_no_timeslice) ? 10000000 : 30;
	uint32 used_milliseconds;

	ProcessNet(target_milliseconds, used_milliseconds);

	ProcessUI(target_milliseconds, used_milliseconds);

	autotest_Process(m_gameLoaded);

	if(g_attractWindow)
		g_attractWindow->AppIdle();

	ProcessSLIC();

	ProcessRobot(target_milliseconds, used_milliseconds);

	if (g_soundManager)
		g_soundManager->Process(target_milliseconds, used_milliseconds);

	if(g_gevManager)
		g_gevManager->Process();

	if (m_gameLoaded && g_savedGameRequest && g_selected_item)
	{
		Player *    p = g_player[g_selected_item->GetCurPlayer()];
		if(p && !p->IsRobot()
		|| g_selected_item->GetVisiblePlayer() == g_selected_item->GetCurPlayer())
		{
			if (g_director)
				g_director->CatchUp();

			if (g_launchIntoCheatMode)
				g_theGameSettings->SetKeepScore(TRUE);

			GameFile::SaveGame(g_savedGameRequest->pathName, g_savedGameRequest);

			if (g_launchIntoCheatMode)
				g_theGameSettings->SetKeepScore(FALSE);

			allocated::clear(g_savedGameRequest);
		}
	}

	return 0;
}

void CivApp::FormatGameIdentity(MBCHAR *text, size_t size, char separator) const
{
	// NetRand supplies the host's starting seed after a client starts up.
	// Read it here, without advancing the generator or caching a local seed.
	char game[9] = "?";
	if (g_rand)
		snprintf(game, sizeof(game), "%08lX", static_cast<unsigned long>(static_cast<uint32>(g_rand->GetSeed())));

	const char *source = g_rand ? m_sourceSaveId : "?";
	if (separator)
		snprintf(text, size, "%s%c%s", game, separator, source);
	else
		snprintf(text, size, "game=%s from=%s", game, source);
}

sint32 CivApp::StartGame(void)
{
	// A returning LAN client receives the world, not the host's save file.
	strcpy(m_sourceSaveId, g_network.IsJoiningSavedGame() ? "host" : "new");
	return InitializeGame(NULL);
}

sint32 CivApp::StartSavedGame(CivArchive &archive, const MBCHAR *sourceSaveId)
{
	// Saving again does not change the file this session started from.
	snprintf(m_sourceSaveId, sizeof(m_sourceSaveId), "%s", sourceSaveId);
	return InitializeGame(&archive);
}

sint32 CivApp::StartSpriteEditor(void)
{
	return InitializeSpriteEditor(NULL);
}

sint32 CivApp::EndGame(void)
{
	if (m_gameLoaded) {
		CleanupGame(false);
		StartMessageSystem();
	}

	AUI_ERRCODE errcode = initialplayscreen_Initialize();
	Assert(errcode == AUI_ERRCODE_OK);

	return initialplayscreen_displayMyWindow();
}

void CivApp::CancelGameLoad()
{
	// The map was not installed. Do not process UI actions against a
	// partially read world, or resume a scenario with incomplete state.
	g_isScenario = FALSE;
	g_startInfoType = STARTINFOTYPE_NONE;
	CleanupGame(false);
	StartMessageSystem();
	EndGame();
}

sint32 CivApp::LoadSavedGame(const SavePath &name)
{
	// Check identity before changing the current game. A localized title,
	// an adjacent scenario.txt or an installation path is not a mod key.
	SaveInfo info;
	info.pathName = name;
	CivArchive archive;
	sint32 version;
	if (!GameFile::PrepareRestore(info, archive, version))
	{
		if (!m_gameLoaded && !g_network.IsActive() && !g_network.IsNetworkLaunch())
			initialplayscreen_displayMyWindow();
		return 0;
	}
	ScenarioPack *pack = NULL;
	Scenario *entry = NULL;
	if (info.scenarioName && !g_civScenarios->FindScenario(info.scenarioName, &pack, &entry))
	{
		const std::string message = std::string(g_theStringDB->GetNameStr("str_ERR_CANT_LOCATE_SCEN"))
		                          + info.scenarioName;
		c3errors_Notify(g_theStringDB->GetNameStr("LOAD_ERROR"), message.c_str());
		if (!m_gameLoaded && !g_network.IsActive() && !g_network.IsNetworkLaunch())
			initialplayscreen_displayMyWindow();
		return 0;
	}
	if (!info.isScenario && !info.scenarioName && info.startInfoType != STARTINFOTYPE_NONE)
	{
		c3errors_ErrorDialogFromDB("LOAD_ERROR", "LOAD_NOT_A_SAVEGAME_FILE");
		return 0;
	}
	if (!name.Matches(info.stamp))
	{
		c3errors_ErrorDialogFromDB("LOAD_ERROR", "SAVE_FILE_CHANGED");
		return 0;
	}
	const bool changeData = entry || g_civPaths->GetCurScenarioPath();
	if (!info.isScenario)
	{
		g_civPaths->ClearCurScenarioPath();
		g_civPaths->ClearCurScenarioPackPath();
		g_theProfileDB->SetIsScenario(FALSE);
		if (entry)
		{
			g_civPaths->SetCurScenarioPath(entry->m_path);
			g_civPaths->SetCurScenarioPackPath(pack->m_path);
		}
	}

	ProgressWindow::BeginProgress(
		g_theProgressWindow,
		"InitProgressWindow",
		1300 );

	g_theProgressWindow->StartCountingTo( 10, g_theStringDB->GetNameStr("LOADING") );

	g_theProgressWindow->StartCountingTo( 20 );

	// Keep the live map's databases until it can no longer draw a frame.
	const bool wasLoaded = m_gameLoaded;
	if (wasLoaded) CleanupGame(true);
	if (wasLoaded || changeData)
	{
		g_theProgressWindow->StartCountingTo( 30 );
		CleanupAppDB();
		g_theProgressWindow->StartCountingTo( 550 );
		if (!InitializeAppDB())
		{
			ProgressWindow::EndProgress(g_theProgressWindow);
			return 0;
		}
		g_theProgressWindow->StartCountingTo( 560 );
		greatlibrary_Cleanup();
		GreatLibrary::Initialize_Great_Library_Data();
		g_theProgressWindow->StartCountingTo( 570 );
		if (wasLoaded) StartMessageSystem();
	}

	g_theProgressWindow->StartCountingTo( 1280 );

	if (!GameFile::RestoreGame(info, archive, version))
	{
		ProgressWindow::EndProgress(g_theProgressWindow);
		CancelGameLoad();
		return 0;
	}

	if (m_gameLoaded)
		m_loadedGameFolder = name.Parent();

	g_theProgressWindow->StartCountingTo( 1290 );

	g_tiledMap->ReloadGoodActors(); // reloads goods according to g_theProfileDB->IsGoodAnim()
	g_tiledMap->InvalidateMap();

	g_theProgressWindow->StartCountingTo( 1300 );

	if (!g_turn->IsHotSeat())
	{
		g_selected_item->NextUnmovedUnit(TRUE, TRUE, false);
	}

	ProgressWindow::EndProgress( g_theProgressWindow );

	return 0;
}

sint32 CivApp::LoadSavedGameMap(const SavePath &name)
{
	FILE * fin = name.Open();

	if (fin)
	{
		fclose(fin);
		GameMapFile::RestoreGameMap(name);
		g_tiledMap->InvalidateMap();
		g_selected_item->NextUnmovedUnit(TRUE, FALSE);
	}
	else
	{
		c3errors_ErrorDialog("Load save game map", "Could not open %s", name.DisplayName().c_str());
	}

	return 0;
}

sint32 CivApp::LoadScenarioGame(const SavePath &file)
{
	SaveInfo info;
	info.pathName = file;
	CivArchive archive;
	sint32 version;
	if (!GameFile::PrepareRestore(info, archive, version)) return 0;

	if (m_gameLoaded) {
		CleanupGame(true);
		StartMessageSystem();
	}

	if (!GameFile::RestoreGame(info, archive, version))
	{
		CancelGameLoad();
		return 0;
	}

	if (g_tiledMap)
		g_tiledMap->InvalidateMap();

	g_selected_item->NextUnmovedUnit(TRUE, FALSE);

	return 0;
}

sint32 CivApp::RestartGame(void)
{
	if (m_gameLoaded) {
		CleanupGame(true);
		StartMessageSystem();
	}

	return StartGame();
}

sint32 CivApp::RestartGameSameMap(void)
{
	Assert(g_rand);
	g_oldRandSeed = g_rand ? g_rand->GetSeed() : 0;

	if (m_gameLoaded)
	{
		CleanupGame(true);
		StartMessageSystem();
	}

	if (g_theProfileDB->IsScenario())
	{
		spnewgamescreen_scenarioExitCallback(NULL, AUI_BUTTON_ACTION_EXECUTE, 0, nullptr);
		return 0;
	}
	else
	{
		return StartGame();
	}
}

sint32 CivApp::QuitToSPShell(void)
{
	if (m_gameLoaded)
	{
		CleanupGame(false);
		StartMessageSystem();
	}

	// We've removed that so go to main menu instead
	// (Change by JJB)
	return initialplayscreen_displayMyWindow();
}

sint32 CivApp::QuitToLobby(void)
{
	if (m_gameLoaded) {
		CleanupGame(false);
		StartMessageSystem();
	}

	return NetShell::Enter( k_NS_FLAGS_RETURN );
}

void CivApp::QuitGame(void)
{
	if (m_gameLoaded)
		CleanupGame(true);

	CleanupApp();
}

void CivApp::AutoSave(sint32 player, bool isQuickSave)
{
	if ((g_network.IsActive() && !g_network.IsHost()) || g_network.IsNetworkLaunch())
		return;

	// These are storage slots. A change of interface language must not
	// change which quicksave we load or which autosaves we rotate.

	// A guest's checkpoint must not rotate the host's autosave.
	const int guest = !isQuickSave && g_network.IsActive() && player != g_network.GetPlayerIndex()
	                  ? player : -1;
	const std::string filename = SavePath::SlotName(
		isQuickSave ? SavePath::Slot::Quick : SavePath::Slot::Auto, guest);
	C3SAVEDIR       dir = (g_network.IsActive()) ? C3SAVEDIR_MP : C3SAVEDIR_GAME;

	MBCHAR			path[_MAX_PATH];
	if (!g_civPaths->GetSavePath(dir, path)) return;

	const SavePath folder = SavePath(path).PlayerFolder(g_theProfileDB->GetLeaderName(), true);
	if (folder.Empty())
	{
		c3errors_ErrorDialogFromDB("SAVE_ERROR", "SAVE_FAILED_TO_SAVE");
		return;
	}

	const SavePath fullpath = folder.Child(filename.c_str());
	const std::string backup = SavePath::SlotName(SavePath::Slot::Previous, guest);
	const SavePath previous = folder.Child(backup.c_str());
	g_isScenario = FALSE;
	SaveInfo info;
	GameFile::GetExtendedInfoFromProfile(&info);
	LoadSaveWindow::GetAutoSavePowerGraph(&info);
	GameFile().Save(fullpath, &info, isQuickSave ? NULL : &previous);
}

void CivApp::RestoreAutoSave(sint32 player)
{
	MBCHAR		filename[_MAX_PATH];
	sprintf(filename, "auto%d.sav", player);

	g_c3ui->AddAction(new LoadSaveGameAction(filename));
}


void CivApp::PostStartGameAction(void)
{
	g_c3ui->AddAction(new StartGameAction());
}

void CivApp::PostSpriteTestAction(void)
{
	g_c3ui->AddAction(new SpriteTestAction());
}

void CivApp::PostLoadSaveGameAction(const SavePath &name)
{
	g_c3ui->AddAction(new LoadSaveGameAction(name));
}

void CivApp::PostLoadQuickSaveAction(sint32 player)
{
	/// @todo Check g_network.IsHost? See AutoSave. Otherwise, the dir assignment
	///       becomes constant.
	if (g_network.IsActive())
	{
		return;
	}

	const C3SAVEDIR dir = C3SAVEDIR_GAME;
	MBCHAR			path[_MAX_PATH];
	if (!g_civPaths->GetSavePath(dir, path)) return;

	const SavePath folder = SavePath(path).PlayerFolder(g_theProfileDB->GetLeaderName(), false);
	if (folder.Empty()) return;
	const SavePath file = folder.Child(SavePath::SlotName(SavePath::Slot::Quick).c_str());
	if (FILE *f = file.Open())
	{
		fclose(f);
		PostLoadSaveGameAction(file);
	}
}

#if 0   // never used
void CivApp::PostLoadSaveGameMapAction(MBCHAR const * name)
{
	g_c3ui->AddAction(new LoadSaveGameMapAction(name));
}
#endif

void CivApp::PostRestartGameAction(void)
{
	g_c3ui->AddAction(new RestartGameAction());
}

void CivApp::PostRestartGameSameMapAction(void)
{
	Player * p = g_player[g_selected_item->GetVisiblePlayer()];

	if (p && g_theProfileDB)
	{
		g_theProfileDB->SetLeaderName(p->GetLeaderName());
		g_theProfileDB->SetCivIndex(p->GetCivilisation()->GetCivilisation());
	}

	g_c3ui->AddAction(new RestartGameSameMapAction());
}

void CivApp::PostQuitToSPShellAction(void)
{
	g_c3ui->AddAction(new QuitToSPShellAction());
}

void CivApp::PostQuitToLobbyAction(void)
{
	g_c3ui->AddAction(new QuitToLobbyAction());
}

void CivApp::PostEndGameAction(void)
{
	g_c3ui->AddAction(new EndGameAction());
}

void CivApp::PostLoadScenarioGameAction(const SavePath &filename)
{
	g_c3ui->AddAction(new LoadScenarioGameAction(filename));
}

void StartGameAction::Execute(aui_Control *control, uint32 action, uint32 data )
{
	g_civApp->StartGame();
}

void SpriteTestAction::Execute(aui_Control *control, uint32 action, uint32 data )
{
	g_civApp->StartSpriteEditor();
}

void LoadSaveGameAction::Execute(aui_Control *control, uint32 action, uint32 data )
{
	g_civApp->LoadSavedGame(m_filename);
}

#if 0   // never used
void LoadSaveGameMapAction::Execute(aui_Control *control, uint32 action, uint32 data )
{
	g_civApp->LoadSavedGameMap(m_filename);
}
#endif
void RestartGameAction::Execute(aui_Control *control, uint32 action, uint32 data )
{
	g_civApp->RestartGame();
}
void RestartGameSameMapAction::Execute(aui_Control *control, uint32 action, uint32 data )
{
	g_civApp->RestartGameSameMap();
}
void QuitToSPShellAction::Execute(aui_Control *control, uint32 action, uint32 data )
{
	g_civApp->QuitToSPShell();
}
void QuitToLobbyAction::Execute(aui_Control *control, uint32 action, uint32 data )
{
	g_civApp->QuitToLobby();
}
void EndGameAction::Execute(aui_Control *control, uint32 action, uint32 data)
{
	g_civApp->EndGame();
}
void LoadScenarioGameAction::Execute(aui_Control *control, uint32 action, uint32 data)
{
	g_civApp->LoadScenarioGame(m_filename);
}

void InitializeGreatLibrary()
{
	delete g_GreatLibPF;
	g_GreatLibPF = new ProjectFile();
	AddSearchDirectories(g_GreatLibPF, C3DIR_GL, "gl.zfs");
}

void InitializeSoundPF()
{
	delete g_SoundPF;
	g_SoundPF = new ProjectFile();
	AddSearchDirectories(g_SoundPF, C3DIR_SOUNDS, "sound.zfs");
}

void InitializeImageMaps()
{
	ProjectFile * imageMaps = new ProjectFile();

	if (g_c3ui->PixelFormat() == AUI_SURFACE_PIXELFORMAT_555)
	{
		AddSearchPacks(imageMaps, C3DIR_PATTERNS, "pat555.zfs");
		AddSearchPacks(imageMaps, C3DIR_PICTURES, "pic555.zfs");
	}
	else
	{
		AddSearchPacks(imageMaps, C3DIR_PATTERNS, "pat565.zfs");
		AddSearchPacks(imageMaps, C3DIR_PICTURES, "pic565.zfs");
	}

	// Images and patterns loaded from the packs point into their file mappings
	// (TargaImageFormat::LoadRIM), and the resource cache keeps them across
	// windows. So the old mappings must stay valid: keep the old packs when
	// nothing changed (no scenario packs), else keep them alive until exit.
	// Unmapping them crashed scenario loads in the progress window's border.
	if (g_ImageMapPF && g_ImageMapPF->SamePaths(*imageMaps))
	{
		delete imageMaps;
		return;
	}

	if (g_ImageMapPF)
	{
		s_RetiredImageMaps.push_back(g_ImageMapPF);
	}
	g_ImageMapPF = imageMaps;
}
