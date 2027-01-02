#ifdef HAVE_PRAGMA_ONCE
#pragma once
#endif
#ifndef KEYPRESS_H
#define KEYPRESS_H 1

#include "keymap.h"

class KeyboardHandler;

extern void init_keymap();
extern void init_defaultKeymap();
extern void cleanup_keymap();
extern void ui_DismissKeypressTip();
void ui_HandleTextKey(const char *text, uint32 scan, bool shift, LPARAM flags);
uint32 ui_GetShortcut(uint32 scan, uint32 modifiers);
extern sint32 ui_HandleKeypress(WPARAM wParam, LPARAM lParam);

void keypress_RegisterHandler(KeyboardHandler *handler);
void keypress_RemoveHandler(KeyboardHandler *handler);

bool keypress_IsGameFunction(KEY_FUNCTION kf);
#endif
