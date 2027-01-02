//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Handling of the key mapping screen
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
// _PLAYTEST
// - Builds executable with additional features for playtesting
//
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - Initialized local variables. (Sep 9th 2005 Martin Gühmann)
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "DisplayText.h"
#include "km_screen.h"

#include "c3window.h"
#include "c3_popupwindow.h"
#include "ctp2_button.h"
#include "c3_listitem.h"
#include "c3_static.h"
#include "c3ui.h"
#include "c3_listbox.h"
#include "radiogroup.h"
#include "c3_switch.h"
#include "aui_uniqueid.h"
#include "aui_ranger.h"

#include "keymap.h"
#include "keypress.h"

#include "c3_dropdown.h"
#include "spnewgamewindow.h"

#include "StrDB.h"
#include "controlpanelwindow.h"
#include "ctp2_Static.h"

extern C3UI         *g_c3ui;
extern KEYMAP       *theKeyMap;
extern StringDB     *g_theStringDB;

namespace
{
    // Key mapping categories
    enum KM
    {
        KM_BASIC,
        KM_UNIT,
        KM_SCREEN,
        KM_MAP,
        KM_GAME,

        // placeholder, used as counter
        KM_MAX
    };

    class TabDescriptor
    {
    public:
        TabDescriptor
        (
            const MBCHAR *      name,
            size_t              count
        )
        :   Name                (name),
            Count               (count)
        { ; };

        const MBCHAR *          Name;
        const size_t            Count;

    private:
#ifdef _MSC_VER
        // Not used. Defined to prevent compiler warning.
        TabDescriptor & TabDescriptor::operator = (TabDescriptor const &);
#endif
    };

    TabDescriptor const TAB_INVALID ("", 0);

    // Keep each localized label with its action, independent of enum and tab order.
    struct KeyCommand
    {
        KEY_FUNCTION    action;
        const MBCHAR *  label;
    };

    KeyCommand const    BASIC_FUNCTION[]        =
        {
            { KEY_FUNCTION_MOVE_NORTH,              "str_tbl_ldl_Move_North" },
            { KEY_FUNCTION_MOVE_NORTHWEST,          "str_tbl_ldl_Move_Northwest" },
            { KEY_FUNCTION_MOVE_NORTHEAST,          "str_tbl_ldl_Move_Northeast" },
            { KEY_FUNCTION_MOVE_WEST,               "str_tbl_ldl_Move_West" },
            { KEY_FUNCTION_MOVE_EAST,               "str_tbl_ldl_Move_East" },
            { KEY_FUNCTION_MOVE_SOUTHWEST,          "str_tbl_ldl_Move_Southwest" },
            { KEY_FUNCTION_MOVE_SOUTH,              "str_tbl_ldl_Move_South" },
            { KEY_FUNCTION_MOVE_SOUTHEAST,          "str_tbl_ldl_Move_Southeast" },
            { KEY_FUNCTION_UNIT_CITY_TOGGLE,        "str_tbl_ldl_UnitCityToggle" },
            { KEY_FUNCTION_NEXT_ITEM,               "str_tbl_ldl_Next_UnitCity" },
            { KEY_FUNCTION_PREVIOUS_ARMY,           "str_tbl_ldl_PreviousArmy" },
            { KEY_FUNCTION_KEYBOARD_SELECT_UNIT,    "str_tbl_ldl_Select_Unit" },
            { KEY_FUNCTION_NEXT_ROUND,              "str_tbl_ldl_Next_Round" },
            { KEY_FUNCTION_FORCE_END_TURN,          "str_tbl_ldl_SkipOrdersEndTurn" },
        };

    TabDescriptor const TAB_BASIC
        ("Basic", sizeof(BASIC_FUNCTION) / sizeof(BASIC_FUNCTION[0]));

