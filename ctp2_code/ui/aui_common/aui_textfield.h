//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ header
// Description  : User interface text field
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
//
//----------------------------------------------------------------------------

#ifndef __AUI_TEXTFIELD_H__
#define __AUI_TEXTFIELD_H__

#include "aui_bitmapfont.h"
#include "aui_win.h"
#include <string>


enum AUI_TEXTFIELD_ACTION
{
	AUI_TEXTFIELD_ACTION_FIRST = 0,
	AUI_TEXTFIELD_ACTION_NULL = 0,
	AUI_TEXTFIELD_ACTION_EXECUTE,
	AUI_TEXTFIELD_ACTION_DISMISS,
	AUI_TEXTFIELD_ACTION_LAST
};


#define k_AUI_TEXTFIELD_LDL_TEXT		"fieldtext"
#define k_AUI_TEXTFIELD_LDL_MULTILINE	"multiline"
#define k_AUI_TEXTFIELD_LDL_AUTOVSCROLL	"autovscroll"
#define k_AUI_TEXTFIELD_LDL_AUTOHSCROLL	"autohscroll"
#define k_AUI_TEXTFIELD_LDL_ISFILENAME	"isfilename"
#define k_AUI_TEXTFIELD_LDL_PASSWORD	"password"
#define k_AUI_TEXTFIELD_LDL_FONT		"fontname"
#define k_AUI_TEXTFIELD_LDL_FONTHEIGHT	"fontheight"
#define k_AUI_TEXTFIELD_LDL_MAXFIELDLEN	"maxfieldlen"


class aui_TextField : public aui_Win
{
public:

	aui_TextField(
		AUI_ERRCODE *retval,
		uint32 id,
		const MBCHAR *ldlBlock,
		ControlActionCallback *ActionFunc = NULL,
		Cookie cookie = nullptr );
	aui_TextField(
		AUI_ERRCODE *retval,
		uint32 id,
		sint32 x,
		sint32 y,
		sint32 width,
		sint32 height,
		const MBCHAR *text = NULL,
		ControlActionCallback *ActionFunc = NULL,
		Cookie cookie = nullptr );
	virtual ~aui_TextField();

protected:
	aui_TextField() : aui_Win() {}
	AUI_ERRCODE InitCommonLdl( const MBCHAR *ldlBlock );
	AUI_ERRCODE InitCommon(
		const MBCHAR *text,
		const MBCHAR *font,
		sint32 fontheight,
		BOOL multiLine,
		BOOL autovscroll = TRUE,
		BOOL autohscroll = TRUE,
		BOOL isfilename = FALSE,
		size_t maxFieldLen = 1024,
		BOOL passwordReady = FALSE);

public:
	// Use the full value for dynamic model strings. The buffer overload
	// copies a complete UTF-8 prefix into a fixed-capacity destination.
	std::string GetFieldText();
	size_t	GetFieldText(MBCHAR *text, size_t maxCount);
	BOOL	SetFieldText(const MBCHAR *text, size_t caretPos = -1);

	void SetIsFileName(BOOL isFileName) { m_isFileName = isFileName; }

	size_t	SetMaxFieldLen( size_t maxFieldLen );
	size_t	GetTextLength();

	virtual aui_Control	*SetKeyboardFocus( void );
	virtual AUI_ERRCODE	ReleaseKeyboardFocus( void );

	virtual AUI_ERRCODE	DrawThis(
		aui_Surface *surface,
		sint32 x,
		sint32 y );

	void HitEnter();
#ifndef __AUI_USE_DIRECTX__
	virtual bool HandleKey(uint32 wParam);
#endif

	void SetSelection(size_t start, size_t end);
	void GetSelection(size_t *start, size_t *end);
	void SelectAll(void);

protected:
	bool AllowsCharacter(uint32 codePoint) const;
#ifdef __AUI_USE_DIRECTX__
	std::wstring WideText() const;
	bool AllowsInsertion(const wchar_t *text, size_t count);
	wchar_t m_highSurrogate = 0;
	static LRESULT CALLBACK TextFieldWindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
	bool AcceptsPaste();
	WNDPROC m_windowProc = NULL;
#else
	bool HandleText(const char *text) override;
	void PreviewText(const char *text, int start, int length) override;
	void CancelPreview();
	size_t VisibleStart(const char *text, size_t view, size_t caret) const;
	std::string m_preedit;
	size_t m_preeditCaret = 0;
	enum class TextStep { Left, Right, WordLeft, WordRight };
	size_t FindBoundary(size_t offset, TextStep step) const;
	bool ReplaceRange(size_t start, size_t end, const std::string &bytes);
#endif

	BOOL	m_blink;
	BOOL	m_blinkThisFrame;

	BOOL	m_multiLine;
	BOOL	m_passwordReady;

	BOOL	m_isFileName;

	size_t	m_maxFieldLen; // UTF-8 bytes including NUL, on both backends
	MBCHAR *m_Text;
	size_t  m_selStart;
	size_t  m_selEnd;
	size_t  m_viewStart;

#if defined(__AUI_USE_SDL__)
	size_t MouseOffset(const aui_MouseEvent &mouse, bool nearest);
	void UpdateView();
#endif

public:
	sint32	m_textHeight;
	MBCHAR	m_desiredFont[256];
#if defined(__AUI_USE_DIRECTX__)
	HFONT	m_hfont;
	HFONT	m_holdfont;
#else
	aui_BitmapFont *m_Font;
	aui_BitmapFont *m_holdfont;
#endif

	virtual void	MouseLGrabOutside(aui_MouseEvent * mouseData);
	virtual void	PostChildrenCallback(aui_MouseEvent * mouseData);

#if defined(__AUI_USE_SDL__)
	virtual void	MouseLDragInside(aui_MouseEvent * mouseData);
	virtual void	MouseLDragOutside(aui_MouseEvent * mouseData);
	virtual void	MouseLGrabInside(aui_MouseEvent * mouseData);
	virtual void	MouseLDoubleClickInside(aui_MouseEvent * mouseData);
#endif
};


#if defined(__AUI_USE_DIRECTX__)
int CALLBACK EnumTextFontsProc( LOGFONT *lplf, TEXTMETRIC *lptm, DWORD dwType, LPARAM lParam );
#elif defined(__AUI_USE_SDL__)
// void TextFieldWindowProc(SDL_Event &event); //this does not exist and should process key-press events, using HandleKey instead similar to SDLMessageHandler (civ3_main.cpp) and aui_ListBox::HandleKey
#endif

#endif
