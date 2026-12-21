#include "c3.h"
#include "aui_ui.h"
#include "aui_ldl.h"

#include "aui_control.h"
#include "aui_window.h"

#include "profileDB.h"

#include "SlicEngine.h"
#include "civapp.h"

extern BOOL			g_helpMode;
extern SlicEngine	*g_slicEngine;
extern aui_UI		*g_ui;
extern CivApp		*g_civApp;
extern ProfileDB	*g_theProfileDB;

// Set when the right button was used to show help for a control, so that the
// window close on right-click can leave those clicks alone.
static uint32 s_helpTriggerWindowId = 0;
static uint32 s_helpTriggerFiredAt  = 0;

BOOL HandleGameSpecificLeftClick( void *control )
{
	BOOL handled = FALSE;

	aui_Ldl *ldl = g_ui->GetLdl();
	if ( ldl )
	{





			g_slicEngine->RunUITriggers( ldl->GetBlock( control ) );

	}

	return handled;
}

BOOL HandleGameSpecificRightClick( void *control )
{
	BOOL handled = FALSE;

	aui_Ldl *ldl = g_ui->GetLdl();
	if ( ldl )
	{
		if (g_helpMode) {
			// Capture the window before the SLIC code runs: a trigger may
			// destroy the control it belongs to.
			aui_Window *parentWindow = ((aui_Control *)control)->GetParentWindow();
			uint32      parentId     = parentWindow ? parentWindow->Id() : 0;

			if (g_slicEngine->RunHelpTriggers(ldl->GetBlock(control))) {
				s_helpTriggerWindowId = parentId;
				s_helpTriggerFiredAt  = GetTickCount();
			}
			handled = TRUE;
		}

	}

	return handled;
}

//----------------------------------------------------------------------------
//
// Name       : FindGameSpecificWindowCloseControl
//
// Description: Find the control of a window that closes it, so that a
//              right-click can activate the very same control the user would.
//
// Parameters : window : window to search
//
// Returns    : the close control, or NULL if the window has none
//
// Remark(s)  : The control names are game specific, so they live here and not
//              in the generic AUI window code.
//
//----------------------------------------------------------------------------

namespace
{
	// Close-like controls, in order of preference. Cancel comes before OK:
	// a right-click is a dismiss gesture, not a confirmation.
	// Controls that dismiss a window without changing anything. These always win
// over the affirmative ones below, so a right-click never confirms a dialog.
char const * const k_dismissControls[] =
	{
		"CloseButton",
		"c3_PopupClose",
		"DismissButton",
		"StandardDismissButton",
		"CancelButton"
	};

// Controls that dismiss a window as well, but may also apply the dialog's
// changes. Only used when the window has no plain dismiss control.
char const * const k_affirmativeControls[] =
	{
		"OkButton",
		"ExitButton"
	};

// Controls that only hide a window (the message window's top-right X moves the
// message to the message list). Used as a last resort when there is no real
// close or confirmation control, so a right-click can dismiss such a window.
char const * const k_minimizeControls[] =
	{
		"StandardMinimizeButton",
		"MinimizeButton"
	};

	MBCHAR const * LdlBlockLeafName( void *object )
	{
		MBCHAR *block = aui_Ldl::GetBlock( object );
		if ( !block ) return NULL;

		MBCHAR *leaf = strrchr( block, '.' );
		return leaf ? leaf + 1 : block;
	}

	bool LdlBlockLeafIs( void *object, char const *name )
	{
		MBCHAR const *leaf = LdlBlockLeafName( object );
		return leaf && stricmp( leaf, name ) == 0;
	}

