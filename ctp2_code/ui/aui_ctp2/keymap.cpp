//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Key map handling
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
// - Added music options key (Ahenobarb)
// - Function table order and range corrections.
// - Functions missing from userkeymap.txt get their keymap.txt key if free.
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "Globals.h"
#include "keymap.h"
#if defined(__AUI_USE_SDL__)
#include <SDL2/SDL_scancode.h>
#else
#include <dinput.h>
#endif
#include "CivPaths.h"
#include "c3files.h"
#include "c3errors.h"
#include "controlpanelwindow.h"

static FUNC_TABLE func2key[] = {

	// No action
	{ 0, KEY_FUNCTION_NOOP, "NOOP"},

	// Basic commands
	{ 0, KEY_FUNCTION_MOVE_NORTH, "MOVE_NORTH"},
	{ 0, KEY_FUNCTION_MOVE_NORTHWEST, "MOVE_NORTHWEST"},
	{ 0, KEY_FUNCTION_MOVE_NORTHEAST, "MOVE_NORTHEAST"},
	{ 0, KEY_FUNCTION_MOVE_WEST, "MOVE_WEST"},
	{ 0, KEY_FUNCTION_MOVE_EAST, "MOVE_EAST"},
	{ 0, KEY_FUNCTION_MOVE_SOUTHWEST, "MOVE_SOUTHWEST"},
	{ 0, KEY_FUNCTION_MOVE_SOUTH, "MOVE_SOUTH"},
	{ 0, KEY_FUNCTION_MOVE_SOUTHEAST, "MOVE_SOUTHEAST"},
	{ 0, KEY_FUNCTION_UNIT_CITY_TOGGLE, "UNIT_CITY_TOGGLE"},
	{ 0, KEY_FUNCTION_NEXT_ITEM, "NEXT_ITEM"},
	{ 0, KEY_FUNCTION_KEYBOARD_SELECT_UNIT, "KEYBOARD_SELECT_UNIT"},
	{ 0, KEY_FUNCTION_NEXT_ROUND, "NEXTROUND"},
	{ 0, KEY_FUNCTION_ENDTURN, "ENDTURN"},

	// Unit controls
	{ 0, KEY_FUNCTION_OPEN_WORK_VIEW, "OPEN_ARMY_MGR"},
	{ 0, KEY_FUNCTION_SLEEP, "SLEEP"},
	{ 0, KEY_FUNCTION_ENTRENCH, "ENTRENCH"},
	{ 0, KEY_FUNCTION_SETTLE, "SETTLE"},
	{ 0, KEY_FUNCTION_PILLAGE, "PILLAGE"},
	{ 0, KEY_FUNCTION_BOMBARD, "BOMBARD"},
	{ 0, KEY_FUNCTION_REFORM, "REFORM"},
	{ 0, KEY_FUNCTION_EXPEL, "EXPEL"},
	{ 0, KEY_FUNCTION_UNLOAD_TRANS, "UNLOAD_TRANS"},
	{ 0, KEY_FUNCTION_INVESTIGATE_CITY, "INVESTIGATE_CITY"},
	{ 0, KEY_FUNCTION_PLANT_NUKE, "PLANT_NUKE"},
	{ 0, KEY_FUNCTION_BIOINFECT, "BIOINFECT"},
	{ 0, KEY_FUNCTION_NANOTERROR, "NANOTERROR"},
	{ 0, KEY_FUNCTION_CREATE_PARK, "CREATE_PARK"},
	{ 0, KEY_FUNCTION_SPACE_LAUNCH, "SPACE_LAUNCH"},
	{ 0, KEY_FUNCTION_DESCEND, "DESCEND"},
	{ 0, KEY_FUNCTION_PARADROP, "PARADROP"},
	{ 0, KEY_FUNCTION_GROUP_ARMY, "GROUP_ARMY"},
	{ 0, KEY_FUNCTION_UNGROUP_ARMY, "UNGROUP_ARMY"},
	{ 0, KEY_FUNCTION_MOVE_ORDER, "MOVE_ORDER"},
	{ 0, KEY_FUNCTION_END_UNIT_TURN, "END_UNIT_TURN"},
	{ 0, KEY_FUNCTION_EXECUTE_ORDERS, "EXECUTE_ORDERS"},
	{ 0, KEY_FUNCTION_PROCESS_UNIT_ORDERS, "PROCESS_UNIT_ORDERS" },

	// Screen controls
	{ 0, KEY_FUNCTION_OPEN_CIV_STATUS, "OPEN_CIV_STATUS"},
	{ 0, KEY_FUNCTION_OPEN_CITY_STATUS, "OPEN_CITY_STATUS"},
	{ 0, KEY_FUNCTION_CITY_MANAGEMENT, "CITY_MANAGEMENT"},
	{ 0, KEY_FUNCTION_BUILD_QUEUE, "BUILD_QUEUE"},
	{ 0, KEY_FUNCTION_CLEAR_QUEUE, "CLEAR_QUEUE"},
	{ 0, KEY_FUNCTION_OPEN_SCIENCE_STATUS, "OPEN_SCIENCE_STATUS"},
	{ 0, KEY_FUNCTION_OPEN_UNIT_STATUS, "OPEN_UNIT_STATUS"},
	{ 0, KEY_FUNCTION_OPEN_TRADE_STATUS, "OPEN_TRADE_STATUS"},
	{ 0, KEY_FUNCTION_TRADE_SUMMARY, "TRADE_SUMMARY"},
	{ 0, KEY_FUNCTION_OPEN_DIPLOMACY, "OPEN_DIPLOMACY"},
	{ 0, KEY_FUNCTION_NEW_PROPOSAL, "NEW_PROPOSAL"},
	{ 0, KEY_FUNCTION_OPEN_MESSAGE, "MESSAGE"},
	{ 0, KEY_FUNCTION_GAIA, "GAIA"},
	{ 0, KEY_FUNCTION_OPEN_GREAT_LIBRARY, "OPEN_GREAT_LIBRARY"},
	{ 0, KEY_FUNCTION_OPEN_INFO_SCREEN, "OPEN_INFO_SCREEN"},
	{ 0, KEY_FUNCTION_TIMELINE, "TIMELINE"},
	{ 0, KEY_FUNCTION_RANK, "RANK"},
	{ 0, KEY_FUNCTION_CIV_TAB, "CIVTAB"},
	{ 0, KEY_FUNCTION_CITY_TAB, "CITYTAB"},
	{ 0, KEY_FUNCTION_UNIT_TAB, "UNITTAB"},
	{ 0, KEY_FUNCTION_MSG_TAB, "MSGTAB"},
	{ 0, KEY_FUNCTION_TILE_TAB, "TILETAB"},
	{ 0, KEY_FUNCTION_CHAT_KEY, "CHAT_KEY"},
	{ 0, KEY_FUNCTION_NETWORK_PLAYERS_SCREEN, "NETWORK_PLAYERS_SCREEN"},
	{ 0, KEY_FUNCTION_OPEN_SCENARIO_EDITOR, "OPEN_SCENARIO_EDITOR"},
	{ 0, KEY_FUNCTION_EXECUTE_EYEPOINT, "EXECUTE_EYEPOINT"},
	{ 0, KEY_FUNCTION_YES, "YES"},
	{ 0, KEY_FUNCTION_NO, "NO"},

	// Game options
	{ 0, KEY_FUNCTION_REMAP_KEYBOARD, "REMAP_KEYBOARD"},
	{ 0, KEY_FUNCTION_OPEN_OPTIONS_SCREEN, "OPEN_OPTIONS_SCREEN"},
	{ 0, KEY_FUNCTION_SOUND_OPTIONS, "SOUND_OPTIONS"},
	{ 0, KEY_FUNCTION_MUSIC_OPTIONS, "MUSIC_OPTIONS"},
	{ 0, KEY_FUNCTION_LANGUAGE_OPTIONS, "LANGUAGE_OPTIONS"},
	{ 0, KEY_FUNCTION_GRAPHICS_OPTIONS, "GRAPHICS_OPTIONS"},
	{ 0, KEY_FUNCTION_GAMEPLAY_OPTIONS, "GAMEPLAY_OPTIONS"},
	{ 0, KEY_FUNCTION_ADVANCED_OPTIONS, "ADVANCED_OPTIONS"},
	{ 0, KEY_FUNCTION_RESTART, "RESTART"},
	{ 0, KEY_FUNCTION_NEW_GAME, "NEW_GAME"},
	{ 0, KEY_FUNCTION_SAVE_GAME, "SAVE_GAME"},
	{ 0, KEY_FUNCTION_LOAD_GAME, "LOAD_GAME"},
	{ 0, KEY_FUNCTION_SAVE_WORLD, "SAVE_WORLD"},
	{ 0, KEY_FUNCTION_LOAD_WORLD, "LOAD_WORLD"},
	{ 0, KEY_FUNCTION_QUIT, "QUIT"},

	// Map controls
	{ 0, KEY_FUNCTION_TOGGLE_CITY_NAMES, "CITY_NAMES"},
	{ 0, KEY_FUNCTION_TOGGLE_TRADE_ROUTES, "TRADE_ROUTES"},
	{ 0, KEY_FUNCTION_CENTER_MAP, "CENTER_MAP"},
	{ 0, KEY_FUNCTION_CLOSE, "CLOSE"},
	{ 0, KEY_FUNCTION_TOGGLE_RADAR, "TOGGLE_RADAR"},
	{ 0, KEY_FUNCTION_TOGGLE_CONTROL_PANEL, "TOGGLE_CONTROL_PANEL"},
	{ 0, KEY_FUNCTION_TOGGLE_ALL, "TOGGLE_ALL"},
	{ 0, KEY_FUNCTION_ZOOM_IN1,  "ZOOM_IN1"},
	{ 0, KEY_FUNCTION_ZOOM_OUT1, "ZOOM_OUT1"},

	// Playtest
	{ 0, KEY_FUNCTION_RAND_TEST, "RAND_TEST"},
	{ 0, KEY_FUNCTION_GAMESTATE_DEBUG, "GAMESTATE_DEBUG"},
	{ 0, KEY_FUNCTION_ENTER_COMMAND, "ENTER_COMMAND"},
	{ 0, KEY_FUNCTION_ENTER_COMMAND_ALTERNATE, "ENTER_COMMAND_ALTERNATE"},

	// Map controls added later
	{ 0, KEY_FUNCTION_TOGGLE_TILE_YIELDS, "TILE_YIELDS"},

	// Miscellaneous (CTP1, not shown at option|keyboard)
	// For these there are no strings available in km_screen.ldl.
	// Everything without strings in km_screen.ldl comes below.
	{ 0, KEY_FUNCTION_TOGGLE_SPACE, "TOGGLE_SPACE"},
	{ 0, KEY_FUNCTION_PREVIOUS_ARMY, "PREVIOUS_ARMY"},
	{ 0, KEY_FUNCTION_ZOOM_OUT2, "ZOOM_OUT2"},
	{ 0, KEY_FUNCTION_ZOOM_IN2, "ZOOM_IN2"},
	{ 0, KEY_FUNCTION_HELP_MODE_TOGGLE, "HELP_MODE_TOGGLE"},
	{ 0, KEY_FUNCTION_MOVE_UP_OR_DOWN, "MOVE_UP_OR_DOWN"},
	{ 0, KEY_FUNCTION_OPEN_CITY_VIEW, "OPEN_CITY_VIEW"},
	{ 0, KEY_FUNCTION_PREVIOUS_CITY, "PREVIOUS_CITY"},
	{ 0, KEY_FUNCTION_NEXT_CITY, "NEXT_CITY"},
	{ 0, KEY_FUNCTION_CONTROL_BUILD, "CONTROL_BUILD"},
	{ 0, KEY_FUNCTION_CONTROL_NEXT, "CONTROL_NEXT"},
	{ 0, KEY_FUNCTION_CONTROL_PREV, "CONTROL_PREV"},
	{ 0, KEY_FUNCTION_AUTO_EXPLORE, "AUTO_EXPLORE"},
	{ 0, KEY_FUNCTION_FORCE_END_TURN, "FORCE_END_TURN"},
	{ 0, KEY_FUNCTION_TOGGLE_FULLSCREEN, "TOGGLE_FULLSCREEN"}
};

