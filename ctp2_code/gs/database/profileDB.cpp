//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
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
// - _DEBUG
//
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - You need two changes here for a profile option
//
// - Option added to enable viewing info on actions that are too expensive.
// - Option added to close a messagebox automatically on eyepoint clicking.
// - Option added to choose a color set.
// - Option added to select which order buttons are displayed for an army.
// - Option added to select message adding style (top or bottom).
// - Option added to include multiple data directories.
// - Replaced old civilisation database by new one. (Aug 20th 2005 Martin Gühmann)
// - Initialized local variables. (Sep 9th 2005 Martin Gühmann)
// - Option added to select whether an army is selected or a city is selected,
//   if both options are available. (Oct 8th 2005 Martin Gühmann)
// - DebugSlic and GoodAnim are now part of the advance options. (Oct 16th 2005 Martin Gühmann)
// - Added option to avoid an end turn if there are cities with empty build
//   queues. (Oct. 22nd 2005 Martin Gühmann)
// - Added option to allow end turn if the game runs in the background,
//   useful for automatic AI testing. (Oct. 22nd 2005 Martin Gühmann)
// - Options CityClick, EndTurnWithEmptyBuildQueues and RunInBackground
//   removed from advance options since they do not work. (May 21st 2006 Martin Gühmann)
// - Made automatic treaty ending an option.
// - Option added to select between square and smooth borders. (Feb 4th 2007 Martin Gühmann)
// - Added additional options, most to be implemented later
// - Implemented NRG - option to ccalculate energy ratio affecting production and demand
// - Added DebugAI option
// - Made the upgrade option show up in the debug version. (19-May-2007 Martin Gühmann)
// - Added debug pathing option for the city astar. (17-Jan-2008 Martin Gühmann)
// - Added a new combat option (28-Feb-2009 Maq)
// - Added a no goody huts option (20-Mar-2009 Maq)
// - Added random map settings option. (5-Apr-2009 Maq)
// - Cleaned up advanced options window by removing options already present
//	 in other windows. (10-Apr-2009 Maq)
// - Added start and end age options. (11-Apr-2009 Maq)
// - Added show city production under name option. (15-Apr-2009 Maq)
// - Added show political map button options. (6-Jul-2009 EPW)
// - Removed the AI specific rules from profile, since they already exist in
//   difficultyDB. (25-Jul-2009 Maq)
// -Added display capital stull (5-Jan-10 EPW)
// -Added display relations options (7-Jan-10 EPW)
//----------------------------------------------------------------------------

#include "c3.h"
#include "SavePath.h"
#include "profileDB.h"
#include "net_const.h"

#include "AgreementData.h"      // k_EXPIRATION_NEVER
#include "c3errors.h"
#include "Civilisation.h"
#include "CivPaths.h"           // g_civPaths
#include "Diffcly.h"
#include "DifficultyRecord.h"   // g_theDifficultyDB
#include "Diplomacy_Log.h"
#include "GameSettings.h"       // g_theGameSettings
#include "Globals.h"
#include "player.h"             // g_player
#include "soundmanager.h"       // g_soundManager
#include "StrDB.h"              // g_theStringDB
#include "Token.h"

extern Diplomacy_Log *      g_theDiplomacyLog;

namespace
{
const char                  kProfileFile[]              = "userprofile-utf8.txt";
// Anet2 UDP default: 0x52A1 + commapi_NET_PORTOFFSET (3) + 1.
sint32 const                DEFAULT_NETWORK_PORT        = 21157;
sint32 const                DEFAULT_LOG_SIZE_KB         = 64;
sint32 const                AUDIO_VOLUME_DEFAULT        = 8;
sint32 const                PLAYER_COUNT_DEFAULT        = 3;
sint32 const                PLAYER_COUNT_MAX_DEFAULT    = 16;
sint32 const                SLIDER_MIDDLE               = 5;

sint32 const                USE_UNKNOWN                 = 0;
}

sint32 ProfileDB::s_networkPortOverride = 0;

void ProfileDB::SetLastLanAddress(const MBCHAR *address)
{
	if (strlen(address) >= sizeof(m_lastLanAddress) || !strcmp(address, m_lastLanAddress))
		return;

	strcpy(m_lastLanAddress, address);
	Save();
}

sint32 ProfileDB::GetNetworkPort() const
{
	if (s_networkPortOverride > 0 && s_networkPortOverride <= 65535)
		return s_networkPortOverride;
	return m_networkPort > 0 && m_networkPort <= 65535 ? m_networkPort : DEFAULT_NETWORK_PORT;
}

ProfileDB::ProfileDB()
:
    m_nPlayers                          (PLAYER_COUNT_DEFAULT),
    m_ai_on                             (FALSE),
    m_use_nice_start                    (FALSE),
    m_use_map_plugin                    (FALSE),
    m_use_ipx                           (FALSE),
    m_setupRadius                       (0),
    m_powerPoints                       (0),
    m_difficulty                        (0),
    m_risklevel                         (0),
    m_genocide                          (FALSE),
    m_trade                             (FALSE),
    m_simplecombat                      (FALSE),
    m_pollution                         (FALSE),
    m_lineofsight                       (FALSE),
    m_unitAnim                          (FALSE),
    m_goodAnim                          (TRUE),
    m_tradeAnim                         (FALSE),
    m_waterAnim                         (FALSE),
    m_libraryAnim                       (FALSE),
    m_wonderMovies                      (FALSE),
    m_bounceMessage                     (FALSE),
    m_messageAdvice                     (FALSE),
    m_tutorialAdvice                    (FALSE),
    m_enemyMoves                        (TRUE),
    m_revoltWarning                     (FALSE),
    m_enemyIntrude                      (FALSE),
    m_unitLostWarning                   (FALSE),
    m_tradeLostWarning                  (FALSE),
    m_cityLostWarning                   (FALSE),
    m_autocenter                        (TRUE),
    m_fullScreenMovies                  (FALSE),
    m_showCityInfluence                 (FALSE),
    m_showMapEdge                       (FALSE),
    m_invulnerableTrade                 (FALSE),
    m_fogOfWar                          (FALSE),
    m_startType                         (FALSE),
    m_autoSave                          (FALSE),
    m_playerNumber                      (1),
    m_civIndex                          (PLAYER_COUNT_MAX_DEFAULT),
    m_gender                            (GENDER_MALE),
    m_isSaved                           (FALSE),
    m_isScenario                        (FALSE),
    m_noHumansOnHost                    (FALSE),
    m_logPlayerStats                    (FALSE),
    m_sfxVolume                         (AUDIO_VOLUME_DEFAULT),
    m_voiceVolume                       (AUDIO_VOLUME_DEFAULT),
    m_musicVolume                       (AUDIO_VOLUME_DEFAULT),
	m_chatMaxLength                     (k_DEFAULT_CHAT_LEN),
    m_xWrap                             (TRUE),
    m_yWrap                             (FALSE),
    m_autoGroup                         (FALSE),
    m_autoDeselect                      (FALSE),
    m_autoSelectNext                    (FALSE),
    m_autoSelectFirstUnit               (FALSE),
    m_autoTurnCycle                     (FALSE),
    m_combatLog                         (FALSE),
    m_useLeftClick                      (FALSE),
    m_showZoomedCombat                  (FALSE),
    m_useFingerprinting                 (FALSE),
    m_useRedbookAudio                   (FALSE),
    m_requireCD                         (FALSE),
    m_protected                         (FALSE),
	m_tryWindowsResolution              (TRUE),
