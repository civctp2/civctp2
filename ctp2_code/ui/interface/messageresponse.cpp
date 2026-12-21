#include "c3.h"

#include "aui.h"
#include "c3ui.h"
#include "aui_control.h"
#include "aui_ldl.h"
#include "aui_uniqueid.h"
#include "aui_bitmapfont.h"
#include "tech_wllist.h"

#include "SlicButton.h"

#include "c3_button.h"
#include "c3_dropdown.h"
#include "c3_static.h"
#include "c3listbox.h"
#include "ctp2_button.h"

#include "message.h"
#include "MessageData.h"
#include "messageactions.h"
#include "messagewindow.h"
#include "messageresponse.h"

#include "SlicSegment.h"
#include "CriticalMessagesPrefs.h"

#include <algorithm>
#include <cctype>
#include <vector>

extern C3UI			*g_c3ui;
extern uint8 g_messageRespButtonSpacing;
extern uint8 g_messageRespTextPadding;
extern uint8 g_messageRespButtonWidth;
extern uint8 g_messageRespDropPadding;

#define k_MESSAGE_RESPONSE_BOTTOM_MARGIN	20

MessageResponseListItem::MessageResponseListItem(AUI_ERRCODE *retval, const MBCHAR * name, sint32 index, const MBCHAR *ldlBlock)
	:
	aui_ImageBase(ldlBlock),
	aui_TextBase(ldlBlock, (MBCHAR *)NULL),
	c3_ListItem( retval, ldlBlock)
{
	Assert( AUI_SUCCESS(*retval) );
	if ( !AUI_SUCCESS(*retval) ) return;

	*retval = InitCommonLdl(name, index, ldlBlock);
	Assert( AUI_SUCCESS(*retval) );
}

AUI_ERRCODE MessageResponseListItem::InitCommonLdl(const MBCHAR * name, sint32 index, const MBCHAR *ldlBlock)
{
	MBCHAR			block[ k_AUI_LDL_MAXBLOCK + 1 ];
	AUI_ERRCODE		retval;

	strcpy(m_name, name);
	m_index = index;

	c3_Static		*subItem;

	sprintf(block, "%s.%s", ldlBlock, "name");
	subItem = new c3_Static(&retval, aui_UniqueId(), block);
	subItem->TextFlags() = k_AUI_BITMAPFONT_DRAWFLAG_JUSTCENTER;
	AddChild(subItem);

	Update();

	return AUI_ERRCODE_OK;
}

void MessageResponseListItem::Update(void)
{
	c3_Static *subItem;

	subItem = (c3_Static *)GetChildByIndex(0);
	subItem->SetText(m_name);
}

sint32 MessageResponseListItem::Compare(c3_ListItem *item2, uint32 column)
{
	return 0;
}

namespace
{
	// Reading order: top to bottom, then left to right.
	bool messageresponse_ReadsBefore(ctp2_Button * a, ctp2_Button * b)
	{
		return (a->Y() != b->Y()) ? (a->Y() < b->Y()) : (a->X() < b->X());
	}

	// The digit 0-9 a button's label starts with ("3", "3. Fire Bolt"), else -1.
	// A leading number of two or more digits ("10 gold") is not a key label.
	sint32 messageresponse_LabelDigit(ctp2_Button * button)
	{
		MBCHAR const * text = button->GetText();
		if (text && text[0] >= '0' && text[0] <= '9'
		    && !isdigit(static_cast<unsigned char>(text[1])))
		{
			return text[0] - '0';
		}
		return -1;
	}

	bool messageresponse_IsCloseLabel(ctp2_Button * button)
	{
		MBCHAR const * text = button ? button->GetText() : NULL;
		return text && text[0] && !text[1]
		    && std::toupper(static_cast<unsigned char>(text[0])) == 'X';
	}
}

