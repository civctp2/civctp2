#ifndef CTP2_MENU_H__
#define CTP2_MENU_H__


#include "ctp2_listitem.h"

class ctp2_Window;
class ctp2_ListBox;
template <class T> class PointerList;
class aui_Control;

enum CTP2_MENU_ACTION {
	CTP2_MENU_ACTION_SELECT,
	CTP2_MENU_ACTION_CANCEL
};

class ctp2_Menu;
class aui_Region;
struct aui_MouseEvent;
class ctp2_MenuButton;

typedef void (CTP2MenuCallback) (
		ctp2_Menu *menu,
		CTP2_MENU_ACTION action,
		sint32 itemIndex,
		Cookie cookie);

class ctp2_Menu
{
private:
	class Item
	{
	public:

		Item() : m_item(NULL), m_shortcut(NULL), m_cookie(nullptr) { }
		~Item() { delete[] m_shortcut; }

		ctp2_ListItem *m_item;
		MBCHAR *m_shortcut;
		Cookie m_cookie;
	};

	ctp2_Window *m_window;
	ctp2_ListBox *m_list;
	PointerList<Item> *m_items;
	sint32 m_maxTextWidth;
	sint32 m_maxIconWidth;
	sint32 m_maxShortcutWidth;
	CTP2MenuCallback *m_callback;
	sint32 m_maxItemHeight;
	bool m_resized;
	bool m_atMouse;
	bool m_openAbove;
	sint32 m_hoverIndex;
	aui_Region *m_siblingArea;

	// The menu bar button that opened this menu, if any (see SetOwner).
	class ctp2_MenuButton *m_owner;

	void Reformat(ctp2_Menu::Item *item);
	ctp2_Menu::Item *CreateItem(const MBCHAR *block, const MBCHAR *text, const MBCHAR *shortcut, const MBCHAR *icon, Cookie cookie);
	void Init(const MBCHAR *block, bool atMouse, CTP2MenuCallback *callback);

	void ListCallback(aui_Control *control, uint32 action, uint32 data);
	static void StaticListCallback(aui_Control *control, uint32 action, uint32 data, Cookie cookie);

	void MouseMoveCallback(aui_Control *control, uint32 action, uint32 data);
	static void StaticMouseMoveCallback(aui_Control *control, uint32 action, uint32 data, Cookie cookie);
	void SetHoverIndex(sint32 index);

	void Resize();

public:

	ctp2_Menu(bool atMouse, CTP2MenuCallback *callback);

	ctp2_Menu(const MBCHAR *block, bool atMouse, CTP2MenuCallback *callback);

	~ctp2_Menu();


	void AddItem(const MBCHAR *text, const MBCHAR *shortcut, Cookie cookie);
	void AddItemWithIcon(const MBCHAR *text, const MBCHAR *icon, const MBCHAR *shortcut, Cookie cookie);

	void Open();


	void Close();

	// Is the menu's window on screen?
	bool IsOpen() const;

	// The button that opens this menu. While the menu is open it holds the
	// mouse, so the button never sees the mouse leave; closing the menu
	// returns the button to its normal look.
	void SetOwner(class ctp2_MenuButton *owner) { m_owner = owner; }

	void Move(sint32 x, sint32 y);

	sint32 GetNumItems() const;

	const MBCHAR *GetShortcutString(sint32 index);


	bool HandleShortcut(const MBCHAR *string);

	void SetCallback(CTP2MenuCallback *callback);

	static void WeaklyModalCancel(aui_MouseEvent *event, ctp2_Window *window, Cookie cookie, bool &passEventOn);

	void	Clear();

	void SetSiblingArea(aui_Region *region) { m_siblingArea = region; }

	// Open the menu with its bottom edge at the mouse pointer instead of its
	// top edge (for menus opened from near the bottom of the screen).
	void SetOpenAbove(bool above) { m_openAbove = above; }

	void ActivateMenu(aui_MouseEvent *mouseData);

	void SetMenuButton(ctp2_MenuButton *butt);
};

#endif
