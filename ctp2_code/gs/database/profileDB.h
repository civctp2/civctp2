//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ header
// Description  : Handling of user preferences.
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
// _BFR_
// - Force CD checking when set (build final release).
//
// _DEBUG
// - Allow the usage of "cheat age" for an excellerated start when set.
//
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - You need to make 3 changes here for a new profile option
//
// - Microsoft extensions removed.
// - Import order modified to enable GCC compilation (no functional change).
// - Option added to enable viewing info on actions that are too expensive.
// - Modified GetWorldShape function to allow four possible shapes instead
//   of two by Martin Gühmann
// - Option added to close a messagebox automatically on eyepoint clicking.
// - Changed the value for an assert to make the assert fire only when the
//   NumPlayers is higher the maximum number of players the game currently
//   supports by Martin Gühmann.
// - Option added to choose a color set.
// - Option added to select which order buttons are displayed for an army.
// - Option added to select message adding style (top or bottom).
// - Option added to include multiple data directories.
// - Improved structure + linux branch synchronisation.
// - Added world shape handling.
// - Made file compilable in Win32 Test configuration.
// - Option added to select whether an army is selected or a city is selected,
//   if both options are available. (Oct 8th 2005 Martin Gühmann)
// - Added option to avoid an end turn if there are cities with empty build
//   queues. (Oct. 22nd 2005 Martin Gühmann)
// - Added option to allow end turn if the game runs in the background,
//   useful for automatic AI testing. (Oct. 22nd 2005 Martin Gühmann)
// - Made automatic treaty ending an option.
// - Made city capture options an option.
// - Option added to select between square and smooth borders. (Feb 4th 2007 Martin Gühmann)
// - Added Army Names and Civflags options
// - Added DebugAI option and SetEnemyHealth to add sceanrio editor options
// - Removed new rules attempt - E 12.27.2006
// - Added debug pathing option for the city astar. (17-Jan-2008 Martin Gühmann)
// - Added a new combat option (28-Feb-2009 Maq)
// - Added a no goody huts option (20-Mar-2009 Maq)
// - Added random map settings option. (5-Apr-2009 Maq)
// - Added start and end age options. (11-Apr-2009 Maq)
// - Added show city production under name option. (15-Apr-2009 Maq)
// - Added show political map button options. (6-Jul-2009 EPW)
// - Removed the AI specific rules from profile, since they already exist in
//   difficultyDB. (25-Jul-2009 Maq)
// - Added display capitol stuff (5-Jan-10 EPW)
// - Added display relotionship options (7-Jan-10 EPW)
// - Disabled the CD-check in the retail version, so that the Apolyton Edition
//   can be used with the good old games version. (27-Feb-2010 Martin Gühmann)
//
//----------------------------------------------------------------------------

#if defined(HAVE_PRAGMA_ONCE)
#pragma once
#endif

#ifndef __PROFILE_DB_H__
#define __PROFILE_DB_H__ 1

//----------------------------------------------------------------------------
// Library imports
//----------------------------------------------------------------------------

#include <string.h>            // strcpy

//----------------------------------------------------------------------------
// Exported names
//----------------------------------------------------------------------------

class   ProfileDB;
class   ProfileVar;

enum    PROF_VAR_TYPE
{
    PV_BOOL,
    PV_NUM,
    PV_STRING
};

enum WORLD_SHAPE
{
    WORLD_SHAPE_EARTH,
    WORLD_SHAPE_DOUGHNUT,
    WORLD_SHAPE_FLAT,
    WORLD_SHAPE_URANUS,
    // dummy, used as end for counting
    WORLD_SHAPE_COUNT
};

#define k_MAX_PERSONALITY_LEN	20
#define k_NUM_MAP_PASSES		4
#define k_NUM_MAP_SETTINGS		2

//----------------------------------------------------------------------------
// Project imports
//----------------------------------------------------------------------------

#include "c3debug.h"            // Assert
#include "c3types.h"            // MBCHAR, sint..., uint...
#include "civarchive.h"         // CivArchive
#include "Civilisation.h"       // GENDER
#include "Utf8.h"
#include "Globals.h"            // MAPSIZE
#include "gstypes.h"            // PLAYER_INDEX
#include "MapPoint.h"           // MapPoint
#include "pointerlist.h"        // PointerList
#include "SimpleDynArr.h"       // SimpleDynamicArray
#include "gfx_options.h"        // for debugai
#include "pixelutils.h"         // pixelutils_OPAQUE

//----------------------------------------------------------------------------
// Class declarations
//----------------------------------------------------------------------------

class ProfileVar
{
public:
    ProfileVar(const char *name, PROF_VAR_TYPE type, sint32 *numValue,
               char *stringValue, bool visible, size_t capacity = 0)
    :
        m_name          (name),
        m_type          (type),
        m_numValue      (numValue),
        m_stringValue   (stringValue),
        m_visible       (visible),
        m_capacity      (capacity)
    { ; }

    const char *m_name;
    PROF_VAR_TYPE m_type;
    sint32 *m_numValue;
    char *m_stringValue;
    bool m_visible;
    size_t m_capacity;
};

class ProfileDB
{
private:
    sint32 m_nPlayers;

    sint32 m_ai_on;
    sint32 m_use_nice_start;
    sint32 m_use_map_plugin;
    sint32 m_use_ipx;

    sint32 m_setupRadius;
    sint32 m_powerPoints;
    sint32 m_difficulty;
    sint32 m_risklevel;

    sint32  m_genocide,
            m_trade,
            m_simplecombat,
            m_pollution,
            m_lineofsight;

    sint32  m_unitAnim,

            m_goodAnim,
            m_tradeAnim,

            m_waterAnim,
            m_libraryAnim,

            m_wonderMovies,
            m_bounceMessage,
            m_messageAdvice,
            m_tutorialAdvice,
            m_enemyMoves,
            m_revoltWarning,
            m_enemyIntrude,
            m_unitLostWarning,
            m_tradeLostWarning,
            m_cityLostWarning,
            m_autocenter;

