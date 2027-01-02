//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Game file handling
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
// _NO_GAME_WATCH
//
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - Repaired multiple memory leaks.
// - Readded Activision patch new magic number 66.
// - Fixed autosave directory name for scenarios to match normal directory.
// - Fixed the scenario savegame bug (but not for autosave, that still needs to be done)
// - Replaced old civilisation database by new one. (Aug 20th 2005 Martin Gühmann)
// - Made progress bar more fluently. (Aug 22nd 2005 Martin Gühmann)
// - Removed old sprite state databases. (Aug 29th 2005 Martin Gühmann)
// - Removed old difficulty database. (April 29th 2006 Martin Gühmann)
// - Removed old pollution database. (July 15th 2006 Martin Gühmann)
// - Removed old gobal warming database. (July 15th 2006 Martin Gühmann)
// - Removed old concept database. (31-Mar-2007 Martin Gühmann)
// - Removed old const database. (5-Aug-2007 Martin Gühmann)
// - Replaced CIV_INDEX by sint32. (2-Jan-2008 Martin Gühmann)
// - Make the Linux version loading and producing Windows compatible
//   savegames. (16-Jan-2019 Martin Gühmann)
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "gamefile.h"

#include "AchievementTracker.h"
#include "AdvanceRecord.h"
#include "Advances.h"
#include "AgeRecord.h"
#include "AgreementPool.h"         // g_theAgreementPool
#include <algorithm>
#include <memory>
#include <new>
#include "ArmyPool.h"
#include "BldQue.h"
#include "BuildingRecord.h"
#include "c3errors.h"
#include "c3files.h"
#include "Cell.h"
#include "citydata.h"
#include "civ3_main.h"
#include "civapp.h"
#include "civarchive.h"
#include "CivilisationPool.h"       // g_theCivilisationPool
#include "CivilisationRecord.h"
#include "CivPaths.h"               // g_civPaths
#include "civscenarios.h"
#include "ctpai.h"
#include "Diffcly.h"
#include "DiplomaticRequestPool.h"  // g_theDiplomaticRequestPool
#include "EventTracker.h"
#include "Exclusions.h"
#include "FeatTracker.h"
#include "gameinit.h"
#include "GameSettings.h"
#include "Gold.h"
#include "installation.h"
#include "installationpool.h"       // g_theInstallationPool
#include "MessagePool.h"            // g_theMessagePool
#include "netshell_game.h"
#include "pixelutils.h"
#include "player.h"                 // g_player
#include "pollution.h"
#include "profileDB.h"              // g_theProfileDB
#include "progresswindow.h"
#include "RandGen.h"                // g_rand
#include "RoboInit.h"
#include "Sci.h"
#include "SelItem.h"                // g_selected_item
#include "SlicEngine.h"
#include "soundmanager.h"           // g_soundManager
#include "StrDB.h"                  // g_theStringDB
#include "TaxRate.h"
#include "TerrainRecord.h"
#include "TerrImprovePool.h"        // g_theUnfinishedImprovementPool
#include "thronedb.h"               // g_theThroneDB
#include "TopTen.h"
#include "TradeBids.h"
#include "TradeOfferPool.h"
#include "TradePool.h"
#include "TurnCnt.h"                // g_turn
#include "UnitData.h"
#include "UnitPool.h"               // g_theUnitPool
#include "UVDB.h"
#include "WonderRecord.h"
#include "WonderTracker.h"
#include "World.h"                  // g_theWorld
#include "Wormhole.h"
#include <zlib.h>
#include <vector>

#ifndef WIN32
#include <sys/types.h>
#include <dirent.h>
#endif

extern  CivApp                      *g_civApp;
extern  OzoneDatabase               *g_theUVDB;
extern  Pollution                   *g_thePollution;
extern  TopTen                      *g_theTopTen;
extern  nf_GameSetup                g_gamesetup;
extern sint32                       g_is565Format;
extern sint32                       g_isGridOn;
extern ProgressWindow *             g_theProgressWindow;
extern PointerList<Player> *        g_deadPlayer;

// Separate the text contract from the binary layout revision. A different
// layout number would change the starting-position and city deserializers.
#if USE_FORMAT_67
#define k_GAME_MAGIC_VALUE		"CTPU467"
#else
#define k_GAME_MAGIC_VALUE		"CTPU466"
#endif

struct MagicValue
{
	const char *string;
	sint32 version;
};

// Legacy save headers do not record the language or the source code page.
#if USE_FORMAT_67
#define k_NUM_MAGIC_VALUES 2
#else
#define k_NUM_MAGIC_VALUES 1
#endif
static const MagicValue s_magicValue[k_NUM_MAGIC_VALUES] =
{
	{ "CTPU466", 66 }
#if USE_FORMAT_67
	, { "CTPU467", 67 }
#endif
};

sint32 gamefile_CurrentVersion()
{
	return s_magicValue[k_NUM_MAGIC_VALUES - 1].version;
}

sint32 g_saveFileVersion = -1;
sint32 g_startInfoType = STARTINFOTYPE_NONE;
sint32 g_isScenario = FALSE;
sint32 g_useScenarioCivs = 2;
sint32 g_showUnitLabels = FALSE;
sint32 g_startingPlayer = -1;

MBCHAR g_scenarioName[k_SCENARIO_NAME_MAX];

void GameFile::SaveGame(const SavePath &filename, SaveInfo *info)
{
	GameFile().Save(filename, info);
}

GameFile::GameFile(void)
{
}

namespace
{
	template<typename T>
	bool WriteField(FILE *file, const T &value)
	{
		return c3files_fwrite(&value, sizeof(value), 1, file) == 1;
	}

	bool WriteBody(FILE *file, CivArchive &archive)
	{
		if (archive.StreamLen() > UINT32_MAX) return false;
		const uint32 length = static_cast<uint32>(archive.StreamLen());
		uLongf bound = compressBound(length);
		if (bound < length) return false;
		std::unique_ptr<uint8[]> compressed(new (std::nothrow) uint8[bound]);
		if (!compressed || compress2(compressed.get(), &bound, archive.GetStream(),
		                             length, Z_DEFAULT_COMPRESSION) != Z_OK ||
		    bound > UINT32_MAX) return false;
		const uint32 size = static_cast<uint32>(bound);
		return WriteField(file, length) && WriteField(file, size) &&
		       c3files_fwrite(compressed.get(), 1, size, file) == size;
	}

	// A fixed-size field is text only up to the first zero. Reject a
	// malformed value before any consumer tries to interpret or display it.
	template<size_t N>
	bool ReadSaveText(FILE *file, MBCHAR (&text)[N])
	{
		if (c3files_fread(text, 1, N, file) != N) return false;
		const void *end = memchr(text, 0, N);
		return end && Utf8::Valid(text, static_cast<const MBCHAR *>(end) - text);
	}

	// Do not write uninitialised padding or an old, longer field's tail.
	template<size_t N>
	bool PrepareSaveText(MBCHAR (&text)[N])
	{
		MBCHAR *end = static_cast<MBCHAR *>(memchr(text, 0, N));
		if (!end || !Utf8::Valid(text, end - text)) return false;
		memset(end, 0, N - (end - text));
		return true;
	}

	bool ReadGameLabels(FILE *file, SaveInfo *info)
	{
		return ReadSaveText(file, info->gameName) && ReadSaveText(file, info->leaderName) &&
		       ReadSaveText(file, info->civName) && ReadSaveText(file, info->note);
	}