    KeyCommand const    UNIT_FUNCTION[]         =
        {
            { KEY_FUNCTION_OPEN_WORK_VIEW,          "str_tbl_ldl_Open_Army_Mgmt" },
            { KEY_FUNCTION_SLEEP,                   "str_tbl_ldl_Sleep" },
            { KEY_FUNCTION_ENTRENCH,                "str_tbl_ldl_Entrench" },
            { KEY_FUNCTION_SETTLE,                  "str_tbl_ldl_Settle" },
            { KEY_FUNCTION_PILLAGE,                 "str_tbl_ldl_Pillage" },
            { KEY_FUNCTION_BOMBARD,                 "str_tbl_ldl_Bombard" },
            { KEY_FUNCTION_REFORM,                  "str_tbl_ldl_Reform" },
            { KEY_FUNCTION_EXPEL,                   "str_tbl_ldl_Expel" },
            { KEY_FUNCTION_UNLOAD_TRANS,            "str_tbl_ldl_Unload_Transport" },
            { KEY_FUNCTION_INVESTIGATE_CITY,        "str_tbl_ldl_Investigate_City" },
            { KEY_FUNCTION_PLANT_NUKE,              "str_tbl_ldl_Plant_Nuke" },
            { KEY_FUNCTION_BIOINFECT,               "str_tbl_ldl_Bioinfect" },
            { KEY_FUNCTION_NANOTERROR,              "str_tbl_ldl_Nano_Terror" },
            { KEY_FUNCTION_CREATE_PARK,             "str_tbl_ldl_Create_Park" },
            { KEY_FUNCTION_SPACE_LAUNCH,            "str_tbl_ldl_Launch" },
            // Apolyton additions
            { KEY_FUNCTION_DESCEND,                 "str_tbl_ldl_Decend" },
            { KEY_FUNCTION_PARADROP,                "str_tbl_ldl_Paradrop" },
            { KEY_FUNCTION_GROUP_ARMY,              "str_tbl_ldl_Group_Army" },
            { KEY_FUNCTION_UNGROUP_ARMY,            "str_tbl_ldl_Ungroup_Army" },
            { KEY_FUNCTION_MOVE_ORDER,              "str_tbl_ldl_Move_Order" },
            { KEY_FUNCTION_END_UNIT_TURN,           "str_tbl_ldl_End_Unit_Turn" },
            { KEY_FUNCTION_EXECUTE_ORDERS,          "str_tbl_ldl_Execute_Orders" },
            { KEY_FUNCTION_PROCESS_UNIT_ORDERS,     "str_tbl_ldl_Process_Unit_Orders" },
            { KEY_FUNCTION_AUTO_EXPLORE,            "str_tbl_ldl_Auto_Explore" },
};
    TabDescriptor const TAB_UNIT
        ("Unit", sizeof(UNIT_FUNCTION) / sizeof(UNIT_FUNCTION[0]));

    KeyCommand const    SCREEN_FUNCTION[]       =
        {
            { KEY_FUNCTION_OPEN_CIV_STATUS,         "str_tbl_ldl_Open_Civ_Status" },
            { KEY_FUNCTION_OPEN_CITY_STATUS,        "str_tbl_ldl_Open_City_Status" },
            { KEY_FUNCTION_CITY_MANAGEMENT,         "str_tbl_ldl_Open_City_Management" },
            { KEY_FUNCTION_BUILD_QUEUE,             "str_tbl_ldl_Open_Build_Queue" },
            { KEY_FUNCTION_CLEAR_QUEUE,             "str_tbl_ldl_Clear_Queue" },
            { KEY_FUNCTION_PREVIOUS_CITY,           "TOOLTIP_CITYMAN_MAIN_PREVCITY_BUTTON" },
            { KEY_FUNCTION_NEXT_CITY,               "TOOLTIP_CITYMAN_MAIN_NEXTCITY_BUTTON" },
            { KEY_FUNCTION_OPEN_SCIENCE_STATUS,     "str_tbl_ldl_Open_Science_Status" },
            { KEY_FUNCTION_OPEN_UNIT_STATUS,        "str_tbl_ldl_Open_Unit_Status" },
            { KEY_FUNCTION_OPEN_TRADE_STATUS,       "str_tbl_ldl_Open_Trade_Status" },
            { KEY_FUNCTION_TRADE_SUMMARY,           "str_tbl_ldl_Open_Trade_Summary" },
            { KEY_FUNCTION_OPEN_DIPLOMACY,          "str_tbl_ldl_Open_Diplomacy" },
            { KEY_FUNCTION_NEW_PROPOSAL,            "str_tbl_ldl_Open_Dip_Wizard" },
            { KEY_FUNCTION_OPEN_MESSAGE,            "str_tbl_ldl_Message" },
            { KEY_FUNCTION_GAIA,                    "str_tbl_ldl_Gaia" },
            { KEY_FUNCTION_OPEN_GREAT_LIBRARY,      "str_tbl_ldl_Open_Great_Library" },
            { KEY_FUNCTION_OPEN_INFO_SCREEN,        "str_tbl_ldl_Open_Info_Screen" },
            { KEY_FUNCTION_TIMELINE,                "str_tbl_ldl_Open_Wonders" },
            { KEY_FUNCTION_RANK,                    "str_tbl_ldl_Open_Ranking" },
            { KEY_FUNCTION_CIV_TAB,                 "str_tbl_ldl_Civ_Tab" },
            { KEY_FUNCTION_CITY_TAB,                "str_tbl_ldl_City_Tab" },
            { KEY_FUNCTION_UNIT_TAB,                "str_tbl_ldl_Unit_Tab" },
            { KEY_FUNCTION_MSG_TAB,                 "str_tbl_ldl_Msg_Tab" },
            { KEY_FUNCTION_TILE_TAB,                "str_tbl_ldl_TileImp_Tab" },
            { KEY_FUNCTION_CHAT_KEY,                "str_tbl_ldl_Open_Chat" },
            { KEY_FUNCTION_NETWORK_PLAYERS_SCREEN,  "str_tbl_ldl_Open_Network_Screen" },
            { KEY_FUNCTION_OPEN_SCENARIO_EDITOR,    "str_tbl_ldl_Open_Scenario_Editor" },
            // Apolyton additions
            { KEY_FUNCTION_EXECUTE_EYEPOINT,        "str_tbl_ldl_Execute_Eyepoint" },
            { KEY_FUNCTION_YES,                     "str_tbl_ldl_Yes" },
            { KEY_FUNCTION_NO,                      "str_tbl_ldl_No" },
        };
    TabDescriptor const TAB_SCREEN
        ("Screen", sizeof(SCREEN_FUNCTION) / sizeof(SCREEN_FUNCTION[0]));

