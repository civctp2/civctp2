#include "c3.h"
#include "aui_hypertextbox.h"
#include "Graphemes.h"

#include "aui_ui.h"
#include "aui_window.h"
#include "aui_uniqueid.h"
#include "aui_ranger.h"
#include "aui_ldl.h"
#include "aui_static.h"
#include "aui_image.h"
#include "aui_surface.h"
#include "CivPaths.h"

#include "ldl_data.hpp"
#include "ldl_file.hpp"

aui_HyperTextBox::aui_HyperTextBox(
	AUI_ERRCODE *retval,
	uint32 id,
	const MBCHAR *ldlBlock,
	ControlActionCallback *ActionFunc,
	Cookie cookie )
	:
	aui_ImageBase( ldlBlock ),
	aui_TextBase( ldlBlock, (const MBCHAR *)NULL ),
	aui_Control( retval, id, ldlBlock, ActionFunc, cookie ),
	aui_HyperTextBase( retval, ldlBlock )
{
	Assert( AUI_SUCCESS(*retval) );
	if ( !AUI_SUCCESS(*retval) ) return;

	*retval = InitCommonLdl( ldlBlock );
	Assert( AUI_SUCCESS(*retval) );
	if ( !AUI_SUCCESS(*retval) ) return;

	*retval = CreateRanger( ldlBlock );
	Assert( AUI_SUCCESS(*retval) );
	if ( !AUI_SUCCESS(*retval) ) return;
}

aui_HyperTextBox::aui_HyperTextBox(
	AUI_ERRCODE *retval,
	uint32 id,
	sint32 x,
	sint32 y,
	sint32 width,
	sint32 height,
	ControlActionCallback *ActionFunc,
	Cookie cookie )
	:
	aui_ImageBase( (sint32)0 ),
	aui_TextBase( NULL ),
	aui_Control( retval, id, x, y, width, height, ActionFunc, cookie ),
	aui_HyperTextBase( retval, NULL, 0 )
{
	Assert( AUI_SUCCESS(*retval) );
	if ( !AUI_SUCCESS(*retval) ) return;

	*retval = InitCommon();
	Assert( AUI_SUCCESS(*retval) );
	if ( !AUI_SUCCESS(*retval) ) return;

	*retval = CreateRanger( NULL );
	Assert( AUI_SUCCESS(*retval) );
	if ( !AUI_SUCCESS(*retval) ) return;
}

AUI_ERRCODE aui_HyperTextBox::InitCommonLdl( const MBCHAR *ldlBlock )
{
	ldl_datablock * block = aui_Ldl::FindDataBlock(ldlBlock);
	Assert( block != NULL );
	if ( !block ) return AUI_ERRCODE_LDLFINDDATABLOCKFAILED;

	AUI_ERRCODE errcode = InitCommon();
	Assert( AUI_SUCCESS(errcode) );
	if ( !AUI_SUCCESS(errcode) ) return errcode;

	m_alwaysRanger = block->GetBool( k_AUI_HYPERTEXTBOX_LDL_ALWAYSRANGER );

	return AUI_ERRCODE_OK;
}

AUI_ERRCODE aui_HyperTextBox::InitCommon( void )
{
	// Hover does not change how the text is drawn.
	SetDrawMask( GetDrawMask() & ~(k_AUI_REGION_DRAWFLAG_MOUSEMOVEOVER |
		k_AUI_REGION_DRAWFLAG_MOUSEMOVEAWAY) );

	m_ranger = NULL;
	m_rangerSize = k_CONTROL_DEFAULT_SIZE;
	m_alwaysRanger = FALSE;

	m_virtualHeight = 0;
	m_curStaticPos.x = m_curStaticPos.y = 0;


	memset( m_hyperTtffile, 0, sizeof( m_hyperTtffile ) );
	strncpy( m_hyperTtffile, m_textttffile, MAX_PATH );
	m_hyperPointSize = m_textpointsize;
	m_hyperBold = m_textbold;
	m_hyperItalic = m_textitalic;
	m_hyperColor = m_textcolor;
	m_hyperUnderline = m_textunderline;
	m_hyperShadow = m_textshadow;
	m_hyperShadowColor = m_textshadowcolor;

	m_hyperFlags = k_AUI_BITMAPFONT_DRAWFLAG_JUSTLEFT;

	return AUI_ERRCODE_OK;
}