#ifdef __AUI_USE_SDL__
	m_useDirectXBlitter                 (FALSE),
#else
	m_useDirectXBlitter                 (TRUE),
#endif
    m_screenResWidth                    (640),
    m_screenResHeight                   (480),
    m_zoomedCombatAlways                (FALSE),
    m_attackEveryone                    (FALSE),
    m_nonRandomCivs                     (FALSE),
    m_autoEndMultiple                   (FALSE),
    m_wetdry                            (SLIDER_MIDDLE),
    m_warmcold                          (SLIDER_MIDDLE),
    m_oceanland                         (SLIDER_MIDDLE),
    m_islandcontinent                   (SLIDER_MIDDLE),
    m_homodiverse                       (SLIDER_MIDDLE),
    m_goodcount                         (SLIDER_MIDDLE),
    m_throneRoom                        (FALSE),
    m_max_players                       (PLAYER_COUNT_MAX_DEFAULT),
    m_mapSize                           (MAPSIZE_MEDIUM),
    m_alienEndGame                      (TRUE),
    m_allow_ai_settle_move_cheat        (FALSE),
    m_unitCompleteMessages              (FALSE),
    m_nonContinuousUnitCompleteMessages (FALSE),
    m_debugSlic                         (FALSE),
    m_debugSlicEvents                   (FALSE),
    m_dontKillMessages                  (FALSE),
    m_aiPopCheat                        (TRUE),
    m_showCityNameAlpha                 (pixelutils_OPAQUE),
    m_showArmyNames                     (FALSE),
    m_showTradeRoutes                   (TRUE),
    m_unitSpeed                         (1),
    m_mouseSpeed                        (SLIDER_MIDDLE),
    m_leftHandedMouse                   (FALSE),
    m_cityBuiltMessage                  (TRUE),
    m_useAttackMessages                 (FALSE),
    m_useOldRegisterClick               (FALSE),
    m_useCTP2Mode                       (TRUE),
    m_is_diplomacy_log_on               (FALSE),
    m_cheat_age                         (0),
    m_autoSwitchTabs                    (TRUE),
    m_showPoliticalBorders              (TRUE),
    m_moveHoldTime                      (500),
    m_battleSpeed                       (SLIDER_MIDDLE),
    m_showEnemyHealth                   (TRUE),
    m_scrollDelay                       (0),
    m_edgeScroll                        (TRUE),
    m_wasdScroll                        (FALSE),
    m_dragScroll                        (TRUE),
    m_wheelZoom                         (FALSE),
    m_rightClickMove                    (FALSE),
    m_continentsMap                     (FALSE),
    m_showTileYields                    (FALSE),
    m_spreadStarts                      (FALSE),
    m_fairStarts                        (FALSE),
    m_mapFullResolution                 (FALSE),
    m_mouseScrollIntervalMs             (k_DEFAULT_MOUSE_SCROLL_INTERVAL_MS),
    m_keyboardScrollSteps              (k_DEFAULT_KEYBOARD_SCROLL_STEPS),
    m_wheelScrollLines                  (1),
    m_mapWheelScrollSteps               (1),
    m_recordReplay                      (FALSE),
    m_autoRenameCities                  (FALSE),
    m_autoOpenCityWindow                (TRUE),
    m_endTurnSound                      (TRUE),
    m_rightClickClose                   (TRUE),
    m_hideButtonForNet                  (TRUE),
    m_enableLogs                        (TRUE),
	m_logSizeKB                         (DEFAULT_LOG_SIZE_KB),
    m_displayUnits                      (TRUE),
    m_displayCities                     (TRUE),
    m_displayBorders                    (TRUE),
    m_displayFilter                     (TRUE),
    m_displayTrade                      (TRUE),
    m_displayTerrain                    (TRUE),
	m_displayPolitical                  (FALSE),
	m_displayCapitols                   (FALSE),
	m_displayRelations                  (FALSE),
    m_forest                            (USE_UNKNOWN),
    m_grass                             (USE_UNKNOWN),
    m_plains                            (USE_UNKNOWN),
    m_desert                            (USE_UNKNOWN),
    m_whitePercent                      (USE_UNKNOWN),
    m_brownPercent                      (USE_UNKNOWN),
    m_temperatureRangeAdjust            (USE_UNKNOWN),
    m_land                              (USE_UNKNOWN),
    m_continent                         (USE_UNKNOWN),
    m_homogenous                        (USE_UNKNOWN),
    m_richness                          (USE_UNKNOWN),
    m_closeEyepoint                     (FALSE),
    m_colorSet                          (0),
    m_showExpensive                     (FALSE),
    m_showOrderUnion                    (FALSE),
    m_recentAtTop                       (FALSE),
    m_cityClick                         (FALSE),
    m_endTurnWithEmptyBuildQueues       (FALSE),
    m_runInBackground                   (FALSE),
    m_autoExpireTreatyTurn              (k_EXPIRATION_NEVER),
    m_cityCaptureOptions                (FALSE),
    m_upgrade                           (FALSE),
    m_smoothBorders                     (FALSE),
    m_CivFlags                          (TRUE),
    m_AICityDefenderBonus               (FALSE),
    m_BarbarianCities                   (FALSE),
    m_SectarianHappiness                (FALSE),
    m_RevoltCasualties                  (FALSE),
    m_RevoltInsurgents                  (FALSE),
    m_BarbarianCamps                    (FALSE),
    m_BarbarianSpawnsBarbarian          (FALSE),
    m_AINoSinking                       (FALSE),
    m_GoldPerUnitSupport                (FALSE),
    m_GoldPerCity                       (FALSE),
    m_AIMilitiaUnit                     (FALSE),
    m_OneCityChallenge                  (FALSE),
    m_NRG                               (FALSE),
    m_debugai                           (FALSE),
    m_ruin                              (FALSE),
    m_NoCityLimit                       (FALSE),
    m_DebugCityAstar                    (FALSE),
    m_newcombat                         (FALSE),
    m_noGoodyHuts                       (FALSE),
    m_randomCustomMap                   (FALSE),
    m_spStartingAge                     (0),
    m_spEndingAge                       (-1),
    m_showCityProduction                (TRUE),
    m_windowedMode                      (FALSE),
    m_sleepingUnitsBoard                (FALSE),
    m_minimapPercent                    (33),
    m_playIntroMovie                    (TRUE),
    m_displayScale                      (-1),
    // Add above this line new profile options
	m_networkPort                      (DEFAULT_NETWORK_PORT),
    m_vars                              (new PointerList<ProfileVar>),
    m_loadedFromTutorial                (FALSE),
    m_dontSave                          (FALSE)
{
	for (size_t player = 0; player < k_MAX_PLAYERS; ++player)
	{
		m_ai_personality[player][0] = 0;
	}

	m_lastLanAddress[0] = 0;
	m_gameName[0]           = 0;
	m_leaderName[0]         = 0;
	m_civName[0]            = 0;
	m_saveNote[0]           = 0;
	m_ruleSets[0]           = 0;
	m_gameWatchDirectory[0] = 0;
	m_LanguageDirectory[0]  = 0;
	strcpy(m_fontCharset, "auto");

	for (size_t map_pass = 0; map_pass < k_NUM_MAP_PASSES; ++map_pass)
	{
		m_map_plugin_name[map_pass][0]  = 0;
		m_map_settings[map_pass]        = NULL;
	};

#if defined(_DEBUG)
	const bool isDebug = true;
#else
	const bool isDebug = false;
#endif

	Var("NumPlayers"                 , PV_NUM   , &m_nPlayers                   , NULL, false);
	Var("AiOn"                       , PV_BOOL  , &m_ai_on                      , NULL, false);
	Var("UseNiceStart"               , PV_BOOL  , &m_use_nice_start             , NULL, false);
	Var("UseMapPlugin"               , PV_BOOL  , &m_use_map_plugin             , NULL, false);

	Var("Difficulty"                 , PV_NUM   , &m_difficulty                 , NULL, false);
	Var("RiskLevel"                  , PV_NUM   , &m_risklevel                  , NULL, false);

	Var("Pollution"                  , PV_BOOL  , &m_pollution                  , NULL, false);
	Var("UnitAnim"                   , PV_BOOL  , &m_unitAnim                   , NULL, false);

	Var("GoodAnim"                   , PV_BOOL  , &m_goodAnim                   , NULL, false);
	Var("TradeAnim"                  , PV_BOOL  , &m_tradeAnim                  , NULL, false);
	Var("WaterAnim"                  , PV_BOOL  , &m_waterAnim                  , NULL, false);
	Var("LibraryAnim"                , PV_BOOL  , &m_libraryAnim                , NULL, false);
	Var("WonderMovies"               , PV_BOOL  , &m_wonderMovies               , NULL, false);
	Var("BounceMessage"              , PV_BOOL  , &m_bounceMessage              , NULL, false);
	Var("MessageAdvice"              , PV_BOOL  , &m_messageAdvice              , NULL, false);
	Var("TutorialAdvice"             , PV_BOOL  , &m_tutorialAdvice             , NULL, false);
	Var("EnemyMoves"                 , PV_BOOL  , &m_enemyMoves                 , NULL, false);
	Var("RevoltWarning"              , PV_BOOL  , &m_revoltWarning              , NULL, false);
	Var("EnemyIntrude"               , PV_BOOL  , &m_enemyIntrude               , NULL, false);
	Var("UnitLostWarning"            , PV_BOOL  , &m_unitLostWarning            , NULL, false);
	Var("TradeLostWarning"           , PV_BOOL  , &m_tradeLostWarning           , NULL, false);
	Var("CityLostWarning"            , PV_BOOL  , &m_cityLostWarning            , NULL, false);
	Var("AutoCenter"                 , PV_BOOL  , &m_autocenter                 , NULL, false);
	Var("FullScreenMovies"           , PV_BOOL  , &m_fullScreenMovies           , NULL, false);
	Var("AutoSave"                   , PV_BOOL  , &m_autoSave                   , NULL, false);
	Var("PlayerNumber"               , PV_NUM   , (sint32 *)&m_playerNumber     , NULL, false);

	Var("CivIndex"                   , PV_NUM   , (sint32 *)&m_civIndex         , NULL, false);

	StringVar("GameName", m_gameName);
	StringVar("LeaderName", m_leaderName);
	StringVar("LanguageDirectory", m_LanguageDirectory);
	StringVar("FontCharset", m_fontCharset);
	StringVar("CivName", m_civName);
	StringVar("SaveNote", m_saveNote);
	Var("Gender"                     , PV_NUM   , (sint32 *)&m_gender           , NULL, false);

	Var("NoHumansOnHost"             , PV_BOOL  , &m_noHumansOnHost             , NULL, false);
	Var("LogPlayerStats"             , PV_BOOL  , &m_logPlayerStats             , NULL, false);

	Var("SfxVolume"                  , PV_NUM   , &m_sfxVolume                  , NULL, false);
	Var("VoiceVolume"                , PV_NUM   , &m_voiceVolume                , NULL, false);
	Var("MusicVolume"                , PV_NUM   , &m_musicVolume                , NULL, false);
	Var("ChatMaxLength"              , PV_NUM   , &m_chatMaxLength              , NULL, false);

	Var("XWrap"                      , PV_BOOL  , &m_xWrap                      , NULL, false);
	Var("YWrap"                      , PV_BOOL  , &m_yWrap                      , NULL, false);
	Var("AutoGroup"                  , PV_BOOL  , &m_autoGroup                  , NULL, false);
	Var("AutoDeselect"               , PV_BOOL  , &m_autoDeselect               , NULL);
	Var("AutoSelectNext"             , PV_BOOL  , &m_autoSelectNext             , NULL);
	Var("AutoSelectFirstUnit"        , PV_BOOL  , &m_autoSelectFirstUnit        , NULL);
	Var("AutoTurnCycle"              , PV_BOOL  , &m_autoTurnCycle              , NULL);
	Var("CombatLog"                  , PV_BOOL  , &m_combatLog                  , NULL, false);

	Var("UseLeftClick"               , PV_BOOL  , &m_useLeftClick               , NULL, false);
	Var("ShowZoomedCombat"           , PV_BOOL  , &m_showZoomedCombat           , NULL, false);
	Var("UseFingerPrinting"          , PV_BOOL  , &m_useFingerprinting          , NULL, false);
	Var("UseRedbookAudio"            , PV_BOOL  , &m_useRedbookAudio            , NULL, false);
	Var("RequireCD"                  , PV_BOOL  , &m_requireCD                  , NULL, false);
	Var("Prophylaxis"                , PV_BOOL  , &m_protected                  , NULL, false);
	Var("TryWindowsResolution"       , PV_BOOL  , &m_tryWindowsResolution       , NULL, false);
	Var("UseDirectXBlitter"          , PV_BOOL  , &m_useDirectXBlitter          , NULL, false);
	Var("ScreenResWidth"             , PV_NUM   , &m_screenResWidth             , NULL, false);
	Var("ScreenResHeight"            , PV_NUM   , &m_screenResHeight            , NULL, false);

	Var("ZoomedCombatAlways"         , PV_BOOL  , &m_zoomedCombatAlways         , NULL, false);
	Var("AttackEveryone"             , PV_BOOL  , &m_attackEveryone             , NULL, false);
	Var("NonRandomCivs"              , PV_BOOL  , &m_nonRandomCivs              , NULL, false);
	StringVar("GameWatchDirectory", m_gameWatchDirectory);
	Var("AutoEndMultiple"            , PV_BOOL  , &m_autoEndMultiple            , NULL);

	Var("WetDry"                     , PV_NUM   , &m_wetdry                     , NULL, false);
	Var("WarmCold"                   , PV_NUM   , &m_warmcold                   , NULL, false);
	Var("OceanLand"                  , PV_NUM   , &m_oceanland                  , NULL, false);
	Var("IslandContinent"            , PV_NUM   , &m_islandcontinent            , NULL, false);
	Var("HomoDiverse"                , PV_NUM   , &m_homodiverse                , NULL, false);
	Var("GoodCount"                  , PV_NUM   , &m_goodcount                  , NULL, false);

	Var("ThroneRoom"                 , PV_BOOL  , &m_throneRoom                 , NULL, false);
	Var("MaxPlayers"                 , PV_NUM   , &m_max_players                , NULL, false);
	Var("MapSize"                    , PV_NUM   , (sint32 *)&m_mapSize          , NULL, false);

	Var("AlienEndGame"               , PV_BOOL  , &m_alienEndGame               , NULL, false);
	Var("Genocide"                   , PV_BOOL  , &m_genocide                   , NULL, false);
	Var("UnitCompleteMessages"       , PV_BOOL  , &m_unitCompleteMessages       , NULL);
	Var("NonContinuousUnitCompleteMessages", PV_BOOL  , &m_nonContinuousUnitCompleteMessages, NULL);
	Var("DebugSlic"                  , PV_BOOL  , &m_debugSlic                  , NULL);
	Var("DebugSlicEvents"            , PV_BOOL  , &m_debugSlicEvents            , NULL);
	Var("DiplomacyLog"               , PV_BOOL  , &m_is_diplomacy_log_on        , NULL, false);
	Var("CheatAge"                   , PV_NUM   , &m_cheat_age                  , NULL, false);
	Var("DontKillMessages"           , PV_BOOL  , &m_dontKillMessages           , NULL, false);
	Var("AIPopCheat"                 , PV_BOOL  , &m_aiPopCheat                 , NULL, false);
	// Note: ShowCityNames is kept for backward compatibility (and may be deprecated in the future)
	// Note: order is important ShowCityNameAlpha should be defined AFTER ShowCityName
	Var("ShowCityNames"              , PV_BOOL  , &m_showCityNameAlpha          , NULL, false);
	Var("ShowCityNameAlpha"          , PV_NUM   , &m_showCityNameAlpha          , NULL, false);
	Var("ShowArmyNames"              , PV_BOOL  , &m_showArmyNames              , NULL, false);
	Var("ShowTradeRoutes"            , PV_BOOL  , &m_showTradeRoutes            , NULL, false);

	Var("UnitSpeed"                  , PV_NUM   , &m_unitSpeed                  , NULL, false);
	Var("MouseSpeed"                 , PV_NUM   , &m_mouseSpeed                 , NULL, false);
	Var("LeftHandedMouse"            , PV_BOOL  , &m_leftHandedMouse            , NULL);

	Var("CityBuiltMessage"           , PV_BOOL  , &m_cityBuiltMessage           , NULL, false);
	Var("UseAttackMessages"          , PV_BOOL  , &m_useAttackMessages          , NULL, false);

	StringVar("MapPlugin0", m_map_plugin_name[0]);
	StringVar("MapPlugin1", m_map_plugin_name[1]);
	StringVar("MapPlugin2", m_map_plugin_name[2]);
	StringVar("MapPlugin3", m_map_plugin_name[3]);

	Var("OldRegisterClick"           , PV_BOOL  , &m_useOldRegisterClick        , NULL, false);
	Var("CTP2Mode"                   , PV_BOOL  , &m_useCTP2Mode                , NULL, false);
	Var("MoveHoldTime"               , PV_NUM   , &m_moveHoldTime               , NULL, false);

	Var("BattleSpeed"                , PV_NUM   , &m_battleSpeed                , NULL);

	Var("ScrollDelay"                , PV_NUM   , &m_scrollDelay                , NULL);
	Var("EdgeScroll"                 , PV_BOOL  , &m_edgeScroll                 , NULL);
	Var("WASDScroll"                 , PV_BOOL  , &m_wasdScroll                 , NULL);
	Var("DragScroll"                 , PV_BOOL  , &m_dragScroll                 , NULL);
	Var("WheelZoom"                  , PV_BOOL  , &m_wheelZoom                  , NULL);
	Var("RightClickMove"             , PV_BOOL  , &m_rightClickMove             , NULL);
	Var("ContinentsMap"              , PV_BOOL  , &m_continentsMap              , NULL);
	Var("ShowTileYields"             , PV_BOOL  , &m_showTileYields             , NULL);
	Var("SpreadStarts"               , PV_BOOL  , &m_spreadStarts               , NULL);
	Var("FairStarts"                 , PV_BOOL  , &m_fairStarts                 , NULL);
	Var("MapFullResolution"          , PV_BOOL  , &m_mapFullResolution          , NULL);
	Var("MouseScrollIntervalMs"      , PV_NUM   , &m_mouseScrollIntervalMs      , NULL, false);
	Var("KeyboardScrollSteps"        , PV_NUM   , &m_keyboardScrollSteps        , NULL);
	Var("WheelScrollLines"           , PV_NUM   , &m_wheelScrollLines           , NULL, false);
	Var("MapWheelScrollSteps"        , PV_NUM   , &m_mapWheelScrollSteps        , NULL, false);
	Var("RecordReplay"               , PV_BOOL  , &m_recordReplay               , NULL);

	Var("AutoSwitchTabs"             , PV_BOOL  , &m_autoSwitchTabs             , NULL);
	Var("AutoRenameCities"           , PV_BOOL  , &m_autoRenameCities           , NULL, false);
	Var("AutoOpenCityWindow"         , PV_BOOL  , &m_autoOpenCityWindow         , NULL);

	Var("ShowEnemyHealth"            , PV_BOOL  , &m_showEnemyHealth            , NULL, false);

	Var("ShowCityInfluence"          , PV_BOOL  , &m_showCityInfluence          , NULL, false);
	Var("ShowPoliticalBorders"       , PV_BOOL  , &m_showPoliticalBorders       , NULL, false);
	Var("ShowMapEdge"                , PV_BOOL  , &m_showMapEdge                , NULL, false);

	Var("GoodRichness"               , PV_NUM   , &m_richness                   , NULL, false);
	Var("EndTurnSound"               , PV_BOOL  , &m_endTurnSound               , NULL);
	Var("HideButtonForNet"           , PV_BOOL  , &m_hideButtonForNet           , NULL, false);
	Var("RightClickClose"            , PV_BOOL  , &m_rightClickClose            , NULL);
	Var("EnableLogs"                 , PV_BOOL  , &m_enableLogs                 , NULL, false);
	Var("LogSizeKB"                  , PV_NUM   , &m_logSizeKB                  , NULL, false);
	StringVar("LogFormat", m_logFormat);
	Var("DisplayUnits"               , PV_BOOL  , &m_displayUnits               , NULL, false);
	Var("DisplayCities"              , PV_BOOL  , &m_displayCities              , NULL, false);
	Var("DisplayBorders"             , PV_BOOL  , &m_displayBorders             , NULL, false);
	Var("DisplayFilter"              , PV_BOOL  , &m_displayFilter              , NULL, false);
	Var("DisplayTrade"               , PV_BOOL  , &m_displayTrade               , NULL, false);
	Var("DisplayTerrain"             , PV_BOOL  , &m_displayTerrain             , NULL, false);
	Var("DisplayPolitical"           , PV_BOOL  , &m_displayPolitical           , NULL, false);
	Var("DisplayCapitols"            , PV_BOOL  , &m_displayCapitols            , NULL, false);
	Var("DisplayRelations"           , PV_BOOL  , &m_displayRelations           , NULL, false);
	Var("CloseOnEyepoint"            , PV_BOOL  , &m_closeEyepoint              , NULL);
	Var("ShowExpensive"              , PV_BOOL  , &m_showExpensive              , NULL);
	Var("ColorSet"                   , PV_NUM   , &m_colorSet                   , NULL, false);
	Var("ShowOrderUnion"             , PV_BOOL  , &m_showOrderUnion             , NULL);
	Var("RecentAtTop"                , PV_BOOL  , &m_recentAtTop                , NULL);
	StringVar("RuleSets", m_ruleSets);
	Var("CityClick"                  , PV_BOOL  , &m_cityClick                  , NULL, false);
	Var("EndTurnWithEmptyBuildQueues", PV_BOOL  , &m_endTurnWithEmptyBuildQueues, NULL, false);
	Var("RunInBackground"            , PV_BOOL  , &m_runInBackground            , NULL);
	Var("NetPort"                    , PV_NUM   , &m_networkPort                , NULL, false);
	StringVar("LastLanAddress", m_lastLanAddress);
	Var("AutoExpireTreatyBase"       , PV_NUM   , &m_autoExpireTreatyTurn       , NULL, false);   //
	Var("CityCaptureOptions"         , PV_BOOL  , &m_cityCaptureOptions         , NULL, false);   //
	/// @todo Move this to the scenario editor
	Var("Upgrade"                    , PV_BOOL  , &m_upgrade                    , NULL, isDebug); //
	Var("SmoothBorders"              , PV_BOOL  , &m_smoothBorders              , NULL, false);
	// emod new profile flags // Please make sure that only those show up which are used.
	Var("CivFlags"                   , PV_BOOL  , &m_CivFlags                   , NULL, false);
	Var("AICityDefenderBonus"        , PV_BOOL  , &m_AICityDefenderBonus        , NULL, false);   //
	Var("BarbarianCities"            , PV_BOOL  , &m_BarbarianCities            , NULL, false);   //
	Var("SectarianHappiness"         , PV_BOOL  , &m_SectarianHappiness         , NULL, false);   //
	Var("RevoltCasualties"           , PV_BOOL  , &m_RevoltCasualties           , NULL, false);   //
	Var("RevoltInsurgents"           , PV_BOOL  , &m_RevoltInsurgents           , NULL, false);   //
	Var("BarbarianCamps"             , PV_BOOL  , &m_BarbarianCamps	            , NULL, false);   //
	Var("BarbarianSpawnsBarbarian"   , PV_BOOL  , &m_BarbarianSpawnsBarbarian   , NULL, false);   //
	Var("AINoSinking"                , PV_BOOL  , &m_AINoSinking                , NULL, false);   //
	Var("GoldPerUnitSupport"         , PV_BOOL  , &m_GoldPerUnitSupport         , NULL, false);   //
	Var("GoldPerCity"                , PV_BOOL  , &m_GoldPerCity                , NULL, false);   //
	Var("AIMilitiaUnit"              , PV_BOOL  , &m_AIMilitiaUnit              , NULL, false);   //
	Var("OneCityChallenge"           , PV_BOOL  , &m_OneCityChallenge           , NULL, false);   //
	Var("EnergySupply&DemandRatio"   , PV_BOOL  , &m_NRG                        , NULL, false);   //
	Var("ShowDebugAI"                , PV_BOOL  , &m_debugai                    , NULL, isDebug);
	Var("CitiesLeaveRuins"           , PV_BOOL  , &m_ruin                       , NULL, false);   //
	Var("NoCityLimit"                , PV_BOOL  , &m_NoCityLimit                , NULL, false);   //
	Var("DebugCityAstar"             , PV_BOOL  , &m_DebugCityAstar             , NULL);
	Var("NewCombat"                  , PV_BOOL  , &m_newcombat                  , NULL, false);
	Var("NoGoodyHuts"                , PV_BOOL  , &m_noGoodyHuts                , NULL, false);
	Var("RandomCustomMap"            , PV_BOOL  , &m_randomCustomMap            , NULL, false);
	Var("SPStartingAge"              , PV_NUM   , &m_spStartingAge              , NULL, false);
	Var("SPEndingAge"                , PV_NUM   , &m_spEndingAge                , NULL, false);
	Var("ShowCityProduction"         , PV_BOOL  , &m_showCityProduction         , NULL, false);

#ifdef __AUI_USE_SDL__
	// Only show with SDL, otherwise unknown how to do window mode
	Var("WindowedMode"               , PV_BOOL  , &m_windowedMode               , NULL);
#else
	Var("WindowedMode"               , PV_BOOL  , &m_windowedMode               , NULL, false);
#endif


	Var("SleepingUnitsBoard"          , PV_BOOL  , &m_sleepingUnitsBoard         , NULL);
	// Minimap size in percent of the screen height (Graphics options)
	Var("MinimapPercent"             , PV_NUM   , &m_minimapPercent             , NULL);
	// Play the intro movie at startup (the nointromovie command line option
	// skips it too)
	Var("PlayIntroMovie"             , PV_BOOL  , &m_playIntroMovie             , NULL);
	Var("DisplayScale"                , PV_NUM   , &m_displayScale               , NULL, false);
}

