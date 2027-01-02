#ifdef HAVE_PRAGMA_ONCE
#pragma once
#endif
#ifndef __SCI_ADVANCESCREEN_H__
#define __SCI_ADVANCESCREEN_H__

#include <string>

#define k_SCI_INCLUDE_CANCEL		1

class aui_Control;
union Cookie;

sint32 sci_advancescreen_displayMyWindow( const MBCHAR *messageText = NULL, sint32 from = 0);
sint32 sci_advancescreen_removeMyWindow(uint32 action);
AUI_ERRCODE sci_advancescreen_Initialize( const MBCHAR *messageText = NULL );
void sci_advancescreen_Cleanup(void);

void sci_advancescreen_cancelPress(aui_Control *control, uint32 action, uint32 data, Cookie cookie );
void sci_advancescreen_backPress(aui_Control *control, uint32 action, uint32 data, Cookie cookie );

sint32 sci_advancescreen_loadList(bool preserveSelection = false);
sint32 sci_advancescreen_updateData( const MBCHAR *messageText = NULL, BOOL defaultMessage = TRUE );
std::string sci_advancescreen_Benefits(sint32 advance, sint32 owner);
sint32 sci_advancescreen_setStatsInfo(const sint32 index, const sint32 owner);
sint32 sci_advancescreen_isOnScreen();
bool   sci_advancescreen_hasGoal();
bool   sci_advancescreen_isGoal(sint32 goal);
void   sci_advancescreen_initAndFillGoalArray(sint32 goal);
void   sci_advancescreen_clearGoalArray();
void   sci_advancescreen_getGoalAdvances(sint32 & have, sint32 & all);

#endif
