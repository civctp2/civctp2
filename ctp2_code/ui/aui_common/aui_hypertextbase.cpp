//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Activision User Interface hyper text base elements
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
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "Utf8.h"
#include "aui_hypertextbase.h"

#include "aui_ui.h"
#include "aui_ldl.h"
#include "aui_surface.h"
#include "aui_bitmapfont.h"
#include "aui_static.h"
#include "ldl_data.hpp"

aui_HyperTextBase::aui_HyperTextBase(
	AUI_ERRCODE *retval,
	const MBCHAR *ldlBlock )
{
	*retval = InitCommonLdl( ldlBlock );
	Assert( AUI_SUCCESS(*retval) );
}


aui_HyperTextBase::aui_HyperTextBase(
	AUI_ERRCODE *retval,
	const MBCHAR *hyperText,
	uint32 hyperMaxLen )
{
	*retval = InitCommon( hyperText, hyperMaxLen );
	Assert( AUI_SUCCESS(*retval) );
}


AUI_ERRCODE aui_HyperTextBase::InitCommonLdl( const MBCHAR *ldlBlock )
{
    ldl_datablock * block = aui_Ldl::FindDataBlock(ldlBlock);
	Assert( block != NULL );
	if ( !block ) return AUI_ERRCODE_LDLFINDDATABLOCKFAILED;

	AUI_ERRCODE errcode = InitCommon(
		block->GetString( k_AUI_HYPERTEXTBASE_LDL_TEXT ),
		block->GetInt( k_AUI_HYPERTEXTBASE_LDL_MAXLEN ) );
	Assert( AUI_SUCCESS(errcode) );

	return errcode;
}


AUI_ERRCODE aui_HyperTextBase::InitCommon(
	const MBCHAR *hyperText,
	uint32 hyperMaxLen )
{
	// Legacy layouts describe buffer capacity in bytes. Use that size as
	// a hint so a translation cannot truncate a link or its closing tag.
	m_hyperText.reserve(hyperMaxLen);
	if (hyperText) m_hyperText.assign(hyperText);

	m_hyperStaticList = new tech_WLList<aui_Static *>;
	Assert( m_hyperStaticList != NULL );
	if ( !m_hyperStaticList ) return AUI_ERRCODE_MEMALLOCFAILED;

	memset( m_hyperTtffile, 0, sizeof( m_hyperTtffile ) );
	strncpy( m_hyperTtffile, "arial.ttf", MAX_PATH );
	m_hyperPointSize = 12;
	m_hyperBold = 0;
	m_hyperItalic = 0;
	m_hyperColor = RGB(255,255,255);
	m_hyperColorOld = RGB( 255, 255, 255 );
	m_hyperUnderline = 0;
	m_hyperShadow = FALSE;
	m_hyperShadowColor = RGB(0,0,0);
	m_hyperFlags = k_AUI_BITMAPFONT_DRAWFLAG_JUSTLEFT;

	return AUI_ERRCODE_OK;
}


aui_HyperTextBase::~aui_HyperTextBase()
{
	if (m_hyperStaticList)
	{
		RemoveHyperStatics();
		delete m_hyperStaticList;
	}
}


AUI_ERRCODE aui_HyperTextBase::SetHyperText
(
	const MBCHAR *  hyperText,
	uint32          maxlen
)
{
	if (!hyperText)
	{
		m_hyperText.clear();
		return AUI_ERRCODE_INVALIDPARAM;
	}

	m_hyperText.assign(hyperText, Utf8::Prefix(hyperText, maxlen));
	return AddHyperStatics(NULL);
}

AUI_ERRCODE aui_HyperTextBase::AppendHyperText( const MBCHAR *hyperText )
{
	if (!hyperText) return AUI_ERRCODE_INVALIDPARAM;

	const size_t start = m_hyperText.size();
	m_hyperText.append(hyperText);
	return AddHyperStatics(m_hyperText.c_str() + start);
}