	bool ObserveTarget(const SavePath &path, SavePath::Stamp &stamp)
	{
		return stamp.observed ? path.Matches(stamp) : path.Observe(stamp);
	}
}

// The standard city record still carries the total and the colour mask.
// Only cities whose counts cannot be inferred need this optional extension.
// It precedes the wonder names, which are always read from the end of the file.
static const uint32 kSlaveOriginsTag = 0x314F4C53; // "SLO1" in little endian

static void SaveSlaveOrigins(CivArchive &archive)
{
	std::vector<Unit> cities;
	for (sint32 player = 0; player < k_MAX_PLAYERS; ++player)
	{
		if (!g_player[player])
			continue;
		for (sint32 i = 0; i < g_player[player]->GetNumCities(); ++i)
		{
			Unit city = g_player[player]->GetCityFromIndex(i);
			if (city.CD()->NeedsSlaveOrigins())
				cities.push_back(city);
		}
	}
	if (cities.empty())
		return;

	archive.PutUINT32(kSlaveOriginsTag);
	archive.PutUINT32(static_cast<uint32>(cities.size()));
	for (const Unit &city : cities)
	{
		archive.PutUINT32(city.m_id);
		for (uint16 count : city.CD()->GetSlaveOrigins())
			if (count)
				archive.PutUINT16(count);
	}
}

void GameFile::LoadSlaveOrigins(CivArchive &archive)
{
	const uint8 *end = archive.GetStream() + archive.StreamLen();
	const uint32 tag = SDL_SwapLE32(kSlaveOriginsTag);
	if (end - archive.m_pbInsert < 4 || memcmp(archive.m_pbInsert, &tag, sizeof(tag)) != 0)
		return;

	archive.GetUINT32();
	const uint32 cities = archive.GetUINT32();
	for (uint32 i = 0; i < cities; ++i)
	{
		Unit city(archive.GetUINT32());
		if (!city.IsValid() || !city.IsCity())
			archive.StopLoading("Unknown city in slave origin data.");

		CityData::SlaveOrigins origins = {};
		const uint32 bits = city.CD()->GetSlaveBits();
		for (sint32 player = 0; player < k_MAX_PLAYERS; ++player)
		{
			if (!(bits & (uint32(1) << player)))
				continue;
			origins[player] = archive.GetUINT16();
		}
		if (!city.CD()->RestoreSlaveOrigins(origins))
			archive.StopLoading("Inconsistent slave origin data.");
	}
}

// The load list hides foreign formats. Do not silently overwrite an
// invisible legacy save, a replay or an unrelated file in the same folder.
bool GameFile::CanSaveAt(const SavePath &path)
{
	if (path.Empty()) return false;
	if (!path.Exists()) return true;
	if (!path.IsRegularFile()) return false;
	FILE *file = path.Open();
	if (!file) return false;
	char header[sizeof(k_GAME_MAGIC_VALUE)];
	SaveInfo stored;
	const bool match = c3files_fread(header, 1, sizeof(header), file) == sizeof(header)
	                && !memcmp(header, k_GAME_MAGIC_VALUE, sizeof(header))
	                && ReadGameLabels(file, &stored);
	c3files_fclose(file);
	return match;
}

namespace
{
	// Keep the component versions in the same order on both sides.
	bool ComponentVersions(CivArchive &archive)
	{
		const uint32 expected[] = {
			World_World_GetVersion(),
			Player_Player_GetVersion(),
			SelectedItem_GetVersion(),
			Advances_Advances_GetVersion(),
			BldQue_BuildQueue_GetVersion(),
			CityData_CityData_GetVersion(),
			Diffcly_Difficulty_GetVersion(),
			GameObj_GameObj_GetVersion(),
			Gold_Gold_GetVersion(),
			ID_ID_GetVersion(),
			ObjPool_ObjPool_GetVersion(),
			Sci_Science_GetVersion(),
			TaxRate_TaxRate_GetVersion(),
			Unit_Unit_GetVersion(),
			UnitData_UnitData_GetVersion(),
			UnitPool_UnitPool_GetVersion(),
			Cell_CELL_GetVersion(),
			MapPoint_MapPoint_GetVersion(),
		};
		if (!archive.IsStoring() && archive.StreamLen() <= sizeof(expected))
			return false;
		for (uint32 version : expected)
		{
			if (archive.IsStoring())
				archive << version;
			else
			{
				uint32 stored;
				archive >> stored;
				if (stored != version) return false;
			}
		}
		return true;
	}
}