void ProfileDB::DefaultSettings(void)
{
	StringId    leaderNameId = g_theCivilisationDB->Get(m_civIndex)->GetLeaderNameMale();
	StringId    civNameId = g_theCivilisationDB->Get(m_civIndex)->GetPluralCivName();

	// A translated civilisation name is derived from CivIndex. A saved
	// player name is literal, even if it matches an old translation.
	if (!m_leaderName[0]) SetLeaderName(g_theStringDB->GetNameStr(leaderNameId));
	SetCivName(g_theStringDB->GetNameStr(civNameId));
}

ProfileDB::~ProfileDB()
{
	Save();

	if (m_vars)
	{
		m_vars->DeleteAll();
		delete m_vars;
	}
}

BOOL ProfileDB::Init(BOOL forTutorial)
{
	MBCHAR profileName[_MAX_PATH];
	MBCHAR *profileTxtFile;

	if (forTutorial)
	{
		m_loadedFromTutorial = TRUE;
		profileTxtFile = g_civPaths->FindFile(C3DIR_GAMEDATA,
		                                      "tut_profile.txt", profileName);
	}
	else
	{
		profileTxtFile = g_civPaths->FindFile(C3DIR_APPBASE, kProfileFile,
		                                      profileName);
		if (!profileTxtFile || !c3files_PathIsValid(profileTxtFile))
		{
			profileTxtFile = g_civPaths->FindFile(C3DIR_GAMEDATA,
			                                      "profile.txt", profileName);
		}
	}

	if (profileTxtFile)
	{
		FILE * pro_file = c3files_fopen(C3DIR_DIRECT, profileTxtFile, "rb");

		if (pro_file)
		{
			sint32 const    saved_width     = m_screenResWidth;
			sint32 const    saved_height    = m_screenResHeight;
			BOOL const      res             = Parse(pro_file);
			fclose(pro_file);

			if (res)
				Save();
			else
				m_dontSave = TRUE; // Also suppress the destructor write on parse failure.

			if (forTutorial)
			{
				m_screenResWidth = saved_width;
				m_screenResHeight = saved_height;
			}

			return res;
		}
	}
	else
	{
		m_nPlayers  = PLAYER_COUNT_DEFAULT;
		m_ai_on     = FALSE;
	}

	return FALSE;
}