AUI_ERRCODE aui_HyperTextBox::CreateRanger( const MBCHAR *ldlBlock )
{
	AUI_ERRCODE errcode = AUI_ERRCODE_OK;

	static MBCHAR block[ k_AUI_LDL_MAXBLOCK + 1 ];

	if ( ldlBlock )
	{
		sprintf( block, "%s.%s", ldlBlock, k_AUI_HYPERTEXTBOX_LDL_RANGERY );

		if (aui_Ldl::GetLdl()->FindDataBlock(block))
			m_ranger = new aui_Ranger(
				&errcode,
				aui_UniqueId(),
				block,
				HyperTextBoxRangerActionCallback,
				this );
	}

	if ( !m_ranger )
		m_ranger = new aui_Ranger(
			&errcode,
			aui_UniqueId(),
			m_width,
			k_CONTROL_DEFAULT_SIZE,
			m_height - 2 * k_CONTROL_DEFAULT_SIZE,
			k_CONTROL_DEFAULT_SIZE,
			AUI_RANGER_TYPE_SCROLLER,
			AUI_RANGER_ORIENTATION_VERTICAL,
			HyperTextBoxRangerActionCallback,
			this );

	Assert( AUI_NEWOK(m_ranger,errcode) );
	if ( !AUI_NEWOK(m_ranger,errcode) ) return AUI_ERRCODE_MEMALLOCFAILED;

	AddChild( m_ranger );

	return RepositionRanger();
}

aui_HyperTextBox::~aui_HyperTextBox()
{
	delete m_ranger;
}

AUI_ERRCODE aui_HyperTextBox::SetHyperText( const MBCHAR *hyperText )
{
	AUI_ERRCODE errcode = aui_HyperTextBase::SetHyperText( hyperText );
	Assert( AUI_SUCCESS(errcode) );
	if ( !AUI_SUCCESS(errcode) ) return errcode;

	return RepositionRanger();
}

AUI_ERRCODE aui_HyperTextBox::AppendHyperText( const MBCHAR *hyperText )
{
	AUI_ERRCODE errcode = aui_HyperTextBase::AppendHyperText( hyperText );
	Assert( AUI_SUCCESS(errcode) );
	if ( !AUI_SUCCESS(errcode) ) return errcode;

	return RepositionRanger();
}

// Message text, chat and library links all lay out styled spans. Wrap at
// words where possible. If one word is wider than a full line, split it
// into complete graphemes and let the caller create the following span.
const MBCHAR *aui_HyperTextBox::PlaceHyperStatic(aui_Static *item,
	const MBCHAR *begin, const MBCHAR *end, sint32 width)
{
	Assert(begin < end);
	const MBCHAR *next = end;
	if (m_curStaticPos.x + item->Width() > width)
	{
		auto fit = [&](sint32 available, bool splitWord) {
			RECT bounds = {0, 0, available, 0};
			POINT pen = {0, 0};
			next = begin;
			item->GetTextFont()->GetLineInfo(&bounds, &pen, NULL, NULL, &next, end, splitWord);
			return pen.x <= available && next > begin;
		};

		if (m_curStaticPos.x && !fit(width - m_curStaticPos.x, false))
		{
			m_curStaticPos.x = 0;
			m_curStaticPos.y = m_virtualHeight;
		}

		if (!m_curStaticPos.x)
		{
			next = end;
			if (item->Width() > width) fit(width, true);
		}
		if (next < end)
		{
			// The displayed label may have normalized line endings.
			const char *label = item->GetText();
			const size_t bytes = Utf8::FitGraphemes(label, label + strlen(label),
			                                        next - begin, Utf8::Overflow::Wrap);
			if (!bytes || bytes > size_t(end - begin)) next = end;
			else next = begin + bytes;
			item->SetText(begin, static_cast<uint32>(next - begin));
			item->Resize(item->GetTextFont()->GetStringWidth(item->GetText()), item->Height());
		}
	}

	item->Move(m_curStaticPos.x, m_curStaticPos.y);
	m_curStaticPos.x += item->Width();
	const sint32 bottom = m_curStaticPos.y + item->Height();
	if (bottom > m_virtualHeight) m_virtualHeight = bottom;
	if (next < end || next[-1] == '\n' || m_curStaticPos.x > width)
	{
		m_curStaticPos.x = 0;
		m_curStaticPos.y = m_virtualHeight;
	}
	return next;
}

