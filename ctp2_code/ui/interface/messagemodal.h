//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ header
// Description  : User interface modal message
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
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - Event handlers declared in a notation that is more standard C++.
// - #pragma once commented out.
//
//----------------------------------------------------------------------------

#ifdef HAVE_PRAGMA_ONCE
#pragma once
#endif

#ifndef __MESSAGEMODAL_H__
#define __MESSAGEMODAL_H__

#include "messagewindow.h"
#include "c3_popupwindow.h"

#define k_MODAL_BUTTON_SPACING			4
#define k_MODAL_BUTTON_TEXT_PADDING			15
#define k_MODAL_BUTTON_DEFAULT_WIDTH		70

class aui_Static;
class aui_Button;
class aui_HyperTextBox;
class Message;

class ctp2_Button;

class MessageEyePointStandard;
class MessageEyePointDropdown;
class MessageEyePointListbox;

class MessageModalResponseAction;

class MessageModal : public c3_PopupWindow
{
public:
	MessageModal(
		AUI_ERRCODE *retval,
		uint32 id,
		const MBCHAR *ldlBlock,
		sint32 bpp,
		Message data,
		AUI_WINDOW_TYPE type = AUI_WINDOW_TYPE_FLOATING );

	virtual ~MessageModal();

	virtual AUI_ERRCODE InitCommon( const MBCHAR *ldlBlock, Message data );

	void BringBorderToTop();
	// Recognize this dialog and its decorative windows as one keyboard surface.
	bool OwnsKeyboardSurface(const aui_Window *window) const;
	AUI_ERRCODE AddBordersToUI();
	AUI_ERRCODE RemoveBordersFromUI();

	Message				*GetMessage( void ) { return &m_message; }

protected:
	virtual void	MouseLGrabInside(aui_MouseEvent * mouseData);
	virtual void	MouseLDragAway(aui_MouseEvent * mouseData);
	virtual void	MouseLDoubleClickInside(aui_MouseEvent * mouseData);

	AUI_ERRCODE CreateWindowEdges( const MBCHAR *ldlBlock );
	AUI_ERRCODE CreateResponses( const MBCHAR *ldlBlock );
	AUI_ERRCODE CreateStandardTextBox( const MBCHAR *ldlBlock );

	AUI_ERRCODE CreateEyePointBox( const MBCHAR *ldlBlock );
	AUI_ERRCODE CreateStandardEyePointBox( const MBCHAR *ldlBlock );
	AUI_ERRCODE CreateDropdownEyePointBox( const MBCHAR *ldlBlock );
	AUI_ERRCODE CreateListboxEyePointBox( const MBCHAR *ldlBlock );

private:
	aui_HyperTextBox						*m_messageText;

	Message							m_message;

	MessageEyePoint					m_messageEyePoint;
	MESSAGE_EYEPOINT_STYLE				m_eyePointStyle;

	aui_Static						*m_leftBar;
	aui_Static						*m_rightBar;

	C3Window						*m_topBar;
	C3Window						*m_bottomBar;

	tech_WLList<ctp2_Button *>			*m_messageModalResponseButton;
	tech_WLList<MessageModalResponseAction *>	*m_messageModalResponseAction;

	POINT	m_offsetTop;
	POINT	m_offsetBottom;

};

int     messagemodal_CreateModalMessage(Message data);
void    messagemodal_DestroyModalMessage(void);
void    messagemodal_CheckCaptureAfterResync(void);
void    messagemodal_PrepareDestroyWindow(void);

#endif