BOOL ProfileDB::Parse(FILE *file)
{
	size_t badLine;
	if (const char *error = Utf8::CheckResource(file, badLine))
	{
		c3errors_ErrorDialog("Profile", "Line %u: %s", unsigned(badLine), error);
		return FALSE;
	}

	char line[8192];
	bool hasListSort = false;
	sint32 linenum = 0;
	while (fgets(line, sizeof(line), file))
	{
		++linenum;
		const size_t length = strlen(line);
		if (length == sizeof(line) - 1 && line[length - 1] != '\n')
		{
			c3errors_ErrorDialog("Profile", "Line %u is too long", unsigned(linenum));
			return FALSE;
		}
		line[strcspn(line, "\r\n")] = 0;

		char *name = line + strspn(line, " \t");
		if (!*name || *name == '#') continue;
		char *value = strchr(name, '=');
		if (!value || value == name)
		{
			c3errors_ErrorDialog("Profile", "Line %u: expected name=value", unsigned(linenum));
			return FALSE;
		}
		*value++ = 0;
		name[strcspn(name, " \t")] = 0;

		if (stricmp(name, "ListSort") == 0)
		{
			hasListSort = true;
			for (auto &entry : m_listSort)
			{
				char *end;
				const auto column = strtoll(value, &end, 10);
				while (*end == ' ' || *end == '\t') ++end;
				entry.value = (*end == ',' || !*end) && column >= INT_MIN && column <= INT_MAX
				            ? static_cast<sint32>(column) : 0;
				// Empty and missing fields keep their positions.
				char *comma = strchr(value, ',');
				value = comma ? comma + 1 : value + strlen(value);
			}
			continue;
		}

		PointerList<ProfileVar>::Walker walk(m_vars);
		bool found = false;
		while(walk.IsValid() && !found) {
			ProfileVar *var = walk.GetObj();
			if(stricmp(var->m_name, name) == 0) {
				found = true;
				if (var->m_type != PV_STRING)
				{
					value += strspn(value, " \t");
					value[strcspn(value, " \t")] = 0;
				}
				switch(var->m_type) {
					case PV_BOOL:
						if(*value == 0) {
							c3errors_ErrorDialog("Profile", "Line %d: no value found", linenum);
							return FALSE;
						}
						if(stricmp(value, "yes") == 0 ||
						   stricmp(value, "true") == 0 ||
						   stricmp(value, "1") == 0) {
							*var->m_numValue = 1;
						} else if(stricmp(value, "no") == 0 ||
								  stricmp(value, "false") == 0 ||
								  stricmp(value, "0") == 0) {
							*var->m_numValue = 0;
						} else {
							c3errors_ErrorDialog("Profile", "Line %d: %s is an illegal value for %s", value, var->m_name);
							return FALSE;
						}
						break;
					case PV_NUM:
						if (var->m_numValue == &m_logSizeKB)
						{
							// Only an explicit zero disables this log. Avoid atoi overflow.
							char *end;
							const long kb = strtol(value, &end, 10);
							if (end == value || *end != '\0' || kb < 0)
								m_logSizeKB = DEFAULT_LOG_SIZE_KB;
							else
								m_logSizeKB = static_cast<sint32>(kb > 1024 ? 1024 : kb);
							break;
						}
						if(*value == 0) {
							c3errors_ErrorDialog("Profile", "Line %d: no value found", linenum);
							return FALSE;
						}
						*var->m_numValue = atoi(value);
						break;
					case PV_STRING:
						if (var->m_stringValue == m_logFormat)
						{
							strcpy(m_logFormat, stricmp(value, "CSV") == 0 ? "CSV" : "TXT");
							break;
						}
						if (strlen(value) >= var->m_capacity) {
							c3errors_ErrorDialog("Profile", "Line %d: %s exceeds %u UTF-8 bytes",
							                     linenum, var->m_name, unsigned(var->m_capacity - 1));
							return FALSE;
						}
						strcpy(var->m_stringValue, value);
						break;
					default:
						Assert(FALSE);
				}
			}
			walk.Next();
		}

		// Import older profiles only when the combined setting is absent.
		if (!found && !hasListSort && strnicmp(name, "Sort", 4) == 0)
			SetValueByName(name, atoi(value));
	}

	return !ferror(file);
}