    KeyCommand const    MAP_FUNCTION[]          =
        {
            { KEY_FUNCTION_TOGGLE_CITY_NAMES,       "str_tbl_ldl_Toggle_City_Names" },
            { KEY_FUNCTION_TOGGLE_TRADE_ROUTES,     "str_tbl_ldl_Toggle_Trade_Routes" },
            { KEY_FUNCTION_TOGGLE_TILE_YIELDS,      "str_tbl_ldl_Toggle_Tile_Yields" },
            { KEY_FUNCTION_CENTER_MAP,              "str_tbl_ldl_Center_Map_on_UnitCity" },
            { KEY_FUNCTION_CLOSE,                   "str_tbl_ldl_Close_Message" },
            { KEY_FUNCTION_TOGGLE_RADAR,            "str_tbl_ldl_Toggle_Radar" },
            { KEY_FUNCTION_TOGGLE_CONTROL_PANEL,    "str_tbl_ldl_Toggle_Ctl_Panel" },
            { KEY_FUNCTION_TOGGLE_ALL,              "str_tbl_ldl_Toggle_All" },
            { KEY_FUNCTION_ZOOM_IN1,                "str_ldl_ZoomIn" },
            { KEY_FUNCTION_ZOOM_OUT1,               "str_ldl_ZoomOut" },
            // Apolyton additions
#if defined(_PLAYTEST)
            { KEY_FUNCTION_GAMESTATE_DEBUG,         "str_tbl_ldl_Gamestate_Debug" },
            { KEY_FUNCTION_RAND_TEST,               "str_tbl_ldl_Rand_Test" },
            { KEY_FUNCTION_ENTER_COMMAND,           "str_tbl_ldl_Command_Enter" },
            { KEY_FUNCTION_ENTER_COMMAND_ALTERNATE, "str_tbl_ldl_Command_Enter_Alternate" },
#endif
            { KEY_FUNCTION_TOGGLE_SPACE,            "str_tbl_ldl_Toggle_Space" },
        };
    TabDescriptor const TAB_MAP
        ("Map", sizeof(MAP_FUNCTION) / sizeof(MAP_FUNCTION[0]));