	// First shown and enabled control with the given LDL block name. Hidden
	// or disabled instances (e.g. the inactive OK/Cancel of a dialog) are
	// skipped so the visible one is used.
	aui_Control * FindShownControl( aui_Region *region, char const *name, bool recurse )
	{
		tech_WLList<aui_Region *> *children = region ? region->ChildList() : NULL;
		if ( !children ) return NULL;

		ListPos position = children->GetHeadPosition();
		for ( size_t i = children->L(); i; i-- )
		{
			aui_Region *child = children->GetNext( position );
			if ( !child || child->IsHidden() || child->IsDisabled() ) continue;

			if ( LdlBlockLeafIs( child, name ) && aui_Control::IsControl( child ) )
				return (aui_Control *)child;
		}

		if ( !recurse ) return NULL;

		position = children->GetHeadPosition();
		for ( size_t i = children->L(); i; i-- )
		{
			aui_Region *child = children->GetNext( position );
			if ( !child || child->IsHidden() || child->IsDisabled() ) continue;

			aui_Control *found = FindShownControl( child, name, true );
			if ( found ) return found;
		}

		return NULL;
	}
}

namespace
{
	// Prefer the window's own controls over ones nested deeper, so that the
	// window's close button is not shadowed by a widget's button: all candidate
	// names are tried on the direct children first, then on the descendants.
	aui_Control * FindCloseControlInList
	(
		aui_Window *window,
		char const * const *names,
		size_t numberOfNames,
		bool   recurse
	)
	{
		for ( size_t i = 0; i < numberOfNames; i++ )
		{
			aui_Control *control = FindShownControl( window, names[i], recurse );
			if ( control ) return control;
		}

		return NULL;
	}
}

aui_Control * FindGameSpecificWindowCloseControl( aui_Window *window )
{
	if ( !window ) return NULL;

	// Right-click closes windows only when the player wants that, and not when
	// the right button was just used to show help for the control under it.
	if ( !g_theProfileDB || !g_theProfileDB->GetRightClickClose() ) return NULL;
	if ( s_helpTriggerWindowId != 0
	&&   s_helpTriggerWindowId == window->Id()
	&&   (uint32)( GetTickCount() - s_helpTriggerFiredAt ) < 250 )
	{
		s_helpTriggerWindowId = 0;
		return NULL;
	}

	// The turn progress window also carries an ExitButton, but it is not a
	// dialog and a stray right-click should not remove it.
	if ( LdlBlockLeafIs( window, "WorkWindow" ) ) return NULL;

	// The message box dialog offers OK (left) and Cancel (right); the right
	// hand button is the closest thing to a close button there.
	if ( LdlBlockLeafIs( window, "MessageBoxDialog" ) )
	{
		aui_Control *cancel = FindShownControl( window, "RightButton", false );
		if ( cancel ) return cancel;

		aui_Control *ok = FindShownControl( window, "LeftButton", false );
		if ( ok ) return ok;
	}


	// Windows that create their close button in code (the c3 popup dialogs) hand
	// it out directly: those buttons have no LDL block to search for.
	aui_Control *control = window->GetCloseControl();
	if ( control && !control->IsHidden() && !control->IsDisabled() ) return control;

	control = FindCloseControlInList
	(
		window,
		k_dismissControls,
		sizeof( k_dismissControls ) / sizeof( k_dismissControls[0] ),
		false
	);
	if ( control ) return control;

	control = FindCloseControlInList
	(
		window,
		k_dismissControls,
		sizeof( k_dismissControls ) / sizeof( k_dismissControls[0] ),
		true
	);
	if ( control ) return control;

	control = FindCloseControlInList
	(
		window,
		k_affirmativeControls,
		sizeof( k_affirmativeControls ) / sizeof( k_affirmativeControls[0] ),
		false
	);
	if ( control ) return control;

	control = FindCloseControlInList
	(
		window,
		k_affirmativeControls,
		sizeof( k_affirmativeControls ) / sizeof( k_affirmativeControls[0] ),
		true
	);
	if ( control ) return control;

	return FindCloseControlInList
	(
		window,
		k_minimizeControls,
		sizeof( k_minimizeControls ) / sizeof( k_minimizeControls[0] ),
		true
	);
}