void ProfileDB::SetTutorialAdvice( BOOL val )
{
	m_tutorialAdvice = val;
}

void ProfileDB::SetDiplmacyLog(BOOL b)
{
	if (b == static_cast<BOOL>(m_is_diplomacy_log_on))
	{
		// No action: keep current log status
	}
	else
	{
		delete g_theDiplomacyLog;
		g_theDiplomacyLog       = b ? new Diplomacy_Log : NULL;
		m_is_diplomacy_log_on   = b;
	}
}

void ProfileDB::SetGenocideRule(BOOL rule)
{
	m_genocide = rule;

	if(g_theGameSettings)
	{
		g_theGameSettings->SetGenocide(m_genocide);
	}
}

void ProfileDB::SetAlienEndGame(BOOL on)
{
	m_alienEndGame = on;

	if(g_theGameSettings)
	{
		g_theGameSettings->SetAlienEndGameOn(m_alienEndGame);
	}
}

void ProfileDB::SetPollutionRule( BOOL rule )
{
	m_pollution = rule;

	if (g_theGameSettings)
	{
		g_theGameSettings->SetPollution( m_pollution );
	}
}

void ProfileDB::SetCityCaptureOptions(BOOL on)
{
	m_cityCaptureOptions = on;

	if(g_theGameSettings)
	{
		g_theGameSettings->SetCityCaptureOptions(m_cityCaptureOptions);
	}
}

