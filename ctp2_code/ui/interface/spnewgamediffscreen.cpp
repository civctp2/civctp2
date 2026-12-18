//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Single player new game difficulty screen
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
// - Memory leaks repaired.
// - Replaced old difficulty and risk level selection button banks by new
//   list boxes. (8-Jul-2007 Martin Gühmann)
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "c3window.h"
#include "c3_popupwindow.h"
#include "c3_button.h"
#include "c3_listitem.h"
#include "c3_dropdown.h"
#include "c3_static.h"
#include "c3slider.h"
#include "c3ui.h"
#include "aui_radio.h"
#include "aui_switchgroup.h"
#include "aui_uniqueid.h"
#include "aui_mouse.h"
#include "aui_ui.h"

#include "profileDB.h"
#include "StrDB.h"

#include "spnewgamewindow.h"
#include "spnewgamediffscreen.h"

#include "ctp2_listbox.h"
#include "ctp2_listitem.h"
#include "ctp2_Static.h"
#include "DifficultyRecord.h"
#include "RiskRecord.h"

#include "keypress.h"

extern C3UI             *g_c3ui;
extern ProfileDB        *g_theProfileDB;

static c3_PopupWindow   *s_spNewGameDiffScreen  = NULL;
static ctp2_ListBox     *s_diffListBox          = NULL;
static ctp2_ListBox     *s_riskListBox          = NULL;

static c3_Static *       s_skillLevel           = NULL; // Skill level selection
static c3_Static *       s_barbarianThreat      = NULL; // Barbarian threat level selection

static sint32            s_difficulty1          = 0;
static sint32            s_difficulty2          = 0;

static c3_Static *       s_info                 = NULL; // hover help text
static aui_Control *     s_helpOwner            = NULL;
static const MBCHAR *    s_lastHelpText         = NULL;

// aui_Control::ToScreen() omits the control's own position (and that of a
// direct child of the window), so walk the parent chain ourselves.
static void sdng_GetScreenRect(aui_Control *control, RECT *rect)
{
	rect->left = 0;
	rect->top = 0;
	rect->right = control->Width();
	rect->bottom = control->Height();

	aui_Region *region = control;
	while(region)
	{
		OffsetRect(rect, region->X(), region->Y());
		region = region->GetParent();
	}
}

// AUI sets/clears Active around hover events, but MouseMoveAway also arrives
// late for controls hovered earlier. Only treat it as a real leave when the
// pointer is outside the control's rectangle.
static bool sdng_PointerOverControl(aui_Control *control)
{
	if(!control || !control->GetParent() || !g_ui || !g_ui->TheMouse())
		return false;

	RECT rect;
	sdng_GetScreenRect(control, &rect);

	POINT p = { g_ui->TheMouse()->X(), g_ui->TheMouse()->Y() };
	return p.x >= rect.left && p.x < rect.right
	    && p.y >= rect.top  && p.y < rect.bottom;
}

static void spnewgamediffscreen_ShowHelp(const MBCHAR *text)
{
	if(!s_info) return;

	if(!text) text = g_theStringDB->GetNameStr("str_ldl_ProfileHelpHint");
	if(!text) text = "";

	if(text == s_lastHelpText) return;
	s_lastHelpText = text;

	s_info->SetText(text);
	if(s_spNewGameDiffScreen)
		s_spNewGameDiffScreen->ShouldDraw(k_AUI_REGION_DRAWFLAG_UPDATE);
}

static void spnewgamediffscreen_ShowItemHelp(const char *prefix, sint32 index)
{
	MBCHAR helpId[64];
	sprintf(helpId, "%s_%d", prefix, index);
	const MBCHAR *text = g_theStringDB->GetNameStr(helpId);
	if(!text) text = g_theStringDB->GetNameStr("str_ldl_ProfileHelpNone");
	spnewgamediffscreen_ShowHelp(text);
}