//----------------------------------------------------------------------------
//
// Name       : messageresponse_AssignNumberKeys
//
// Description: Give SLIC response buttons their visible digit keys, including 0.
//
// Parameters : buttons : the response buttons of one message, laid out
//
// Remark(s)  : A menu that labels its buttons with digits answers to those
//              digits, and only unique labels get a key. A menu with no digit
//              labels is numbered 1-9 in reading order. A unique X close button
//              receives 0 only when no response is explicitly labelled 0.
//              Buttons past the ninth get no key. Keys reach the buttons because
//              ui_HandleKeypress offers every key to the top window before the key map.
//
//----------------------------------------------------------------------------
void messageresponse_AssignNumberKeys(tech_WLList<ctp2_Button *> * buttons)
{
	std::vector<ctp2_Button *> ordered;
	bool                       labelled = false;
	sint32                     counts[10] = { 0 };
	sint32                     closeCount = 0;

	ListPos position = buttons->GetHeadPosition();
	for (size_t i = buttons->L(); i; i--)
	{
		ctp2_Button * button = buttons->GetNext(position);
		ordered.push_back(button);
		sint32 digit = messageresponse_LabelDigit(button);
		if (digit >= 0)
		{
			++counts[digit];
			labelled = true;
		}
		else if (messageresponse_IsCloseLabel(button))
		{
			++closeCount;
		}
	}

	std::stable_sort(ordered.begin(), ordered.end(), messageresponse_ReadsBefore);

	bool   used[10] = { false };
	sint32 next     = 1;
	for (size_t i = 0; i < ordered.size(); ++i)
	{
		sint32 digit = messageresponse_LabelDigit(ordered[i]);
		if (digit < 0 && counts[0] == 0 && closeCount == 1
		    && messageresponse_IsCloseLabel(ordered[i]))
		{
			ordered[i]->SetActionKey('0');
			used[0] = true;
			continue;
		}
		if (!labelled)
		{
			digit = (next <= 9) ? next++ : -1;
		}

		if (digit >= 0 && (!labelled || counts[digit] == 1) && !used[digit])
		{
			ordered[i]->SetActionKey(static_cast<uint32>('0' + digit));
			used[digit] = true;
		}
	}
}


















MessageResponseStandard::MessageResponseStandard(
	AUI_ERRCODE *retval,
	const MBCHAR *ldlBlock,
	MessageWindow *window )
{
	*retval = InitCommon( ldlBlock, window );
	Assert( AUI_SUCCESS(*retval) );
	if ( !AUI_SUCCESS(*retval) ) return;
}