uint32 GameFile::Save(const SavePath &filepath, SaveInfo *info, const SavePath *previous)
{
#if defined(_DEBUG) || defined(USE_LOGGING)
	clock_t start = clock();
#endif

	CivArchive	archive;
	archive.SetStore();
	archive.m_gameFile = true;

	Assert(k_MAX_PLAYERS > 0);
	if (k_MAX_PLAYERS <= 0) {
		c3errors_FatalDialogFromDB("SAVE_ERROR", "SAVE_INCORRECT_NUM_PLAYERS");
		return GAMEFILE_ERR_STORE_FAILED;
	}

	SavePath::Stamp target = info ? info->stamp : SavePath::Stamp();
	SavePath::Stamp backup;
	if (!ObserveTarget(filepath, target) || (previous && !previous->Observe(backup)))
	{
		c3errors_ErrorDialogFromDB("SAVE_ERROR", "SAVE_FAILED_TO_SAVE");
		return GAMEFILE_ERR_STORE_FAILED;
	}

	const bool showProgress = !previous;

#define PROGRESS(i) if(showProgress) { g_theProgressWindow->StartCountingTo(i); }

	if (showProgress)
	{
		ProgressWindow::BeginProgress(g_theProgressWindow, "InitProgressWindow", 520);
		g_theProgressWindow->StartCountingTo(100, g_theStringDB->GetNameStr("SAVING"));
	}

	ComponentVersions(archive);

	g_rand->Serialize(archive);

	PROGRESS( 110 );

	g_theGameSettings->Serialize(archive);

	PROGRESS( 120 );

	bool const  saveEverything =
	    !g_isScenario || (g_startInfoType == STARTINFOTYPE_NOLOCS);

#if 0
	g_theWorld->ClearStartingPoints();
	for(i = 1; i < k_MAX_PLAYERS; i++) {
		if(g_player[i] && g_player[i]->m_all_units->Num() > 0) {
			g_theWorld->AddStartingPoint(g_player[i]->m_all_units->Access(0).RetPos(),
										 g_player[i]->m_civilisation->GetCivilisation());
		}
	}
#endif

	g_theWorld->Serialize(archive);

	PROGRESS( 130 );

	if(saveEverything)
	{
		// Network players already become local humans when a save is loaded offline.
		const SaveInfo::ExportMode mode = info ? info->exportMode : SaveInfo::ExportMode::Current;
		g_turn->Serialize(archive, mode == SaveInfo::ExportMode::Current
			? g_turn->IsHotSeat() != FALSE : mode == SaveInfo::ExportMode::Hotseat);
	}

	PROGRESS( 140 );

	if(saveEverything)
		g_selected_item->Serialize(archive);

	PROGRESS( 150 );

	if(saveEverything)
		g_theUnitPool->Serialize(archive);

	PROGRESS( 160 );

	if(saveEverything)
		g_theArmyPool->Serialize(archive);

	PROGRESS( 170 );

	PROGRESS( 180 );

	if(saveEverything)
		g_theTradePool->Serialize(archive);

	PROGRESS( 190 );

	PROGRESS( 200 );

	if(saveEverything)
		g_thePollution->Serialize(archive);

	PROGRESS( 210 );

	PROGRESS( 220 );

	g_slicEngine->Serialize(archive);

	PROGRESS( 230 );

	if(saveEverything)
		g_theUnfinishedImprovementPool->Serialize(archive);

	PROGRESS( 240 );

	PROGRESS( 250 );

	if(saveEverything)
		g_theCivilisationPool->Serialize(archive);

	PROGRESS( 260 );

	PROGRESS( 270 );

	if(saveEverything)
		g_theMessagePool->Serialize(archive);

	PROGRESS( 280 );

	if(saveEverything)
		g_theInstallationPool->Serialize(archive);

	PROGRESS( 290 );

	PROGRESS( 300 );

	if(saveEverything)
		g_theWonderTracker->Serialize(archive);

	PROGRESS( 310 );

	PROGRESS( 320 );

	if (g_exclusions)
	{
		g_exclusions->Serialize(archive);
	}
	else
	{
		Exclusions().Serialize(archive);
	}

	PROGRESS( 330 );

	if(saveEverything)
		g_featTracker->Serialize(archive);

	if(saveEverything)
		g_eventTracker->Serialize(archive);

	PROGRESS( 340 );

	for (sint32 i=0; i<k_MAX_PLAYERS; i++)
	{
		sint32 playerAlive = g_player[i] != NULL;

		if (g_isScenario && g_startInfoType != STARTINFOTYPE_NOLOCS) {

			playerAlive = 0;
		}
		archive << playerAlive;
		if(playerAlive)
			g_player[i]->Serialize(archive);
	}

	if (g_isScenario && g_startInfoType != STARTINFOTYPE_NOLOCS) {

		sint32 num = 0;
		archive << num;
	} else {
		sint32 num = g_deadPlayer->GetCount();
		archive << num;
		PointerList<Player>::Walker walk(g_deadPlayer);
		while(walk.IsValid()) {
			walk.GetObj()->Serialize(archive);
			walk.Next();
		}
	}

	PROGRESS( 350 );

	if (saveEverything)
	{
		CtpAi::Save(archive);
		SaveSlaveOrigins(archive);
		g_eventTracker->SaveWonderBuilderNames(archive);
	}

	PROGRESS( 360 );

	if (!archive.m_error.empty())
	{
		if (showProgress) ProgressWindow::EndProgress(g_theProgressWindow);
		c3errors_Notify(g_theStringDB->GetNameStr("SAVE_ERROR"), archive.m_error.c_str());
		return GAMEFILE_ERR_STORE_FAILED;
	}

	std::unique_ptr<SaveInfo> automatic;
	if (!info)
	{
		automatic.reset(new SaveInfo());
		info = automatic.get();
	}

	PROGRESS( 380 );

	SavePath temporary;
	FILE *fpSave = CanSaveAt(filepath) && (!previous || CanSaveAt(*previous))
	             ? filepath.OpenTemporary(temporary) : NULL;
	bool saved = false;
	if (fpSave)
	{
		saved = WriteField(fpSave, k_GAME_MAGIC_VALUE) && SaveExtendedGameInfo(fpSave, info);
		PROGRESS( 390 );
		saved = saved && WriteBody(fpSave, archive) && !ferror(fpSave);
		saved = c3files_fclose(fpSave) == 0 && saved;
		PROGRESS( 520 );
	}
#undef PROGRESS

	// Complete the new file before moving either checkpoint. Keep the old
	// save available even if a flush, close or rename fails.
	saved = saved && filepath.Matches(target) && (!previous || previous->Matches(backup));
	bool rotated = false;
	if (saved && previous && target.present)
		saved = rotated = filepath.Replace(*previous);
	if (saved)
		saved = temporary.Replace(filepath);
	if (!saved)
	{
		if (rotated) previous->Replace(filepath);
		if (fpSave) temporary.Remove();
		if (showProgress) ProgressWindow::EndProgress(g_theProgressWindow);
		c3errors_ErrorDialogFromDB("SAVE_ERROR", "SAVE_FAILED_TO_SAVE");
		return GAMEFILE_ERR_STORE_FAILED;
	}

	DPRINTF(k_DBG_FILE,
	        ("Time to save game data = %4.2f seconds\n", (double)(clock() - start) / CLOCKS_PER_SEC)
	       );

	if (showProgress)
	{
		ProgressWindow::EndProgress(g_theProgressWindow);
	}

	return GAMEFILE_ERR_STORE_OK;
}

bool GameFile::RestoreGame(SaveInfo &info, CivArchive &archive, sint32 version)
{
	// World and script initialization consult the saved settings. Keep the
	// caller's profile until the restore has succeeded, including text that
	// would otherwise be written to the profile on a later normal exit.
	SaveInfo previous;
	GetExtendedInfoFromProfile(&previous);
	previous.gameSetup = g_gamesetup;
	const MUSICSTYLE music = g_soundManager->GetMusicStyle();
	const PLAYER_INDEX player = g_theProfileDB->GetPlayerIndex();
	const sint32 players = g_theProfileDB->GetNPlayers();

	g_saveFileVersion = version;
	SetProfileFromExtendedInfo(&info);
	archive.m_gameFile = true;
	g_civApp->StartSavedGame(archive, g_isScenario ? "new" : info.fileId);
	if (!g_civApp->IsGameLoaded())
	{
		g_theProfileDB->SetGameName(previous.gameName);
		g_theProfileDB->SetLeaderName(previous.leaderName);
		g_theProfileDB->SetCivName(previous.civName);
		g_theProfileDB->SetSaveNote(previous.note);
		g_theProfileDB->SetTutorialAdvice(previous.options.tutorialadvice);
		g_theProfileDB->SetPlayerIndex(player);
		g_theProfileDB->SetNPlayers(players);
		g_gamesetup = previous.gameSetup;
		g_isGridOn = previous.options.grid;
		g_showUnitLabels = previous.showLabels;
		g_startingPlayer = previous.startingPlayer;
		g_soundManager->SetAutoRepeat(previous.options.autoRepeat);
		g_soundManager->SetMusicStyle(music);
		if (previous.options.musicOn)
			g_soundManager->EnableMusic();
		else
			g_soundManager->DisableMusic();
		if (!archive.m_error.empty())
			c3errors_Notify(g_theStringDB->GetNameStr("LOAD_ERROR"), archive.m_error.c_str());
	}
	// In-memory loads and future saves always use the running build's layout.
	g_saveFileVersion = gamefile_CurrentVersion();
	return g_civApp->IsGameLoaded();
}

