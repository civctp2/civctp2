//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Call to Power 2 hypertextbox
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
// - Improved robustness.
// - Interpret a zero-length link text as display of the text from gl_str.txt.
//   Example: <L:DATABASE_UNITS,UNIT_STEALTH_BOMBER><e> will display a
//            "Stealth Bomber" hyperlink when using the English version.
// - Initialized local variables. (Sep 9th 2005 Martin Gühmann)
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "ctp2_hypertextbox.h"

#include <algorithm>
#include "aui.h"
#include "aui_ui.h"
#include "aui_window.h"
#include "aui_uniqueid.h"
#include "aui_ldl.h"
#include "aui_control.h"
#include "aui_action.h"
#include "c3_static.h"
#include "c3_ranger.h"
#include "c3ui.h"
#include "colorset.h"
#include "ctp2_listitem.h"
#include "ctp2_listbox.h"
#include "greatlibrary.h"
#include "CTPRecord.h"
#include "pattern.h"
#include "patternbase.h"
#include "pixelutils.h"
#include "primitives.h"
#include "screenutils.h"

#include "ldl_data.hpp"

extern C3UI	*   g_c3ui;

#define k_CTP2_HYPERTEXTBOX_BEVELWIDTH	2
#define k_CTP2_HYPERTEXTBOX_INSETWIDTH	5

//----------------------------------------------------------------------------
//
// Name       : ctp2_HyperTextBox::FormatText
//
// Description: Format a text by wrapping it into a text box.
//
// Parameters : a_Text		: start of text to add
//				a_TextEnd	: (one past) end of text to add
//				a_Database	: link to database
//				a_Index		: link to index within database
//				a_IsLink	: text is a hyperlink
//
// Globals    : -
//
// Returns    : -
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
void ctp2_HyperTextBox::FormatText
(
	MBCHAR const *	a_Text,
	MBCHAR const *	a_TextEnd,
	sint32			a_Database,
	sint32			a_Index,
	bool			a_IsLink
)
{
	for (MBCHAR const * ptr = a_Text; ptr < a_TextEnd; )
	{
		aui_Static *hs = CreateHyperStatic(ptr, static_cast<uint32>(a_TextEnd - ptr));
		Assert(hs);
		if (!hs) return;

		MBCHAR *		cReturn	= strrchr(hs->GetText(), '\r');
		if (cReturn)
		{
			*cReturn = ' ';
		}

		m_hyperStaticList->AddTail(hs);

		ptr = PlaceHyperStatic(hs, ptr, a_TextEnd, m_width);

		// Removed the arbitrary limit of k_AUI_HYPERTEXTBOX_LDL_MAXSTATICS
		// (= 100) hyperstatic list items, because it resulted in a mismatch
		// between the hyperstatic and hyperlink lists, causing a crash later.

		if (a_IsLink)
		{
			ctp2_HyperLink * hl	= new ctp2_HyperLink;
			hl->m_static		= hs;
			hl->m_db			= a_Database;
			hl->m_index			= a_Index;
			hl->m_frame			= FALSE;
			hl->m_oldColor		= m_hyperColor;
			hl->m_selectColor	= RGB(0,0,255);
			m_hyperLinkList->AddTail(hl);
		}
	} // for
}