    sint32  m_fullScreenMovies;
    sint32  m_showCityInfluence;
    sint32  m_showMapEdge;

    sint32  m_invulnerableTrade,
            m_fogOfWar,
            m_startType;

    sint32  m_autoSave;

    PLAYER_INDEX	m_playerNumber;

    sint32		m_civIndex;

    MBCHAR	m_gameName[_MAX_PATH];
    MBCHAR	m_LanguageDirectory[_MAX_PATH];
	MBCHAR m_fontCharset[_MAX_PATH];
    MBCHAR	m_leaderName[k_MAX_NAME_LEN];
    MBCHAR	m_civName[k_MAX_NAME_LEN];
    MBCHAR	m_saveNote[_MAX_PATH];
    GENDER	m_gender;

    sint32	m_isSaved;

    sint32	m_isScenario;

    sint32    m_noHumansOnHost;

    sint32	m_logPlayerStats;

    sint32	m_sfxVolume;
    sint32	m_voiceVolume;
    sint32	m_musicVolume;
	sint32 m_chatMaxLength;

    sint32    m_xWrap;
    sint32    m_yWrap;
    sint32    m_autoGroup;
    sint32    m_autoDeselect;
    sint32    m_autoSelectNext;
    sint32    m_autoSelectFirstUnit;
    sint32    m_autoTurnCycle;
    sint32    m_combatLog;

    sint32	m_useLeftClick;

    sint32	m_showZoomedCombat;
    sint32	m_useFingerprinting;
    sint32	m_useRedbookAudio;
    sint32	m_requireCD;
    sint32	m_protected;
    sint32	m_tryWindowsResolution;
    sint32	m_useDirectXBlitter;
    sint32	m_screenResWidth;
    sint32	m_screenResHeight;

    sint32	m_zoomedCombatAlways;

    sint32    m_attackEveryone;
    sint32    m_nonRandomCivs; //1

    MBCHAR	m_gameWatchDirectory[_MAX_PATH];

    sint32    m_autoEndMultiple;

    sint32 m_wetdry, m_warmcold, m_oceanland, m_islandcontinent,
           m_homodiverse, m_goodcount;
    sint32   m_throneRoom;

    sint32 m_max_players;

    MAPSIZE m_mapSize;

    sint32 m_alienEndGame;

    sint32 m_allow_ai_settle_move_cheat;

    sint32 m_unitCompleteMessages;
    sint32 m_nonContinuousUnitCompleteMessages;

    sint32 m_debugSlic;
    sint32 m_debugSlicEvents;

    sint32 m_dontKillMessages;
    sint32 m_aiPopCheat;

    sint32 m_showCityNameAlpha;
    sint32 m_showArmyNames; //emod1
    sint32 m_showTradeRoutes;

    sint32 m_unitSpeed;
    sint32 m_mouseSpeed;

    sint32 m_leftHandedMouse;

    sint32 m_cityBuiltMessage;
    sint32 m_useAttackMessages;

    sint32 m_useOldRegisterClick;
    sint32 m_useCTP2Mode;

    SimpleDynamicArray<double> *m_map_settings[k_NUM_MAP_PASSES];
    char m_ai_personality[k_MAX_PLAYERS][k_MAX_PERSONALITY_LEN+1];
    char m_map_plugin_name[k_NUM_MAP_PASSES][MAX_PATH];
    sint32 m_is_diplomacy_log_on;
    sint32 m_cheat_age;

    sint32 m_autoSwitchTabs;
    sint32 m_showPoliticalBorders;
    sint32 m_moveHoldTime;

    sint32 m_battleSpeed;

    sint32 m_showEnemyHealth;  //emod1 - already here but implementing a scenario editor switch
    sint32 m_scrollDelay;
    sint32 m_edgeScroll;
    sint32 m_wasdScroll;
    sint32 m_dragScroll;
    sint32 m_wheelZoom;
    sint32 m_rightClickMove;
    sint32 m_continentsMap;
    sint32 m_showTileYields;
    sint32 m_spreadStarts;
    sint32 m_fairStarts;
    sint32 m_mapFullResolution;
    sint32 m_mouseScrollIntervalMs;
    sint32 m_keyboardScrollSteps;
    sint32 m_wheelScrollLines;
    sint32 m_mapWheelScrollSteps;
    sint32 m_recordReplay;

    static const sint32 k_DEFAULT_MOUSE_SCROLL_INTERVAL_MS = 20;
    // For DirectX, set KeyboardScrollSteps=8 in userprofile-utf8.txt for smoother scrolling.
    static const sint32 k_DEFAULT_KEYBOARD_SCROLL_STEPS = 1;
    static const sint32 k_MAX_KEYBOARD_SCROLL_STEPS = 8;

    sint32 m_autoRenameCities;
    sint32 m_autoOpenCityWindow;

    sint32 m_endTurnSound;
    sint32 m_rightClickClose;
    sint32 m_hideButtonForNet;

    sint32 m_enableLogs;
	sint32 m_logSizeKB;
	MBCHAR m_logFormat[4] = "TXT";

    sint32 m_displayUnits;
    sint32 m_displayCities;
    sint32 m_displayBorders;
    sint32 m_displayFilter;
    sint32 m_displayTrade;
    sint32 m_displayTerrain;
    sint32 m_displayPolitical;
    sint32 m_displayCapitols;
    sint32 m_displayRelations;

    sint32 m_forest;
    sint32 m_grass;
    sint32 m_plains;
    sint32 m_desert;
    sint32 m_whitePercent;
    sint32 m_brownPercent;
    sint32 m_temperatureRangeAdjust;
    double m_land;
    double m_continent;
    double m_homogenous;
    sint32 m_richness;