static bool ReadPreview(FILE *file, uint64_t bytes, bool pixels, sint32 &width, sint32 &height, Pixel16 *&data)
{
	delete [] data;
	data = NULL;
	if (c3files_fread(&width, sizeof(width), 1, file) != 1 ||
	    c3files_fread(&height, sizeof(height), 1, file) != 1 ||
	    width < 0 || height < 0) return false;
	if (width == 0 || height == 0) return true;
	// c3files_fseek takes a signed 32-bit offset.
	if (width > (0x7fffffff / static_cast<sint32>(sizeof(Pixel16))) / height) return false;
	const sint32 count = width * height;
	const long offset = ftell(file);
	if (offset < 0 || static_cast<uint64_t>(offset) > bytes ||
	    count * sizeof(Pixel16) > bytes - offset) return false;
	if (!pixels)
		return c3files_fseek(file, static_cast<sint32>(count * sizeof(Pixel16)), SEEK_CUR) == 0;

	data = new Pixel16[count];
	if (c3files_fread(data, sizeof(Pixel16), count, file) != static_cast<size_t>(count)) return false;
	if (!g_is565Format)
		std::transform(data, data + count, data, pixelutils_Convert565to555);
	return true;
}

// Listing a save may skip the previews, but must consume exactly the same
// fields as loading it. The scenario key comes *after* the starting positions.
static bool ReadGameInfo(FILE *saveFile, SaveInfo *info, bool previews, sint32 version)
{
	if (!ReadGameLabels(saveFile, info) ||
	    !ReadPreview(saveFile, info->stamp.bytes, previews, info->radarMapWidth, info->radarMapHeight, info->radarMapData) ||
	    !ReadPreview(saveFile, info->stamp.bytes, previews, info->powerGraphWidth, info->powerGraphHeight, info->powerGraphData))
		return false;
	size_t n;

	sint32 numPlayers;
	n = c3files_fread(&numPlayers, sizeof(uint8), sizeof(sint32), saveFile);
	if (n != sizeof(sint32))
	{
		return false;
	}
	if (numPlayers < 0 || numPlayers > k_MAX_PLAYERS) return false;
	info->numCivs = numPlayers;

	sint32 has_robot;
	for (sint32 i=0; i<k_MAX_PLAYERS; i++)
	{
		if (c3files_fread(&has_robot, sizeof(has_robot), 1, saveFile) != 1) return false;

		if (has_robot)
		{
			if (!ReadSaveText(saveFile, info->civList[i])) return false;
		}
		else
		{
			info->civList[i][0] = '\0';
		}

		sint32 civindex;
		GUID guid;
		n = c3files_fread(&civindex, 1, sizeof(sint32), saveFile);
		if(n != sizeof(sint32))
		{
			return false;
		}

		n = c3files_fread(&guid, 1, sizeof(guid), saveFile);
		if(n != sizeof(guid))
		{
			return false;
		}

		info->networkGUID[i].civIndex = civindex;
		info->networkGUID[i].guid = guid;
	}

	info->gameSetup.ReadFromFile(saveFile);
	if (!info->gameSetup.ValidSaveFields()) return false;

	NETFunc::Session *  s       = (NETFunc::Session *) &info->gameSetup;
	dp_session_t *      sess    =
	    (dp_session_t *)((uint8*)s + sizeof(NETFunc::Key)); // Problem
	sess->sessionType = GAMEID;

	n = c3files_fread(&info->options, sizeof(SaveInfo::OptionScreenSettings), 1, saveFile); // No problem, unless BOOL is not 4 bytes
	if (n != 1)
	{
		return false;
	}

	n = c3files_fread(&info->isScenario, sizeof(info->isScenario), 1, saveFile);
	if(n != 1)
	{
		return false;
	}

	n = c3files_fread(&info->startInfoType, sizeof(info->startInfoType), 1, saveFile);
	if(n != 1)
	{
		return false;
	}

	n = c3files_fread(&info->numPositions, sizeof(info->numPositions), 1, saveFile);
	if(n != 1)
	{
		return false;
	}

	if (info->numPositions < 0 || info->numPositions > k_MAX_START_POINTS ||
	    info->startInfoType < STARTINFOTYPE_NONE || info->startInfoType > STARTINFOTYPE_NOLOCS)
		return false;

	if (version < 67)
	{
		StartingPositionDiskV66 legacy[k_MAX_START_POINTS];
		n = c3files_fread(legacy, sizeof(StartingPositionDiskV66), k_MAX_START_POINTS, saveFile);
		if(n != k_MAX_START_POINTS)
		{
			return false;
		}
		StartingPosition_FromDiskV66(info->positions, legacy, k_MAX_START_POINTS);
	}
	else
	{
		StartingPositionDisk disk[k_MAX_START_POINTS];
		n = c3files_fread(disk, sizeof(StartingPositionDisk), k_MAX_START_POINTS, saveFile);
		if(n != k_MAX_START_POINTS)
		{
			return false;
		}
		StartingPosition_FromDisk(info->positions, disk, k_MAX_START_POINTS);
	}

	MBCHAR name[k_SCENARIO_NAME_MAX];
	if (!ReadSaveText(saveFile, name)) return false;

	delete [] info->scenarioName;
	info->scenarioName = NULL;

	if (strlen(name) > 0)
	{
		info->scenarioName = new MBCHAR[strlen(name)+1];
		strcpy(info->scenarioName, name);
	}

	return c3files_fread(info->playerCivIndexList, sizeof(sint32), k_MAX_PLAYERS, saveFile) == k_MAX_PLAYERS &&
	       c3files_fread(&info->showLabels, sizeof(info->showLabels), 1, saveFile) == 1 &&
	       c3files_fread(&info->startingPlayer, sizeof(info->startingPlayer), 1, saveFile) == 1 &&
	       info->startingPlayer >= -1 && info->startingPlayer < k_MAX_PLAYERS;
}

static bool WritePreview(FILE *file, sint32 width, sint32 height, const Pixel16 *data)
{
	if (width < 0 || height < 0 || !WriteField(file, width) || !WriteField(file, height))
		return false;
	if (width == 0 || height == 0) return true;
	if (!data || width > (INT32_MAX / static_cast<sint32>(sizeof(Pixel16))) / height)
		return false;
	size_t count = width * height;
	if (g_is565Format)
		return c3files_fwrite(data, sizeof(Pixel16), count, file) == count;

	// Don't mutate the live preview. A retry must not convert it twice.
	Pixel16 block[1024];
	while (count)
	{
		const size_t n = std::min<size_t>(count, sizeof(block) / sizeof(*block));
		for (size_t i = 0; i < n; ++i)
			block[i] = ((data[i] & 0x7FE0) << 1) | (data[i] & 0x001F);
		if (c3files_fwrite(block, sizeof(Pixel16), n, file) != n) return false;
		data += n;
		count -= n;
	}
	return true;
}