ctp2_HyperTextBox::ctp2_HyperTextBox(
	AUI_ERRCODE *retval,
	uint32 id,
	const MBCHAR *ldlBlock,
	ControlActionCallback *ActionFunc,
	Cookie cookie )
	:

	aui_ImageBase( ldlBlock ),
	aui_TextBase( ldlBlock, (const MBCHAR *)NULL ),
	aui_HyperTextBox(),
	PatternBase(ldlBlock, NULL)
{
	*retval = aui_Region::InitCommonLdl(id, ldlBlock);
	Assert( AUI_SUCCESS(*retval) );
	if ( !AUI_SUCCESS(*retval) ) return;

	*retval = aui_Control::InitCommonLdl(ldlBlock, ActionFunc, cookie);
	Assert( AUI_SUCCESS(*retval) );
	if ( !AUI_SUCCESS(*retval) ) return;

	*retval = aui_SoundBase::InitCommonLdl( ldlBlock );
	Assert( AUI_SUCCESS(*retval) );
	if ( !AUI_SUCCESS(*retval) ) return;

	*retval = aui_HyperTextBase::InitCommonLdl(ldlBlock);
	Assert( AUI_SUCCESS(*retval) );
	if ( !AUI_SUCCESS(*retval) ) return;

	*retval = aui_HyperTextBox::InitCommonLdl(ldlBlock);
	Assert( AUI_SUCCESS(*retval) );
	if ( !AUI_SUCCESS(*retval) ) return;

	*retval = InitCommonLdl( ldlBlock );
	Assert( AUI_SUCCESS(*retval) );
	if ( !AUI_SUCCESS(*retval) ) return;

	*retval = CreateRanger( ldlBlock );
	Assert( AUI_SUCCESS(*retval) );
}

ctp2_HyperTextBox::ctp2_HyperTextBox(
	AUI_ERRCODE *retval,
	uint32 id,
	sint32 x,
	sint32 y,
	sint32 width,
	sint32 height,
	const MBCHAR *pattern,
	ControlActionCallback *ActionFunc,
	Cookie cookie )
	:
	aui_ImageBase( (sint32)0 ),
	aui_TextBase( NULL ),
	aui_HyperTextBox(retval, id, x,y, width, height, ActionFunc, cookie),
	PatternBase(pattern)
{
	Assert( AUI_SUCCESS(*retval) );
	if ( !AUI_SUCCESS(*retval) ) return;

	*retval = InitCommon();
	Assert( AUI_SUCCESS(*retval) );
	if ( !AUI_SUCCESS(*retval) ) return;

	*retval = CreateRanger( NULL );
	Assert( AUI_SUCCESS(*retval) );
}

AUI_ERRCODE ctp2_HyperTextBox::InitCommonLdl( const MBCHAR *ldlBlock )
{
	ldl_datablock * block = aui_Ldl::FindDataBlock(ldlBlock);
	Assert( block != NULL );
	if ( !block ) return AUI_ERRCODE_LDLFINDDATABLOCKFAILED;

	AUI_ERRCODE errcode = InitCommon();
	Assert( AUI_SUCCESS(errcode) );
	if ( !AUI_SUCCESS(errcode) ) return errcode;

	if(block->GetAttribute(k_AUI_LDL_BEVELWIDTH)) {
		m_bevelWidth = block->GetInt(k_AUI_LDL_BEVELWIDTH);
	} else {
		m_bevelWidth = k_CTP2_HYPERTEXTBOX_BEVELWIDTH;
	}

	return AUI_ERRCODE_OK;
}

AUI_ERRCODE ctp2_HyperTextBox::InitCommon( void )
{
	m_hyperLinkList = new tech_WLList<ctp2_HyperLink *>;
	Assert( m_hyperLinkList != NULL );
	if ( !m_hyperLinkList ) return AUI_ERRCODE_MEMALLOCFAILED;

	m_hyperColor = RGB(50,50,50);

	return AUI_ERRCODE_OK;
}

ctp2_HyperTextBox::~ctp2_HyperTextBox()
{
	if (m_hyperLinkList)
	{
		RemoveHyperLinks();
		delete m_hyperLinkList;
	}
}

