//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ header
// Description  : User interface control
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
// _MSC_VER
// - Use Microsoft C++ extensions when set.
//
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - Event handlers declared in a notation that is more standard C++.
// - Prevented crash in destructor after using the default constructor.
// - Added a constom status bar text for orders. (13-Sep-2008 Martin Gühmann)
//
//----------------------------------------------------------------------------

#ifndef __AUI_CONTROL_H__
#define __AUI_CONTROL_H__

#include "aui_region.h"
#include "aui_imagebase.h"
#include "aui_textbase.h"
#include "aui_soundbase.h"
#include "aui_keyboard.h"
#include "aui_joystick.h"

#include <utility>

class aui_ImageList;
class aui_Window;
class aui_Action;
class aui_StringTable;

#define k_CONTROL_DEFAULT_SIZE			20
#define k_CONTROL_DEFAULT_TIMEOUT		500
#define k_CONTROL_DEFAULT_REPEATTIME	50


#define k_AUI_CONTROL_LDL_TIPWINDOW			"tipwindow"
#define k_AUI_CONTROL_LDL_STRINGTABLE		"stringtable"

union Cookie
{
	Cookie(void* ptr = nullptr) : m_voidPtr(ptr) {};
	Cookie(sint32 data)         : m_voidPtr(nullptr) { m_sin32Type = data; }; // Make sure that the whole union is nulled
	Cookie(uint32 data)         : m_voidPtr(nullptr) { m_uin32Type = data; }; // Make sure that the whole union is nulled

	Cookie& operator=(void* ptr) { m_voidPtr = ptr; return *this; }

	void*  m_voidPtr;
	sint32 m_sin32Type;
	uint32 m_uin32Type;
};