namespace Shortcut
{
// Use physical positions so a layout switch never changes the shortcut.
#if defined(__AUI_USE_SDL__)
#define SCAN(directInput, sdl) SDL_SCANCODE_##sdl
#else
#define SCAN(directInput, sdl) DIK_##directInput
#endif
#define KEY(key) { #key, SCAN(key, key) }

struct Key
{
    const char *name;
    uint32 scan;
    char symbol = 0;
};

static const Key keys[] = {
    KEY(A), KEY(B), KEY(C), KEY(D), KEY(E), KEY(F), KEY(G), KEY(H), KEY(I),
    KEY(J), KEY(K), KEY(L), KEY(M), KEY(N), KEY(O), KEY(P), KEY(Q), KEY(R),
    KEY(S), KEY(T), KEY(U), KEY(V), KEY(W), KEY(X), KEY(Y), KEY(Z),
    KEY(0), KEY(1), KEY(2), KEY(3), KEY(4), KEY(5), KEY(6), KEY(7), KEY(8), KEY(9),
    KEY(F1), KEY(F2), KEY(F3), KEY(F4), KEY(F5), KEY(F6), KEY(F7), KEY(F8),
    KEY(F9), KEY(F10), KEY(F11), KEY(F12), KEY(F13), KEY(F14), KEY(F15),

    {"Grave", SCAN(GRAVE, GRAVE), '`'}, {"Minus", SCAN(MINUS, MINUS), '-'},
    {"Equal", SCAN(EQUALS, EQUALS), '='}, {"Backslash", SCAN(BACKSLASH, BACKSLASH), '\\'},
    {"LeftBracket", SCAN(LBRACKET, LEFTBRACKET), '['},
    {"RightBracket", SCAN(RBRACKET, RIGHTBRACKET), ']'},
    {"Semicolon", SCAN(SEMICOLON, SEMICOLON), ';'},
    {"Apostrophe", SCAN(APOSTROPHE, APOSTROPHE), '\''},
    {"Comma", SCAN(COMMA, COMMA), ','}, {"Period", SCAN(PERIOD, PERIOD), '.'},
    {"Slash", SCAN(SLASH, SLASH), '/'}, {"IntlBackslash", SCAN(OEM_102, NONUSBACKSLASH)},

    {"Space", SCAN(SPACE, SPACE)}, {"Enter", SCAN(RETURN, RETURN)},
    {"Tab", SCAN(TAB, TAB)}, {"Backspace", SCAN(BACK, BACKSPACE)},
    {"Escape", SCAN(ESCAPE, ESCAPE)}, {"Delete", SCAN(DELETE, DELETE)},
    {"Insert", SCAN(INSERT, INSERT)}, {"Home", SCAN(HOME, HOME)}, {"End", SCAN(END, END)},
    {"PageUp", SCAN(PRIOR, PAGEUP)}, {"PageDown", SCAN(NEXT, PAGEDOWN)},
    {"Left", SCAN(LEFT, LEFT)}, {"Right", SCAN(RIGHT, RIGHT)},
    {"Up", SCAN(UP, UP)}, {"Down", SCAN(DOWN, DOWN)},

    {"NumPad0", SCAN(NUMPAD0, KP_0)}, {"NumPad1", SCAN(NUMPAD1, KP_1)},
    {"NumPad2", SCAN(NUMPAD2, KP_2)}, {"NumPad3", SCAN(NUMPAD3, KP_3)},
    {"NumPad4", SCAN(NUMPAD4, KP_4)}, {"NumPad5", SCAN(NUMPAD5, KP_5)},
    {"NumPad6", SCAN(NUMPAD6, KP_6)}, {"NumPad7", SCAN(NUMPAD7, KP_7)},
    {"NumPad8", SCAN(NUMPAD8, KP_8)}, {"NumPad9", SCAN(NUMPAD9, KP_9)},
    {"NumPadEnter", SCAN(NUMPADENTER, KP_ENTER)}, {"NumPadDecimal", SCAN(DECIMAL, KP_PERIOD)},
    {"NumPadPlus", SCAN(ADD, KP_PLUS)}, {"NumPadMinus", SCAN(SUBTRACT, KP_MINUS)},
    {"NumPadMultiply", SCAN(MULTIPLY, KP_MULTIPLY)}, {"NumPadDivide", SCAN(DIVIDE, KP_DIVIDE)}
};
#undef KEY

uint32 SingleKey(uint32 scan, bool shift)
{
    for (const Key &key : keys)
    {
        if (key.scan != scan) continue;
        if (key.symbol) return key.symbol;
        if (key.name[1]) return 0;
        const char c = key.name[0];
        return !shift && c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c;
    }
    return 0;
}

uint32 FromScan(uint32 scan, uint32 modifiers)
{
    if (!modifiers) return 0;
    if ((modifiers & Alt) && (scan == SCAN(TAB, TAB) || scan == SCAN(F4, F4)
                             || scan == SCAN(SPACE, SPACE))) return 0;
    if ((modifiers & (Ctrl | Alt)) && scan == SCAN(ESCAPE, ESCAPE)) return 0;

    for (const Key &key : keys)
        if (key.scan == scan)
            return modifiers | scan;
    return 0;
}
#undef SCAN

uint32 Parse(const char *text)
{
    uint32 modifiers = 0;
    while (const char *plus = strchr(text, '+'))
    {
        if (!strnicmp(text, "Ctrl+", 5))       modifiers |= Ctrl;
        else if (!strnicmp(text, "Shift+", 6)) modifiers |= Shift;
        else if (!strnicmp(text, "Alt+", 4))   modifiers |= Alt;
        else return 0;
        text = plus + 1;
    }

    for (const Key &key : keys)
        if (!stricmp(text, key.name) || (text[0] && !text[1] && text[0] == key.symbol))
            return FromScan(key.scan, modifiers);
    return 0;
}

std::string Name(uint32 code, const char *ctrl)
{
    std::string name;
    if (code & Ctrl)  name += std::string(ctrl) + "+";
    if (code & Shift) name += "Shift+";
    if (code & Alt)   name += "Alt+";

    for (const Key &key : keys)
        if (key.scan == (code & ~(Ctrl | Shift | Alt)))
            return name + key.name;
    return {};
}
} // namespace Shortcut

