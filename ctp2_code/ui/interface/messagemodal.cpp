#include "c3.h"
#include "messagemodal.h"

#include "aui.h"
#include "c3ui.h"
#include "aui_button.h"
#include "aui_static.h"
#include "aui_ldl.h"
#include "aui_uniqueid.h"
#include "aui_hypertextbox.h"

#include "c3_popupwindow.h"

#include "SlicObject.h"
#include "SlicButton.h"
#include "ctp2_button.h"
#include "aui_dimension.h"

#include "message.h"
#include "MessageData.h"
#include "SlicSegment.h"
#include "messageactions.h"
#include "messagewindow.h"
#include "messageeyepoint.h"
#include "messageresponse.h"    // messageresponse_AssignNumberKeys
#include "MessagePool.h"        // g_theMessagePool
#include "profileDB.h"          // g_theProfileDB
#include "player.h"             // g_player
#include "SelItem.h"            // g_selected_item

extern C3UI			*g_c3ui;

extern sint32 g_ScreenHeight;

MessageModal		*g_modalMessage = NULL;

// A snapshot replaces the player's message list, but the window can
// still own the prompt created by a locally predicted victory.
void messagemodal_CheckCaptureAfterResync()
{
	if (!g_modalMessage || !g_theMessagePool)
		return;

	Message msg = *g_modalMessage->GetMessage();
	if (!g_theMessagePool->IsValid(msg))
		return;

	MessageData *data = msg.AccessData();
	const SlicSegment *segment = data->GetSlicSegment();
	if (!segment || !segment->GetName() ||
	    strcmp(segment->GetName(), "999CITYCAPTUREOPTIONS") != 0)
		return;

	SlicButton *button = data->GetNumButtons() ? data->GetButton(0) : NULL;
	const SlicObject *context = button ? button->GetContext() : NULL;
	if (context && context->GetNumCities())
	{
		Unit city = context->GetCity(0);
		if (city.IsValid() && city.IsCity() && city.GetOwner() == msg.GetOwner())
			return;
	}
	msg.Kill();
}

int messagemodal_CreateModalMessage( Message data )
{
	AUI_ERRCODE	errcode = AUI_ERRCODE_OK;
	MBCHAR		windowBlock[ k_AUI_LDL_MAXBLOCK + 1 ];

	if ( g_modalMessage ) return 1;

	uint32 count = data.AccessData()->GetNumButtons();
	Assert( count > 0 );
	if ( count == 0 ) return -1;

	strcpy( windowBlock, "ModalWindow" );

	g_modalMessage = new MessageModal( &errcode, aui_UniqueId(),
										windowBlock, 16, data );
	Assert( AUI_NEWOK( g_modalMessage, errcode ));
	if ( !AUI_NEWOK( g_modalMessage, errcode )) return -1;
	g_modalMessage->SetDraggable( TRUE );

	if(g_ScreenHeight >= 768) {
		g_modalMessage->Move(0, 228);
	}

	g_c3ui->AddWindow( g_modalMessage );

	g_modalMessage->AddBordersToUI();

	return 1;
}

void messagemodal_PrepareDestroyWindow()
{
	g_c3ui->AddDestructiveAction( new MessageModalDestroyAction());
}

void messagemodal_DestroyModalMessage( void )
{
	if ( g_modalMessage )
	{
		if ( g_c3ui->GetWindow( g_modalMessage->Id() ))
			g_c3ui->RemoveWindow( g_modalMessage->Id() );

		g_modalMessage->RemoveBordersFromUI();

		delete g_modalMessage;
		g_modalMessage = NULL;


		if(g_player && g_player[g_selected_item->GetVisiblePlayer()]) {
			g_player[g_selected_item->GetVisiblePlayer()]->NotifyModalMessageDestroyed();
		}
	}
}


MessageModal::MessageModal(
	AUI_ERRCODE *retval,
	uint32 id,
	const MBCHAR *ldlBlock,
	sint32 bpp,
	Message data,
	AUI_WINDOW_TYPE type )
	:
	c3_PopupWindow(retval, id, ldlBlock, bpp, type)
{
	*retval = InitCommon( ldlBlock, data );
	Assert( AUI_SUCCESS(*retval) );
	if ( !AUI_SUCCESS(*retval) ) return;
}