    /// Close message box when clicking the eyepoint.
    sint32 m_closeEyepoint;
    /// The # to use when opening colors#.txt.
    sint32 m_colorSet;
    /// Show cost and effects of expensive actions.
    sint32 m_showExpensive;
    /// Show order button when any unit is capable.
    sint32 m_showOrderUnion;
    /// Add the most recent messages at the top.
    sint32 m_recentAtTop;
    /// Data directory "include" path(s)
    MBCHAR m_ruleSets[MAX_PATH];
    /// Opens/selects a city instead of an army.
    sint32 m_cityClick;
    /// End turn even if there are empty build queues (human player only)
    sint32 m_endTurnWithEmptyBuildQueues;
    /// Allow the application to run in the background with autoturn
    sint32 m_runInBackground;
    /// Automatically expiry treaties after a number of turns
    sint32 m_autoExpireTreatyTurn;
    /// Enable city capture options pop-up
    sint32 m_cityCaptureOptions;  //emod1
    /// Enable unit upgrade
    sint32 m_upgrade;
    /// Smooth the borders instead of diplaying square borders
    sint32 m_smoothBorders;
    /// emod new profile options
    /// enables civ flags
    sint32 m_CivFlags;
    /// adds population defense to AI cities
    sint32 m_AICityDefenderBonus;
    /// after entrenching chance barbs makes cities
    sint32 m_BarbarianCities;
    /// increased unhapiness for city's with differnt culture owners
    sint32 m_SectarianHappiness;
    /// when city revolts population dies
    sint32 m_RevoltCasualties;
    /// when city revolts it may spawn barbarians
    sint32 m_RevoltInsurgents;
    /// chance barabarians make a camp tileimp
    sint32 m_BarbarianCamps;
    /// chance barbarians will reproduce
    sint32 m_BarbarianSpawnsBarbarian;
    /// sinking flag enabled?
    /// ai ships don't sink
    sint32 m_AINoSinking;
    /// gold unit support
    sint32 m_GoldPerUnitSupport;
    /// gold per city
    sint32 m_GoldPerCity;
    /// empty ai units spawn cheapest unit
    sint32 m_AIMilitiaUnit;
    /// human player cant create settlers
    sint32 m_OneCityChallenge;
    /// energy demand-supply ratio affects production and gold
    sint32 m_NRG;
    /// Show army goals
    sint32 m_debugai;   //emod1
    /// Destroyed cities leave ruins
    sint32 m_ruin;
    /// Disables the city limit
    sint32 m_NoCityLimit;
    /// Shows the path along that a city governor would build a road
    sint32 m_DebugCityAstar;
    /// Enable new combat
    sint32 m_newcombat;
    /// Enable no goody huts
    sint32 m_noGoodyHuts;
    /// Enable random map settings (wet/dry, warm/cold etc.)
    sint32 m_randomCustomMap;
    /// Starting age in single player only
    sint32 m_spStartingAge;
    /// Ending age in single player only
    sint32 m_spEndingAge;
    /// Show what a city is producing under it's name
    sint32 m_showCityProduction;
    /// Swtich between windowed and fullscreen mode
    sint32 m_windowedMode;
    /// Sleeping units automatically board
    sint32 m_sleepingUnitsBoard;
    /// Minimap size in percent of the screen height (33: a third)
    sint32 m_minimapPercent;
    /// Play the intro movie at startup (the nointromovie command line
    /// option skips it too)
    sint32 m_playIntroMovie;
    /// ctp2-redux: sharp integer scaling of the picture: -1 off (the
    /// resolution is stretched to the screen), 0 automatic, 1 to 4 fixed
    sint32 m_displayScale;

	/// UDP port for LAN discovery and game traffic; the launch override is not saved.
	sint32 m_networkPort;
	MBCHAR m_lastLanAddress[k_MAX_NAME_LEN];
	static sint32 s_networkPortOverride;

    PointerList<ProfileVar> *m_vars;
    BOOL m_loadedFromTutorial;
    // ListSort positions are persistent. Append new lists at the end.
    struct ListSortEntry
    {
        const char *name;
        sint32 value;
    };
    ListSortEntry m_listSort[15] = {
        {"SortUnitStats", 0}, {"SortUnitTactical", 0}, {"SortUnitAdvice", 0},
        {"SortCityResources", 0}, {"SortCityStatus", 0}, {"SortCitySpecialists", 0},
        {"SortBuildUnits", 0}, {"SortBuildBuildings", 0}, {"SortBuildWonders", 0},
        {"SortTradeMarket", 0}, {"SortTradeExport", 0}, {"SortTradeImport", 0},
        {"SortWonders", 0}, {"SortAdvances", 0}, {"SortMainframes", 0},
    };

    BOOL m_dontSave;

	template<size_t N>
	void StringVar(const char *name, char (&field)[N])
	{
		m_vars->AddTail(new ProfileVar(name, PV_STRING, NULL, field, false, N));
	}

	template<size_t N>
	static void safe_strcpy(char (&dst)[N], const char *src)
	{
		if (!src || dst == src) return;
		const size_t length = strlen(src);
		if (length < N && Utf8::Valid(src, length) && !strpbrk(src, "\r\n"))
			memmove(dst, src, length + 1);
	}

public:
    ProfileDB();
    ~ProfileDB();
    BOOL Init(BOOL forTutorial);

    void DefaultSettings();

    PointerList<ProfileVar> *GetVars() { return m_vars; }

    BOOL IsAIOn() const { return m_ai_on; }
    void SetAI(BOOL on) { m_ai_on = on; }

    BOOL IsUseNiceStart() const { return m_use_nice_start; }
    BOOL UseMapPlugin() const { return m_use_map_plugin; }
    const char *MapPluginName(sint32 pass) const { return m_map_plugin_name[pass]; }
    BOOL UseIPX() const { return m_use_ipx; }
    sint32 SetupRadius() const { return m_setupRadius; }
    sint32 PowerPoints() const { return m_powerPoints; }

    const char *GetPersonality(sint32 m_ai_num);

    BOOL Parse(FILE *file);