static uint32 ParseKey(const char *text)
{
    if (!text[1]) return static_cast<unsigned char>(*text);
    if (!stricmp(text, "PAGEUP"))   return k_KEYCODE_PAGE_UP;
    if (!stricmp(text, "PAGEDOWN")) return k_KEYCODE_PAGE_DOWN;
    if (!stricmp(text, "SPACE"))     return ' ';
    if (!stricmp(text, "ENTER"))     return '\r' + 128;
    if (!stricmp(text, "TAB"))       return '\t' + 128;
    if (!stricmp(text, "BACKSPACE")) return 8 + 128;

    // Legacy ^1..^0, ^! and ^@ are function keys. ^S means Ctrl+S.
    if (*text == '^' && !text[2])
    {
        if (strchr("0123456789!@", text[1])) return text[1] + 128;
        if (isalpha(static_cast<unsigned char>(text[1])))
            return Shortcut::Parse((std::string("Ctrl+") + text[1]).c_str());
        return 0;
    }
    return Shortcut::Parse(text);
}

static std::string KeyToken(uint32 code)
{
    if (Shortcut::IsShortcut(code))
    {
        const std::string name = Shortcut::Name(code);
        if (name.size() == 6 && name.compare(0, 5, "Ctrl+") == 0 && isalpha(name[5]))
            return std::string("^") + static_cast<char>(tolower(name[5]));
        return name;
    }
    switch (code)
    {
        case k_KEYCODE_PAGE_UP:   return "PAGEUP";
        case k_KEYCODE_PAGE_DOWN: return "PAGEDOWN";
        case ' ':        return "SPACE";
        case '\r' + 128: return "ENTER";
        case '\t' + 128: return "TAB";
        case 8 + 128:    return "BACKSPACE";
    }
    if (code > 128 && code < 256 && strchr("0123456789!@", code - 128))
        return std::string("^") + static_cast<char>(code - 128);
    if (code >= 32 && code < 127)
        return std::string(1, static_cast<char>(code));
    return {};
}