AUI_ERRCODE MessageResponseStandard::InitCommon( const MBCHAR *ldlBlock, MessageWindow *window )
{
	m_messageResponseAction = NULL;

	m_messageResponseButton = new tech_WLList<ctp2_Button *>;
	Assert( m_messageResponseButton != NULL );
	if ( m_messageResponseButton == NULL ) return AUI_ERRCODE_MEMALLOCFAILED;

	m_messageResponseAction = new tech_WLList<MessageResponseAction *>;
	Assert( m_messageResponseAction != NULL );
	if ( m_messageResponseAction == NULL ) return AUI_ERRCODE_MEMALLOCFAILED;

	MBCHAR			buttonBlock[ k_AUI_LDL_MAXBLOCK + 1 ];
	AUI_ERRCODE		errcode         = AUI_ERRCODE_OK;
	ctp2_Button	*   lastbutton      = NULL;
	sint32			responseCount   = 0;

	MessageData * const msgData = window->GetMessage()->AccessData();
	bool const useVertical = (msgData && msgData->GetSlicSegment() && msgData->GetSlicSegment()->IsVerticalButtons());
	bool const useUniformWidth = (msgData && msgData->GetSlicSegment() && msgData->GetSlicSegment()->IsUniformButtonWidth());
	uint32 uniformTextLength = 0;

	while (SlicButton * sButton =
	        msgData->GetButton(responseCount)
	      )
	{
		MBCHAR const *  text    = sButton->GetName();

		sprintf(buttonBlock, "%s.%s", ldlBlock, "StandardResponseButton");
		ctp2_Button	*   button  = new ctp2_Button(&errcode, aui_UniqueId(), buttonBlock);
		Assert( AUI_NEWOK( button, errcode ));
		if ( !AUI_NEWOK( button, errcode )) return AUI_ERRCODE_MEMALLOCFAILED;

		button->TextReloadFont();

		aui_BitmapFont * font   = button->GetTextFont();
		Assert(font);

		if (useUniformWidth && uniformTextLength == 0) {
			sint32 idx = 0;
			while (SlicButton * sb = msgData->GetButton(idx++)) {
				uint32 tl = std::max<uint32>(font->GetStringWidth(sb->GetName()), g_messageRespButtonWidth);
				if (tl > uniformTextLength) {
					uniformTextLength = tl;
				}
			}
		}

		uint32  textlength      = useUniformWidth
		    ? uniformTextLength
		    : std::max<uint32>(font->GetStringWidth(text), g_messageRespButtonWidth);

		button->Resize( ( textlength + ( g_messageRespTextPadding << 1 )), button->Height() );

		button->SetText( text );

		m_messageResponseButton->AddTail( button );


		if ( lastbutton ) {
			if ( useVertical ) {
				// Opt-in vertical stacking: each button below the previous one, right-aligned
				button->Move( lastbutton->X() + lastbutton->Width() - button->Width(),
							  lastbutton->Y() + lastbutton->Height() +
							  g_messageRespButtonSpacing );
			} else {
				button->Move( lastbutton->X() -
							  button->Width() -
							  g_messageRespButtonSpacing, button->Y() );
			}
		} else {

			button->Move( button->X() -
				( textlength - g_messageRespButtonWidth + g_messageRespTextPadding ),
				button->Y() );
		}

		MessageResponseAction * action =
		    new MessageResponseAction(window, responseCount);
		Assert( action != NULL );
		if ( action == NULL ) return AUI_ERRCODE_MEMALLOCFAILED;

		m_messageResponseAction->AddTail( action );

		button->SetAction( action );

		window->AddControl( button );

		button->Enable(TRUE);

		lastbutton = button;

		responseCount++;
	}

	// Grow the window only for opt-in vertical-stacked messages with multiple buttons.
	if (useVertical && responseCount > 1) {
		sint32 neededHeight = lastbutton->Y() + lastbutton->Height() +
		                      g_messageRespButtonSpacing + k_MESSAGE_RESPONSE_BOTTOM_MARGIN;
		if (neededHeight > window->Height()) {
			window->Resize(window->Width(), neededHeight);
		}
	}
	MessageData *responseData = window->GetMessage()->AccessData();
	if (responseData && responseData->GetSlicSegment())
		messageresponse_AssignNumberKeys(m_messageResponseButton);

	m_dontShowButton=NULL;
	m_identifier=NULL;
	if(((MessageData*)window->GetMessage()->GetData())->GetSlicSegment())
	{
		if(g_theCriticalMessagesPrefs->IsEnabled(((MessageData*)window->GetMessage()->GetData())->GetSlicSegment()->GetName())>0)
		{
			sprintf(buttonBlock, "%s.%s", ldlBlock, "StandardDontShowButton");
			m_dontShowButton = new ctp2_Button( &errcode, aui_UniqueId(), buttonBlock );
			Assert( AUI_NEWOK( m_dontShowButton, errcode ));
			m_dontShowButton->SetActionFuncAndCookie(	DontShowButtonActionCallback, this);
			m_identifier=new MBCHAR[strlen(((MessageData*)window->GetMessage()->GetData())->GetSlicSegment()->GetName())+1];
			strcpy(m_identifier,((MessageData*)window->GetMessage()->GetData())->GetSlicSegment()->GetName());

			window->AddControl(m_dontShowButton);
		}
	}
	return AUI_ERRCODE_OK;
}


MessageResponseStandard::~MessageResponseStandard()
{

	if ( m_messageResponseAction ) {
		MessageResponseAction *action = NULL;
		ListPos position = m_messageResponseAction->GetHeadPosition();

		for ( size_t i = m_messageResponseAction->L(); i; i-- ) {
			action = m_messageResponseAction->GetNext( position );

			if ( action ) {
				delete action;
				action = NULL;
			}
		}

		m_messageResponseAction->DeleteAll();
		delete m_messageResponseAction;
		m_messageResponseAction = NULL;
	}

	if ( m_messageResponseButton ) {
		ctp2_Button *button = NULL;
		ListPos position = m_messageResponseButton->GetHeadPosition();

		for ( size_t i = m_messageResponseButton->L(); i; i-- ) {
			button = m_messageResponseButton->GetNext( position );

			if ( button ) {
				delete button;
				button = NULL;
			}
		}

		m_messageResponseButton->DeleteAll();
		delete m_messageResponseButton;
		m_messageResponseButton = NULL;
	}
	if(m_identifier)
	{
		delete [] m_identifier;
		m_identifier=NULL;
	}

	if(m_dontShowButton) delete m_dontShowButton;
}




