AUI_ERRCODE ctp2_HyperTextBox::CreateRanger( const MBCHAR *ldlBlock )
{
	AUI_ERRCODE errcode = AUI_ERRCODE_OK;

	static MBCHAR block[ k_AUI_LDL_MAXBLOCK + 1 ];

	if ( ldlBlock )
	{
		sprintf( block, "%s.%s", ldlBlock, k_AUI_HYPERTEXTBOX_LDL_RANGERY );

		if (aui_Ldl::FindDataBlock( block ) )
			m_ranger = new c3_Ranger(
				&errcode,
				aui_UniqueId(),
				block,
				HyperTextBoxRangerActionCallback,
				this );
	}

	const MBCHAR * pattern = (m_pattern) ? m_pattern->GetFilename() : NULL;

	if ( !m_ranger )
		m_ranger = new c3_Ranger(
			&errcode,
			aui_UniqueId(),
			m_width,
			k_CONTROL_DEFAULT_SIZE,
			m_height - 2 * k_CONTROL_DEFAULT_SIZE,
			k_CONTROL_DEFAULT_SIZE,
			AUI_RANGER_TYPE_SCROLLER,
			AUI_RANGER_ORIENTATION_VERTICAL,
			pattern,
			HyperTextBoxRangerActionCallback,
			this );

	Assert( AUI_NEWOK(m_ranger,errcode) );
	if ( !AUI_NEWOK(m_ranger,errcode) ) return AUI_ERRCODE_MEMALLOCFAILED;

	AddChild( m_ranger );

	SetRangerSize(m_ranger->Width());
	return RepositionRanger();
}

AUI_ERRCODE ctp2_HyperTextBox::AddHyperStatics( const MBCHAR *hyperText )
{
	if (!hyperText)
	{
		RemoveHyperStatics();
		RemoveHyperLinks();
		m_curStaticPos.x = 0;
		m_curStaticPos.y = 0;
		m_virtualHeight = 0;
		hyperText = GetHyperText();
	}

	size_t len = strlen( hyperText );
	if ( !len ) return AUI_ERRCODE_OK;

	const MBCHAR *ptr = hyperText;
	const MBCHAR *stop = ptr + len;

	sint32      hyperLinkDB     = 0;
	sint32      hyperLinkIndex  = CTPRecord::INDEX_INVALID;
	bool        isHyperLink     = false;
	COLORREF    oldColor        = 0;
	sint32      oldUnderline    = 0;

	while ( ptr != stop )
	{
		if ( *ptr == '<' )
		{
			const MBCHAR *endTag = strchr(++ptr, '>');
			if (!endTag) return AUI_ERRCODE_INVALIDPARAM;
			if (ApplyStyle(ptr, endTag))
			{
				ptr = endTag + 1;
				continue;
			}

			switch (*ptr)
			{
			case 'l':
			case 'L':
				if (!GreatLibrary::ReadLink(ptr, endTag, hyperLinkDB, hyperLinkIndex))
					return AUI_ERRCODE_INVALIDPARAM;

				oldUnderline = m_hyperUnderline;
				oldColor = m_hyperColor;
				m_hyperColorOld = m_hyperColor;
				m_hyperUnderline = 1;
				m_hyperColor = RGB(0,0,100);
				isHyperLink = true;
				break;

			case 'e':
				if (isHyperLink)
				{
					// <L> or <l> directly followed by <e>.
					// Perform database text lookup.
					const MBCHAR *name = GreatLibrary::GetObjectName(hyperLinkDB, hyperLinkIndex);
					if (name)
					{
						FormatText(name, name + strlen(name), hyperLinkDB, hyperLinkIndex, true);
					}

					m_hyperUnderline	= oldUnderline;
					isHyperLink			= false;
				}
				m_hyperColor = m_hyperColorOld;
				break;

			default:

				Assert( FALSE );
				return AUI_ERRCODE_INVALIDPARAM;
			}

			ptr = endTag + 1;
		}
		else
		{

			MBCHAR const *  nextLine	= std::find(ptr, stop, '\n');
			MBCHAR const *	nextStop	= std::find(ptr, nextLine, '<');

			if ((nextStop != stop) && (*nextStop == '\n'))
			{
				// Include the end of line marker in the string
				++nextStop;
			}

			FormatText(ptr, nextStop, hyperLinkDB, hyperLinkIndex, isHyperLink);
			ptr	= nextStop;

			if (isHyperLink)
			{
				isHyperLink         = false;
				m_hyperUnderline    = oldUnderline;
				m_hyperColor        = oldColor;
			}
		}
	}

	return AUI_ERRCODE_OK;
}