KEYMAP::KEYMAP(BOOL useDefault)
{
    for (auto &entry : func2key)
        entry.keycode = 0;

    FILE *user = useDefault ? NULL : c3files_fopen(C3DIR_APPBASE, "userkeymap.txt", "r");
    if (user) load(user, false);

    // Keep user choices and add new commands only if their default keys are free.
    FILE *defaults = c3files_fopen(C3DIR_UIDATA, "keymap.txt", "r");
    if (defaults)
        load(defaults, user != NULL);
    else if (!user)
        c3errors_FatalDialog("keymap.txt", "Could not open keymap.txt or userkeymap.txt");

    set_default(KEY_FUNCTION_AUTO_EXPLORE, 'i');
    set_default(KEY_FUNCTION_TOGGLE_SPACE, 'v');
#if defined(__AUI_USE_SDL__)
    set_default(KEY_FUNCTION_TOGGLE_FULLSCREEN, Shortcut::Parse("Alt+Enter"));
#endif
    set_default(KEY_FUNCTION_FORCE_END_TURN, Shortcut::Parse("Ctrl+Enter"));
}

// Defaults for commands added after a player or mod created its keymap.
void KEYMAP::set_default(KEY_FUNCTION action, uint32 code)
{
    if (!get_keycode(action) && get_function(code) == KEY_FUNCTION_NOOP)
        remap_key(action, code);
}