    KeyCommand const    GAME_FUNCTION[]         =
        {
            { KEY_FUNCTION_REMAP_KEYBOARD,          "str_tbl_ldl_ReMap_Keyboard" },
            { KEY_FUNCTION_OPEN_OPTIONS_SCREEN,     "str_tbl_ldl_Open_Options_Screen" },
            { KEY_FUNCTION_SOUND_OPTIONS,           "str_tbl_ldl_Sound_Options" },
            { KEY_FUNCTION_MUSIC_OPTIONS,           "str_tbl_ldl_Music_Options" },
            { KEY_FUNCTION_LANGUAGE_OPTIONS,        "str_tbl_ldl_Language_Options" },
            { KEY_FUNCTION_GRAPHICS_OPTIONS,        "str_tbl_ldl_Graphics_Options" },
#if defined(__AUI_USE_SDL__)
            { KEY_FUNCTION_TOGGLE_FULLSCREEN,       "str_tbl_ldl_ToggleFullscreen" },
#endif
            { KEY_FUNCTION_GAMEPLAY_OPTIONS,        "str_tbl_ldl_Gameplay_Options" },
            { KEY_FUNCTION_ADVANCED_OPTIONS,        "str_tbl_ldl_Advanced_Options" },
            { KEY_FUNCTION_RESTART,                 "str_tbl_ldl_Restart_Game" },
            { KEY_FUNCTION_NEW_GAME,                "str_tbl_ldl_New_Game" },
            { KEY_FUNCTION_SAVE_GAME,               "str_tbl_ldl_Save_Game" },
            { KEY_FUNCTION_LOAD_GAME,               "str_tbl_ldl_Load_Game" },
            { KEY_FUNCTION_SAVE_WORLD,              "str_tbl_ldl_Save_World" },
            { KEY_FUNCTION_LOAD_WORLD,              "str_tbl_ldl_Load_World" },
            { KEY_FUNCTION_QUIT,                    "str_tbl_ldl_Quit" },
        };
    TabDescriptor const TAB_GAME
        ("Game", sizeof(GAME_FUNCTION) / sizeof(GAME_FUNCTION[0]));

    TabDescriptor const * TAB[KM_MAX] =
        {
            &TAB_BASIC,
            &TAB_UNIT,
            &TAB_SCREEN,
            &TAB_MAP,
            &TAB_GAME
        };

//----------------------------------------------------------------------------
// Function prototypes
//----------------------------------------------------------------------------

    AUI_ERRCODE km_screen_Initialize(void);
    void        km_screen_loadKeyList(void);

//----------------------------------------------------------------------------
// Variables
//----------------------------------------------------------------------------

