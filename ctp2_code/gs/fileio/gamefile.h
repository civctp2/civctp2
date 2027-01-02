//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ header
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
// - Replaced CIV_INDEX by sint32. (2-Jan-2008 Martin Gühmann)
//
//----------------------------------------------------------------------------

#if defined(HAVE_PRAGMA_ONCE)
#pragma once
#endif

#ifndef GAMEFILE_H__
#define GAMEFILE_H__

#include "SavePath.h"

class GameFile;
class GameInfo;
class GameMapFile;
class GameMapInfo;
class SaveInfo;
class SaveMapInfo;


enum GAMEFILE_ERR
{
	GAMEFILE_ERR_LOAD_OK,
	GAMEFILE_ERR_LOAD_FAILED,
	GAMEFILE_ERR_INCORRECT_VERSION,
	GAMEFILE_ERR_STORE_OK,
	GAMEFILE_ERR_STORE_FAILED,
	GAMEFILE_ERR_MAX
};

enum SAVEINFOLOAD
{
	SAVEINFOLOAD_NONE = -1,

	SAVEINFOLOAD_BASIC,
	SAVEINFOLOAD_EXTENDED,

	SAVEINFOLOAD_MAX
};

#include "pixeltypes.h"
#include "pointerlist.h"
#include "ns_gamesetup.h"
#include "MapPoint.h"
#include "StartingPosition.h"
#include "civscenarios.h"
#include "CivilisationPool.h"
class CivArchive;


struct CivGuid {
	sint32 civIndex;
	GUID guid;
};


class SaveInfo {
public:
	SaveInfo();
	SaveInfo(SaveInfo *copyMe);
	~SaveInfo();

	MBCHAR					gameName[_MAX_PATH];
	MBCHAR					fileName[_MAX_PATH];
	SavePath				pathName;
	SavePath::Stamp         stamp;
	MBCHAR                  fileId[9] = {}; // Metadata only, never serialized.
	MBCHAR					leaderName[k_MAX_NAME_LEN];
	MBCHAR					civName[k_MAX_NAME_LEN];
	MBCHAR					note[_MAX_PATH];
	sint32					radarMapWidth;
	sint32					radarMapHeight;
	Pixel16					*radarMapData;
	sint32					powerGraphWidth;
	sint32					powerGraphHeight;
	Pixel16					*powerGraphData;
	sint32					numCivs;
	MBCHAR					civList[k_MAX_PLAYERS][k_MAX_NAME_LEN];
	CivGuid                 networkGUID[k_MAX_PLAYERS];

	nf_GameSetup gameSetup;

	struct OptionScreenSettings
	{

		BOOL	tutorialadvice;
		BOOL	leftrightclickmove;
		BOOL	autocycleturn;
		BOOL	autocycleunits;
		BOOL	battleview;
		BOOL	monument;

		BOOL	walk;
		BOOL	goods;
		BOOL	attack;
		BOOL	trade;
		BOOL	wonder;
		BOOL	library;
		BOOL	message;
		BOOL	water;
		BOOL	movie;
		BOOL	grid;

		sint32	sfxVolume;
		sint32	musicVolume;
		sint32	voiceVolume;

		BOOL	autoRepeat;
		BOOL	randomOrder;
		BOOL	musicOn;
	} options;

	enum class ExportMode : uint8 { Current, Network, Hotseat };
	ExportMode exportMode = ExportMode::Current;
	BOOL isScenario;
	STARTINFOTYPE startInfoType;
	sint32 numPositions;
	StartingPosition positions[k_MAX_START_POINTS];

	SAVEINFOLOAD	loadType;




	MBCHAR			*scenarioName;


	sint32		playerCivIndexList[k_MAX_PLAYERS];




	BOOL	showLabels;
	sint32	startingPlayer;
};

class GameInfo {
public:
	GameInfo();
	~GameInfo();
	MBCHAR					name[_MAX_PATH];
	SavePath				path;
	PointerList<SaveInfo>	*files;
};

class GameFile
{
public:
	GameFile();

	uint32 Save(const SavePath &filepath, SaveInfo *info, const SavePath *previous = NULL);
	static bool CanSaveAt(const SavePath &path);

	// Read and validate a single snapshot before replacing the current game.
	static bool PrepareRestore(SaveInfo &info, CivArchive &archive, sint32 &version);
	static bool RestoreGame(SaveInfo &info, CivArchive &archive, sint32 version);

	static bool SaveExtendedGameInfo(FILE *saveFile, SaveInfo *info);

	static void SetProfileFromExtendedInfo(SaveInfo *info);
	static void GetExtendedInfoFromProfile(SaveInfo *info);

	static void LoadSlaveOrigins(CivArchive &archive);
	static void SaveGame(const SavePath &filename, SaveInfo *info);

	static bool ValidateGameFile(SaveInfo *info);
	static bool FetchExtendedSaveInfo(const SavePath &path, SaveInfo *info);
	static PointerList<GameInfo> * BuildSaveList(C3SAVEDIR dir);
};




class SaveMapInfo {
public:
	SaveMapInfo();

	MBCHAR					gameMapName[_MAX_PATH];
	MBCHAR					fileName[_MAX_PATH];
	SavePath				pathName;
	SavePath::Stamp         stamp;
	MBCHAR					note[_MAX_PATH];
	sint32					radarMapWidth;
	sint32					radarMapHeight;
	Pixel16					*radarMapData;
};

class GameMapInfo {
public:
	GameMapInfo();
	MBCHAR					name[_MAX_PATH];
	SavePath				path;
	PointerList<SaveMapInfo>	*files;
};

class GameMapFile
{
public:
	GameMapFile() ;

	uint32 Save(const SavePath &filepath, SaveMapInfo *info) ;
	uint32 Restore(const SavePath &filepath) ;

	static bool LoadExtendedGameMapInfo(FILE *saveFile, SaveMapInfo *info);
	static void SaveExtendedGameMapInfo(FILE *saveFile, SaveMapInfo *info);

	static void SetProfileFromExtendedInfo(SaveMapInfo *info);
	static void GetExtendedInfoFromProfile(SaveMapInfo *info);

	static void RestoreGameMap(const SavePath &filename) ;
	static void SaveGameMap(const SavePath &filename, SaveMapInfo *info) ;

	static bool ValidateGameMapFile(SaveMapInfo *info);
	static PointerList<GameMapInfo> *BuildSaveMapList(C3SAVEDIR dir);
};

extern sint32 g_saveFileVersion;
extern sint32 g_startInfoType;
extern sint32 g_isScenario;
extern sint32 g_useScenarioCivs;
extern MBCHAR g_scenarioName[k_SCENARIO_NAME_MAX];

extern sint32 g_showUnitLabels;
extern sint32 g_startingPlayer;

sint32 gamefile_CurrentVersion();

#endif
