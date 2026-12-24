//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : The advance options profile edit window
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
// - Initialized local variables. (Sep 9th 2005 Martin Gühmann)
// - Removed unit animations option stuff, since the option is already present
//	 in the graphics window, and should not clutter this one. (10-Apr-2009 Maq)
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "aui_ui.h"
#include "c3ui.h"
#include "ctp2_Window.h"
#include "aui_ldl.h"
#include "ctp2_listbox.h"
#include "ctp2_listitem.h"
#include "ctp2_Static.h"
#include "ctp2_button.h"
#include "ctp2_textfield.h"
#include "ctp2_Switch.h"
#include "aui_mouse.h"

#include "profileDB.h"
#include "MessageBoxDialog.h"
#include "ProfileEdit.h"
#include "StrDB.h"

#include "CriticalMessagesPrefs.h"

#include "civapp.h"
extern CivApp *g_civApp;

#include "SpriteGroupList.h"
extern SpriteGroupList		*g_unitSpriteGroupList;

extern C3UI *g_c3ui;

ProfileEdit *s_profileEdit = NULL;
static aui_Control *s_helpOwner = NULL;
static const MBCHAR *s_lastShownText = NULL;

ProfileEdit::ProfileEdit(AUI_ERRCODE *err)
{
	*err = AUI_ERRCODE_OK;

	m_window = (ctp2_Window *)aui_Ldl::BuildHierarchyFromRoot("ProfileEdit");
	Assert(m_window);

	m_list = (ctp2_ListBox *)aui_Ldl::GetObject("ProfileEdit.List");
	Assert(m_list);

	m_info = (ctp2_Static *)aui_Ldl::GetObject("ProfileEdit.Info");
	Assert(m_info);


	m_list->SetAbsorbancy(FALSE);
	m_list->SetActionFuncAndCookie(ListCallback, nullptr);

	aui_Ldl::SetActionFuncAndCookie("ProfileEdit.CloseButton", CloseWindow, nullptr);
	aui_Ldl::SetActionFuncAndCookie("ProfileEdit.EnableMessages", EnableMessages, nullptr);
}

ProfileEdit::~ProfileEdit()
{
	if(m_window) {
		aui_Ldl::DeleteHierarchyFromRoot("ProfileEdit");
	}
}

AUI_ERRCODE ProfileEdit::Initialize()
{

	if(s_profileEdit)
		return AUI_ERRCODE_OK;

	AUI_ERRCODE err = AUI_ERRCODE_OK;
	s_profileEdit = new ProfileEdit(&err);

	Assert(err == AUI_ERRCODE_OK);

	return err;
}

AUI_ERRCODE ProfileEdit::Display()
{
	if(!s_profileEdit)
		Initialize();

	Assert(s_profileEdit);
	if(!s_profileEdit)
		return AUI_ERRCODE_INVALIDPARAM;

	AUI_ERRCODE err = AUI_ERRCODE_OK;

	if(s_profileEdit->m_window) {
		err = g_c3ui->AddWindow(s_profileEdit->m_window);
		Assert(err == AUI_ERRCODE_OK);
		if(err == AUI_ERRCODE_OK)
			err = s_profileEdit->m_window->Show();

		if(err == AUI_ERRCODE_OK) {
			s_profileEdit->FillList();
		}
	}
	return err;
}

AUI_ERRCODE ProfileEdit::Hide()
{
	if(!s_profileEdit)
		return AUI_ERRCODE_OK;

	if(!s_profileEdit->m_window) {
		return AUI_ERRCODE_OK;
	}
	s_profileEdit->m_window->Hide();
	g_c3ui->RemoveWindow(s_profileEdit->m_window->Id());

	return AUI_ERRCODE_OK;
}

AUI_ERRCODE ProfileEdit::Cleanup()
{
	if(s_profileEdit) {
		if(s_profileEdit->m_window) {
			g_c3ui->RemoveWindow(s_profileEdit->m_window->Id());
		}
		delete s_profileEdit;
		s_profileEdit = NULL;
	}
	s_helpOwner = NULL;
	s_lastShownText = NULL;
	return AUI_ERRCODE_OK;
}