void KEYMAP::load(FILE *file, bool onlyUnbound)
{
    char line[1024], key[80], action[80];
    while (fgets(line, sizeof(line), file))
    {
        if (sscanf(line, "%79s %79s", key, action) != 2) continue;
        const uint32 code = ParseKey(key);
        if (!code) continue;
        for (auto &entry : func2key)
        {
            if (strcmp(entry.str, action) == 0)
            {
                if (!onlyUnbound || (!entry.keycode && get_function(code) == KEY_FUNCTION_NOOP))
                    entry.keycode = code;
                break;
            }
        }
    }
    fclose(file);
}

KEY_FUNCTION KEYMAP::get_function(unsigned long code)
{
    if (!code) return KEY_FUNCTION_NOOP;
    for (const auto &entry : func2key)
        if (entry.keycode == code) return entry.function;
    return KEY_FUNCTION_NOOP;
}

uint32 KEYMAP::get_keycode(KEY_FUNCTION key)
{
    return func2key[key].keycode;
}

void KEYMAP::remap_key(KEY_FUNCTION action, uint32 code)
{
    // SDL navigation keys can reach the menu as raw keycodes. Never drop a
    // working binding for a key that cannot be saved and read back.
    if (KeyToken(code).empty()) return;
    func2key[get_function(code)].keycode = 0;
    func2key[action].keycode = code;
}

void KEYMAP::save()
{
    FILE *file = c3files_fopen(C3DIR_APPBASE, "userkeymap.txt", "w");
    if (!file)
    {
        c3errors_ErrorDialog("keymap.txt", "Could not open userkeymap.txt");
        return;
    }

    for (const auto &entry : func2key)
    {
        const std::string key = KeyToken(entry.keycode);
        if (!key.empty())
            fprintf(file, "%s %s\n", key.c_str(), entry.str);
    }
    fclose(file);
    ControlPanelWindow::RebuildMenus();
}