bool GameFile::SaveExtendedGameInfo(FILE *file, SaveInfo *info)
{
	if (!PrepareSaveText(info->gameName) || !PrepareSaveText(info->leaderName) ||
	    !PrepareSaveText(info->civName) || !PrepareSaveText(info->note) ||
	    !WriteField(file, info->gameName) || !WriteField(file, info->leaderName) ||
	    !WriteField(file, info->civName) || !WriteField(file, info->note) ||
	    !WritePreview(file, info->radarMapWidth, info->radarMapHeight, info->radarMapData) ||
	    !WritePreview(file, info->powerGraphWidth, info->powerGraphHeight, info->powerGraphData))
		return false;

	const sint32 slots = k_MAX_PLAYERS;
	if (!WriteField(file, slots)) return false;
	for (sint32 i = 0; i < slots; ++i)
	{
		const sint32 present = g_player[i] ? 1 : 0;
		if (!WriteField(file, present)) return false;
		GUID guid = {};
		sint32 civ = -1;
		if (present)
		{
			MBCHAR name[k_MAX_NAME_LEN] = {};
			g_player[i]->GetPluralCivName(name);
			if (!PrepareSaveText(name) || !WriteField(file, name)) return false;
			guid = g_player[i]->m_networkGuid;
			civ = g_player[i]->m_civilisation->GetCivilisation();
		}
		if (!WriteField(file, civ) || !WriteField(file, guid)) return false;
	}

	if (!info->gameSetup.ValidSaveFields()) return false;
	info->gameSetup.WriteToFile(file);
#if USE_FORMAT_67
	StartingPositionDisk positions[k_MAX_START_POINTS];
	StartingPosition_ToDisk(positions, info->positions, k_MAX_START_POINTS);
#else
	StartingPositionDiskV66 positions[k_MAX_START_POINTS];
	StartingPosition_ToDiskV66(positions, info->positions, k_MAX_START_POINTS);
#endif
	MBCHAR name[k_SCENARIO_NAME_MAX];
	memcpy(name, g_scenarioName, sizeof(name));
	return !ferror(file) && PrepareSaveText(name) &&
	       WriteField(file, info->options) && WriteField(file, info->isScenario) &&
	       WriteField(file, info->startInfoType) && WriteField(file, info->numPositions) &&
	       WriteField(file, positions) && WriteField(file, name) &&
	       WriteField(file, info->playerCivIndexList) && WriteField(file, info->showLabels) &&
	       WriteField(file, info->startingPlayer);
}

void GameFile::SetProfileFromExtendedInfo(SaveInfo *info)
{
	Assert(info && g_theProfileDB);
	if (!info || !g_theProfileDB) return;

	if (g_isScenario)
	{
		const std::string folder = SavePath::SuggestedName(g_theProfileDB->GetLeaderName());
		g_theProfileDB->SetGameName(SavePath::ValidName(folder) ? folder.c_str() : "");
	}
	else
	{
		g_theProfileDB->SetGameName(info->gameName);
	}


	if (info->startInfoType != STARTINFOTYPE_CIVS &&
	    info->startInfoType != STARTINFOTYPE_POSITIONSFIXED)
	{
		g_theProfileDB->SetLeaderName(info->leaderName);
		g_theProfileDB->SetCivName(info->civName);
		g_theProfileDB->SetSaveNote(info->note);
	}

	nf_GameSetup temp = g_gamesetup;
	g_gamesetup = info->gameSetup;

	memcpy(
		g_gamesetup.GetTribeSlots(),
		temp.GetTribeSlots(),
		8  * sizeof( TribeSlot ) );

	g_gamesetup.SetLaunched(true);
	g_gamesetup.Pack();

	g_theProfileDB->SetTutorialAdvice(info->options.tutorialadvice);

	g_isGridOn = info->options.grid;

	Assert( g_soundManager != NULL );
	if ( !g_soundManager ) return;

	g_soundManager->SetAutoRepeat(info->options.autoRepeat);
	if ( info->options.randomOrder )
		g_soundManager->SetMusicStyle(MUSICSTYLE_RANDOM);
	else
		g_soundManager->SetMusicStyle(MUSICSTYLE_NONE);
	if ( info->options.musicOn )
		g_soundManager->EnableMusic();
	else
		g_soundManager->DisableMusic();

	// A template starts with the key already selected in the catalog.
	if (!info->isScenario)
	{
		memset(g_scenarioName, 0, k_SCENARIO_NAME_MAX);
		if (info->scenarioName) strcpy(g_scenarioName, info->scenarioName);
	}
	g_isScenario = info->isScenario;
	g_startInfoType = info->startInfoType;
	g_showUnitLabels = info->showLabels;
	g_startingPlayer = info->startingPlayer;
}

void GameFile::GetExtendedInfoFromProfile(SaveInfo *info)
{
	Assert(info && g_theProfileDB);
	if (!info || !g_theProfileDB) return;

	strcpy(info->gameName, g_theProfileDB->GetGameName());
	strcpy(info->leaderName, g_theProfileDB->GetLeaderName());
	const PLAYER_INDEX index = g_theProfileDB->GetPlayerIndex();
	if (index >= 0 && index < k_MAX_PLAYERS && g_player && g_player[index] &&
	    g_player[index]->m_civilisation && g_theCivilisationPool &&
	    g_theCivilisationPool->IsValid(*g_player[index]->m_civilisation))
		g_player[index]->GetPluralCivName(info->civName);
	else
		Utf8::Copy(info->civName, sizeof(info->civName), g_theProfileDB->GetCivName());
	strcpy(info->note, g_theProfileDB->GetSaveNote());

	info->gameSetup = g_gamesetup;

	memset(
		info->gameSetup.GetTribeSlots(),
		0,
		8  * sizeof( TribeSlot ) );

	if(g_isScenario)
	{
		memset(info->gameSetup.GetSavedTribeSlots(),
			   0,
			   8 * sizeof(TribeSlot));
	}

	info->options.tutorialadvice = g_theProfileDB->IsTutorialAdvice();
	info->options.leftrightclickmove = g_theProfileDB->IsUseLeftClick();
	info->options.autocycleturn = g_theProfileDB->IsAutoTurnCycle();
	info->options.autocycleunits = g_theProfileDB->IsAutoSelectFirstUnit();
	info->options.battleview = g_theProfileDB->IsZoomedCombatAlways();
	info->options.monument = g_theProfileDB->IsThroneRoom();


	info->options.walk = g_theProfileDB->IsUnitAnim();
	info->options.goods = g_theProfileDB->IsGoodAnim();

	info->options.trade = g_theProfileDB->IsTradeAnim();
	info->options.wonder = g_theProfileDB->IsWonderMovies();
	info->options.library = g_theProfileDB->IsLibraryAnim();
	info->options.message = g_theProfileDB->IsBounceMessage();

	info->options.movie = g_theProfileDB->IsFullScreenMovies();

	info->options.grid = g_isGridOn;

	info->options.sfxVolume = g_theProfileDB->GetSFXVolume();
	info->options.musicVolume = g_theProfileDB->GetMusicVolume();
	info->options.voiceVolume = g_theProfileDB->GetVoiceVolume();

	Assert( g_soundManager != NULL );
	if ( !g_soundManager ) return;

	info->options.autoRepeat = g_soundManager->IsAutoRepeat();
	info->options.randomOrder = g_soundManager->GetMusicStyle() == MUSICSTYLE_RANDOM;
	info->options.musicOn = g_soundManager->IsMusicEnabled();

	info->isScenario = g_isScenario;
	info->startInfoType = g_isScenario ? (STARTINFOTYPE)g_startInfoType : STARTINFOTYPE_NONE;

	memset(info->positions, 0, sizeof(info->positions));

	if(g_theWorld)
	{
		info->numPositions = g_theWorld->GetNumStartingPositions();
		sint32 i;
		for(i = 0; i < info->numPositions; i++)
		{
			info->positions[i].point = g_theWorld->GetStartingPoint(i);
			info->positions[i].civIndex = g_theWorld->GetStartingPointCiv(i);
		}
	}

	info->showLabels = g_showUnitLabels;
	info->startingPlayer = g_startingPlayer;
}