    ctp2_Static  *      s_groupStatic       = NULL;
    c3_ListBox  *       s_keyList           = NULL;
    c3_PopupWindow *    s_km_screen         = NULL;
    ctp2_Button *       s_resetButton       = NULL;
    KM                  s_selected          = KM_BASIC;
    ctp2_Button **      s_switch            = NULL;

//----------------------------------------------------------------------------
// Function definitions
//----------------------------------------------------------------------------

//----------------------------------------------------------------------------
//
// Name       : km_screen_loadKeyList
//
// Description: Generate a list of key mappings to display
//
// Parameters : -
//
// Globals    : s_selected  : (input) category of key mappings to display
//              s_keyList   : (output) the generated list
//
// Returns    : -
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
void km_screen_loadKeyList(void)
{
	MBCHAR ldl[_MAX_PATH];
	sprintf(ldl, "KeyListItem");

    KeyCommand const    *   functionList;
    size_t                  functionCount;

	switch (s_selected)
    {
    default:
        functionCount   = TAB_INVALID.Count;
        functionList    = NULL;
        break;

	case KM_BASIC:
        functionCount   = TAB[s_selected]->Count;
        functionList    = BASIC_FUNCTION;
		break;

	case KM_UNIT:
        functionCount   = TAB[s_selected]->Count;
        functionList    = UNIT_FUNCTION;
		break;

	case KM_SCREEN:
        functionCount   = TAB[s_selected]->Count;
        functionList    = SCREEN_FUNCTION;
        break;

	case KM_MAP:
        functionCount   = TAB[s_selected]->Count;
        functionList    = MAP_FUNCTION;
		break;

	case KM_GAME:
        functionCount   = TAB[s_selected]->Count;
        functionList    = GAME_FUNCTION;
		break;
	}

	s_keyList->Clear();
	for (size_t i = 0; i < functionCount; ++i)
    {
        const KeyCommand &command = functionList[i];
        const MBCHAR *name = g_theStringDB->GetNameStr(command.label);
        if (!name && command.action == KEY_FUNCTION_FORCE_END_TURN)
            name = "End turn (skip orders)";
        if (!name && command.action == KEY_FUNCTION_TOGGLE_FULLSCREEN)
            name = "Toggle fullscreen";
        if (!name) continue; // Function not supported by this mod

        AUI_ERRCODE errcode = AUI_ERRCODE_OK;
        KeyListItem *item = new KeyListItem(&errcode, command.action,
            theKeyMap->get_keycode(command.action), ldl, name);
        Assert(AUI_NEWOK(item, errcode));
        if (AUI_NEWOK(item, errcode))
            s_keyList->AddItem(item);
    }
}

//----------------------------------------------------------------------------
//
// Name       : km_screen_Initialize
//
// Description: Initialise static variables
//
// Parameters : -
//
// Globals    : s_groupStatic
//              s_keyList
//              s_km_screen
//              s_resetButton
//              s_switch
//
// Returns    : AUI_ERRCODE : initialisation result
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
AUI_ERRCODE km_screen_Initialize( void )
{
	AUI_ERRCODE errcode = AUI_ERRCODE_OK;
	MBCHAR		windowBlock[ k_AUI_LDL_MAXBLOCK + 1 ];
	MBCHAR		groupBlock[ k_AUI_LDL_MAXBLOCK + 1 ];
	MBCHAR		controlBlock[ k_AUI_LDL_MAXBLOCK + 1 ];
	sint32 i;

	if ( s_km_screen ) return AUI_ERRCODE_OK;

	strcpy(windowBlock, "KmScreen");

	{
		s_km_screen = new c3_PopupWindow( &errcode, aui_UniqueId(), windowBlock, 16, AUI_WINDOW_TYPE_FLOATING );
		Assert( AUI_NEWOK(s_km_screen, errcode) );
		if ( !AUI_NEWOK(s_km_screen, errcode) ) return errcode;

		s_km_screen->Resize(s_km_screen->Width(),s_km_screen->Height());
		s_km_screen->GrabRegion()->Resize(s_km_screen->Width(),s_km_screen->Height());
		s_km_screen->SetStronglyModal(TRUE);
	}

	s_km_screen->AddClose( km_screen_backPress );

	sprintf( controlBlock, "%s.%s", windowBlock, "Name" );
	s_km_screen->AddTitle( controlBlock );


	s_switch = new ctp2_Button*[KM_MAX];

	sprintf( groupBlock, "%s.%s", windowBlock, "Group" );




	s_groupStatic = new ctp2_Static(&errcode, aui_UniqueId(), groupBlock);
	Assert(AUI_NEWOK(s_groupStatic, errcode));
	if(!AUI_NEWOK(s_groupStatic, errcode)) return errcode;

	for ( i = KM_BASIC;i < KM_MAX;i++ ) {
		sprintf(controlBlock, "%s.%s", groupBlock, TAB[i]->Name);
		s_switch[i] = new ctp2_Button( &errcode, aui_UniqueId(), controlBlock, km_screen_switchPress );
		Assert( AUI_NEWOK(s_switch[i], errcode) );
		if ( !AUI_NEWOK(s_switch[i], errcode) ) return errcode;
	}

	s_switch[s_selected]->SetToggleState(true);

	sprintf( controlBlock, "%s.%s", windowBlock, "ResetButton" );
	s_resetButton = new ctp2_Button( &errcode, aui_UniqueId(), controlBlock, km_screen_resetPress );
	Assert( AUI_NEWOK(s_resetButton, errcode) );
	if ( !AUI_NEWOK(s_resetButton, errcode) ) return errcode;

	sprintf( controlBlock, "%s.%s", windowBlock, "KeyList" );
	s_keyList = new c3_ListBox( &errcode, aui_UniqueId(), controlBlock );
	Assert( AUI_NEWOK(s_keyList, errcode) );
	if ( !AUI_NEWOK(s_keyList, errcode) ) return errcode;

	errcode = aui_Ldl::SetupHeirarchyFromRoot( windowBlock );
	Assert( AUI_SUCCESS(errcode) );

	return AUI_ERRCODE_OK;
}

} // namespace








sint32	g_isKMScreen = FALSE;