    void Var(const char *name, PROF_VAR_TYPE type, sint32 *numValue,
             char *stringValue, bool visible = true);
    void Save();
	const MBCHAR *GetFontCharset() const { return m_fontCharset; }
	sint32 GetChatMaxLength() const;

    sint32 GetValueByName(const char *name) const;
    void SetValueByName(const char *name, sint32 value);

    //Added by Martin Gühmann to avoid an assert if NumPlayer is under the maximum supported players.
    void SetNPlayers(uint32 n)                          { Assert((n > 1) && (n <= k_MAX_PLAYERS)); m_nPlayers = n; }

    void SetLeaderName(MBCHAR const *name)              { safe_strcpy(m_leaderName, name); }
    void SetCivName(MBCHAR const *name)                 { safe_strcpy(m_civName, name); }
    void SetSaveNote(MBCHAR const * note)               { safe_strcpy(m_saveNote, note); }
    void SetIsSaved(BOOL isSaved)                       { m_isSaved = isSaved; }
    void SetGameName(MBCHAR const * name)               { safe_strcpy(m_gameName, name); }
    void SetLanguageDirectory(MBCHAR const * lanDir)    { safe_strcpy(m_LanguageDirectory, lanDir); }

    void SetCivIndex(sint32 civ)                        { m_civIndex = civ; }
    void SetPlayerIndex(PLAYER_INDEX index)             { m_playerNumber = index; }
    void SetGender(GENDER gender)                       { m_gender = gender; }

    void SetMapSize(MAPSIZE size)                       { m_mapSize = size; }

    void SetDifficulty(uint32 x);
    void SetRiskLevel(uint32 x)                         { Assert((x>=0) && (x<5)); m_risklevel = x; }
    void SetPowerPoints(sint32 powerPoints)             { m_powerPoints = powerPoints; }

    void SetGenocideRule(BOOL rule);
    void SetTradeRule(BOOL rule)                        { m_trade = rule; }
    void SetSimpleCombatRule(BOOL rule)                 { m_simplecombat = rule; }
    void SetPollutionRule(BOOL rule);
    void SetLineOfSightRule(BOOL rule)                  { m_lineofsight = rule; }

    void SetUnitAnim(BOOL val)                          { m_unitAnim = val; }
    void SetGoodAnim(BOOL val)                          { m_goodAnim = val; }

    void SetTradeAnim(BOOL val)                         { m_tradeAnim = val; }

    void SetLibraryAnim(BOOL val)                       { m_libraryAnim = val; }
    void SetWonderMovies(BOOL val)                      { m_wonderMovies = val; }
    void SetBounceMessage(BOOL val)                     { m_bounceMessage = val; }
    void SetMessageAdvice(BOOL val)                     { m_messageAdvice = val; }

    void SetTutorialAdvice(BOOL val);
    void SetEnemyMoves(BOOL val)                        { m_enemyMoves = val; }
    void SetRevoltWarning(BOOL val)                     { m_revoltWarning = val; }
    void SetEnemyIntrude(BOOL val)                      { m_enemyIntrude = val; }
    void SetUnitLostWarning(BOOL val)                   { m_unitLostWarning = val; }
    void SetTradeLostWarning(BOOL val)                  { m_tradeLostWarning = val; }
    void SetCityLostWarning(BOOL val)                   { m_cityLostWarning = val; }
    void SetAutoCenter(BOOL val)                        { m_autocenter = val; }

    void SetInvulnerableTrade(BOOL val)                 { m_invulnerableTrade = val; }
    void SetFogOfWar(BOOL val)                          { m_fogOfWar = val; }
    void SetStartType(BOOL val)                         { m_startType = val; }

    void SetFullScreenMovies(BOOL val)                  { m_fullScreenMovies = val; }
    void SetShowCityInfluence(BOOL val)                 { m_showCityInfluence = val; }
    void SetShowMapEdge(BOOL val)                       { m_showMapEdge = val; }
    void SetIsScenario(BOOL val)                        { m_isScenario = val; }

    void SetAutoSave(BOOL on)                           { m_autoSave = on; }
    void SetXWrap(BOOL on)                              { m_xWrap = on; }
    void SetYWrap(BOOL on)                              { m_yWrap = on; }
    void SetAutoGroup(BOOL on)                          { m_autoGroup = on; }
    void SetAutoDeselect(BOOL on)                       { m_autoDeselect = on; }
    void SetAutoSelectNext(BOOL on)                     { m_autoSelectNext = on; }

    void SetSFXVolume(sint32 vol);
    void SetVoiceVolume(sint32 vol);
    void SetMusicVolume(sint32 vol);
    void SetCombatLog(BOOL on)                          { m_combatLog = on; }

    void SetUseLeftClick( BOOL on )                     { m_useLeftClick = on; }

    void SetShowZoomedCombat(BOOL show)                 { m_showZoomedCombat = show; }
    void SetUseFingerprinting(BOOL use)                 { m_useFingerprinting = use; }
    void SetUseRedbookAudio(BOOL use)                   { m_useRedbookAudio = use; }
    void SetRequireCD(BOOL require)                     { m_requireCD = require; }
    void SetProtected(BOOL pro)                         { m_protected = pro; }
    void SetTryWindowsResolution(BOOL tryIt)            { m_tryWindowsResolution = tryIt; }
#ifdef __AUI_USE_SDL__
    void SetUseDirectXBlitter(BOOL tryIt)               { m_useDirectXBlitter = FALSE; (void)tryIt; } // disabled on SDL
#else
    void SetUseDirectXBlitter(BOOL tryIt)               { m_useDirectXBlitter = tryIt; }
#endif
    void SetScreenResWidth(sint32 width)                { m_screenResWidth = width; }
    void SetScreenResHeight(sint32 height)              { m_screenResHeight = height; }