bool aui_HyperTextBox::ApplyStyle(const MBCHAR *tag, const MBCHAR *end)
{
	const MBCHAR *value = tag + 1;
	switch (*tag)
	{
	case 't':
	{
		if (value >= end || *value++ != ':') return false;
		const size_t length = end - value;
		if (length >= sizeof(m_hyperTtffile)) return false;
		if (length)
		{
			memcpy(m_hyperTtffile, value, length);
			m_hyperTtffile[length] = 0;
		}
		return true;
	}
	case 'p': return sscanf(value, ":%d>", &m_hyperPointSize) == 1;
	case 'b': return sscanf(value, ":%d>", &m_hyperBold) == 1;
	case 'i': return sscanf(value, ":%d>", &m_hyperItalic) == 1;
	case 'u': return sscanf(value, ":%d>", &m_hyperUnderline) == 1;
	case 's': return sscanf(value, ":%d>", &m_hyperShadow) == 1;
	case 'c':
	case 'h':
	{
		uint32 r, g, b;
		if (sscanf(value, ":%u,%u,%u>", &r, &g, &b) != 3) return false;
		if (*tag == 'h')
		{
			m_hyperShadowColor = RGB(r,g,b);
		}
		else
		{
			m_hyperColorOld = m_hyperColor;
			m_hyperColor = RGB(r,g,b);
		}
		return true;
	}
	default: return false;
	}
}

AUI_ERRCODE aui_HyperTextBox::AddHyperStatics( const MBCHAR *hyperText )
{
	if ( !hyperText )
	{
		RemoveHyperStatics();
		m_virtualHeight = 0;
		m_curStaticPos.x = m_curStaticPos.y = 0;
		hyperText = GetHyperText();
	}

	size_t len = strlen( hyperText );
	if ( !len ) return AUI_ERRCODE_OK;

	const MBCHAR *ptr = hyperText;
	const MBCHAR *stop = ptr + len;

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
			case 'e':
				m_hyperColor = m_hyperColorOld;
				break;

			case 'g':
			{
				MBCHAR imgName[MAX_PATH + 1];
				imgName[0] = '\0';
				if ( ptr[1] == ':' )
				{
					const MBCHAR *nameStart = ptr + 2;
					size_t nameLen = (size_t)(endTag - nameStart);
					if ( nameLen > 0 && nameLen <= MAX_PATH )
					{
						memcpy( imgName, nameStart, nameLen );
						imgName[nameLen] = '\0';
					}
				}
				if ( imgName[0] )
				{
					AUI_ERRCODE imgErr = AUI_ERRCODE_OK;
					aui_Static *hs = new aui_Static(
						&imgErr,
						0,
						0, 0, 0, 0,
						NULL,
						0 );
					if ( hs && AUI_SUCCESS(imgErr) )
					{
						MBCHAR fullPath[MAX_PATH + 1];
						if ( g_civPaths && g_civPaths->FindFile( C3DIR_PICTURES, imgName, fullPath ) )
						{
							hs->SetImage( fullPath, 0, AUI_IMAGEBASE_SUBSTATE_STATE );
						}
						else
						{
							hs->SetImage( imgName, 0, AUI_IMAGEBASE_SUBSTATE_STATE );
						}
						aui_Image *im = hs->GetImage( 0, AUI_IMAGEBASE_SUBSTATE_STATE );
						if ( im && im->TheSurface() )
						{
							hs->SetBlindness( TRUE );
							sint32 iw = im->TheSurface()->Width();
							sint32 ih = im->TheSurface()->Height();
							if ( m_width > 0 && iw > m_width ) iw = m_width;
							hs->Resize( iw, ih );
							if ( m_curStaticPos.x > 0 )
							{
								m_virtualHeight += 4;
							}
							hs->Move( m_curStaticPos.x = 0, m_curStaticPos.y = m_virtualHeight );
							m_virtualHeight += hs->Height() + 4;
							m_curStaticPos.y = m_virtualHeight;
							m_hyperStaticList->AddTail( hs );
							if ( m_hyperStaticList->L() > k_AUI_HYPERTEXTBOX_LDL_MAXSTATICS )
							{
								delete m_hyperStaticList->RemoveHead();
							}
						}
						else
						{
							delete hs;
						}
					}
					else if ( hs )
					{
						delete hs;
					}
				}
			}
			break;

			default:

				Assert( FALSE );
				return AUI_ERRCODE_INVALIDPARAM;
			}

			ptr = endTag + 1;
		}
		else
		{
			const MBCHAR *nextCmd = strchr( ptr, '<' );
			len = nextCmd ? nextCmd - ptr : strlen( ptr );

			const MBCHAR *nextLine = strchr( ptr, '\n' );
			if ( nextLine && ( !nextCmd || nextLine < nextCmd ) )
				len = nextLine - ptr + 1;

			const MBCHAR *subStop = ptr + len;
			while ( ptr != subStop )
			{
				aui_Static *hs = CreateHyperStatic(ptr, static_cast<uint32>(subStop - ptr));
				Assert( hs != NULL );
				if ( !hs ) return AUI_ERRCODE_MEMALLOCFAILED;

				m_hyperStaticList->AddTail( hs );

				ptr = PlaceHyperStatic(hs, ptr, subStop, m_width);

				if (m_hyperStaticList->L() > k_AUI_HYPERTEXTBOX_LDL_MAXSTATICS)
				{
					delete m_hyperStaticList->RemoveHead();

					sint32 topY = m_hyperStaticList->GetHead()->Y();
					ListPos pos = m_hyperStaticList->GetHeadPosition();
					for ( size_t i = m_hyperStaticList->L(); i; i-- )
						m_hyperStaticList->GetNext( pos )->Offset( 0, -topY );
				}
			}
		}
	}

	return AUI_ERRCODE_OK;
}