void ProfileEdit::FillList()
{
	PointerList<ProfileVar>::Walker walk(g_theProfileDB->GetVars());
	m_list->Clear();
	m_list->BuildListStart();
	s_helpOwner = NULL;
	ShowOptionInfo(NULL);
	for(; walk.IsValid(); walk.Next()) {
		if(!walk.GetObj()->m_visible) {

			continue;
		}

		const char *itemname = NULL;
		switch(walk.GetObj()->m_type) {
			case PV_NUM:
				itemname = "ProfileEditNumItem";
				break;
			case PV_STRING:

				continue;
			case PV_BOOL:
				itemname = "ProfileEditBoolItem";
				break;
		}
		ctp2_ListItem *item = (ctp2_ListItem *)aui_Ldl::BuildHierarchyFromRoot(itemname);
		Assert(item);
		if(!item) break;

		ctp2_Static *box = (ctp2_Static *)item->GetChildByIndex(0);
		Assert(box);
		if(box) {
			ctp2_Switch *label = (ctp2_Switch *)box->GetChildByIndex(0);
			Assert(label);
			if(!label) break;

			// Cover the gap between the caption and its control.
			aui_Region *editor = box->GetChildByIndex(1);
			if (editor && editor->X() > label->X())
				label->Resize(editor->X() - label->X(), label->Height());
			label->SetActionFuncAndCookie(RowAction, walk.GetObj());

			char localId[k_MAX_NAME_LEN];
			sprintf(localId, "str_profile_%s", walk.GetObj()->m_name);
			const char *localName = g_theStringDB->GetNameStr(localId);

			if(localName) {
				label->SetText(localName);
			} else {
				label->SetText(walk.GetObj()->m_name);
			}

			switch(walk.GetObj()->m_type) {
				case PV_BOOL:
				{
					ctp2_Button *button = (ctp2_Button *)box->GetChildByIndex(1);
					Assert(button);
					if(button) {
						if(*walk.GetObj()->m_numValue) {
							button->SetText("X");
						} else {
							button->SetText(" ");
						}
						button->SetActionFuncAndCookie(ToggleBoolVar, walk.GetObj());
					}
					break;
				}
				case PV_NUM:
				{
					ctp2_TextField *field = (ctp2_TextField *)box->GetChildByIndex(1);
					Assert(field);
					if(field) {
						char buf[50];
						sprintf(buf, "%d", *walk.GetObj()->m_numValue);
						field->SetFieldText(buf);
						field->SetActionFuncAndCookie(SetNumVar, walk.GetObj());
					}
					break;
				}
				default:
					break;
			}
		}
		item->SetUserData(walk.GetObj());

		m_list->AddItem(item);
	}
	m_list->BuildListEnd();
}

void ProfileEdit::ListCallback(aui_Control *control, uint32 action, uint32 data, Cookie cookie)
{
	if(action != AUI_LISTBOX_ACTION_SELECT && action != AUI_LISTBOX_ACTION_DOUBLECLICKSELECT)
		return;

	if(!s_profileEdit || !s_profileEdit->m_list)
		return;

	aui_Item *item = s_profileEdit->m_list->GetSelectedItem();
	if(item) {
		// The selected row takes over the pane: drop the hover owner so a late
		// leave notification from a previously hovered row cannot clear it.
		s_helpOwner = NULL;
		ShowOptionInfo((ProfileVar *)((ctp2_ListItem *)item)->GetUserDataPtr());
	}
}

static bool s_rowActionBusy = false;

// AUI clears/sets Active on hover but can also call MouseMoveAway while the
// pointer is still over the control (another control claims the mouse for an
// event). Only treat it as a real leave when the pointer is outside the rect.
static bool pe_PointerOverControl(aui_Control *control)
{
	if(!control || !g_ui || !g_ui->TheMouse())
		return false;

	RECT rect = { 0, 0, control->Width(), control->Height() };
	control->ToScreen(&rect);

	POINT p = { g_ui->TheMouse()->X(), g_ui->TheMouse()->Y() };
	return p.x >= rect.left && p.x < rect.right
	    && p.y >= rect.top  && p.y < rect.bottom;
}

void ProfileEdit::UpdateRowHover(aui_Control *control, ProfileVar *var)
{
	aui_Region *box = control->GetParent();
	if (!box || !var)
		return;

	aui_Control *label = static_cast<aui_Control *>(box->GetChildByIndex(0));
	aui_Control *editor = static_cast<aui_Control *>(box->GetChildByIndex(1));
	if (!label || !editor)
		return;

	// Both halves of the row share the highlight and the help pane.
	const bool hovered = label->IsActive() || editor->IsActive() || pe_PointerOverControl(control);
	if (var->m_type == PV_BOOL)
		static_cast<ctp2_Button *>(editor)->Highlight(hovered);
	else if (var->m_type == PV_NUM)
		static_cast<ctp2_TextField *>(editor)->SetHoverFrame(hovered);

	// A late leave from the previous row must not dismiss the current help.
	if (hovered) {
		s_helpOwner = editor->IsActive() ? editor : label;
		ShowOptionInfo(var);
	} else if (s_helpOwner == label || s_helpOwner == editor) {
		s_helpOwner = NULL;
		ShowOptionInfo(NULL);
	}
}