    void SetAttackEveryone(BOOL on)                     { m_attackEveryone = on; }
    void SetAutoSelectFirstUnit(BOOL on)                { m_autoSelectFirstUnit = on; }
    void SetGameWatchDirectory(MBCHAR *dir)             { safe_strcpy(m_gameWatchDirectory, dir); }
    void SetAutoTurnCycle(BOOL on)                      { m_autoTurnCycle = on; }
    void SetNonRandomCivs(BOOL on)                      { m_nonRandomCivs = on; } //2

    void SetZoomedCombatAlways(BOOL on)                 { m_zoomedCombatAlways = on; }
    void SetAutoEndMultiple(BOOL on)                    { m_autoEndMultiple = on; }

    void SetWetDry(sint32 x)                            { m_wetdry = x; }
    void SetWarmCold(sint32 x)                          { m_warmcold = x; }
    void SetOceanLand(sint32 x)                         { m_oceanland = x; }
    void SetIslandContinent(sint32 x)                   { m_islandcontinent = x; }
    void SetHomoDiverse(sint32 x)                       { m_homodiverse = x; }
    void SetGoodCount(sint32 x)                         { m_goodcount = x; }

    void SetThroneRoom(BOOL throneRoom)                 { m_throneRoom = throneRoom; }

    void SetMaxPlayers(sint32 max)                      { m_max_players = max; }
	void SetAlienEndGame(BOOL on);
    void SetAllowAISettleMoveCheat(BOOL on)             { m_allow_ai_settle_move_cheat = on; }
    void SetAllUnitCompleteMessages(BOOL on)            { m_unitCompleteMessages = on; }
    void SetNonContinuousUnitCompleteMessages(BOOL on)  { m_nonContinuousUnitCompleteMessages = on; }

    void SetShowCityNameAlpha(uint32 alpha)             { m_showCityNameAlpha = alpha; }
    void SetShowArmyNames(BOOL on)                      { m_showArmyNames = on; }
    void SetShowTradeRoutes(BOOL on)                    { m_showTradeRoutes = on; }

    void SetMoveHoldTime(sint32 t)                      { m_moveHoldTime = t; }

    void SetUnitSpeed(sint32 speed)                     { m_unitSpeed = speed; }
    void SetMouseSpeed(sint32 speed)                    { m_mouseSpeed = speed; }

    void SetLeftHandedMouse(BOOL lefty)                 { m_leftHandedMouse = lefty; }

    void SetCityBuiltMessage(BOOL on)                   { m_cityBuiltMessage = on; }

    void SetDontSave(BOOL on)                           { m_dontSave = on; }

    void SetAutoSwitchTabs(BOOL on)                     { m_autoSwitchTabs = on; }

    void SetShowPoliticalBorders(BOOL on)               { m_showPoliticalBorders = on; }

    void SetEndTurnSound(BOOL on)                       { m_endTurnSound = on;}

    void SetDisplayUnits(BOOL on)                       { m_displayUnits = on;}
    void SetDisplayCities(BOOL on)                      { m_displayCities = on;}
    void SetDisplayBorders(BOOL on)                     { m_displayBorders = on;}
    void SetDisplayFilter(BOOL on)                      { m_displayFilter = on;}
    void SetDisplayTrade(BOOL on)                       { m_displayTrade = on;}
    void SetDisplayTerrain(BOOL on)                     { m_displayTerrain = on;}
    void SetDisplayPolitical(BOOL on)                   { m_displayPolitical = on;}
    void SetDisplayCapitols(BOOL on)                    { m_displayCapitols = on;}
    void SetDisplayRelations(BOOL on)                   { m_displayRelations = on;}
    void SetRunInBackground(BOOL on)                    { m_runInBackground = on;}
    void SetShowCivFlags(BOOL on)                       { m_CivFlags = on; }
    void SetCityCaptureOptions(BOOL on);
    void SetShowSmooth(BOOL on)                         { m_smoothBorders = on; }
	void SetOneCity(BOOL on);
	void SetRevoltInsurgents(BOOL on);
    void SetAICityDefenderBonus(BOOL on)                { m_AICityDefenderBonus = on; }
    void SetBarbarianCities(BOOL on)                    { m_BarbarianCities = on; }
    void SetSectarianHappiness(BOOL on)                 { m_SectarianHappiness = on; }
	void SetRevoltCasualties(BOOL on);
    void SetBarbarianCamps(BOOL on)                     { m_BarbarianCamps = on; }
	void SetBarbarianSpawnsBarbarian(BOOL on);
    void SetAINoSinking(BOOL on)                        { m_AINoSinking = on; }
	void SetGoldPerUnitSupport(BOOL on);
	void SetGoldPerCity(BOOL on);
    void SetAIMilitiaUnit(BOOL on)                      { m_AIMilitiaUnit = on; }
    void SetNRG(BOOL on)                                { m_NRG = on; }
    void SetEnemyHealth(BOOL on)                        { m_showEnemyHealth = on; }  //emod2 - implementing a scenario editor switch
    void SetCityLeavesRuins(BOOL on)                    { m_ruin = on; }
    void SetDebugAI(BOOL on)                            { m_debugai = on; }
	void SetNoCityLimit(BOOL on);
	void SetUpgrade(BOOL on);
	void SetNewCombat(BOOL on);
    void SetNoGoodyHuts(BOOL on)                        { m_noGoodyHuts = on; }
    void SetRandomCustomMap(BOOL on)                    { m_randomCustomMap = on; }
    void SetSPStartingAge(sint32 x)                     { m_spStartingAge = x; }
    void SetSPEndingAge(sint32 x)                       { m_spEndingAge = x; }
    void SetShowCityProduction(BOOL on)                 { m_showCityProduction = on; }

    void SetWindowedMode(BOOL val)                      { m_windowedMode = val; }
    void SetSleepingUnitsBoard(BOOL val)                { m_sleepingUnitsBoard = val; }
    void SetMinimapPercent(sint32 val)                  { m_minimapPercent = val; }
    void SetPlayIntroMovie(BOOL val)                    { m_playIntroMovie = val; }
    void SetDisplayScale(sint32 scale)                  { m_displayScale = scale; }