namespace
{
	// Inflate in blocks: a damaged size field must not turn a short file into
	// an allocation of the declared size. Accept exactly one complete stream.
	bool ReadBody(FILE *input, CivArchive &archive)
	{
		uint32 raw, packed;
		if (fread(&raw, sizeof(raw), 1, input) != 1 ||
		    fread(&packed, sizeof(packed), 1, input) != 1 || !raw || !packed)
			return false;

		z_stream stream = {};
		if (inflateInit(&stream) != Z_OK) return false;
		struct EndInflate
		{
			z_stream *stream;
			~EndInflate() { inflateEnd(stream); }
		} cleanup = { &stream };

		uint8 source[16384], output[32768];
		for (;;)
		{
			if (!stream.avail_in && packed)
			{
				const size_t n = std::min<size_t>(sizeof(source), packed);
				if (fread(source, 1, n, input) != n) return false;
				packed -= static_cast<uint32>(n);
				stream.next_in = source;
				stream.avail_in = static_cast<uInt>(n);
			}
			stream.next_out = output;
			stream.avail_out = sizeof(output);
			const int status = inflate(&stream, Z_NO_FLUSH);
			if (status != Z_OK && status != Z_STREAM_END) return false;
			const size_t n = sizeof(output) - stream.avail_out;
			if (n > raw) return false;
			if (n) archive.Store(output, n);
			raw -= static_cast<uint32>(n);
			if (status == Z_STREAM_END)
				return !raw && !packed && !stream.avail_in &&
				       fgetc(input) == EOF && !ferror(input);
		}
	}

	// Use the full file so the same ID can be checked with a standard CRC32
	// tool. The caller has finished reading this stream and will close it.
	static void GetSaveId(FILE *file, MBCHAR (&id)[9])
	{
		strcpy(id, "?");
		if (c3files_fseek(file, 0, SEEK_SET) != 0)
			return;

		Bytef buffer[4096];
		uLong crc = crc32(0L, Z_NULL, 0);
		size_t count;
		while ((count = c3files_fread(buffer, 1, sizeof(buffer), file)) != 0)
		{
			crc = crc32(crc, buffer, static_cast<uInt>(count));
		}
		if (!ferror(file) && c3files_feof(file))
			snprintf(id, sizeof(id), "%08lX", static_cast<unsigned long>(crc));
	}

	const char *ReadSave(const SavePath &path, SaveInfo &info, bool previews,
	                     CivArchive *archive, sint32 &version)
	try
	{
		if (!ObserveTarget(path, info.stamp) || !info.stamp.present)
			return "LOAD_FAILED_TO_LOAD_GAME";
		std::unique_ptr<FILE, int (*)(FILE *)> file(path.Open(), &fclose);
		if (!file) return "LOAD_FAILED_TO_LOAD_GAME";

		char header[sizeof(k_GAME_MAGIC_VALUE)];
		if (fread(header, 1, sizeof(header), file.get()) != sizeof(header))
			return "LOAD_UNABLE_TO_READ_GAME";

		version = -1;
		for (const MagicValue &value : s_magicValue)
		{
			if (memcmp(header, value.string, sizeof(header)) == 0)
			{
				version = value.version;
				break;
			}
		}
		if (version < 0) return "LOAD_NOT_A_SAVEGAME_FILE";
		if (!ReadGameInfo(file.get(), &info, previews, version))
			return "LOAD_UNABLE_TO_READ_GAME";
		if (archive)
		{
			if (!ReadBody(file.get(), *archive)) return "LOAD_INCORRECT_FILE_SIZE";
			archive->ResetForLoad();
			if (!ComponentVersions(*archive)) return "LOAD_INCORRECT_VERSION_INFO";
		}
		if (archive || previews) GetSaveId(file.get(), info.fileId);
		if (!path.Matches(info.stamp)) return "SAVE_FILE_CHANGED";
		info.loadType = previews ? SAVEINFOLOAD_EXTENDED : SAVEINFOLOAD_BASIC;
		return NULL;
	}
	catch (const std::bad_alloc &)
	{
		return "LOAD_INCORRECT_FILE_SIZE";
	}
}

bool GameFile::PrepareRestore(SaveInfo &info, CivArchive &archive, sint32 &version)
{
	const char *error = ReadSave(info.pathName, info, false, &archive, version);
	if (!error) return true;
	c3errors_ErrorDialogFromDB("LOAD_ERROR", error);
	return false;
}

bool GameFile::ValidateGameFile(SaveInfo *info)
{
	sint32 version;
	return !ReadSave(info->pathName, *info, false, NULL, version);
}

bool GameFile::FetchExtendedSaveInfo(const SavePath &fullPath, SaveInfo *info)
{
	sint32 version;
	return !ReadSave(fullPath, *info, true, NULL, version);
}

namespace
{
	template <class Group, class Entry>
	PointerList<Group> *BuildList(C3SAVEDIR dir, bool (*validate)(Entry *))
	{
		PointerList<Group> *list = new PointerList<Group>;
		MBCHAR root[_MAX_PATH];
		if (!g_civPaths->GetSavePath(dir, root)) return list;

		for (const SavePath &folder : SavePath(root).List(SavePath::Kind::FOLDERS))
		{
			const std::string folderName = folder.DisplayName();
			if (!SavePath::ValidName(folderName)) continue;
			Group *group = new Group;
			group->path = folder;
			strcpy(group->name, folderName.c_str());
			group->files = new PointerList<Entry>;
			list->AddTail(group);

			for (const SavePath &file : folder.List(SavePath::Kind::FILES))
			{
				const std::string fileName = file.DisplayName();
				if (!SavePath::ValidName(fileName)) continue;
				Entry *entry = new Entry;
				entry->pathName = file;
				strcpy(entry->fileName, fileName.c_str());
				if (validate(entry))
					group->files->AddTail(entry);
				else
					delete entry;
			}
		}
		return list;
	}
}

PointerList<GameInfo> *GameFile::BuildSaveList(C3SAVEDIR dir)
{
	return BuildList<GameInfo, SaveInfo>(dir, ValidateGameFile);
}

//----------------------------------------------------------------------------
//
// Name       : SaveInfo::SaveInfo
//
// Description: Constructor
//
// Parameters : -
//
// Globals    : -
//
// Returns    : -
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
SaveInfo::SaveInfo()
:
	radarMapWidth       (0),
	radarMapHeight      (0),
	radarMapData        (NULL),
	powerGraphWidth     (0),
	powerGraphHeight    (0),
	powerGraphData      (0),
	numCivs             (0),
	options             (),
	isScenario          (false),
	startInfoType       (STARTINFOTYPE_NONE),
	numPositions        (0),
	loadType            (SAVEINFOLOAD_NONE),
	scenarioName        (NULL),
	showLabels          (false),
	startingPlayer      (CIV_INDEX_VANDALS)
{
	gameName[0] = '\0';
	fileName[0] = '\0';
	leaderName[0] = '\0';
	civName[0] = '\0';
	note[0] = '\0';

	for (sint32 i=0; i<k_MAX_PLAYERS; i++) {
		civList[i][0] = '\0';
		memset(&networkGUID[i], 0, sizeof(CivGuid));
	}

	std::fill_n(playerCivIndexList, k_MAX_PLAYERS, CIV_INDEX_VANDALS);
}