AUI_ERRCODE aui_HyperTextBase::AddHyperStatics( const MBCHAR *hyperText )
{
	if ( !hyperText )
	{
		RemoveHyperStatics();
		hyperText = GetHyperText();
	}

	size_t len = strlen( hyperText );
	if ( !len ) return AUI_ERRCODE_OK;

	aui_Static *hs = CreateHyperStatic(hyperText, static_cast<uint32>(len));
	Assert( hs != NULL );
	if ( !hs ) return AUI_ERRCODE_MEMALLOCFAILED;

	m_hyperStaticList->AddTail( hs );

	if ( m_hyperStaticList->L() > k_AUI_HYPERTEXTBOX_LDL_MAXSTATICS )
	{
		delete m_hyperStaticList->RemoveHead();
	}

	return AUI_ERRCODE_OK;
}


void aui_HyperTextBase::RemoveHyperStatics(void)
{
	for (size_t i = m_hyperStaticList->L(); i; --i)
	{
		delete m_hyperStaticList->RemoveTail();
	}
}


aui_Static *aui_HyperTextBase::CreateHyperStatic(const MBCHAR *string, uint32 len)
{
	AUI_ERRCODE errcode = AUI_ERRCODE_OK;
	aui_Static *hs = new aui_Static(
		&errcode,
		0,
		0, 0, 0, 0,
		string,
		len );
	Assert( AUI_NEWOK(hs,errcode) );
	if ( !AUI_NEWOK(hs,errcode) ) return NULL;

	hs->SetBlindness( TRUE );

	hs->TextFlags() = m_hyperFlags;
	hs->SetTextColor(m_hyperColor);
	hs->SetTextUnderline(m_hyperUnderline);
	hs->SetTextShadow(m_hyperShadow);
	hs->SetTextShadowColor(m_hyperShadowColor);

	hs->SetTextFont(m_hyperTtffile);
	hs->SetTextFontSize(m_hyperPointSize);
	hs->SetTextBold(m_hyperBold);
	hs->SetTextItalic(m_hyperItalic);
	hs->TextReloadFont();

	hs->Resize(
		hs->GetTextFont()->GetStringWidth( hs->GetText() ),
		hs->GetTextFont()->GetLineSkip() );

	return hs;
}

AUI_ERRCODE aui_HyperTextBase::DrawThisHyperText(
	aui_Surface *destSurf,
	RECT *clipRect,
	sint32 x,
	sint32 y )
{
	ListPos position = m_hyperStaticList->GetHeadPosition();
	for (size_t i = m_hyperStaticList->L(); i; i-- )
	{
		aui_Static *hs = m_hyperStaticList->GetNext( position );

		RECT bound;
		bound.left = x + hs->X() + clipRect->left;
		bound.top = y + hs->Y() + clipRect->top;
		bound.right = bound.left + hs->Width();
		bound.bottom = bound.top + hs->Height();

		if ( hs->GetImage( 0, AUI_IMAGEBASE_SUBSTATE_STATE ) )
		{
			if ( bound.bottom > clipRect->top && bound.top < clipRect->bottom && bound.right > clipRect->left && bound.left < clipRect->right )
			{
				hs->DrawThisStateImage( 0, destSurf, &bound );
			}
			continue;
		}

		if ( m_hyperShadow )
		{
			RECT shadowRect = bound;
			OffsetRect( &shadowRect, -1, 1 );
			AUI_ERRCODE errcode = hs->GetTextFont()->DrawString(
				destSurf,
				&shadowRect,
				clipRect,
				hs->GetText(),
				hs->TextFlags(),
				hs->GetTextShadowColor(),
				hs->GetTextUnderline() );
			Assert( AUI_SUCCESS(errcode) );
			if ( !AUI_SUCCESS(errcode) ) return errcode;
		}

		hs->GetTextFont()->DrawString(
			destSurf,
			&bound,
			clipRect,
			hs->GetText(),
			hs->TextFlags(),
			hs->GetTextColor(),
			hs->GetTextUnderline() );
	}

	return AUI_ERRCODE_OK;
}