    sint32      GetNPlayers() const             { return m_nPlayers; }

    MAPSIZE     GetMapSize() const              { return m_mapSize; }
    sint32      GetDifficulty() const           { return m_difficulty; }
    sint32      GetRiskLevel() const            { return m_risklevel; }

    MBCHAR      *GetLeaderName()                { return m_leaderName; }
    MBCHAR      *GetCivName()                   { return m_civName; }
    MBCHAR      *GetSaveNote()                  { return m_saveNote; }
    BOOL        IsSaved() const                 { return m_isSaved; }
    MBCHAR      *GetGameName()                  { return m_gameName; }
    MBCHAR      *GetLanguageDirectory()         { return m_LanguageDirectory; }
    sint32      GetCivIndex() const             { return m_civIndex; }

    PLAYER_INDEX    GetPlayerIndex() const      { return m_playerNumber; }
    GENDER      GetGender() const               { return m_gender; }

    sint32      GetSFXVolume() const            { return m_sfxVolume; }
    sint32      GetVoiceVolume() const          { return m_voiceVolume; }
    sint32      GetMusicVolume() const          { return m_musicVolume; }

    BOOL        IsGenocideRule() const          { return m_genocide; }
    BOOL        IsTradeRule() const             { return m_trade; }
    BOOL        IsSimpleCombatRule() const      { return m_simplecombat; }
    BOOL        IsPollutionRule() const         { return m_pollution; }
    BOOL        IsLineOfSightRule() const       { return m_lineofsight; }

    BOOL        IsUnitAnim() const              { return m_unitAnim; }
    BOOL        IsGoodAnim() const              { return m_goodAnim; }

    BOOL        IsTradeAnim() const             { return m_tradeAnim; }
    BOOL        IsWaterAnim() const             { return m_waterAnim; }
    BOOL        IsLibraryAnim() const           { return m_libraryAnim; }
    BOOL        IsWonderMovies() const          { return m_wonderMovies; }
    BOOL        IsBounceMessage() const         { return m_bounceMessage; }
    BOOL        IsMessageAdvice() const         { return m_messageAdvice; }
    BOOL        IsTutorialAdvice() const        { return m_tutorialAdvice; }
    BOOL        IsEnemyMoves() const            { return m_enemyMoves; }
    BOOL        IsRevoltWarning() const         { return m_revoltWarning; }
    BOOL        IsEnemyIntrude() const          { return m_enemyIntrude; }
    BOOL        IsUnitLostWarning() const       { return m_unitLostWarning; }
    BOOL        IsTradeLostWarning() const      { return m_tradeLostWarning; }
    BOOL        IsCityLostWarning() const       { return m_cityLostWarning; }
    BOOL        IsAutoCenter()const             { return m_autocenter; }

    BOOL        IsInvulnerableTrade(void) const { return m_invulnerableTrade; }
    BOOL        IsFogOfWar(void) const          { return m_fogOfWar; }
    BOOL        IsStartType(void) const         { return m_startType; }

    BOOL        IsFullScreenMovies(void) const  { return m_fullScreenMovies; }
    BOOL        IsShowCityInfluence(void) const { return m_showCityInfluence; }
    BOOL        IsShowMapEdge(void) const       { return m_showMapEdge; }

    void SetCheatAge(const sint32 age)
    {
        m_cheat_age = age;
    }

    BOOL        GetCheatAge(sint32 &age)
    {
#ifdef _DEBUG
        age = m_cheat_age;
        return 0 < m_cheat_age;
#else
        age = 0;
        return FALSE;
#endif
    }

    BOOL        IsScenario() const              { return m_isScenario; }

    BOOL        IsAutoSave() const              { return m_autoSave;}
    BOOL        NoHumanPlayersOnHost() const    { return m_noHumansOnHost; }

    BOOL        LogPlayerStats() const          { return m_logPlayerStats; }

    BOOL        IsYWrap() const                 { return m_yWrap; }
    BOOL        IsXWrap() const                 { return m_xWrap; }
    BOOL        IsAutoGroup() const             { return m_autoGroup; }
    BOOL        IsAutoDeselect() const          { return m_autoDeselect; }
    BOOL        IsAutoSelectNext() const        { return m_autoSelectNext; }
    BOOL        IsCombatLog() const             { return m_combatLog; }

    BOOL        IsUseLeftClick() const          { return m_useLeftClick; }

    BOOL        IsShowZoomedCombat() const      { return m_showZoomedCombat; }
    BOOL        IsUseFingerprinting() const     { return m_useFingerprinting; }
    BOOL        IsUseRedbookAudio() const       { return m_useRedbookAudio; }

#ifdef _BFR_
    BOOL        IsRequireCD() const             { return FALSE; }
#else
    BOOL        IsRequireCD() const             { return m_requireCD; }
#endif

#ifdef _BFR_
    BOOL        IsProtected() const             { return FALSE; }
#else
    BOOL        IsProtected() const             { return m_protected; }
#endif

    BOOL        IsTryWindowsResolution() const  { return m_tryWindowsResolution; }
#ifdef __AUI_USE_SDL__
    BOOL        IsUseDirectXBlitter() const     { return FALSE; }
#else
    BOOL        IsUseDirectXBlitter() const     { return m_useDirectXBlitter; }
#endif
    sint32      GetScreenResWidth() const       { return m_screenResWidth; }
    sint32      GetScreenResHeight() const      { return m_screenResHeight; }

    BOOL        IsAttackEveryone() const        { return m_attackEveryone; }
    BOOL        IsAutoSelectFirstUnit() const   { return m_autoSelectFirstUnit; }
    BOOL        IsAutoTurnCycle() const         { return m_autoTurnCycle; }
    BOOL        IsNonRandomCivs() const         { return m_nonRandomCivs; } //3
    BOOL        IsZoomedCombatAlways() const    { return m_zoomedCombatAlways; }
    BOOL        IsAutoEndMulitpleTurns() const  { return m_autoEndMultiple; }
    const double     *GetMapSettings(sint32 pass, sint32 &count);