void ctp2_HyperTextBox::RemoveHyperLinks( void )
{
	for (size_t i = m_hyperLinkList->L(); i; --i)
	{
		delete m_hyperLinkList->RemoveTail();
	}
	m_selectedHyperLink = NULL;
}

AUI_ERRCODE ctp2_HyperTextBox::DrawThis(
	aui_Surface *surface,
	sint32 x,
	sint32 y )
{
	if ( IsHidden() ) return AUI_ERRCODE_OK;

	if ( !surface ) surface = m_window->TheSurface();

	RECT rect = { 0, 0, m_width, m_height };
	OffsetRect( &rect, m_x + x, m_y + y );
	ToWindow( &rect );

	rect.left -= k_CTP2_HYPERTEXTBOX_INSETWIDTH;
	rect.top -= k_CTP2_HYPERTEXTBOX_INSETWIDTH;
	rect.bottom += k_CTP2_HYPERTEXTBOX_INSETWIDTH;

	if ( m_pattern ) {
		if ( m_srcWidthPix || m_srcHeightPix ) {
			RECT srcRect = { m_srcX, m_srcY, m_srcX + m_srcWidthPix, m_srcY + m_srcHeightPix };
			m_pattern->Draw( surface, &rect, &srcRect );
		}
		else {
			m_pattern->Draw( surface, &rect );
		}
		if(m_bevelWidth > 0) {
			primitives_BevelRect16( surface, &rect, m_bevelWidth, 1, 16, 16);
		}

	}

	DrawThisStateImage(
		0,
		surface,
		&rect );

	rect.left += k_CTP2_HYPERTEXTBOX_INSETWIDTH;
	rect.top += k_CTP2_HYPERTEXTBOX_INSETWIDTH;
	rect.bottom -= k_CTP2_HYPERTEXTBOX_INSETWIDTH;

	DrawThisHyperText(
		surface,
		&rect,
		0,
		-m_ranger->GetValueY() );

	rect.left -= k_CTP2_HYPERTEXTBOX_INSETWIDTH;
	rect.top -= k_CTP2_HYPERTEXTBOX_INSETWIDTH;
	rect.bottom += k_CTP2_HYPERTEXTBOX_INSETWIDTH;

	if ( surface == m_window->TheSurface() )
		m_window->AddDirtyRect( &rect );

	return AUI_ERRCODE_OK;
}