void ProfileDB::SetOneCity(BOOL on)
{
	m_OneCityChallenge = on;

	if(g_theGameSettings)
	{
		g_theGameSettings->SetOneCityChallenge(m_OneCityChallenge);
	}
}

void ProfileDB::SetRevoltInsurgents(BOOL on)
{
	m_RevoltInsurgents = on;

	if(g_theGameSettings)
	{
		g_theGameSettings->SetRevoltInsurgents(m_RevoltInsurgents);
	}
}

void ProfileDB::SetRevoltCasualties(BOOL on)
{
	m_RevoltCasualties = on;

	if(g_theGameSettings)
	{
		g_theGameSettings->SetRevoltCasualties(m_RevoltCasualties);
	}
}

void ProfileDB::SetBarbarianSpawnsBarbarian(BOOL on)
{
	m_BarbarianSpawnsBarbarian = on;

	if(g_theGameSettings)
	{
		g_theGameSettings->SetBarbarianSpawnsBarbarian(m_BarbarianSpawnsBarbarian);
	}
}

void ProfileDB::SetGoldPerUnitSupport(BOOL on)
{
	m_GoldPerUnitSupport = on;

	if(g_theGameSettings)
	{
		g_theGameSettings->SetGoldPerUnitSupport(m_GoldPerUnitSupport);
	}
}