void ProfileEdit::RowAction(aui_Control *control, uint32 action, uint32 data, Cookie cookie)
{
	if(!control || !cookie.m_voidPtr)
		return;

	if(action == 0) {
		UpdateRowHover(control, (ProfileVar *)cookie.m_voidPtr);
		return;
	}

	if(s_rowActionBusy)
		return;

	if(action != AUI_SWITCH_ACTION_ON && action != AUI_SWITCH_ACTION_OFF)
		return;

	s_rowActionBusy = true;

	ProfileVar *var = (ProfileVar *)cookie.m_voidPtr;
	ctp2_Static *box = (ctp2_Static *)control->GetParent();

	if(var->m_type == PV_BOOL && box) {
		ctp2_Button *toggle = (ctp2_Button *)box->GetChildByIndex(1);
		if (toggle && !toggle->IsDisabled()) {
			toggle->SetKeyboardFocus();
			ToggleBoolVar(toggle, AUI_BUTTON_ACTION_EXECUTE, data, cookie);
		}
	} else if(var->m_type == PV_NUM && box) {
		ctp2_TextField *field = (ctp2_TextField *)box->GetChildByIndex(1);
		if(field) {
			field->SetKeyboardFocus();
		}
	}

	// Keep the label switch in its off state so the text does not jump.
	((ctp2_Switch *)control)->SetState(0);

	// Repaint the whole window: the pressed switch drew its text 2 pixels lower.
	if(s_profileEdit && s_profileEdit->m_window) {
		s_profileEdit->m_window->ShouldDraw(k_AUI_REGION_DRAWFLAG_UPDATE);
	}

	s_rowActionBusy = false;
}

void ProfileEdit::ShowOptionInfo(ProfileVar *var)
{
	if(!s_profileEdit || !s_profileEdit->m_info)
		return;

	const MBCHAR *text = NULL;
	if(var) {
		char helpId[k_MAX_NAME_LEN];
		sprintf(helpId, "str_profilehelp_%s", var->m_name);
		text = g_theStringDB->GetNameStr(helpId);
		if(!text) {
			text = g_theStringDB->GetNameStr("str_ldl_ProfileHelpNone");
		}
	} else {
		text = g_theStringDB->GetNameStr("str_ldl_ProfileHelpHint");
	}

	const MBCHAR *shown = text ? text : "";
	if(shown == s_lastShownText)
		return;
	s_lastShownText = shown;

	s_profileEdit->m_info->SetText(shown);
	if(s_profileEdit->m_window) {
		// Repaint the whole window so the plate and the text are redrawn in the right order.
		s_profileEdit->m_window->ShouldDraw(k_AUI_REGION_DRAWFLAG_UPDATE);
	}
}

void ProfileEdit::ToggleBoolVar(aui_Control *control, uint32 action, uint32 data, Cookie cookie)
{
	if (action == 0) {
		UpdateRowHover(control, (ProfileVar *)cookie.m_voidPtr);
		return;
	}

	if(action != AUI_BUTTON_ACTION_EXECUTE) return;

	// A button clears Active before executing, so a direct click may have no leave event.
	if (s_helpOwner == control) {
		s_helpOwner = NULL;
		ShowOptionInfo(NULL);
	}

	ProfileVar *var = (ProfileVar *)cookie.m_voidPtr;
	Assert(g_theProfileDB);
	if(g_theProfileDB) {
		*var->m_numValue = !*var->m_numValue;
		ctp2_Button *button = (ctp2_Button *)control;
		if(*var->m_numValue) {
			button->SetText("X");
		} else {
			button->SetText(" ");
		}
	}
}

void ProfileEdit::SetNumVar(aui_Control *control, uint32 action, uint32 data, Cookie cookie)
{
	if (action == 0) {
		UpdateRowHover(control, (ProfileVar *)cookie.m_voidPtr);
		return;
	}

	if(action == AUI_TEXTFIELD_ACTION_EXECUTE || action == AUI_TEXTFIELD_ACTION_DISMISS) {
		ctp2_TextField *field = (ctp2_TextField *)control;
		char buf[50];
		field->GetFieldText(buf, 50);
		ProfileVar *var = (ProfileVar *)cookie.m_voidPtr;
		*var->m_numValue = atoi(buf);
	}
}

void ProfileEdit::CloseWindow(aui_Control *control, uint32 action, uint32 data, Cookie cookie)
{
	if(action == AUI_BUTTON_ACTION_EXECUTE) {

		g_theProfileDB->Save();

		ProfileEdit::Hide();
	}
}

void ProfileEdit::EnableMessages(aui_Control *control, uint32 action, uint32 data, Cookie cookie)
{
	if(action== AUI_BUTTON_ACTION_EXECUTE) {
		g_theCriticalMessagesPrefs->EnableAll();
	}
}
