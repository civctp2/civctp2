//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ header
// Description  : User interface menu button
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
//
//----------------------------------------------------------------------------

#ifndef CTP2_MENUBUTTON_H__
#define CTP2_MENUBUTTON_H__

#include "c3_button.h"

class ctp2_Menu;

class ctp2_MenuButton : public c3_Button
{
  public:
	ctp2_MenuButton(AUI_ERRCODE *retval,
					uint32 id,
					const MBCHAR *ldlBlock,
					ControlActionCallback *ActionFunc = NULL,
					Cookie cookie = nullptr );

	virtual ~ctp2_MenuButton();

	// Back to the normal look: called when this button's menu closes, as the
	// open menu holds the mouse and the button never sees it leave.
	void Release();
	virtual BOOL IsThisA(uint32 classId)
	{
		return classId == m_menuButtonClassId ||
			aui_Control::IsThisA(classId);
	}
	static uint32 m_menuButtonClassId;

	void SetMenu(ctp2_Menu *menu) { m_menu = menu; }
	void SetLeftNeighbor(ctp2_MenuButton *butt) { m_leftNeighbor = butt; }
	void SetRightNeighbor(ctp2_MenuButton *butt) { m_rightNeighbor = butt; }

	ctp2_Menu *GetMenu() { return m_menu; }

  protected:
	ctp2_MenuButton() : c3_Button() {}

	virtual void	MouseLGrabInside	(aui_MouseEvent * mouseData);
	virtual void	MouseLDragAway		(aui_MouseEvent * mouseData);

	friend class ctp2_ListBox;

	ctp2_Menu *m_menu;
	ctp2_MenuButton *m_rightNeighbor, *m_leftNeighbor;
};

#endif