void ProfileDB::SetGoldPerCity(BOOL on)
{
	m_GoldPerCity = on;

	if(g_theGameSettings)
	{
		g_theGameSettings->SetGoldPerCity(m_GoldPerCity);
	}
}

void ProfileDB::SetNoCityLimit(BOOL on)
{
	m_NoCityLimit = on;

	if(g_theGameSettings)
	{
		g_theGameSettings->SetNoCityLimit(m_NoCityLimit);
	}
}

void ProfileDB::SetUpgrade(BOOL on)
{
	m_upgrade = on;

	if(g_theGameSettings)
	{
		g_theGameSettings->SetUpgrade(m_upgrade);
	}
}

void ProfileDB::SetNewCombat(BOOL on)
{
	m_newcombat = on;

	if(g_theGameSettings)
	{
		g_theGameSettings->SetNewCombat(m_newcombat);
	}
}

void ProfileDB::SetSFXVolume(sint32 vol)
{
	m_sfxVolume = vol;
	if ( g_soundManager ) {
		g_soundManager->SetVolume( SOUNDTYPE_SFX, vol );
	}
}

void ProfileDB::SetVoiceVolume(sint32 vol)
{
	m_voiceVolume = vol;
	if ( g_soundManager ) {
		g_soundManager->SetVolume( SOUNDTYPE_VOICE, vol );
	}
}