// The list box action only tells us that the pointer is somewhere inside it;
// compute the item under the pointer from the pointer's Y position (same
// arithmetic as aui_ListBox::CalculateItemIndexByRelativeY, which is private).
static sint32 spnewgamediffscreen_HoveredItemIndex(ctp2_ListBox *box)
{
	if(!box || !box->GetParent() || !g_ui || !g_ui->TheMouse())
		return -1;

	POINT p = { g_ui->TheMouse()->X(), g_ui->TheMouse()->Y() };

	RECT rect;
	sdng_GetScreenRect(box, &rect);

	if(p.x < rect.left || p.x >= rect.right || p.y < rect.top || p.y >= rect.bottom)
		return -1;

	sint32 itemHeight = 0;
	if(box->NumItems() > 0)
	{
		aui_Item *first = box->GetItemByIndex(0);
		if(first) itemHeight = first->Height();
	}
	if(itemHeight <= 0)
		return -1;

	sint32 index = (p.y - rect.top) / itemHeight;
	if(box->GetVerticalRanger())
		index += box->GetVerticalRanger()->GetValueY();

	aui_Item *item = box->GetItemByIndex(index);
	return item ? ((ctp2_ListItem *)item)->GetUserDataSint32() : -1;
}

static void spnewgamediffscreen_ListHover(ctp2_ListBox *box, const char *prefix, aui_Control *control)
{
	if(control->IsActive() || sdng_PointerOverControl(control))
	{
		sint32 const index = spnewgamediffscreen_HoveredItemIndex(box);
		if(index >= 0)
		{
			s_helpOwner = control;
			spnewgamediffscreen_ShowItemHelp(prefix, index);
			return;
		}
	}
	else if(s_helpOwner == control)
	{
		s_helpOwner = NULL;
		spnewgamediffscreen_ShowHelp(NULL);
	}
}

static void spnewgamediffscreen_diffHover(aui_Control *control, uint32 action, uint32 data, Cookie cookie)
{
	if(action != 0) return;
	spnewgamediffscreen_ListHover(s_diffListBox, "str_ldl_DiffHelp", control);
}

static void spnewgamediffscreen_riskHover(aui_Control *control, uint32 action, uint32 data, Cookie cookie)
{
	if(action != 0) return;
	spnewgamediffscreen_ListHover(s_riskListBox, "str_ldl_RiskHelp", control);
}

sint32 spnewgamediffscreen_getDifficulty1( void )
{
	return s_difficulty1;
}

sint32 spnewgamediffscreen_getDifficulty2( void )
{
	return s_difficulty2;
}

void spnewgamediffscreen_setDifficulty1( sint32 d )
{
	Assert( d >= 0 && d < g_theDifficultyDB->NumRecords() );
	if ( d < 0 || d >= g_theDifficultyDB->NumRecords() )
	{
		s_difficulty1 = (s_difficulty1 >= 0 && s_difficulty1 < g_theDifficultyDB->NumRecords()) ? s_difficulty1 : 0;
		s_diffListBox->SelectItem(s_difficulty1);
		return;
	}

	Assert( d >= 0 && d < g_theDifficultyDB->NumRecords() );
	s_diffListBox->SelectItem(d);

	g_theProfileDB->SetDifficulty( s_difficulty1 = d );
}

void spnewgamediffscreen_setDifficulty2( sint32 d )
{
	Assert( d >= 0 && d < g_theRiskDB->NumRecords() );
	if ( d < 0 || d >= g_theRiskDB->NumRecords() )
	{
		s_difficulty2 = (s_difficulty2 >= 0 && s_difficulty2 < g_theRiskDB->NumRecords()) ? s_difficulty2 : 0;
		s_riskListBox->SelectItem(s_difficulty2);
		return;
	}

	s_riskListBox->SelectItem(d);

	g_theProfileDB->SetRiskLevel( s_difficulty2 = d );
}