    WORLD_SHAPE GetWorldShape(void) const
    {
        if (m_xWrap)
        {
            return (m_yWrap) ? WORLD_SHAPE_DOUGHNUT : WORLD_SHAPE_EARTH;
        }
        else
        {
            return (m_yWrap) ? WORLD_SHAPE_URANUS   : WORLD_SHAPE_FLAT;
        }
    };

    MBCHAR      *GetGameWatchDirectory(void)    { return m_gameWatchDirectory; }

    sint32      GetWetDry()                     { return m_wetdry; }
    sint32      GetWarmCold()                   { return m_warmcold; }
    sint32      GetOceanLand()                  { return m_oceanland; }
    sint32      GetIslandContinent()            { return m_islandcontinent; }
    sint32      GetHomoDiverse()                { return m_homodiverse; }
    sint32      GetGoodCount()                  { return m_goodcount; }

    BOOL        IsThroneRoom()                  { return m_throneRoom; }

    sint32      GetMaxPlayers()                 { return m_max_players; }

    BOOL        IsAlienEndGameOn() const        { return m_alienEndGame; }
    BOOL        AllowAISettleMoveCheat() const  { return m_allow_ai_settle_move_cheat; }
    BOOL        IsDiplomacyLogOn() const        { return m_is_diplomacy_log_on; }
    void        SetDiplmacyLog(BOOL b);
    BOOL        IsAllUnitCompleteMessages() const { return m_unitCompleteMessages; }
    BOOL        IsNonContinuousUnitCompleteMessages() const { return m_nonContinuousUnitCompleteMessages; }

    BOOL        IsDebugSlic() const             { return m_debugSlic; }
    BOOL        IsDebugSlicEvents() const       { return m_debugSlicEvents; }

    BOOL        DontKillMessages() const        { return m_dontKillMessages; }
    BOOL        AIPopCheat() const              { return m_aiPopCheat; }

    uint32      GetShowCityNameAlpha()          { return m_showCityNameAlpha != 1 ? m_showCityNameAlpha : pixelutils_OPAQUE; }
    BOOL        GetShowTradeRoutes()            { return m_showTradeRoutes; }

    sint32      GetUnitSpeed(void)              { return m_unitSpeed; }
    sint32      GetMouseSpeed(void)             { return m_mouseSpeed; }

    sint32      GetLeftHandedMouse(void)        { return m_leftHandedMouse; }

    sint32      GetCityBuiltMessage(void)       { return m_cityBuiltMessage; }

    BOOL        GetUseAttackMessages(void)      { return m_useAttackMessages; }
    BOOL        GetUseOldRegisterClick(void)    { return m_useOldRegisterClick; }
    BOOL        IsUseCTP2Mode(void)             { return m_useCTP2Mode; }

    sint32      GetMoveHoldTime()               { return m_moveHoldTime; }

    sint32      GetBattleSpeed()                { return m_battleSpeed; }

    BOOL GetAutoSwitchTabs()                    { return m_autoSwitchTabs; }
    BOOL GetShowPoliticalBorders()              { return m_showPoliticalBorders; }

    sint32 GetScrollDelay()                     { return m_scrollDelay; }
    BOOL   IsEdgeScroll() const                 { return m_edgeScroll; }
    BOOL   IsWASDScroll() const                 { return m_wasdScroll; }
    BOOL   IsDragScroll() const                 { return m_dragScroll; }
    BOOL   IsWheelZoom() const                  { return m_wheelZoom; }
    BOOL   IsRightClickMove() const             { return m_rightClickMove; }
    BOOL   IsContinentsMap() const              { return m_continentsMap; }
    BOOL   IsShowTileYields() const             { return m_showTileYields; }
    void   SetShowTileYields(BOOL on)           { m_showTileYields = on; }
    BOOL   IsSpreadStarts() const               { return m_spreadStarts; }
    BOOL   IsFairStarts() const                 { return m_fairStarts; }
    BOOL   IsMapFullResolution() const          { return m_mapFullResolution; }
    sint32 GetMouseScrollIntervalMs() const
    {
        return m_mouseScrollIntervalMs > 0 ? m_mouseScrollIntervalMs : k_DEFAULT_MOUSE_SCROLL_INTERVAL_MS;
    }
    sint32 GetWheelScrollLines() const
    {
        return m_wheelScrollLines >= 1 && m_wheelScrollLines <= 10 ? m_wheelScrollLines : 1;
    }
    sint32 GetMapWheelScrollSteps() const
    {
        return m_mapWheelScrollSteps >= 1 && m_mapWheelScrollSteps <= 10 ? m_mapWheelScrollSteps : 1;
    }
    sint32 GetKeyboardScrollSteps() const
    {
        // Limit each batch so the UI can process key releases promptly.
        return m_keyboardScrollSteps > 0 && m_keyboardScrollSteps <= k_MAX_KEYBOARD_SCROLL_STEPS
            ? m_keyboardScrollSteps : k_DEFAULT_KEYBOARD_SCROLL_STEPS;
    }
    BOOL   IsRecordReplay() const               { return m_recordReplay; }
    BOOL GetShowEnemyHealth()                   { return m_showEnemyHealth; } //emod3
    BOOL GetDebugAI()                           { return m_debugai; }   //emod3

    BOOL GetAutoRenameCities()                  { return m_autoRenameCities; }
    BOOL GetAutoOpenCityWindow()                { return m_autoOpenCityWindow; }
    BOOL GetEndTurnSound()                      { return m_endTurnSound; }

    BOOL GetHideButtonForNet()                 { return m_hideButtonForNet; }
    BOOL GetRightClickClose()                   { return m_rightClickClose; }
    void SetRightClickClose(BOOL on)            { m_rightClickClose = on; }