MessageResponseDropdown::MessageResponseDropdown(
	AUI_ERRCODE *retval,
	const MBCHAR *ldlBlock,
	MessageWindow *window )
{
	*retval = InitCommon( ldlBlock, window );
	Assert( AUI_SUCCESS(*retval) );
	if ( !AUI_SUCCESS(*retval) ) return;
}


AUI_ERRCODE MessageResponseDropdown::InitCommon( const MBCHAR *ldlBlock, MessageWindow *window )
{
	AUI_ERRCODE		errcode = AUI_ERRCODE_OK;
	MBCHAR			buttonBlock[ k_AUI_LDL_MAXBLOCK + 1 ];

	m_action        = NULL;
	m_dropdown      = NULL;

	sprintf( buttonBlock, "%s.%s", ldlBlock, "StandardResponseButton");
	m_submitButton = new ctp2_Button( &errcode, aui_UniqueId(), buttonBlock );
	Assert( AUI_NEWOK( m_submitButton, errcode ));
	if ( !AUI_NEWOK( m_submitButton, errcode )) return AUI_ERRCODE_MEMALLOCFAILED;

	m_action = new MessageResponseSubmitAction( window );
	Assert( m_action != NULL );
	if ( m_action == NULL ) return AUI_ERRCODE_MEMALLOCFAILED;

	m_submitButton->TextReloadFont();

	if (const MBCHAR * submitText = window->GetMessage()->AccessData()->GetSubmitString())
	{
		m_submitButton->SetText(submitText);
	}

	m_submitButton->SetAction(m_action);

	window->AddControl(m_submitButton);

#if 0
	// This code block determines the maximum length of all submit button texts,
	// but the resulting textlength is never used.
	aui_BitmapFont *    font        = m_submitButton->GetTextFont();
	Assert(font);
	sint32              textlength  = g_messageRespButtonWidth;
	sint32              i           = 0;

	while (SlicButton * subButton = window->GetMessage()->AccessData()->GetButton(i++))
	{
		textlength  = std::max<sint32>
		                (textlength, font->GetStringWidth(subButton->GetName()));
	}
#endif

	sprintf( buttonBlock, "%s.%s", ldlBlock, "StandardResponseDropdown" );
	m_dropdown = new c3_DropDown( &errcode, aui_UniqueId(), buttonBlock );
	Assert( AUI_NEWOK( m_dropdown, errcode ));
	if ( !AUI_NEWOK( m_dropdown, errcode )) return AUI_ERRCODE_MEMALLOCFAILED;

	m_action->SetDropdown( m_dropdown );

	sprintf( buttonBlock, "%s.%s", ldlBlock, "StandardResponseDropdownItem" );
	sint32 i = 0;
	while (SlicButton * sButton = window->GetMessage()->AccessData()->GetButton(i++))
	{
		MessageResponseListItem	* item =
			new MessageResponseListItem(&errcode, sButton->GetName(), i, buttonBlock);

		if (item)
		{
			m_dropdown->AddItem((aui_Item *) item);
		}
	}

	m_dropdown->Offset( -m_dropdown->Width() - g_messageRespDropPadding, 0 );

	window->AddControl( m_dropdown );

	return AUI_ERRCODE_OK;
}


MessageResponseDropdown::~MessageResponseDropdown()
{
	delete m_submitButton;
	delete m_action;
	delete m_dropdown;
}

void MessageResponseStandard::DontShowButtonActionCallback(aui_Control *control,
	uint32 action, uint32 data, Cookie cookie)
{

	if(action != static_cast<uint32>(AUI_BUTTON_ACTION_EXECUTE))
		return;

	MessageResponseStandard *dialog =
		static_cast<MessageResponseStandard*>(cookie.m_voidPtr);

	dialog->m_dontShowButton->SetToggleState(!dialog->m_dontShowButton->GetToggleState());
	g_theCriticalMessagesPrefs->SetEnabled(dialog->m_identifier,!dialog->m_dontShowButton->GetToggleState());
}
