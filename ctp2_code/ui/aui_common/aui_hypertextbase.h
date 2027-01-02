#ifndef __AUI_HYPERTEXTBASE_H__
#define __AUI_HYPERTEXTBASE_H__

#include "tech_wllist.h"
#include <string>

class aui_Static;
class aui_Surface;
class aui_BitmapFont;


#define k_AUI_HYPERTEXTBOX_LDL_MAXSTATICS		100


#define k_AUI_HYPERTEXTBASE_LDL_TEXT			"hypertext"
#define k_AUI_HYPERTEXTBASE_LDL_MAXLEN			"hypermaxlength"


class aui_HyperTextBase
{
public:

	aui_HyperTextBase(
		AUI_ERRCODE *retval,
		const MBCHAR *ldlBlock );
	aui_HyperTextBase(
		AUI_ERRCODE *retval,
		const MBCHAR *hyperText,
		uint32 hyperMaxLen );
	virtual ~aui_HyperTextBase();

protected:
	aui_HyperTextBase() {}
	AUI_ERRCODE InitCommonLdl( const MBCHAR *ldlBlock );
	AUI_ERRCODE InitCommon(
		const MBCHAR *hyperText,
		uint32 hyperMaxLen );

public:
	const MBCHAR *GetHyperText( void ) const { return m_hyperText.c_str(); }
	virtual AUI_ERRCODE	SetHyperText(
		const MBCHAR *hyperText,
		uint32 maxlen = 0xffffffff );
	virtual AUI_ERRCODE	AppendHyperText( const MBCHAR *hyperText );

protected:
	virtual AUI_ERRCODE AddHyperStatics( const MBCHAR *hyperText );
	void RemoveHyperStatics( void );
	aui_Static *CreateHyperStatic(const MBCHAR *string, uint32 len);

	AUI_ERRCODE DrawThisHyperText(
		aui_Surface *destSurf,
		RECT *clipRect,
		sint32 x = 0,
		sint32 y = 0 );

	std::string m_hyperText;

	tech_WLList<aui_Static *>	*m_hyperStaticList = NULL;

	MBCHAR		m_hyperTtffile[ MAX_PATH + 1 ];
	sint32		m_hyperPointSize;
	sint32		m_hyperBold;
	sint32		m_hyperItalic;
	COLORREF	m_hyperColor;
	COLORREF	m_hyperColorOld;
	sint32		m_hyperUnderline;
	BOOL		m_hyperShadow;
	COLORREF	m_hyperShadowColor;
	uint32		m_hyperFlags;
};

#endif