//----------------------------------------------------------------------------
//
// Name       : SaveInfo::SaveInfo
//
// Description: Copy constructor
//
// Parameters : copyMe			: pointer to object to copy
//
// Globals    : -
//
// Returns    : -
//
// Remark(s)  : * The pointer data in copyMe that has been allocated on the
//                heap is not shared, but freshly allocated. This enables
//                both objects to be deallocated independently.
//
//----------------------------------------------------------------------------
SaveInfo::SaveInfo(SaveInfo *copyMe)
: SaveInfo(*copyMe)
{

	sint32 numPixels, numBytes;

	if (copyMe->radarMapWidth > 0 &&
		copyMe->radarMapHeight > 0 &&
		copyMe->radarMapData != NULL)
	{
		numPixels = copyMe->radarMapWidth * copyMe->radarMapHeight;
		numBytes = numPixels * sizeof(Pixel16);

		radarMapData = new Pixel16[numPixels];
		memcpy(radarMapData, copyMe->radarMapData, numBytes);
	}

	if (copyMe->powerGraphWidth > 0 &&
		copyMe->powerGraphHeight > 0 &&
		copyMe->powerGraphData != NULL)
	{

		numPixels = copyMe->powerGraphWidth * copyMe->powerGraphHeight;
		numBytes = numPixels * sizeof(Pixel16);

		powerGraphData = new Pixel16[numPixels];
		memcpy(powerGraphData, copyMe->powerGraphData, numBytes);
	}

	if (copyMe->scenarioName)
	{
		size_t const	sizeHeap	= strlen(copyMe->scenarioName) + 1;
		scenarioName				= new MBCHAR[sizeHeap];
		memcpy(scenarioName, copyMe->scenarioName, sizeHeap);
	}
}

//----------------------------------------------------------------------------
//
// Name       : SaveInfo::~SaveInfo
//
// Description: Destructor
//
// Parameters : -
//
// Globals    : -
//
// Returns    : -
//
// Remark(s)  : * powerGraphData, radarMapData, and scenarioName are allocated
//                with new [] in ReadGameInfo or when copying SaveInfo.
//
//----------------------------------------------------------------------------
SaveInfo::~SaveInfo()
{
	delete [] powerGraphData;
	delete [] radarMapData;
	delete [] scenarioName;
}

//----------------------------------------------------------------------------

GameInfo::GameInfo()
:
	files   (NULL)
{
	name[0] = '\0';
}

GameInfo::~GameInfo()
{
	if (files)
    {
		files->DeleteAll();
	}
	delete files;
}

SaveMapInfo::SaveMapInfo()
:
	radarMapWidth    (0),
	radarMapHeight   (0),
	radarMapData     (NULL)
{
	gameMapName[0] = '\0';
	fileName[0] = '\0';
	note[0] = '\0';
}

GameMapInfo::GameMapInfo()
:
    files   (NULL)
{
	name[0] = '\0';
}

// Map files written with one cell grid per plane carry CTPMAP69; files with the plane
// coordinate but one grid carry CTPMAP68; files from before carry CTPMAP__ and hold
// positions without the plane. All three headers have the same length.
// Spec: specs/ctp2-dual-maps.spec.md, DM-ENG-REQ-005, DM-ENG-REQ-006 and DM-ENG-REQ-013.
#if USE_FORMAT_67
#define k_GAMEMAP_MAGIC_VALUE		"CTPMAP67"
#else
#define k_GAMEMAP_MAGIC_VALUE		"CTPMAP__"
#endif
#define k_GAMEMAP_MAGIC_VALUE_F67	"CTPMAP67"
#define k_GAMEMAP_MAGIC_VALUE_LEGACY	"CTPMAP__"

void GameMapFile::RestoreGameMap(const SavePath &filename)
{
	GameMapFile().Restore(filename);
}

void GameMapFile::SaveGameMap(const SavePath &filename, SaveMapInfo *info)
{
	GameMapFile().Save(filename, info);
}

GameMapFile::GameMapFile(void)
{
}

uint32 GameMapFile::Save(const SavePath &filepath, SaveMapInfo *info)
{
#if defined(_DEBUG) || defined(USE_LOGGING)
	clock_t start = clock();
#endif

	CivArchive	archive;
	archive.SetStore();

	archive<<World_World_GetVersion();

	g_theWorld->SerializeJustMap(archive);

	FILE * fpSave = filepath.OpenForWriting();
	if (fpSave == NULL)
	{
		c3errors_ErrorDialogFromDB("SAVE_ERROR", "SAVE_FAILED_TO_SAVE");

		return GAMEFILE_ERR_STORE_FAILED;
	}

	size_t  n;
	MBCHAR	sHeader[_MAX_PATH];
	strcpy(sHeader, k_GAMEMAP_MAGIC_VALUE);
	n = c3files_fwrite(sHeader, sizeof(uint8), sizeof(k_GAMEMAP_MAGIC_VALUE), fpSave);
	if (n!=sizeof(k_GAMEMAP_MAGIC_VALUE))
	{
		c3files_fclose(fpSave);
		c3errors_FatalDialogFromDB("SAVE_ERROR", "SAVE_UNABLE_TO_WRITE_SAVEGAME");

		return GAMEFILE_ERR_STORE_FAILED;
	}

	bool createInfo = (info == NULL);
	if (createInfo)
	{
		info = new SaveMapInfo();
		GetExtendedInfoFromProfile(info);
	}

	SaveExtendedGameMapInfo(fpSave, info);

	if (createInfo)
		delete info;

	uint32 ulLen = static_cast<uint32>(archive.StreamLen());
	n = c3files_fwrite(&ulLen, sizeof(ulLen), 1, fpSave);
	if (n!=1)
	{
		c3files_fclose(fpSave);
		c3errors_FatalDialogFromDB("SAVE_ERROR", "SAVE_UNABLE_TO_WRITE_SAVEGAME");

		return GAMEFILE_ERR_STORE_FAILED;
	}

	n = c3files_fwrite(archive.GetStream(), sizeof(uint8), ulLen, fpSave);
	if (n != ulLen)
	{
		c3files_fclose(fpSave);
		c3errors_FatalDialogFromDB("SAVE_ERROR", "SAVE_UNABLE_TO_WRITE_SAVEGAME");

		return GAMEFILE_ERR_STORE_FAILED;
	}

	c3files_fclose(fpSave);

	DPRINTF(k_DBG_FILE,
	        ("Time to save gamemap data = %4.2f seconds\n", (double)(clock() - start) / CLOCKS_PER_SEC)
	       );

	return GAMEFILE_ERR_STORE_OK;
}