sint32 km_screen_displayMyWindow()
{
	g_isKMScreen = TRUE;

	sint32 const    retval  = s_km_screen ? 0 : km_screen_Initialize();
	km_screen_loadKeyList();

	if (g_c3ui)
	{
		AUI_ERRCODE const   auiErr = g_c3ui->AddWindow(s_km_screen);
		Assert(auiErr == AUI_ERRCODE_OK);
		g_c3ui->RegisterCleanup(&km_screen_Cleanup);
	}

	return retval;
}

sint32 km_screen_removeMyWindow(uint32 action)
{
	if ( action != (uint32)AUI_BUTTON_ACTION_EXECUTE ) return 0;

	if(!s_km_screen) return 0;

	if (g_c3ui && s_km_screen)
	{
		AUI_ERRCODE const auiErr = g_c3ui->RemoveWindow(s_km_screen->Id());
		Assert( auiErr == AUI_ERRCODE_OK );
	}

	g_isKMScreen = FALSE;

	if(theKeyMap) {
		theKeyMap->save();
	}

	return 1;
}




void km_screen_Cleanup()
{
	g_isKMScreen    = FALSE;

#define mycleanup(mypointer) { delete mypointer; mypointer = NULL; };

	if (g_c3ui && s_km_screen)
	{
		g_c3ui->RemoveWindow(s_km_screen->Id());
	}

	mycleanup( s_groupStatic );

	if (s_switch)
	{
		for (size_t i = 0; i < KM_MAX; ++i)
		{
			mycleanup( s_switch[i] );
		}
		delete [] s_switch;
		s_switch = NULL;
	}

	mycleanup( s_resetButton );
	mycleanup( s_keyList );
	mycleanup(s_km_screen);
#undef mycleanup

}




void km_screen_backPress(aui_Control *control, uint32 action, uint32 data, Cookie cookie )
{
	if(km_screen_removeMyWindow(action))
	{
	}
}

void km_screen_resetPress(aui_Control *control, uint32 action, uint32 data, Cookie cookie )
{
	if ( action != (uint32)AUI_BUTTON_ACTION_EXECUTE ) return;

	cleanup_keymap();
	init_defaultKeymap();
	km_screen_loadKeyList();
}

void km_screen_switchPress(aui_Control *control, uint32 action, uint32 data, Cookie cookie )
{
	if (AUI_SWITCH_ACTION_ON == action)
	{
		s_switch[s_selected]->SetToggleState(false);

		for (size_t i = 0; i < KM_MAX; ++i)
		{
			if (control == s_switch[i])
			{
				s_switch[i]->SetToggleState(true);
				s_selected = static_cast<KM>(i);
				km_screen_loadKeyList();
			}
		}
	}
}

sint32 km_screen_remapKey( WPARAM wParam, LPARAM lParam )
{
	KeyListItem *item;

	item = (KeyListItem *)s_keyList->GetSelectedItem();
	if (!item || (lParam & (1L << 30))) return 0;

	KEY_FUNCTION keyFunc = KEY_FUNCTION(item->GetKey());
	theKeyMap->remap_key(keyFunc, static_cast<uint32>(wParam));
	item->UpdateKey( theKeyMap->get_keycode(keyFunc) );


	sint32 curIndex = s_keyList->GetSelectedItemIndex();
	sint32 curRangerPos = s_keyList->GetVerticalRanger()->GetValueY();

	km_screen_loadKeyList();

	s_keyList->SelectItem(curIndex);
	s_keyList->GetVerticalRanger()->SetValue(0, curRangerPos);

	return 1;
}

KeyListItem::KeyListItem(AUI_ERRCODE *retval, sint32 index, uint32 keycode, const MBCHAR *ldlBlock, const MBCHAR *name)
	:
	aui_ImageBase(ldlBlock),
	aui_TextBase(ldlBlock, (const MBCHAR *)NULL),
	c3_ListItem( retval, ldlBlock),
	m_name(name)
{
	Assert( AUI_SUCCESS(*retval) );
	if ( !AUI_SUCCESS(*retval) ) return;

	*retval = InitCommonLdl(index, keycode, ldlBlock);
	Assert( AUI_SUCCESS(*retval) );
	if ( !AUI_SUCCESS(*retval) ) return;
}