void ctp2_HyperTextBox::MouseLDropInside( aui_MouseEvent *mouseData )
{
	if (IsDisabled()) return;

	if ( !GetWhichSeesMouse() || GetWhichSeesMouse() == this )
	{
		SetWhichSeesMouse( this );

		if ( GetMouseOwnership() == this )
		{
			ReleaseMouseOwnership();

			PlaySound( AUI_SOUNDBASE_SOUND_EXECUTE );

			m_mouseCode = AUI_ERRCODE_HANDLEDEXCLUSIVE;

			GetAttributes().Reset(ControlAttribute::Active);

			POINT pos;
			pos.x = mouseData->position.x - m_x;
			pos.y = mouseData->position.y - m_y;

			pos.y += m_ranger->GetValueY();

			m_selectedHyperLink = NULL;

			ListPos lp = m_hyperLinkList->GetHeadPosition();
			for (uint32 i = 0; i < m_hyperLinkList->L(); i++)
			{
				ctp2_HyperLink *hl = m_hyperLinkList->GetNext( lp );
				RECT rect;
				rect.left = hl->m_static->X();
				rect.top = hl->m_static->Y();
				rect.right = rect.left + hl->m_static->Width();
				rect.bottom = rect.top + hl->m_static->Height();

				if ( PtInRect(&rect, pos) ) {
					hl->m_frame = TRUE;
					m_selectedHyperLink = hl;
				}
				else {
					hl->m_frame = FALSE;
					hl->m_static->SetTextColor( hl->m_oldColor );
				}
			}

			if ( m_selectedHyperLink ) {

				m_draw |= m_drawMask & k_AUI_REGION_DRAWFLAG_MOUSELDROPINSIDE;

				if ( !HandleGameSpecificLeftClick( this ) )
				if ( m_ActionFunc )
					m_ActionFunc( this, CTP2_HYPERLINK_ACTION_EXECUTE, 0, m_cookie );
				else if ( m_action )
					m_action->Execute( this, CTP2_HYPERLINK_ACTION_EXECUTE, 0 );
				else {

					open_GreatLibrary();
					if(g_greatLibrary) {
						g_greatLibrary->SetLibrary(m_selectedHyperLink->m_index, (DATABASE)m_selectedHyperLink->m_db);
					}
				}
			}
			else {
				m_draw |= m_drawMask & k_AUI_REGION_DRAWFLAG_UPDATE;
			}
		}
		else
		{
			PlaySound( AUI_SOUNDBASE_SOUND_ACTIVATE );

			if ( m_mouseCode == AUI_ERRCODE_UNHANDLED )
				m_mouseCode = AUI_ERRCODE_HANDLED;

			GetAttributes().Set(ControlAttribute::Active);
			m_draw |= m_drawMask & k_AUI_REGION_DRAWFLAG_MOUSELDROPINSIDE;
		}
	}
	else
		MouseLDropOutside( mouseData );
}

void ctp2_HyperTextBox::MouseLDropOutside( aui_MouseEvent *mouseData )
{
	if (IsDisabled()) return;

	m_selectedHyperLink = NULL;

	ListPos lp = m_hyperLinkList->GetHeadPosition();
	for ( uint32 i = 0;i < m_hyperLinkList->L();i++ ) {
		ctp2_HyperLink *hl = m_hyperLinkList->GetNext( lp );

		hl->m_frame = FALSE;
		hl->m_static->SetTextColor( hl->m_oldColor );
	}

	m_draw |= m_drawMask & k_AUI_REGION_DRAWFLAG_MOUSELDROPOUTSIDE;
}

void ctp2_HyperTextBox::MouseLGrabInside( aui_MouseEvent *mouseData )
{
	if (IsDisabled()) return;

	if ( !GetWhichSeesMouse() || GetWhichSeesMouse() == this )
	{
		SetWhichSeesMouse( this );

		PlaySound( AUI_SOUNDBASE_SOUND_ENGAGE );

		HideTipWindow();

		SetMouseOwnership();
		SetKeyboardFocus();

		m_mouseCode = AUI_ERRCODE_HANDLEDEXCLUSIVE;

		GetAttributes().Set(ControlAttribute::Down | ControlAttribute::Active);
		m_draw |= m_drawMask & k_AUI_REGION_DRAWFLAG_MOUSELGRABINSIDE;

		POINT pos;
		pos.x = mouseData->position.x - m_x;
		pos.y = mouseData->position.y - m_y;

		pos.y += m_ranger->GetValueY();

		m_selectedHyperLink = NULL;

		ListPos lp = m_hyperLinkList->GetHeadPosition();
		for ( uint32 i = 0;i < m_hyperLinkList->L();i++ ) {
			ctp2_HyperLink *hl = m_hyperLinkList->GetNext( lp );
			RECT rect;
			rect.left = hl->m_static->X();
			rect.top = hl->m_static->Y();
			rect.right = rect.left + hl->m_static->Width();
			rect.bottom = rect.top + hl->m_static->Height();

			if ( PtInRect(&rect, pos) ) {
				hl->m_frame = TRUE;
				hl->m_static->SetTextColor( hl->m_selectColor );
				m_selectedHyperLink = hl;
			}
			else {
				hl->m_frame = FALSE;
				hl->m_static->SetTextColor( hl->m_oldColor );
			}
		}
	}
	else
		MouseLGrabOutside( mouseData );
}