uint32 GameMapFile::Restore(const SavePath &filepath)
{
#if defined(_DEBUG) || defined(USE_LOGGING)
	clock_t start   = clock();
#endif
	FILE *  fpLoad  = filepath.Open();
	if (fpLoad == NULL) {
		c3errors_ErrorDialog("LOAD_ERROR", "LOAD_FAILED_TO_LOAD_GAME");
		return GAMEFILE_ERR_LOAD_FAILED;
	}

	MBCHAR sHeader[_MAX_PATH];
	size_t n = c3files_fread(sHeader, sizeof(uint8), sizeof(k_GAMEMAP_MAGIC_VALUE), fpLoad);
	Assert(n==sizeof(k_GAMEMAP_MAGIC_VALUE));
	if (n!=sizeof(k_GAMEMAP_MAGIC_VALUE))
	{
		c3files_fclose(fpLoad);
		c3errors_FatalDialogFromDB("LOAD_ERROR", "LOAD_UNABLE_TO_READ_GAME");

		return GAMEFILE_ERR_LOAD_FAILED;
	}

	if (0 == strcmp(sHeader, k_GAMEMAP_MAGIC_VALUE_F67))
	{
		g_saveFileVersion = 67;
	}
	else if (0 == strcmp(sHeader, k_GAMEMAP_MAGIC_VALUE_LEGACY))
	{
		g_saveFileVersion = 66;
	}
	else
	{
		c3files_fclose(fpLoad);
		c3errors_FatalDialogFromDB("LOAD_ERROR", "LOAD_NOT_A_SAVEGAME_FILE");

		return GAMEFILE_ERR_LOAD_FAILED;
	}

	{
		SaveMapInfo * info = new SaveMapInfo();
		LoadExtendedGameMapInfo(fpLoad, info);
		SetProfileFromExtendedInfo(info);
		delete info;
	}

	uint32 ulLen;
	n = c3files_fread(&ulLen, sizeof(ulLen), 1, fpLoad);
	Assert(n==1);
	if (n!=1)
	{
		c3files_fclose(fpLoad);
		c3errors_FatalDialogFromDB("LOAD_ERROR", "LOAD_INCORRECT_FILE_SIZE");

		return GAMEFILE_ERR_LOAD_FAILED;
	}

	CivArchive	archive;
	archive.SetSize(ulLen);
	archive.SetLoad();

	n = c3files_fread(archive.GetStream(), sizeof(uint8), ulLen, fpLoad);
	if (n!=ulLen)
	{
		c3files_fclose(fpLoad);
		c3errors_FatalDialogFromDB("LOAD_ERROR", "LOAD_INCORRECT_FILE_SIZE");

		return GAMEFILE_ERR_LOAD_FAILED;
	}

	c3files_fclose(fpLoad);

	uint32	ver;
	archive>>ver;
	if (ver!=World_World_GetVersion())
	{
		c3errors_FatalDialogFromDB("LOAD_ERROR", "LOAD_INCORRECT_VERSION_INFO");

		return GAMEFILE_ERR_LOAD_FAILED;
	}

	delete g_theWorld;
	g_theWorld = new World(archive, true);

	// The map is now in memory in the current format (see GameFile::RestoreGame).
	g_saveFileVersion = gamefile_CurrentVersion();

	DPRINTF(k_DBG_FILE,
	        ("Time to load gamemap data = %4.2f seconds\n", (double)(clock() - start) / CLOCKS_PER_SEC)
	       );

	return GAMEFILE_ERR_LOAD_OK;
}

bool GameMapFile::LoadExtendedGameMapInfo(FILE *saveFile, SaveMapInfo *info)
{
	size_t n = c3files_fread(info->gameMapName, sizeof(uint8), _MAX_PATH, saveFile);
	if (n != _MAX_PATH)
	{
		c3files_fclose(saveFile);
		return false;
	}

	n = c3files_fread(info->note, sizeof(uint8), _MAX_PATH, saveFile);
	if (n != _MAX_PATH)
	{
		c3files_fclose(saveFile);
		return false;
	}

	n = c3files_fread(&info->radarMapWidth, sizeof(uint8), sizeof(info->radarMapWidth), saveFile);
	if (n != sizeof(info->radarMapWidth))
	{
		c3files_fclose(saveFile);
		return false;
	}
	n = c3files_fread(&info->radarMapHeight, sizeof(uint8), sizeof(info->radarMapHeight), saveFile);
	if (n != sizeof(info->radarMapHeight))
	{
		c3files_fclose(saveFile);
		return false;
	}

	if (info->radarMapHeight > 0 && info->radarMapWidth > 0)
	{
		info->radarMapData = new Pixel16[info->radarMapWidth * info->radarMapHeight];
		n = c3files_fread(info->radarMapData, sizeof(uint8),
							sizeof(Pixel16) * info->radarMapWidth * info->radarMapHeight, saveFile);
		if (n != info->radarMapWidth * info->radarMapHeight * sizeof(Pixel16))
		{
			c3files_fclose(saveFile);
			return false;
		}
	}

	return true;
}

void GameMapFile::SaveExtendedGameMapInfo(FILE *saveFile, SaveMapInfo *info)
{
	MBCHAR const functionName[] = "GameMapFile::SaveExtendedGameMapInfo";
	MBCHAR const errorString[]  = "Unable to write savemap file.";

	size_t n = c3files_fwrite(info->gameMapName, sizeof(MBCHAR), _MAX_PATH, saveFile);
	if (n != _MAX_PATH)
	{
		c3errors_FatalDialog(functionName, errorString);
		return;
	}

	n = c3files_fwrite(info->note, sizeof(MBCHAR), _MAX_PATH, saveFile);
	if (n != _MAX_PATH)
	{
		c3errors_FatalDialog(functionName, errorString);
		return;
	}

	n = c3files_fwrite(&info->radarMapWidth, sizeof(uint8), sizeof(info->radarMapWidth), saveFile);
	if (n != sizeof(info->radarMapWidth))
	{
		c3errors_FatalDialog(functionName, errorString);
		return;
	}
	n = c3files_fwrite(&info->radarMapHeight, sizeof(uint8), sizeof(info->radarMapHeight), saveFile);
	if (n != sizeof(info->radarMapHeight))
	{
		c3errors_FatalDialog(functionName, errorString);
		return;
	}
	if (info->radarMapWidth > 0 && info->radarMapHeight > 0)
	{
		n = c3files_fwrite(info->radarMapData, sizeof(uint8),
							sizeof(Pixel16) * info->radarMapHeight * info->radarMapWidth,
							saveFile);
		if (n != sizeof(Pixel16) * info->radarMapHeight * info->radarMapWidth)
		{
			c3errors_FatalDialog(functionName, errorString);
			return;
		}
	}
}

void GameMapFile::SetProfileFromExtendedInfo(SaveMapInfo *info)
{
	Assert(info && g_theProfileDB);
}

void GameMapFile::GetExtendedInfoFromProfile(SaveMapInfo *info)
{
	Assert(info && g_theProfileDB);
}

bool GameMapFile::ValidateGameMapFile(SaveMapInfo *info)
{
	FILE *saveFile = info->pathName.Open();
	if (saveFile == NULL)
		return false;

	MBCHAR  header[_MAX_PATH];
	size_t  n = c3files_fread(header, sizeof(uint8), sizeof(k_GAMEMAP_MAGIC_VALUE), saveFile);
	if (n!=sizeof(k_GAMEMAP_MAGIC_VALUE)) {
		c3files_fclose(saveFile);
		return false;
	}

	if (strcmp(header, k_GAMEMAP_MAGIC_VALUE_F67)
	 && strcmp(header, k_GAMEMAP_MAGIC_VALUE_LEGACY)) {
		c3files_fclose(saveFile);
		return false;
	}

	bool success = LoadExtendedGameMapInfo(saveFile, info);

	c3files_fclose(saveFile);

	return success;
}

PointerList<GameMapInfo> *GameMapFile::BuildSaveMapList(C3SAVEDIR dir)
{
	return BuildList<GameMapInfo, SaveMapInfo>(dir, ValidateGameMapFile);
}