AUI_ERRCODE MessageModal::InitCommon( const MBCHAR *ldlBlock, Message data )
{
	AUI_ERRCODE errcode = AUI_ERRCODE_OK;

	m_messageText = NULL;
	m_message = data;
	m_messageEyePoint.m_messageEyePointStandard = NULL;
	m_eyePointStyle = MESSAGE_EYEPOINT_STYLE_NONE;

	m_leftBar = NULL;
	m_topBar = NULL;
	m_rightBar = NULL;
	m_bottomBar = NULL;

	SetStronglyModal( TRUE );
	SetDraggable( TRUE );
	SetDoubleClickTimeOut( 600 );

	errcode = CreateResponses( ldlBlock );
	Assert( errcode == AUI_ERRCODE_OK );
	if ( errcode != AUI_ERRCODE_OK ) return errcode;





	errcode = CreateEyePointBox( ldlBlock );
	Assert( errcode == AUI_ERRCODE_OK );
	if ( errcode != AUI_ERRCODE_OK ) return errcode;


	MakeSureSurfaceIsValid( );

	errcode = CreateStandardTextBox( ldlBlock );
	Assert( errcode == AUI_ERRCODE_OK );
	if ( errcode != AUI_ERRCODE_OK ) return errcode;

	return AUI_ERRCODE_OK;
}













































AUI_ERRCODE MessageModal::CreateStandardTextBox( const MBCHAR *ldlBlock )
{
	MBCHAR			textBlock[ k_AUI_LDL_MAXBLOCK + 1 ];
	AUI_ERRCODE		errcode = AUI_ERRCODE_OK;

	sprintf( textBlock, "%s.%s", ldlBlock, "MessageTextBox" );
	m_messageText = new aui_HyperTextBox( &errcode, aui_UniqueId(), textBlock );
	Assert( AUI_NEWOK( m_messageText, errcode ));
	if ( !AUI_NEWOK( m_messageText, errcode )) return AUI_ERRCODE_MEMALLOCFAILED;





	m_messageText->SetDrawMask( k_AUI_REGION_DRAWFLAG_UPDATE );

	AddControl( m_messageText );

	errcode = m_messageText->SetHyperText( m_message.GetText( ));
	Assert( errcode == AUI_ERRCODE_OK );
	if ( errcode != AUI_ERRCODE_OK ) return errcode;

	return AUI_ERRCODE_OK;
}

AUI_ERRCODE MessageModal::CreateEyePointBox( const MBCHAR *ldlBlock )
{
	m_eyePointStyle = m_message.AccessData()->GetEyePointStyle();
	switch( m_eyePointStyle )
	{
	case MESSAGE_EYEPOINT_STYLE_NONE:
		return AUI_ERRCODE_OK;
	case MESSAGE_EYEPOINT_STYLE_STANDARD:
		return CreateStandardEyePointBox( ldlBlock );
	case MESSAGE_EYEPOINT_STYLE_DROPDOWN:
		return CreateDropdownEyePointBox( ldlBlock );
	case MESSAGE_EYEPOINT_STYLE_LIST:
		return CreateListboxEyePointBox( ldlBlock );
	default:
		return AUI_ERRCODE_OK;
	}
}


AUI_ERRCODE MessageModal::CreateStandardEyePointBox( const MBCHAR *ldlBlock )
{
	AUI_ERRCODE		errcode = AUI_ERRCODE_OK;

	m_messageEyePoint.m_messageEyePointStandard = new MessageEyePointStandard( &errcode,
						ldlBlock, this );
	Assert( m_messageEyePoint.m_messageEyePointStandard != NULL );
	if ( m_messageEyePoint.m_messageEyePointStandard == NULL )
		return AUI_ERRCODE_MEMALLOCFAILED;

	return AUI_ERRCODE_OK;
}


AUI_ERRCODE MessageModal::CreateDropdownEyePointBox( const MBCHAR *ldlBlock )
{
	AUI_ERRCODE		errcode = AUI_ERRCODE_OK;

	m_messageEyePoint.m_messageEyePointDropdown = new MessageEyePointDropdown( &errcode,
						ldlBlock, this );
	Assert( m_messageEyePoint.m_messageEyePointDropdown != NULL );
	if ( m_messageEyePoint.m_messageEyePointDropdown == NULL )
		return AUI_ERRCODE_MEMALLOCFAILED;

	return AUI_ERRCODE_OK;
}


AUI_ERRCODE MessageModal::CreateListboxEyePointBox( const MBCHAR *ldlBlock )
{
	AUI_ERRCODE		errcode = AUI_ERRCODE_OK;

	m_messageEyePoint.m_messageEyePointListbox = new MessageEyePointListbox( &errcode,
						ldlBlock, this );
	Assert( m_messageEyePoint.m_messageEyePointListbox != NULL );
	if ( m_messageEyePoint.m_messageEyePointListbox == NULL )
		return AUI_ERRCODE_MEMALLOCFAILED;

	return AUI_ERRCODE_OK;
}