class aui_Control
:
	public virtual aui_ImageBase,
	public virtual aui_TextBase,
	public aui_Region,
	public aui_SoundBase
{
public:
	typedef void (ControlActionCallback)(
		aui_Control *control,
		uint32 state,
		uint32 data,
		Cookie cookie );

	aui_Control(
		AUI_ERRCODE *retval,
		uint32 id,
		const MBCHAR *ldlBlock,
		ControlActionCallback *ActionFunc = NULL,
		Cookie cookie = nullptr );
	aui_Control(
		AUI_ERRCODE *retval,
		uint32 id,
		sint32 x,
		sint32 y,
		sint32 width,
		sint32 height,
		ControlActionCallback *ActionFunc = NULL,
		Cookie cookie = nullptr );
	virtual ~aui_Control();

	virtual BOOL IsThisA( uint32 classId )
	{
		return classId == s_controlClassId
		||     aui_Region::IsThisA( classId );
	}

protected:
	class ControlAttribute
	{
	private:
		constexpr static uint32 First = RegionAttribute::Last() << 1;
	public:
		constexpr static uint32 Down   = First << 0;
		constexpr static uint32 On     = First << 1;
		constexpr static uint32 Active = First << 2;
		constexpr static uint32 Last() { return Active; }
	};

	aui_Control()
	:	aui_ImageBase       (),
		aui_TextBase        (),
		aui_Region          (),
		aui_SoundBase       (),
		m_stringTable       (NULL),
		m_window            (NULL),
		m_tip               (NULL),
		m_allocatedTip      (false),
		m_showingTip        (false),
		m_statusText        (NULL),
		m_statusTextCopy    (NULL),
		m_numberOfLayers    (0),
		m_imagesPerLayer    (0),
		m_imageLayerList    (NULL),
		m_layerRenderFlags  (NULL),
		m_renderFlags       (k_AUI_CONTROL_LAYER_FLAG_ALWAYS)
	{};

	AUI_ERRCODE InitCommonLdl(
		const MBCHAR *ldlBlock,
		ControlActionCallback *ActionFunc,
		Cookie cookie );
	AUI_ERRCODE InitCommon(
		ControlActionCallback *ActionFunc,
		Cookie cookie );

public:

	virtual AUI_ERRCODE ResetThis( void );

	AUI_ERRCODE AddSubControl( aui_Control *control )
	{ return AddChild( (aui_Region *)control ); }
	AUI_ERRCODE InsertSubControl( aui_Control *control, sint32 index )
	{ return InsertChild( (aui_Region *)control, index ); }
	AUI_ERRCODE RemoveSubControl( uint32 controlId )
	{ return RemoveChild( controlId ); }
	aui_Control	*GetSubControl( uint32 controlId )
	{ return (aui_Control *)GetChild( controlId ); }
	virtual AUI_ERRCODE	AddChild( aui_Region *child );
	virtual AUI_ERRCODE InsertChild( aui_Region *child, sint32 index );
	virtual AUI_ERRCODE	RemoveChild( uint32 controlId );

	aui_Window	*GetParentWindow( void ) const { return m_window; }
	AUI_ERRCODE	SetParentWindow( aui_Window *window );

	aui_Window	*GetTipWindow( void ) const { return m_tip; }
	aui_Window	*SetTipWindow( aui_Window *window );

	AUI_ERRCODE	ToWindow( RECT *rect );
	AUI_ERRCODE	ToWindow( POINT *point );
	AUI_ERRCODE	ToScreen( RECT *rect );
	AUI_ERRCODE	ToScreen( POINT *point );

	bool IsDown() const {
		return GetAttributes().IsSet(ControlAttribute::Down); }
	bool IsOn() const {
		return GetAttributes().IsSet(ControlAttribute::On); }
	bool IsActive() const {
		return GetAttributes().IsSet(ControlAttribute::Active); }

	virtual AUI_ERRCODE	SetText(
		const MBCHAR *text,
		uint32 maxlen = 0xffffffff )
	{
		m_draw |= m_drawMask & k_AUI_REGION_DRAWFLAG_UPDATE;
		return aui_TextBase::SetText( text, maxlen );
	}
	virtual AUI_ERRCODE AppendText(const MBCHAR * text)
	{
		m_draw |= m_drawMask & k_AUI_REGION_DRAWFLAG_UPDATE;
		return aui_TextBase::AppendText(text);
	}

	AUI_ERRCODE SetActionFuncAndCookie(
		ControlActionCallback *ActionFunc,
		Cookie cookie );

	ControlActionCallback *GetActionFunc( void ) const
	{ return m_ActionFunc; }

	Cookie GetCookie( void ) const
	{ Assert( m_ActionFunc != NULL ); return m_cookie; }

	aui_Action *SetAction( aui_Action *action );

	aui_Action *GetAction( void ) const
	{ Assert( m_ActionFunc == NULL ); return m_action; }

	virtual AUI_ERRCODE ShowThis();

	virtual AUI_ERRCODE	HideThis( void );

	uint32		GetTimeOut( void ) const { return m_timeOut; }
	AUI_ERRCODE	SetTimeOut( uint32 timeOut )
		{ m_timeOut = timeOut; return AUI_ERRCODE_OK; }

	uint32		GetRepeatTime( void ) const { return m_repeatTime; }
	AUI_ERRCODE	SetRepeatTime( uint32 repeatTime )
		{ m_repeatTime = repeatTime; return AUI_ERRCODE_OK; }

	static aui_Control	*GetMouseOwnership( void ) { return s_whichOwnsMouse; }
	virtual aui_Control	*SetMouseOwnership( void );
	virtual AUI_ERRCODE	ReleaseMouseOwnership( void );

	static aui_Control	*GetKeyboardFocus( void ) { return s_whichHasFocus; }

	// Runtime type check without RTTI: is this region really a control?
	static bool	IsControl( aui_Region *region )
	{ return region && region->IsThisA( s_controlClassId ); }
	virtual aui_Control	*SetKeyboardFocus( void );
	virtual AUI_ERRCODE	ReleaseKeyboardFocus( void );

	void SetActionKeyToESC( void ) { m_actionKey = VK_ESCAPE; }
	void SetActionKey( uint32 key ) { m_actionKey = key; }

	virtual AUI_ERRCODE Draw(
		aui_Surface *surface = NULL,
		sint32 x = 0,
		sint32 y = 0 );
	virtual AUI_ERRCODE DrawThis(
		aui_Surface *surface = NULL,
		sint32 x = 0,
		sint32 y = 0 );

	AUI_ERRCODE DrawThisStateImage(
		size_t state,
		aui_Surface *destSurf,
		RECT *destRect );

	virtual AUI_ERRCODE	HandleKeyboardEvent( aui_KeyboardEvent *input );
	virtual AUI_ERRCODE	HandleJoystickEvent( aui_JoystickEvent *input );

	BOOL	ShowTipWindow( aui_MouseEvent *mouseData );
	BOOL	HideTipWindow( void );

protected:

	typedef void (KeyboardEventCallback)( aui_KeyboardEvent *mouseData );
	typedef void (JoystickEventCallback)( aui_JoystickEvent *mouseData );

	virtual void	KeyboardCallback(aui_KeyboardEvent * keyBoardData) {};
	virtual void	JoystickCallback(aui_JoystickEvent * joystickData) {};

	virtual void	MouseMoveOver(aui_MouseEvent * mouseData);
	virtual void	MouseMoveAway(aui_MouseEvent * 	mouseData);
	virtual void	MouseMoveInside(aui_MouseEvent * mouseData);

	virtual void	MouseLDragInside(aui_MouseEvent * mouseData);
	virtual void	MouseRDragInside(aui_MouseEvent * mouseData);
	virtual void	MouseLDragOver(aui_MouseEvent * mouseData);
	virtual void	MouseLDragAway(aui_MouseEvent * mouseData);
	virtual void	MouseRDragOver(aui_MouseEvent * mouseData);
	virtual void	MouseRDragAway(aui_MouseEvent * mouseData);

	virtual void	MouseNoChange(aui_MouseEvent * mouseData);

public:

	void ExchangeImage(sint32 layerIndex, sint32 imageIndex,
		const MBCHAR *imageName);


	virtual AUI_ERRCODE Resize(sint32 width, sint32 height);

	virtual void SendKeyboardAction();
	virtual bool HandleKey(uint32 wParam);
#ifdef __AUI_USE_SDL__
	// Committed text can contain several scalars and is distinct from a shortcut.
	virtual bool HandleText(const char *) { return false; }
	virtual void PreviewText(const char *, int, int) {}
#endif


	void SetStatusText(const MBCHAR *text);
	void SetStatusTextCopy(const MBCHAR *text);

	virtual sint32 KeyboardFocusIndex() { return m_focusIndex; }

protected:

	void InitializeLayerFlag(ldl_datablock *theBlock, sint32 layerIndex,
		const MBCHAR *flagString, sint32 flag,
		const MBCHAR *layerIndexString = NULL);

	void DrawLayers(aui_Surface *surface, RECT *rectangle);

	void SetCurrentRenderFlags(sint32 flags) { m_renderFlags = flags; }

	void AddRenderFlags(sint32 flags) { m_renderFlags |= flags; }

	void RemoveRenderFlags(sint32 flags) { m_renderFlags &= ~flags; }

	sint32 GetCurrentRenderFlags() const { return(m_renderFlags); }

	sint32 GetNumberOfLayers() const { return(m_numberOfLayers); }





	virtual void ResetCurrentRenderFlags();

	virtual void Highlight(bool status = true);


	virtual bool IgnoreHighlight() { return(false); }

private:

	static const sint32 k_AUI_CONTROL_LAYER_FLAG_ALWAYS;
	static const sint32 k_AUI_CONTROL_LAYER_FLAG_HIGHLIGHT;
	static const sint32 k_AUI_CONTROL_LAYER_FLAG_DISABLED;
	static const sint32 k_AUI_CONTROL_LAYER_FLAG_ENABLED;

	static uint32           s_controlClassId;
	/// The control that owns the mouse
	static aui_Control *    s_whichOwnsMouse;
	/// The control that has the focus
	static aui_Control *    s_whichHasFocus;

	void InitializeLayerFlags(ldl_datablock *theBlock,
		sint32 layerIndex);


	bool AllocateImageLayers(ldl_datablock *theBlock);

	void InitializeFlagLayers(ldl_datablock *theBlock);

	void LoadLayerImages(ldl_datablock *theBlock,
		sint32 layerIndex);

	void LoadLayers(ldl_datablock *theBlock);


	typedef std::pair<sint32, sint32> FillSize;

	sint32 DesiredWidth(ldl_datablock *theBlock,
		sint32 layerIndex) const;


	FillSize WidthToFill(ldl_datablock *theBlock,
		sint32 layerIndex, sint32 imageStart,
		sint32 imageEnd, sint32 desiredWidth) const;


	bool FillWidth(ldl_datablock *theBlock,
		sint32 layerIndex, sint32 imageStart,
		sint32 imageEnd, const FillSize &desiredSize,
		sint32 &width);





	bool ResizeLayerWidth(ldl_datablock *theBlock,
		sint32 layerIndex, sint32 numberOfRows,
		sint32 *rowIndices, sint32 &width);

	sint32 DesiredHeight(ldl_datablock *theBlock,
		sint32 layerIndex) const;


	FillSize HeightToFill(ldl_datablock *theBlock,
		sint32 layerIndex, sint32 numberOfRows,
		sint32 *rowIndices, sint32 column,
		sint32 desiredHeight) const;


	bool FillHeight(ldl_datablock *theBlock,
		sint32 layerIndex, sint32 numberOfRows,
		sint32 *rowIndices, sint32 column,
		const FillSize &desiredSize,
		sint32 &height);





	bool ResizeLayerHeight(ldl_datablock *theBlock,
		sint32 layerIndex, sint32 numberOfRows,
		sint32 *rowIndices, sint32 &height);


	sint32 PreviousRowColumnIndex(sint32 numberOfRows, sint32 *rowIndices,
		sint32 row, sint32 column) const;


	sint32 RowColumnIndex(sint32 numberOfRows, sint32 *rowIndices,
		sint32 row, sint32 column) const;

	sint32 NumberOfColumns(sint32 numberOfRows,
		sint32 *rowIndices) const;





	sint32 SegmentImages(ldl_datablock *theBlock,
		sint32 layerIndex, sint32 *rowIndices) const;





	void ResizeLayers(ldl_datablock *theBlock);

	void BaseResetCurrentRenderFlags();

	void InitializeImageLayers(ldl_datablock *theBlock);


public:
	aui_StringTable *m_stringTable;

protected:
	union
	{
		Cookie m_cookie;
		aui_Action *m_action;
	};
	ControlActionCallback *m_ActionFunc;

	aui_Window		*m_window;
	aui_Window		*m_tip;
	bool			m_allocatedTip;
	bool			m_showingTip;

	uint32			m_startWaitTime;
	uint32			m_timeOut;

	uint32			m_repeatTime;
	uint32			m_lastRepeatTime;

	aui_KeyboardEvent	m_keyboardEvent;
	aui_JoystickEvent	m_joystickEvent;

	uint32 m_actionKey;
	uint32 m_keyboardAction;

private:
	const MBCHAR *m_statusText;
	MBCHAR *m_statusTextCopy;

	sint32 m_numberOfLayers;
	sint32 m_imagesPerLayer;

	aui_ImageList *m_imageLayerList;

	sint32 *m_layerRenderFlags;

	sint32 m_renderFlags;

	sint32 m_focusIndex;
};

#endif