AUI_ERRCODE aui_HyperTextBox::Resize( sint32 width, sint32 height )
{
	aui_Control::Resize( width, height );

	AddHyperStatics( NULL );
	RepositionRanger();

	return AUI_ERRCODE_OK;
}

AUI_ERRCODE aui_HyperTextBox::Show( void )
{
	aui_Control::Show();

	RepositionRanger();

	return AUI_ERRCODE_OK;
}

AUI_ERRCODE aui_HyperTextBox::RepositionRanger( void )
{
	sint32 rangerButtonSize = m_ranger->GetButtonSize();
	sint32 rangerDimension = m_height - 2 * rangerButtonSize;
	if ( rangerDimension < 0 ) rangerDimension = 0;

	m_ranger->Resize( m_rangerSize, rangerDimension );

	m_ranger->Move( m_width, rangerButtonSize );

	sint32 newMax = m_virtualHeight - m_height;
	if ( newMax < 0 ) newMax = 0;

	m_ranger->SetMaximum( m_ranger->GetMaximumX(), newMax );
	m_ranger->SetPage( m_ranger->GetPageX(), m_height );
	m_ranger->SetIncrement( m_ranger->GetIncrementX(), rangerButtonSize );

	if ( !IsHidden() && ( m_alwaysRanger || newMax ) )
	{
		if ( m_ranger->IsHidden() )
			m_ranger->Show();
	}
	else
	{
		if ( !m_ranger->IsHidden() )
		{
			m_ranger->Hide();
			if ( m_parent ) m_parent->ShouldDraw();
		}
	}

	return AUI_ERRCODE_OK;
}

AUI_ERRCODE aui_HyperTextBox::DrawThis(
	aui_Surface *surface,
	sint32 x,
	sint32 y )
{
	if ( IsHidden() ) return AUI_ERRCODE_OK;

	if ( !surface ) surface = m_window->TheSurface();

	RECT rect = { 0, 0, m_width, m_height };
	OffsetRect( &rect, m_x + x, m_y + y );
	ToWindow( &rect );

	DrawThisStateImage(
		0,
		surface,
		&rect );

	DrawThisHyperText(
		surface,
		&rect,
		0,
		-m_ranger->GetValueY() );

	if ( surface == m_window->TheSurface() )
		m_window->AddDirtyRect( &rect );

	return AUI_ERRCODE_OK;
}

AUI_ERRCODE aui_HyperTextBox::RangerMoved( void )
{
	m_draw |= m_drawMask & k_AUI_REGION_DRAWFLAG_UPDATE;

	return AUI_ERRCODE_OK;
}

void HyperTextBoxRangerActionCallback(
	aui_Control *control,
	uint32 action,
	uint32 data,
	Cookie cookie )
{
	if ( action == (uint32)AUI_RANGER_ACTION_VALUECHANGE )
	{
		aui_HyperTextBox *hypertextbox = (aui_HyperTextBox *)cookie.m_voidPtr;

		hypertextbox->RangerMoved();
	}
}
