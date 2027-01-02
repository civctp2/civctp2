// edit rulesscreen code to be more like gameplay options
// now it works
#ifdef HAVE_PRAGMA_ONCE
#pragma once
#endif
#ifndef __SPNEWGAMERULESSCREEN_H__
#define __SPNEWGAMERULESSCREEN_H__

#include <string>

std::string spnewgamerulesscreen_BarbarianCitiesHelp(const char *separator);

void spnewgamerulesscreen_exitPress(aui_Control *control, uint32 action, uint32 data, Cookie cookie);
sint32 spnewgamerulesscreen_displayMyWindow(aui_Control::ControlActionCallback *closeCallback = spnewgamerulesscreen_exitPress);
sint32 spnewgamerulesscreen_removeMyWindow(uint32 action);
AUI_ERRCODE spnewgamerulesscreen_Cleanup();

void spnewgamerulesscreen_agesPress(aui_Control *control, uint32 action, uint32 data, Cookie cookie);
void spnewgamerulesscreen_checkPress(aui_Control *control, uint32 action, uint32 data, Cookie cookie);

void spnewgamerulesscreen_mouseSlide(aui_Control *control, uint32 action, uint32 data, Cookie cookie);
#endif