sint32	spnewgamediffscreen_displayMyWindow(BOOL viewMode,BOOL reinit)
{
	sint32 retval=0;
	if(!s_spNewGameDiffScreen) { retval = spnewgamediffscreen_Initialize(); }

	if(reinit)
	{
		s_spNewGameDiffScreen->Ok()->SetActionFuncAndCookie(spnewgamediffscreen_backPress, nullptr);
	}

	AUI_ERRCODE auiErr;

	sint32 i;
	for(i = 0; i < s_diffListBox->NumItems(); i++)
		s_diffListBox->GetItemByIndex(i)->Enable(!viewMode);
	for(i = 0; i < s_riskListBox->NumItems(); i++)
		s_riskListBox->GetItemByIndex(i)->Enable(!viewMode);

	s_helpOwner = NULL;
	spnewgamediffscreen_ShowHelp(NULL);

	auiErr = g_c3ui->AddWindow(s_spNewGameDiffScreen);
	keypress_RegisterHandler(s_spNewGameDiffScreen);

	Assert( auiErr == AUI_ERRCODE_OK );

	return retval;
}

sint32 spnewgamediffscreen_removeMyWindow(uint32 action)
{
	if ( action != (uint32)AUI_BUTTON_ACTION_EXECUTE ) return 0;

	spnewgamediffscreen_setDifficulty1(s_diffListBox->GetSelectedItemIndex());
	spnewgamediffscreen_setDifficulty2(s_riskListBox->GetSelectedItemIndex());

	AUI_ERRCODE auiErr = g_c3ui->RemoveWindow( s_spNewGameDiffScreen->Id() );
	keypress_RemoveHandler(s_spNewGameDiffScreen);

	Assert( auiErr == AUI_ERRCODE_OK );

	spnewgamescreen_update();

	return 1;
}

AUI_ERRCODE spnewgamediffscreen_Initialize( aui_Control::ControlActionCallback *callback )
{
	AUI_ERRCODE errcode = AUI_ERRCODE_OK;
	MBCHAR		windowBlock[ k_AUI_LDL_MAXBLOCK + 1 ];
	MBCHAR		controlBlock[ k_AUI_LDL_MAXBLOCK + 1 ];

	if ( s_spNewGameDiffScreen ) {
		if(callback) {
			s_spNewGameDiffScreen->Ok()->SetActionFuncAndCookie(callback, nullptr);
		}
		return AUI_ERRCODE_OK;
	}

	strcpy(windowBlock, "SPNewGameDiffScreen");

	{
		s_spNewGameDiffScreen = new c3_PopupWindow( &errcode, aui_UniqueId(), windowBlock, 16, AUI_WINDOW_TYPE_FLOATING, false);
		Assert( AUI_NEWOK(s_spNewGameDiffScreen, errcode) );
		if ( !AUI_NEWOK(s_spNewGameDiffScreen, errcode) ) return errcode;

		s_spNewGameDiffScreen->Resize(s_spNewGameDiffScreen->Width(),s_spNewGameDiffScreen->Height());
		s_spNewGameDiffScreen->GrabRegion()->Resize(s_spNewGameDiffScreen->Width(),s_spNewGameDiffScreen->Height());
		s_spNewGameDiffScreen->SetStronglyModal(TRUE);
	}

	if ( !callback ) callback = spnewgamediffscreen_backPress;

	sprintf( controlBlock, "%s.%s", windowBlock, "Name" );
	s_spNewGameDiffScreen->AddTitle( controlBlock );
	s_spNewGameDiffScreen->AddClose( callback );

	s_skillLevel = spNew_c3_Static(&errcode,windowBlock,"SkillLevel");
	s_barbarianThreat = spNew_c3_Static(&errcode,windowBlock,"BarbarianThreat");
	s_info = spNew_c3_Static(&errcode,windowBlock,"Info");
	Assert(s_info);

	s_diffListBox = (ctp2_ListBox *)aui_Ldl::BuildHierarchyFromRoot("SPNewGameDiffScreen.DiffBox");
	s_riskListBox = (ctp2_ListBox *)aui_Ldl::BuildHierarchyFromRoot("SPNewGameDiffScreen.RiskBox");

	Assert(s_diffListBox);
	Assert(s_riskListBox);
	s_diffListBox->SetForceSelect(TRUE);
	s_riskListBox->SetForceSelect(TRUE);
	s_diffListBox->SetActionFuncAndCookie(spnewgamediffscreen_diffHover, nullptr);
	s_riskListBox->SetActionFuncAndCookie(spnewgamediffscreen_riskHover, nullptr);
	s_diffListBox->SetMouseMoveFuncAndCookie(spnewgamediffscreen_diffHover, nullptr);
	s_riskListBox->SetMouseMoveFuncAndCookie(spnewgamediffscreen_riskHover, nullptr);

	sint32 i;
	for(i = 0; i < g_theDifficultyDB->NumRecords(); ++i){
		ctp2_ListItem *item = (ctp2_ListItem *)aui_Ldl::BuildHierarchyFromRoot("DiffRiskItem");
		Assert(item);
		if(!item)
			break;

		item->SetUserData(i);

		ctp2_Static *text = (ctp2_Static *)item->GetChildByIndex(0);
		Assert(text);
		if(!text)
			break;

		text->SetText(g_theDifficultyDB->Get(i)->GetNameText());
		s_diffListBox->AddItem(item);
	}

	Assert( g_theProfileDB->GetDifficulty() >= 0 );
	if(g_theProfileDB->GetDifficulty() < 0)
		g_theProfileDB->SetDifficulty(0);

	// In the case of a mod change and the mods have different number of difficulties:
	if(g_theProfileDB->GetDifficulty() >= g_theDifficultyDB->NumRecords())
		g_theProfileDB->SetDifficulty(g_theDifficultyDB->NumRecords() - 1);

	s_diffListBox->SelectItem(g_theProfileDB->GetDifficulty());

	for(i = 0; i < g_theRiskDB->NumRecords(); ++i){
		ctp2_ListItem *item = (ctp2_ListItem *)aui_Ldl::BuildHierarchyFromRoot("DiffRiskItem");
		Assert(item);
		if(!item)
			break;

		item->SetUserData(i);

		ctp2_Static *text = (ctp2_Static *)item->GetChildByIndex(0);
		Assert(text);
		if(!text)
			break;

		text->SetText(g_theRiskDB->Get(i)->GetNameText());
		s_riskListBox->AddItem(item);
	}

	Assert( g_theProfileDB->GetRiskLevel() >= 0 );
	if(g_theProfileDB->GetRiskLevel() < 0)
		g_theProfileDB->SetRiskLevel(0);

	// In the case of a mod change and the mods have different number of difficulties:
	if(g_theProfileDB->GetRiskLevel() >= g_theRiskDB->NumRecords())
		g_theProfileDB->SetRiskLevel(g_theRiskDB->NumRecords() - 1);

	s_riskListBox->SelectItem(g_theProfileDB->GetRiskLevel());

	errcode = aui_Ldl::SetupHeirarchyFromRoot( windowBlock );
	Assert( AUI_SUCCESS(errcode) );

	return AUI_ERRCODE_OK;
}