AUI_ERRCODE MessageModal::CreateResponses( const MBCHAR *ldlBlock )
{
	AUI_ERRCODE		errcode = AUI_ERRCODE_OK;
	ctp2_Button		*lastbutton = NULL;
	MBCHAR			buttonBlock[ k_AUI_LDL_MAXBLOCK + 1 ];
	sprintf(buttonBlock, "%s.%s", ldlBlock, "ModalResponseButton");
	sint32			responseCount = 0;

	m_messageModalResponseButton = new tech_WLList<ctp2_Button *>;
	m_messageModalResponseAction = new tech_WLList<MessageModalResponseAction *>;

	MessageData * const msgData = m_message.AccessData();
	bool const useVertical = (msgData && msgData->GetSlicSegment() && msgData->GetSlicSegment()->IsVerticalButtons());
	bool const useUniformWidth = (msgData && msgData->GetSlicSegment() && msgData->GetSlicSegment()->IsUniformButtonWidth());
	sint32 uniformWidth = 0;

	while (SlicButton * sButton = msgData->GetButton(responseCount))
    {
		ctp2_Button	*       button  = new ctp2_Button(&errcode, aui_UniqueId(), buttonBlock);
		Assert( AUI_NEWOK( button, errcode ));
		if ( !AUI_NEWOK( button, errcode )) return AUI_ERRCODE_MEMALLOCFAILED;

		button->TextReloadFont();
		button->Enable(TRUE);

		aui_BitmapFont *    font        = button->GetTextFont();
		Assert(font);

		if (useUniformWidth && uniformWidth == 0) {
			sint32 idx = 0;
			while (SlicButton * sb = msgData->GetButton(idx++)) {
				sint32 w = font->GetStringWidth(sb->GetName()) + k_MODAL_BUTTON_TEXT_PADDING;
				if (w > uniformWidth) {
					uniformWidth = w;
				}
			}
		}

		MBCHAR const *      text        = sButton->GetName();
		sint32              textlength  = font->GetStringWidth(text);
		sint32              btnWidth    = useUniformWidth ? uniformWidth : (textlength + k_MODAL_BUTTON_TEXT_PADDING);

		button->Resize(btnWidth, button->Height());
		button->SetText(text);

		m_messageModalResponseButton->AddTail( button );


		if ( lastbutton ) {
			if ( useVertical ) {
				button->Move( lastbutton->X() + lastbutton->Width() - button->Width(),
							  lastbutton->Y() + lastbutton->Height() +
							  k_MODAL_BUTTON_SPACING );
			} else {
				button->Move( lastbutton->X() -
							  button->Width() -
							  k_MODAL_BUTTON_SPACING, button->Y() );
			}
		} else {




			button->Move(Width() - button->Width() - k_MODAL_BUTTON_SPACING - button->GetDim()->HorizontalPositionData(), button->Y());
		}

		MessageModalResponseAction	* action =
            new MessageModalResponseAction( &m_message, responseCount );
		Assert( action != NULL );
		if ( action == NULL ) return AUI_ERRCODE_MEMALLOCFAILED;

		m_messageModalResponseAction->AddTail( action );

		button->SetAction( action );

		AddControl( button );

		button->ResetThis();

		lastbutton = button;

		responseCount++;
	}

	if ( useVertical && responseCount > 1 && lastbutton ) {
		sint32 neededHeight = lastbutton->Y() + lastbutton->Height() + k_MODAL_BUTTON_SPACING + 20;
		if ( neededHeight > Height() ) {
			Resize( Width(), neededHeight );
		}
	}
	if (m_message.AccessData()->GetSlicSegment())
		messageresponse_AssignNumberKeys(m_messageModalResponseButton);

	return AUI_ERRCODE_OK;
}