AUI_ERRCODE KeyListItem::InitCommonLdl(sint32 index, uint32 keycode, const MBCHAR *ldlBlock)
{
	MBCHAR			block[ k_AUI_LDL_MAXBLOCK + 1 ];
	AUI_ERRCODE		retval;

	// Keep the numbered strings in existing layouts and mods in place.
	m_index = index;
	m_keycode = keycode;

	c3_Static		*subItem;

	sprintf(block, "%s.%s", ldlBlock, "Name");
	subItem = new c3_Static(&retval, aui_UniqueId(), block);
	AddChild(subItem);

	sprintf( block, "%s.%s", ldlBlock, "Keycode" );
	subItem = new c3_Static( &retval, aui_UniqueId(), block );
	AddChild( subItem );

	Update();

	return AUI_ERRCODE_OK;
}

//----------------------------------------------------------------------------
//
// Name       : km_GetKeyName
//
// Description: Get the name of a key code.
//
// Parameters : code            : the key code
//
// Globals    : g_theStringDB
//
// Returns    : MBCHAR const *  : the name
//
// Remark(s)  : The returned result is only valid until the next call of this
//              function.
//              TODO: replace this with something like a std::string, to get
//                    rid of this life-time problem.
//
//----------------------------------------------------------------------------
const MBCHAR * km_GetKeyName(uint32 code)
{
	static MBCHAR str[_MAX_PATH];
	const char *ctrl = g_theStringDB->GetNameStr("str_control_key");

	if (Shortcut::IsShortcut(code))
	{
		static std::string name;
		name = Shortcut::Name(code, ctrl ? ctrl : "Ctrl");
		return name.c_str();
	}

	switch(code) {
		case '\t' + 128: strcpy(str, g_theStringDB->GetNameStr("KEY_NAME_TAB")); break;
		case '\r' + 128: strcpy(str, g_theStringDB->GetNameStr("KEY_NAME_ENTER"));  break;
		case ' ': strcpy(str, g_theStringDB->GetNameStr("KEY_NAME_SPACE"));   break;
		case 8 + 128:   strcpy(str, g_theStringDB->GetNameStr("KEY_NAME_BACKSPACE")); break;
		case k_KEYCODE_PAGE_UP:   return "Page Up";
		case k_KEYCODE_PAGE_DOWN: return "Page Down";
		case '0' + 128: strcpy(str, "F10"); break;
		case '!' + 128: strcpy(str, "F11"); break;
		case '@' + 128: strcpy(str, "F12"); break;
		default:
			if(code >= ('1' | 0x80) && code <= ('9' | 0x80))
			{
				sprintf(str, "F%d", code & 0x7f - '1' + 1);
			}
			else if(isprint(code))
			{
				sprintf(str, "%c", code);
			}
			else if(code >= 1 && code <= 26)
			{
				sprintf(str, "%s + %c", ctrl, code + 'a' - 1);
			}
			else
			{
				sprintf(str, "%c", code);
			}
			break;
	}

	return str;
}

void KeyListItem::Update(void)
{
	c3_Static * subName = static_cast<c3_Static *>(GetChildByIndex(0));
	subName->SetText(m_name);

	c3_Static * subKey  = static_cast<c3_Static *>(GetChildByIndex(1));
	subKey->SetText(km_GetKeyName(m_keycode));
}

void KeyListItem::UpdateKey( uint32 keycode )
{
	m_keycode = keycode;

	c3_Static * subKey  = static_cast<c3_Static *>(GetChildByIndex(1));
	subKey->SetText(km_GetKeyName(m_keycode));

	s_keyList->ShouldDraw();
}

//----------------------------------------------------------------------------
//
// Name       : KeyListItem::GetKeyFromKMScreen
//
// Description: Get the name of a key code.
//
// Parameters : keycode         : the key code
//
// Globals    : -
//
// Returns    : MBCHAR const *  : the name
//
// Remark(s)  : The returned result is only valid until the next call of this
//              function.
//              TODO: replace this with something like a std::string, to get
//                    rid of this life-time problem.
//
//----------------------------------------------------------------------------
const MBCHAR * KeyListItem::GetKeyFromKMScreen(uint32 keycode)
{
	return km_GetKeyName(keycode);
}

sint32 KeyListItem::Compare(c3_ListItem *item2, uint32 column)
{
	switch (column)
	{
		default:
			break;

		case 0:
		case 1:
		{
			c3_Static * i1 = (c3_Static *)this->GetChildByIndex(column);
			c3_Static * i2 = (c3_Static *)item2->GetChildByIndex(column);

			return DisplayText::Compare(i1->GetText(), i2->GetText());
		}
	}

	return 0;
}