    BOOL GetDisplayUnits()                      { return m_displayUnits; }
    BOOL GetDisplayCities()                     { return m_displayCities; }
    BOOL GetDisplayBorders()                    { return m_displayBorders; }
    BOOL GetDisplayFilter()                     { return m_displayFilter; }
    BOOL GetDisplayTrade()                      { return m_displayTrade; }
    BOOL GetDisplayTerrain()                    { return m_displayTerrain; }
    BOOL GetDisplayPolitical()                  { return m_displayPolitical; }
    BOOL GetDisplayCapitols()                   { return m_displayCapitols; }
    BOOL GetDisplayRelations()                  { return m_displayRelations; }
    BOOL GetEnableLogs()                        { return m_enableLogs; }
	sint32 GetLogSizeKB() const                 { return m_logSizeKB; }
	bool UseCsvLog() const                     { return m_logFormat[0] == 'C'; }
    MBCHAR const *  GetRuleSets(void) const     { return m_ruleSets; };

    void SetPercentForest(sint32 forest)        { m_forest = forest; }
    void SetPercentGrass(sint32 grass)          { m_grass = grass; }
    void SetPercentPlains(sint32 plains)        { m_plains = plains; }
    void SetPercentDesert(sint32 desert)        { m_desert = desert; }
    void SetPercentWhite(sint32 white)          { m_whitePercent = white; }
    void SetPercentBrown(sint32 brown)          { m_brownPercent = brown; }
    void SetTemperatureRangeAdjust(sint32 adjust) { m_temperatureRangeAdjust = adjust; }
    void SetPercentLand(double land)            { m_land = land; }
    void SetPercentContinent(double continent)  { m_continent = continent; }
    void SetHomogenous(sint32 homogenous)       { m_homogenous = double(homogenous)/100.0f; }
    void SetPercentRichness(sint32 richness)    { m_richness = richness; }
    void SetWorldShape(WORLD_SHAPE const & shape)
    {
        Assert((0 <= shape) && (shape < WORLD_SHAPE_COUNT));
        m_xWrap = (WORLD_SHAPE_DOUGHNUT == shape) || (WORLD_SHAPE_EARTH  == shape);
        m_yWrap = (WORLD_SHAPE_DOUGHNUT == shape) || (WORLD_SHAPE_URANUS == shape);
    };

    sint32 PercentForest()                      { return m_forest; }
    sint32 PercentGrass()                       { return m_grass; }
    sint32 PercentPlains()                      { return m_plains; }
    sint32 PercentDesert()                      { return m_desert; }
    sint32 PercentWhite()                       { return m_whitePercent; }
    sint32 PercentBrown()                       { return m_brownPercent; }
    sint32 TemperatureRangeAdjust()             { return m_temperatureRangeAdjust; }
    double PercentLand()                        { return m_land; }
    double PercentContinent()                   { return m_continent; }
    double PercentHomogenous()                  { return m_homogenous; }
    sint32 PercentRichness()                    { return m_richness; }
	sint32 GetNetworkPort() const;
	const MBCHAR *GetLastLanAddress() const { return m_lastLanAddress; }
	void SetLastLanAddress(const MBCHAR *address);
	static void SetNetworkPortOverride(sint32 port) { s_networkPortOverride = port; }

    BOOL    IsRunInBackground()                 { return m_runInBackground; }
    BOOL    IsSmoothBorders()                   { return m_smoothBorders; } //emod3
    BOOL    GetShowArmyNames()                  { return m_showArmyNames; } //emod3
    BOOL    IsCityCaptureOptions()              { return m_cityCaptureOptions; } //emod3
    BOOL    IsRevoltInsurgents()                { return m_RevoltInsurgents; } //emod3
    BOOL    IsRevoltCasualties()                { return m_RevoltCasualties; } //emod3

//emod new profile flags later to be gameplay rules options
    BOOL    IsCivFlags()                        { return m_CivFlags; } //emod3
    BOOL    IsAICityDefenderBonus()             { return m_AICityDefenderBonus; }
    BOOL    IsBarbarianCities()                 { return m_BarbarianCities; }
    BOOL    IsSectarianHappiness()              { return m_SectarianHappiness; }
    BOOL    IsBarbarianCamps()                  { return m_BarbarianCamps; }
    BOOL    IsBarbarianSpawnsBarbarian()        { return m_BarbarianSpawnsBarbarian; } //emod3
    BOOL    IsAINoSinking()                     { return m_AINoSinking; }
    BOOL    IsGoldPerUnitSupport()              { return m_GoldPerUnitSupport; }
    BOOL    IsGoldPerCity()                     { return m_GoldPerCity; }
    BOOL    IsAIMilitiaUnit()                   { return m_AIMilitiaUnit; }
    BOOL    IsOneCityChallenge()                { return m_OneCityChallenge; }
    BOOL    IsNRG()                             { return m_NRG; }
    BOOL    GetCityLeavesRuins()                { return m_ruin; }
    BOOL    IsNoCityLimit()                     { return m_NoCityLimit; }
    BOOL    IsDebugCityAstar()                  { return m_DebugCityAstar; }
    BOOL    IsUpgrade()                         { return m_upgrade; }
    BOOL    IsNewCombat()                       { return m_newcombat; }
    BOOL    IsNoGoodyHuts()                     { return m_noGoodyHuts; }
    BOOL    IsRandomCustomMap()                 { return m_randomCustomMap; }
    sint32  GetSPStartingAge() const            { return m_spStartingAge; }
    sint32  GetSPEndingAge() const              { return m_spEndingAge; }
    BOOL    IsShowCityProduction()              { return m_showCityProduction; }

    BOOL    IsWindowedMode() const              { return m_windowedMode; }
    BOOL    IsSleepingUnitsBoard() const        { return m_sleepingUnitsBoard; }
    sint32  GetMinimapPercent() const           { return m_minimapPercent; }
    BOOL    IsPlayIntroMovie() const            { return m_playIntroMovie; }
    sint32  GetDisplayScale() const             { return m_displayScale; }
};

extern ProfileDB *g_theProfileDB;

#endif // __PROFILE_DB_H__