MessageModal::~MessageModal ()
{
	delete m_messageText;
	m_messageText = NULL;

	switch (m_eyePointStyle)
	{
	case MESSAGE_EYEPOINT_STYLE_STANDARD:
		delete m_messageEyePoint.m_messageEyePointStandard;
		m_messageEyePoint.m_messageEyePointStandard = NULL;
		break;
	case MESSAGE_EYEPOINT_STYLE_DROPDOWN:
		delete m_messageEyePoint.m_messageEyePointDropdown;
		m_messageEyePoint.m_messageEyePointDropdown = NULL;
		break;
	case MESSAGE_EYEPOINT_STYLE_LIST:
		delete m_messageEyePoint.m_messageEyePointListbox;
		m_messageEyePoint.m_messageEyePointListbox = NULL;
		break;
	default:
		break;
	}

	if ( m_messageModalResponseAction ) {
		ListPos position = m_messageModalResponseAction->GetHeadPosition();

		for ( size_t i = m_messageModalResponseAction->L(); i; i-- )
		{
			delete m_messageModalResponseAction->GetNext( position );
		}

		m_messageModalResponseAction->DeleteAll();
		delete m_messageModalResponseAction;
	}

	if ( m_messageModalResponseButton )
	{
		ListPos position = m_messageModalResponseButton->GetHeadPosition();

		for ( size_t i = m_messageModalResponseButton->L(); i; i-- )
		{
			delete m_messageModalResponseButton->GetNext( position );
		}

		m_messageModalResponseButton->DeleteAll();
		delete m_messageModalResponseButton;
	}

}


void MessageModal::MouseLGrabInside (aui_MouseEvent *mouseData)
{
	if ( IsDisabled() ) return;
	C3Window::MouseLGrabInside(mouseData);

	BringBorderToTop();

}


void MessageModal::MouseLDragAway (aui_MouseEvent *mouseData)
{
	if ( IsDisabled() ) return;
	C3Window::MouseLDragAway(mouseData);

	if ( m_topBar )
		m_topBar->Move( m_offsetTop.x + m_x, m_offsetTop.y + m_y );

	if ( m_bottomBar )
		m_bottomBar->Move( m_offsetBottom.x + m_x, m_offsetBottom.y + m_y );

}


bool MessageModal::OwnsKeyboardSurface(const aui_Window *window) const
{
	return window && (window == this || window == m_topBar || window == m_bottomBar);
}

// Double-clicking a message jumps to its first eyepoint (city, unit or map
// location), mirroring the eyepoint button.
void MessageModal::MouseLDoubleClickInside(aui_MouseEvent *mouseData)
{
	if ( IsDisabled() ) return;

	if ( !mouseData || !m_messageText || !g_theMessagePool->IsValid( m_message ) )
	{
		C3Window::MouseLDoubleClickInside( mouseData );
		return;
	}

	sint32 const localX = mouseData->position.x - m_x;
	sint32 const localY = mouseData->position.y - m_y;

	if ( !m_messageText->IsInside( localX, localY ) )
	{
		C3Window::MouseLDoubleClickInside( mouseData );
		return;
	}

	m_mouseCode = AUI_ERRCODE_HANDLEDEXCLUSIVE;

	Message targetMessage(m_message);
	if ( message_EyeAction( &targetMessage ) &&
	     g_theMessagePool->IsValid( targetMessage ) )
	{
		targetMessage.Minimize();
	}
}

void MessageModal::BringBorderToTop()
{
	if ( m_topBar )
		g_c3ui->BringWindowToTop( m_topBar );

	if ( m_bottomBar )
		g_c3ui->BringWindowToTop( m_bottomBar );
}


AUI_ERRCODE MessageModal::AddBordersToUI()
{
	AUI_ERRCODE errcode = AUI_ERRCODE_OK;

	if ( m_topBar )
	{
		errcode = g_c3ui->AddWindow( m_topBar );
		Assert( errcode == AUI_ERRCODE_OK );
		if(	errcode != AUI_ERRCODE_OK ) return errcode;
	}

	if ( m_bottomBar )
	{
		errcode = g_c3ui->AddWindow( m_bottomBar );
		Assert( errcode == AUI_ERRCODE_OK );
		if(	errcode != AUI_ERRCODE_OK ) return errcode;
	}

	return AUI_ERRCODE_OK;
}


AUI_ERRCODE MessageModal::RemoveBordersFromUI()
{
	AUI_ERRCODE errcode = AUI_ERRCODE_OK;

	if ( m_topBar )
	{
		errcode = g_c3ui->RemoveWindow( m_topBar->Id( ));
		Assert( errcode == AUI_ERRCODE_OK );
		if ( errcode != AUI_ERRCODE_OK ) return errcode;
	}

	if ( m_bottomBar )
	{
		errcode = g_c3ui->RemoveWindow( m_bottomBar->Id( ));
		Assert( errcode == AUI_ERRCODE_OK );
		if ( errcode != AUI_ERRCODE_OK ) return errcode;
	}

	return AUI_ERRCODE_OK;
}