void ProfileDB::SetMusicVolume(sint32 vol)
{
	m_musicVolume = vol;
	if ( g_soundManager ) {
		g_soundManager->SetVolume( SOUNDTYPE_MUSIC, vol );
	}
}

void ProfileDB::SetDifficulty(uint32 x)
{
	Assert((x>=0) && (x<7));
	if(x >= 0 && x < 7)
	{
		m_difficulty = x;
		if (g_player)
		{
			for (sint32 p = 0; p < k_MAX_PLAYERS; p++)
			{
				if (g_player[p])
				{
					delete g_player[p]->m_difficulty;
					g_player[p]->m_difficulty =
					    new Difficulty(x,
					                   p,
					                   !g_player[p]->IsRobot()
					                  );
				}
			}
		}
	}
}

void ProfileDB::Var(const char *name, PROF_VAR_TYPE type, sint32 *numValue,
                    char *stringValue, bool visible)
{
	m_vars->AddTail(new ProfileVar(name, type, numValue, stringValue, visible));
}

sint32 ProfileDB::GetChatMaxLength() const
{
	return m_chatMaxLength >= 1 && m_chatMaxLength <= k_MAX_CHAT_LEN ?
		m_chatMaxLength : k_DEFAULT_CHAT_LEN;
}

void ProfileDB::Save()
{
	m_chatMaxLength = GetChatMaxLength();
	if(m_loadedFromTutorial || m_dontSave) {
		return;
	}

	MBCHAR path[_MAX_PATH];
	if (!g_civPaths->FindFile(C3DIR_APPBASE, kProfileFile, path)) return;
	const SavePath destination(path);
	SavePath temporary;
	FILE *file = destination.OpenTemporary(temporary);
	if(file) {
		PointerList<ProfileVar>::Walker walk(m_vars);
		while(walk.IsValid()) {
			ProfileVar *var = walk.GetObj();
			fprintf(file, "%s=", var->m_name);

			switch(var->m_type) {
				case PV_BOOL:
					if(*var->m_numValue) {
						fprintf(file, "Yes\n");
					} else {
						fprintf(file, "No\n");
					}
					break;
				case PV_NUM:
					fprintf(file, "%d\n", *var->m_numValue);
					break;
				case PV_STRING:
					fprintf(file, "%s\n", var->m_stringValue);
					break;
			}
			walk.Next();
		}
		const char *separator = "ListSort=";
		for (const auto &entry : m_listSort)
		{
			fprintf(file, "%s%d", separator, entry.value);
			separator = ",";
		}
		fputc('\n', file);
		const bool written = !ferror(file);
		const bool closed = (fclose(file) == 0);
		if (written && closed && temporary.Replace(destination)) return;
		temporary.Remove();
	}
	c3errors_ErrorDialog("Profile", "Could not write %s", kProfileFile);
}

sint32 ProfileDB::GetValueByName(const char * name) const
{
	for
	(
	    PointerList<ProfileVar>::Walker walk(m_vars);
	    walk.IsValid();
	    walk.Next()
	)
	{
		ProfileVar *    var = walk.GetObj();
		if (stricmp(var->m_name, name) == 0)
		{
			if (var->m_type == PV_BOOL || var->m_type == PV_NUM)
			{
				return *var->m_numValue;
			}
			else
			{
				// This function only works for boolean or integer values
				return 0;
			}
		}
	}

	for (const auto &entry : m_listSort)
		if (stricmp(entry.name, name) == 0)
			return entry.value;

	return 0;
}

void ProfileDB::SetValueByName(const char *name, sint32 value)
{
	PointerList<ProfileVar>::Walker walk(m_vars);
	while(walk.IsValid()) {
		ProfileVar *var = walk.GetObj();
		if(stricmp(var->m_name, name) == 0) {
			if(var->m_type == PV_BOOL || var->m_type == PV_NUM) {
				*var->m_numValue = value;
				return;
			} else {
				return;
			}
		}
		walk.Next();
	}

	for (auto &entry : m_listSort)
		if (stricmp(entry.name, name) == 0)
			entry.value = value;
}