//----------------------------------------------------------------------------
//
// Name       : spnewgamediffscreen_Cleanup
//
// Description: Release the memory of the screen.
//
// Parameters : -
//
// Globals    : s_spNewGameDiffScreen
//              s_barbarianThreat
//              s_riskBox
//              s_skillLevel
//              s_diffListBox
//              s_riskListBox
//
// Returns    : AUI_ERRCODE : always AUI_ERRCODE_OK
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
AUI_ERRCODE spnewgamediffscreen_Cleanup()
{
	if (s_spNewGameDiffScreen)
	{
		g_c3ui->RemoveWindow(s_spNewGameDiffScreen->Id());
		keypress_RemoveHandler(s_spNewGameDiffScreen);

#define mycleanup(mypointer) { delete mypointer; mypointer = NULL; }
		mycleanup(s_diffListBox);
		mycleanup(s_riskListBox);
		mycleanup(s_skillLevel);
		mycleanup(s_barbarianThreat);
		mycleanup(s_info);
		mycleanup(s_spNewGameDiffScreen);
#undef mycleanup
	}

	s_helpOwner = NULL;
	s_lastHelpText = NULL;

	return AUI_ERRCODE_OK;
}

void spnewgamediffscreen_backPress(aui_Control *control, uint32 action, uint32 data, Cookie cookie )
{
	spnewgamediffscreen_removeMyWindow(action) ;
}
