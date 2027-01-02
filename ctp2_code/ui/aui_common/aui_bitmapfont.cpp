//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Activision User Interface bitmap font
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
// _JAPANESE
// - Add provisions for handling SJIS characters.
//
// _MBCS
// _UNICODE
//
// _DEBUG
// - Generate debug version when set.
//
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
//  fixed for japanese by t.s. 2003.12
//
//  fix
//      AUI_ERRCODE aui_BitmapFont::RenderLine
//      aui_BitmapFont::GlyphInfo *aui_BitmapFont::GetGlyphInfo( MBCHAR c )
//      AUI_ERRCODE aui_BitmapFont::DrawString
//      BOOL aui_BitmapFont::TruncateString( MBCHAR *name, sint32 width )
//
//  add
//      aui_BitmapFont::GlyphInfo *aui_BitmapFont::GetGlyphInfo2( MBCHAR *c )
//
// - Initialized local variables. (Sep 9th 2005 Martin Gühmann)
// - Standardized code (May 21th 2006 Martin Gühmann)
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "Utf8.h"
#include "Graphemes.h"
#include "HexFont.h"
#include "aui_bitmapfont.h"
#include "CivPaths.h"

#include <algorithm>
#include "aui_blitter.h"
#include "aui_surface.h"
#include "aui_pixel.h"
#include "aui_rectangle.h"
#include "aui_ui.h"
#include <locale.h>


namespace
{
	sint32 RasterWidth(const TT_BBox &box)
	{
		// FreeType 1 writes four gray pixels at a time. Include fractional
		// edges of the 26.6 outline before rounding up to a whole block.
		const sint32 pixels = (box.xMax - box.xMin + 63) / 64;
		return (pixels + 3) & ~3;
	}

	// One optional face shared by all sizes. Keeping the original files
	// sufficient for startup also lets packagers omit the fallback.
	const HexFont::Glyph *Fallback(uint32 code)
	{
		static const HexFont font = []() {
			HexFont result;
			MBCHAR path[MAX_PATH + 1];
			if (g_civPaths && g_civPaths->FindFile(C3DIR_FONTS, "unifont.hex", path,
			                                    true, false, false, false))
			{
				FILE *file = fopen(path, "rb");
				if (file)
				{
					if (!result.Load(file))
						fprintf(stderr, "Ignoring malformed fallback font %s\\n", path);
					fclose(file);
				}
			}
			return result;
		}();
		return font.Find(code);
	}

    bool    SUPPORT_MBCS      = false;
    bool    SUPPORT_UNICODE   = false;
}

sint32      aui_BitmapFont::s_bitmapFontRefCount    = 0;
TT_Engine   aui_BitmapFont::s_ttEngine              = { NULL };

aui_BitmapFont::aui_BitmapFont(
	AUI_ERRCODE *retval,
	const MBCHAR *descriptor )
	:
	aui_Base()
{
	*retval = InitCommon( descriptor );
	Assert( AUI_SUCCESS(*retval) );
}


void aui_BitmapFont::AttributesToDescriptor(
	MBCHAR out[ k_AUI_BITMAPFONT_MAXDESCLEN + 1 ],
	const MBCHAR * ttffile,
	sint32 pointSize,
	sint32 bold,
	sint32 italic )
{
	sprintf(
		out,
		"%s|%d|%d|%d",
		ttffile,
		pointSize,
		bold,
		italic );
}


void aui_BitmapFont::DescriptorToAttributes(
	const MBCHAR * in,
	MBCHAR ttffile[ MAX_PATH + 1 ],
	sint32 *pointSize,
	sint32 *bold,
	sint32 *italic )
{
	sscanf(
		in,
		"%[^\t\n|]|%d|%d|%d",
		ttffile,
		pointSize,
		bold,
		italic );
}

AUI_ERRCODE aui_BitmapFont::InitCommon( const MBCHAR *descriptor )
{
	AUI_ERRCODE errcode = SetFilename( descriptor );
	Assert( AUI_SUCCESS(errcode) );
	if ( !AUI_SUCCESS(errcode) ) return errcode;

	memset( m_ttffile, '\0', sizeof( m_ttffile ) );
	m_pointSize = 0;
	m_bold = 0;
	m_italic = 0;
	m_scaledFont = NULL;
	m_scaledFontScale = 0;
	m_inPixels = false;
	m_isScaledTwin = false;

	DescriptorToAttributes(
		m_descriptor,
		m_ttffile,
		&m_pointSize,
		&m_bold,
		&m_italic );

#if defined(_MBCS)
    Assert(SUPPORT_MBCS);
#endif
#if defined(_UNICODE)
    Assert(SUPPORT_UNICODE);
#endif

	m_glyphs.clear();

	m_curOffset = 0;
	m_maxHeight = 0;
	m_baseLine = 0;
	m_lineSkip = 0;
	m_tabSkip = -1;

	m_ttFace.z = NULL;
	m_ttInstance.z = NULL;
	m_ttCharMap.z = NULL;

	memset( &m_ttFaceProperties, 0, sizeof( m_ttFaceProperties ) );
	memset( &m_ttInstanceMetrics, 0, sizeof( m_ttInstanceMetrics ) );

	m_surfaceList = new tech_WLList<aui_Surface *>;
	Assert( m_surfaceList != NULL );
	if ( !m_surfaceList ) return AUI_ERRCODE_MEMALLOCFAILED;

	if ( !s_bitmapFontRefCount++ )
	{
		sint32 error = TT_Init_FreeType(&s_ttEngine);
		Assert( error == 0 );
		if ( error ) return AUI_ERRCODE_HACK;

		static uint8 palette[ 5 ]=
		{
			0,
			86,
			128,
			170,
			255
		};

		error = TT_Set_Raster_Gray_Palette(s_ttEngine, palette );
		Assert( error == 0 );
		if ( error ) return AUI_ERRCODE_HACK;

#ifdef WIN32
		static MBCHAR fontdir[ MAX_PATH + 1 ];
		sint32 last = GetWindowsDirectory( fontdir, MAX_PATH ) - 1;
		if (last > 1)
		{
			if ( fontdir[ last ] == FILE_SEPC )
				fontdir[ last ] = '\0';

			strcat( fontdir, FILE_SEP "fonts" );

			g_ui->GetBitmapFontResource()->AddSearchPath( fontdir );
		}
#endif // WIN32
	}
	return AUI_ERRCODE_OK;
}


aui_BitmapFont::~aui_BitmapFont()
{
	Unload();

	delete m_surfaceList;

	if ( !--s_bitmapFontRefCount )
	{
		if (s_ttEngine.z)
		{
			TT_Done_FreeType(s_ttEngine);
			s_ttEngine.z = NULL;
		}
	}
}


aui_BitmapFont *aui_BitmapFont::ScaledFont( sint32 scale )
{
	if ( m_scaledFont && m_scaledFontScale == scale ) return m_scaledFont;

	MBCHAR descriptor[ k_AUI_BITMAPFONT_MAXDESCLEN + 1 ];
	AttributesToDescriptor( descriptor, m_ttffile, m_pointSize * scale, m_bold, m_italic );
	// an entry of its own in the font cache (the parser ignores the rest)
	strcat( descriptor, "|scaled" );

	// kept by the font cache of the UI until the end
	aui_BitmapFont *font = g_ui->LoadBitmapFont( descriptor );
	if ( font )
	{
		font->m_isScaledTwin = true;
		m_scaledFont      = font;
		m_scaledFontScale = scale;
	}
	return font;
}

AUI_ERRCODE aui_BitmapFont::SetFilename( const MBCHAR * descriptor )
{
	memset( m_descriptor, '\0', sizeof( m_descriptor ) );

	if ( !descriptor ) return AUI_ERRCODE_INVALIDPARAM;

	strncpy( m_descriptor, descriptor, MAX_PATH );

	return AUI_ERRCODE_OK;
}


AUI_ERRCODE aui_BitmapFont::Load( void )
{

	Unload();

	static MBCHAR fullPath[ MAX_PATH + 1 ];
	if ( g_ui->GetBitmapFontResource()->FindFile( fullPath, m_ttffile ) )
		strncpy( m_ttffile, fullPath, MAX_PATH );
	else if (g_civPaths->FindFile(C3DIR_FONTS, m_ttffile, fullPath, TRUE)) // try C3DIR_FONTS if GetBitmapFontResource fails (e.g. is not yet available)
		strncpy( m_ttffile, fullPath, MAX_PATH );

#ifdef __linux__
	sint32 error = TT_Open_Face(s_ttEngine, CI_FixName(m_ttffile), &m_ttFace);
#else
	sint32 error = TT_Open_Face(s_ttEngine, m_ttffile, &m_ttFace);
#endif
	Assert( error == 0 );
	if ( error ) { fprintf(stderr, "Font %s (%s) failled\n", m_ttffile, fullPath); return AUI_ERRCODE_HACK;}

	error = TT_Get_Face_Properties( m_ttFace, &m_ttFaceProperties );
	Assert( error == 0 );
	if ( error ) return AUI_ERRCODE_HACK;

	error = TT_New_Instance( m_ttFace, &m_ttInstance );
	Assert( error == 0 );
	if ( error ) return AUI_ERRCODE_HACK;

	uint16 dpi = 96;
	error = TT_Set_Instance_Resolutions( m_ttInstance, dpi, dpi );
	Assert( error == 0 );
	if ( error ) return AUI_ERRCODE_HACK;


	uint16 n = m_ttFaceProperties.num_CharMaps;
	Assert( n != 0 );
	if ( !n ) return AUI_ERRCODE_HACK;

	uint16 i;
	for (i = 0; i < n; i++ )
	{
		uint16 platform, encoding;
		TT_Get_CharMap_ID( m_ttFace, i, &platform, &encoding );
		if ( ( platform == 3 && encoding == 1 )
		||   ( platform == 0 && encoding == 0 ) )
		{
			error = TT_Get_CharMap( m_ttFace, i, &m_ttCharMap );
			Assert( error == 0 );
			if ( error )
				return AUI_ERRCODE_HACK;
			else
				break;
		}
	}

	Assert( i != n );
	if ( i == n ) return AUI_ERRCODE_HACK;

	SetPointSize( m_pointSize );

	return AUI_ERRCODE_OK;
}


AUI_ERRCODE aui_BitmapFont::Unload( void )
{
	for ( size_t i = m_surfaceList->L(); i; i-- )
		delete m_surfaceList->RemoveHead();

	m_glyphs.clear();

	if ( m_ttFace.z )
	{
		TT_Close_Face( m_ttFace );
		m_ttFace.z = NULL;
		m_ttInstance.z = NULL;
		m_ttCharMap.z = NULL;
	}

	return AUI_ERRCODE_OK;
}


AUI_ERRCODE aui_BitmapFont::SetTTFFile( const MBCHAR * ttffile )
{

	Assert( !IsLoaded() );
	if ( IsLoaded() ) return AUI_ERRCODE_HACK;

	memset( m_ttffile, '\0', sizeof( m_ttffile ) );

	if ( !ttffile ) return AUI_ERRCODE_INVALIDPARAM;

	strncpy( m_ttffile, ttffile, MAX_PATH );

	return AUI_ERRCODE_OK;
}


AUI_ERRCODE aui_BitmapFont::SetPointSize( sint32 pointSize )
{

// diabled because SetPointSize needed in linux debug version before m_surfaceList is populated	Assert( !HasCached() );
	if ( HasCached() ) return AUI_ERRCODE_HACK;

	sint32 error = TT_Set_Instance_CharSize( m_ttInstance, pointSize * 64 );
	Assert( error == 0 );
	if ( error ) return AUI_ERRCODE_HACK;

	m_pointSize = pointSize;

	error = TT_Get_Instance_Metrics( m_ttInstance, &m_ttInstanceMetrics );
	Assert( error == 0 );
	if ( error ) return AUI_ERRCODE_HACK;

	sint32 maxAscend = 0;
	sint32 maxDescend = 0;


	// Keep the original line metrics independent of the language and cache order.
	for ( uint16 i = 0; i < 256; i++ )
	{
		TT_Glyph ttGlyph;
		error = TT_New_Glyph( m_ttFace, &ttGlyph );
		Assert( error == 0 );
		if ( error ) return AUI_ERRCODE_MEMALLOCFAILED;

		// load glyph of code i to ttGlyph
		error = TT_Load_Glyph(
			m_ttInstance,
			ttGlyph,
			TT_Char_Index( m_ttCharMap, i ),
			TTLOAD_DEFAULT );
		Assert( error == 0 );
		if ( error ) return AUI_ERRCODE_HACK;

		static TT_Glyph_Metrics ttMetrics;
		// extracts the ttGlyph's metrics and copy them to the ttMetrics.
		error = TT_Get_Glyph_Metrics( ttGlyph, &ttMetrics );
		Assert( error == 0 );
		if ( error ) return AUI_ERRCODE_HACK;

		// maxAscend = max ttMetrics.bearingY
		sint32 units = ttMetrics.bearingY;
		if ( units > maxAscend ) maxAscend = units;

		// maxDescend = max ttMetrics.bbox.yMax
		//		- ttMetrics.bbox.yMin - ttMetrics.bearingY
		units = ttMetrics.bbox.yMax - ttMetrics.bbox.yMin - units;
		if ( units > maxDescend ) maxDescend = units;

		TT_Done_Glyph( ttGlyph );
	}

	SetBaseLine( maxAscend / 64 );
	SetMaxHeight( m_baseLine + maxDescend / 64 );
	SetLineSkip( m_maxHeight );

	return AUI_ERRCODE_OK;
}


sint32 aui_BitmapFont::SetBold( sint32 bold )
{

	Assert( !HasCached() );
	if ( HasCached() ) return AUI_ERRCODE_HACK;

	sint32 prevBold = m_bold;
	m_bold = bold;
	return prevBold;
}


sint32 aui_BitmapFont::SetItalic( sint32 italic )
{

	Assert( !HasCached() );
	if ( HasCached() ) return AUI_ERRCODE_HACK;

	sint32 prevItalic = m_italic;
	m_italic = italic;
	return prevItalic;
}


sint32 aui_BitmapFont::SetLineSkip( sint32 lineSkip )
{
	sint32 prevLineSkip = m_lineSkip;
	m_lineSkip = lineSkip;
	return prevLineSkip;
}


sint32 aui_BitmapFont::SetTabSkip( sint32 tabSkip )
{
	sint32 prevTabSkip = m_tabSkip;
	m_tabSkip = tabSkip;
	return prevTabSkip;
}


sint32 aui_BitmapFont::SetMaxHeight( sint32 maxHeight )
{

	Assert( !HasCached() );
	if ( HasCached() ) return AUI_ERRCODE_HACK;

	sint32 prevMaxHeight = m_maxHeight;
	m_maxHeight = maxHeight;
	return prevMaxHeight;
}


sint32 aui_BitmapFont::SetBaseLine( sint32 baseLine )
{

	Assert( !HasCached() );
	if ( HasCached() ) return AUI_ERRCODE_HACK;

	sint32 prevBaseLine = m_baseLine;
	m_baseLine = baseLine;
	return prevBaseLine;
}

aui_Surface *aui_BitmapFont::ReserveGlyph(RECT &box, sint32 width)
{
	// Line metrics come from the original 256 characters. Accents in other
	// scripts can rise above that ascent or extend below the descent.
	// Keep the usual rasterization origin when possible. Only the bitmap's
	// position in the cache can change, never its bearing on screen.
	const sint32 height = box.bottom - box.top;
	if (width < box.right - box.left || width >= k_AUI_BITMAPFONT_SURFACEWIDTH || height < 0) return NULL;
	if (!m_surfaceList->L() || m_curOffset + width >= k_AUI_BITMAPFONT_SURFACEWIDTH
		|| height > m_surfaceList->GetTail()->Height())
	{
		AUI_ERRCODE status = AUI_ERRCODE_OK;
		aui_Surface *cache = new aui_Surface(&status, k_AUI_BITMAPFONT_SURFACEWIDTH,
		                                     std::max(m_maxHeight, height), 8);
		if (!AUI_NEWOK(cache, status))
		{
			delete cache;
			return NULL;
		}
		m_surfaceList->AddTail(cache);
		m_curOffset = 0;
	}
	const sint32 top = std::max<sint32>(0, std::min<sint32>(box.top, m_maxHeight - height));
	OffsetRect(&box, m_curOffset - box.left, top - box.top);
	m_curOffset += width;
	return m_surfaceList->GetTail();
}

aui_BitmapFont::GlyphInfo *aui_BitmapFont::GetGlyphInfo(uint32 c)
{
	GlyphInfo *gi = &m_glyphs[c];
	if (!gi->surface)
	{
		AUI_ERRCODE errcode = AUI_ERRCODE_OK;

		if ( c == '\t' )
		{
			GlyphInfo *space = GetGlyphInfo( ' ' );
			Assert( space != NULL );
			if ( !space ) return NULL;

			*gi = *space;
			gi->c = '\t';

			if ( m_tabSkip < 0 ) m_tabSkip = ( gi->advance *= 4 );
			return gi;
		}

		gi->c = c;

		// FreeType 1 takes a 16-bit character code. Keep the whole scalar as
		// cache key, including for glyphs from supplementary planes.
		uint16 index = c <= 0xffff ? TT_Char_Index(m_ttCharMap, static_cast<uint16>(c)) : 0;
		if (!index && c >= 0xa0)
		{
			const HexFont::Glyph *glyph = Fallback(c);
			if (glyph && m_maxHeight > 0)
			{
				const sint32 height = m_maxHeight < 16 ? m_maxHeight : (m_maxHeight / 16) * 16;
				const sint32 width = (glyph->width * height + 15) / 16;
				const sint32 top = m_baseLine - (13 * height + 8) / 16;
				SetRect(&gi->bbox, 0, top, width, top + height);
				aui_Surface *page = ReserveGlyph(gi->bbox, width);
				if (!page) return NULL;
				void *pixels = NULL;
				if (!AUI_SUCCESS(page->Lock(&gi->bbox, &pixels, 0))) return NULL;
				glyph->Draw(static_cast<uint8 *>(pixels), page->Pitch(), width, height);
				if (!AUI_SUCCESS(page->Unlock(pixels))) return NULL;
				gi->surface = page;
				gi->advance = static_cast<sint16>(width);
				gi->bearingX = 0;
				gi->bearingY = static_cast<sint16>(gi->bbox.top - m_baseLine);
				return gi;
			}
			if (c > 0xffff) index = TT_Char_Index(m_ttCharMap, 0xfffd);
		}

		TT_Glyph ttGlyph;
		ttGlyph.z = NULL;
		sint32 error = TT_New_Glyph( m_ttFace, &ttGlyph );
		Assert( error == 0 );
		if ( error ) goto Error;


		error = TT_Load_Glyph(
			m_ttInstance,
			ttGlyph,
			index,
			TTLOAD_DEFAULT );
		Assert( error == 0 );
		if ( error ) goto Error;

		TT_Glyph_Metrics ttMetrics;
		error = TT_Get_Glyph_Metrics( ttGlyph, &ttMetrics );
		Assert( error == 0 );
		if ( error ) goto Error;

		SetRect(
			&gi->bbox,
			(sint32)floor( (double)ttMetrics.bbox.xMin / 64.0 + 0.5 ),
			m_baseLine - ttMetrics.bbox.yMax / 64,
			(sint32)floor( (double)ttMetrics.bbox.xMax / 64.0 + 0.5 ),
			m_baseLine - ttMetrics.bbox.yMin / 64 );

		gi->bearingX = (sint16)floor( (double)ttMetrics.bearingX / 64.0 + 0.5 );
		gi->bearingY = static_cast<sint16>(-ttMetrics.bearingY / 64);
		gi->advance = (sint16)floor( (double)ttMetrics.advance / 64.0 + 0.5 );

		gi->surface = ReserveGlyph(gi->bbox, RasterWidth(ttMetrics.bbox));
		if (!gi->surface) goto Error;

		TT_Raster_Map bitmap;
		memset( &bitmap, 0, sizeof( bitmap ) );
		// A page shared with a taller glyph must not change the rasterization
		// origin. FreeType expects vertical translations in whole pixels.
		bitmap.rows = std::max<sint32>(m_maxHeight, gi->bbox.bottom);
		bitmap.cols = gi->surface->Pitch();
		bitmap.width = gi->surface->Width() - gi->bbox.left;
		bitmap.flow = TT_Flow_Down;

		bitmap.size = bitmap.rows * bitmap.cols;

		RECT rect;
		SetRect(
			&rect,
			gi->bbox.left,
			0,
			gi->surface->Width(),
			bitmap.rows );

		//	rect of gi->surface is "rocked".
		//	bitmap.bitmap = ( top-left of rect in gi->surface.m_saveBuffer )
		errcode = gi->surface->Lock( &rect, &bitmap.bitmap, 0 );
		Assert( AUI_SUCCESS(errcode) );
		if ( AUI_SUCCESS(errcode) )
		{
			TT_Outline ttOutline;
			error = TT_Get_Glyph_Outline( ttGlyph, &ttOutline );
			Assert( error == 0 );
			if ( !error )
			{

				TT_Translate_Outline(
					&ttOutline,
					-ttMetrics.bbox.xMin,
					(bitmap.rows - gi->bbox.top + gi->bearingY) * 64 );

				// copy pixcel map of font to gi->surface.m_saveBuffer
				error = TT_Get_Outline_Pixmap(
					s_ttEngine,
					&ttOutline,
					&bitmap );
				Assert( error == 0 );
			}

			//	rect of gi->surface is "unrocked".
			errcode = gi->surface->Unlock( bitmap.bitmap );
			Assert( AUI_SUCCESS(errcode) );
			if ( !AUI_SUCCESS(errcode) ) goto Error;
		}

		TT_Done_Glyph( ttGlyph );

		return gi;

	Error:
		gi->surface = NULL;
		if ( ttGlyph.z ) TT_Done_Glyph( ttGlyph );
		return NULL;
	}
	return gi;
}



AUI_ERRCODE aui_BitmapFont::WrapLine(const MBCHAR *&cursor, const MBCHAR *end, sint32 width)
{
	RECT bounds = {0, 0, width, 0};
	POINT pen = {0, 0};
	const MBCHAR *fit = cursor;
	AUI_ERRCODE result = GetLineInfo(&bounds, &pen, NULL, NULL, &fit, end, true);
	if (AUI_SUCCESS(result))
		cursor += Utf8::FitGraphemes(cursor, end, fit - cursor, Utf8::Overflow::Wrap);
	return result;
}

AUI_ERRCODE aui_BitmapFont::GetLineBreaks(const MBCHAR *text, sint32 width,
                                          std::vector<size_t> &ends)
{
	ends.clear();
	const MBCHAR *stop = text + Utf8::Prefix(text, k_AUI_BITMAPFONT_MAXSTRLEN);
	const MBCHAR *next = text;
	while (next < stop)
	{
		AUI_ERRCODE result = WrapLine(next, stop, width);
		if (!AUI_SUCCESS(result)) return result;
		ends.push_back(next - text);
	}
	return AUI_ERRCODE_OK;
}

AUI_ERRCODE aui_BitmapFont::DrawString(
	aui_Surface *surface,
	RECT *bound,
	RECT *clip,
	const MBCHAR *string,
	uint32 flags,
	COLORREF color,
	sint32 underline,
	size_t selStart,
	size_t selEnd,
	COLORREF highLightColorFG,
	COLORREF highLightColorBG )
{
	AUI_ERRCODE errcode;

	if ( !string ) return AUI_ERRCODE_OK;

	if ( !surface ) surface = g_ui->Secondary();

	// ctp2-redux: on a surface with a scale the text is set by the same font
	// at that many times the size, in pixels of the surface, so it is sharp
	if ( !m_inPixels && !m_isScaledTwin && surface->Scale() > 1 )
	{
		const sint32 scale = surface->Scale();
		aui_BitmapFont *scaled = ScaledFont( scale );
		if ( scaled )
		{
			RECT scaledBound, scaledClip;
			if ( bound )
			{
				scaledBound.left   = bound->left   * scale;
				scaledBound.top    = bound->top    * scale;
				scaledBound.right  = bound->right  * scale;
				scaledBound.bottom = bound->bottom * scale;
			}
			if ( clip )
			{
				scaledClip.left   = clip->left   * scale;
				scaledClip.top    = clip->top    * scale;
				scaledClip.right  = clip->right  * scale;
				scaledClip.bottom = clip->bottom * scale;
			}

			scaled->m_inPixels = true;
			errcode = scaled->DrawString(
				surface,
				bound ? &scaledBound : NULL,
				clip ? &scaledClip : NULL,
				string,
				flags,
				color,
				underline * scale,
				selStart,
				selEnd,
				highLightColorFG,
				highLightColorBG );
			scaled->m_inPixels = false;
			return errcode;
		}
	}

	RECT localRect = { 0, 0, surface->Width(), surface->Height() };
	if ( !bound )
		bound = &localRect;
	else
	{
		if ( !Rectangle_Clip( bound, &localRect ) )
			return AUI_ERRCODE_OK;
	}

	if ( !clip )
		clip = &localRect;
	else
	{
		if ( !Rectangle_Clip( clip, &localRect ) )
			return AUI_ERRCODE_OK;
	}

	if ( !Rectangle_Intersect( bound, clip ) ) return AUI_ERRCODE_OK;

	const size_t len = Utf8::Prefix(string, k_AUI_BITMAPFONT_MAXSTRLEN);
	const MBCHAR *stop = string + len;
	const MBCHAR *selStartPtr = string + std::min(len, std::min(selStart, selEnd));
	const MBCHAR *selEndPtr = string + std::min(len, std::max(selStart, selEnd));
	const bool wrapped = (flags & k_AUI_BITMAPFONT_DRAWFLAG_WORDWRAP) != 0;
	const bool centered = (flags & k_AUI_BITMAPFONT_DRAWFLAG_VERTCENTER) != 0;

	std::vector<size_t> ends;
	sint32 lines = 1;
	if (wrapped)
	{
		errcode = GetLineBreaks(string, bound->right - bound->left, ends);
		if (!AUI_SUCCESS(errcode)) return errcode;
		lines = static_cast<sint32>(ends.size());
	}
	else if (centered)
	{
		lines += static_cast<sint32>(std::count(string, stop, '\n'));
	}

	POINT pen = {bound->left, bound->top + m_baseLine};
	if (centered)
		pen.y = m_baseLine + (bound->bottom + bound->top - lines * m_lineSkip) / 2;

	const bool alignRight = (flags & k_AUI_BITMAPFONT_DRAWFLAG_JUSTRIGHT) != 0;
	const bool alignCenter = (flags & k_AUI_BITMAPFONT_DRAWFLAG_JUSTCENTER) != 0;
	const MBCHAR *ptr = string;
	size_t row = 0;
	while (ptr < stop)
	{
		// Do not inject a newline into the last byte of a multibyte letter.
		// Both measurement and painting keep the original selection offsets.
		const MBCHAR *end = wrapped ? string + ends[row++] : stop;
		const MBCHAR *visible = end;
		if (wrapped && end < stop && end > ptr && (end[-1] == ' ' || end[-1] == '\t'))
			--visible;

		pen.x = bound->left;
		if (alignRight || alignCenter)
		{
			const MBCHAR *measure = ptr;
			pen.x = 0;
			errcode = GetLineInfo(NULL, &pen, NULL, NULL, &measure, visible);
			if (!AUI_SUCCESS(errcode)) return errcode;
			pen.x = alignRight ? bound->right - pen.x : (bound->right + bound->left - pen.x) / 2;
		}
		errcode = RenderLine(surface, bound, clip, &pen, &ptr, visible, color, underline,
		                     selStartPtr, selEndPtr, highLightColorFG, highLightColorBG);
		if (!AUI_SUCCESS(errcode)) return errcode;
		if (wrapped) ptr = end;
		pen.y += m_lineSkip;
		if (pen.y > bound->bottom) break;
	}

	return AUI_ERRCODE_OK;
}


// Draw each single line on the screen from (**start) to (*stop)
AUI_ERRCODE aui_BitmapFont::RenderLine(
	aui_Surface *surface,
	RECT *bound,
	RECT *clip,
	POINT *penPos,
	const MBCHAR **start,
	const MBCHAR *stop,
	COLORREF color,
	sint32 underline,
	const MBCHAR *selStartPtr,
	const MBCHAR *selEndPtr,
	COLORREF highLightColorFG,
	COLORREF highLightColorBG,
	sint32 *ascend,
	sint32 *descend,
	bool wrap,
	bool midWordBreaks,
	bool midWordBreaksOnly )
{
	if ( wrap && !midWordBreaksOnly )
	{
		Assert( bound != NULL );
		if ( !bound ) return AUI_ERRCODE_INVALIDPARAM;
	}

	GlyphInfo tab;
	sint32 tabBase = penPos->x;
	const MBCHAR *lastBreakPtr = NULL;
	sint32 lastBreakPos = 0;

	if ( ascend ) *ascend = 0;
	if ( descend ) *descend = 0;

	const MBCHAR *ptr = *start;
	while ( ptr != stop )
	{
		GlyphInfo *gi = NULL;

		sint32 prevPenPos = penPos->x;

		const MBCHAR *next = ptr;
		const uint32 codePoint = Utf8::NextGlyph(next, stop);
		if (Utf8::DefaultIgnorable(codePoint))
		{
			ptr = next;
			continue;
		}
		switch (codePoint)
		{
		case '\n':
			*start = next;
			return AUI_ERRCODE_OK;

		case '\b':
			gi = GetGlyphInfo(' ');
			if (gi)
			{
				penPos->x -= gi->advance;
			}
			break;

		case '\t':
			// Loading the first tab initializes the default stop from the space glyph.
			gi = GetGlyphInfo('\t');
			if (!gi) return AUI_ERRCODE_HACK;
			if (m_tabSkip > 0)
			{
				do
					tabBase += m_tabSkip;
				while (tabBase <= penPos->x);

				// Keep the column-dependent advance out of the glyph cache.
				tab = *gi;
				tab.advance = static_cast<sint16>(tabBase - penPos->x);
				gi = &tab;
			}
			// Fall through. Tabs and spaces are both word breaks.
		case ' ':
			if ( wrap && !midWordBreaksOnly )
			{
				lastBreakPtr = next;
				lastBreakPos = penPos->x;
			}

		default:
			if ( !gi )
			{
				gi = GetGlyphInfo(codePoint);

				Assert( gi != NULL );
				if ( !gi ) return AUI_ERRCODE_HACK;
			}

			if ( surface )
			{
				bool isSelected = selStartPtr != selEndPtr && selStartPtr <= ptr && ptr < selEndPtr;
				COLORREF actualColor = (isSelected ? highLightColorFG : color);

				if(g_ui->TheBlitter() && isSelected)
				{
					RECT bgRect = *bound;
					bgRect.left = penPos->x;
					bgRect.right = bgRect.left + gi->advance;

					AUI_ERRCODE errcode = g_ui->TheBlitter()->ColorBlt(
						surface,
						&bgRect,
						highLightColorBG,
						m_inPixels ? k_AUI_BLITTER_FLAG_PIXELS : 0);
				}

				AUI_ERRCODE errcode = RenderGlyph(
					surface,
					clip,
					penPos,
					gi,
					actualColor,
					underline);
				Assert( AUI_SUCCESS(errcode) );
				if ( !AUI_SUCCESS(errcode) ) return errcode;
			}

			if ( ascend )
			{
				*ascend = std::min<sint32>(*ascend, gi->bearingY);
			}

			if ( descend )
			{
				*descend = std::max<sint32>(*descend, gi->bearingY + gi->bbox.bottom - gi->bbox.top);
			}

			penPos->x += gi->advance;
			break;
		}

		if ( wrap && penPos->x > bound->right )
		{
			if ( lastBreakPtr )
			{
				*start = lastBreakPtr;
				penPos->x = lastBreakPos;
				return AUI_ERRCODE_OK;
			}
			else if ( midWordBreaks || midWordBreaksOnly )
			{
				*start = ptr;
				penPos->x = prevPenPos;
				return AUI_ERRCODE_OK;
			}
		}

		ptr = next;
	}

	*start = stop;

	return AUI_ERRCODE_OK;
}




AUI_ERRCODE aui_BitmapFont::GetLineInfo(
	RECT *wrap,
	POINT *penPos,
	sint32 *ascend,
	sint32 *descend,
	const MBCHAR **start,
	const MBCHAR *stop,
	bool midWordBreaks,
	bool midWordBreaksOnly )
{
	// ctp2-redux: with windows in the pixels of the frame the text is set by
	// the font at that many times the size; measure with it as well, so the
	// text fits where it is placed (rounded up to whole game pixels)
	const sint32 scale = g_ui ? g_ui->Scale() : 1;
	aui_BitmapFont *scaled = ( !m_inPixels && !m_isScaledTwin && scale > 1 ) ? ScaledFont( scale ) : NULL;
	if ( scaled )
	{
		RECT scaledWrap;
		if ( wrap )
		{
			scaledWrap.left   = wrap->left   * scale;
			scaledWrap.top    = wrap->top    * scale;
			scaledWrap.right  = wrap->right  * scale;
			scaledWrap.bottom = wrap->bottom * scale;
		}
		POINT scaledPen = { penPos->x * scale, penPos->y * scale };
		AUI_ERRCODE errcode = scaled->GetLineInfo( wrap ? &scaledWrap : NULL, &scaledPen, ascend, descend,
		                                           start, stop, midWordBreaks, midWordBreaksOnly );
		penPos->x = ( scaledPen.x + scale - 1 ) / scale;
		penPos->y = ( scaledPen.y + scale - 1 ) / scale;
		if ( ascend )  *ascend  = ( *ascend  + scale - 1 ) / scale;
		if ( descend ) *descend = ( *descend + scale - 1 ) / scale;
		return errcode;
	}

	return RenderLine(
		NULL,
		wrap,
		wrap,
		penPos,
		start,
		stop,
		0,
		0,
		NULL,
		NULL,
		0,
		0,
		ascend,
		descend,
		wrap != NULL,
		midWordBreaks,
		midWordBreaksOnly );
}




sint32 aui_BitmapFont::GetStringWidth(const MBCHAR *text, const MBCHAR *end)
{
	Assert(text);
	if (!text) return 0;
	if (!end) end = text + strlen(text);

	POINT pen = {0, 0};
	GetLineInfo(NULL, &pen, NULL, NULL, &text, end);
	return pen.x;
}

AUI_ERRCODE aui_BitmapFont::RenderGlyph(
	aui_Surface *destSurf,
	RECT *clipRect,
	POINT *penPos,
	GlyphInfo *gi,
	COLORREF color,
	sint32 underline)
{
	RECT srcRect = gi->bbox;
	RECT destRect = srcRect;
	OffsetRect(
		&destRect,
		penPos->x + gi->bearingX - destRect.left,
		penPos->y + gi->bearingY - destRect.top );

	if ( underline )
	{
		static RECT underlineRect;
		underlineRect.left = destRect.left - gi->bearingX;
		underlineRect.right = underlineRect.left + gi->advance;
		underlineRect.top = destRect.top - gi->bearingY + underline;
		underlineRect.bottom = underlineRect.top + underline;


		if ( Rectangle_Clip( &underlineRect, clipRect ) )
		{
			AUI_ERRCODE errcode = g_ui->TheBlitter()->ColorBlt(
				destSurf,
				&underlineRect,
				color,
				m_inPixels ? k_AUI_BLITTER_FLAG_PIXELS : 0 );
			Assert( AUI_SUCCESS(errcode) );
			if ( !AUI_SUCCESS(errcode) ) return errcode;
		}
	}

	sint32  leftClip    = std::min<sint32>(0, destRect.left - clipRect->left);
	sint32  topClip     = std::min<sint32>(0, destRect.top - clipRect->top);
	sint32  rightClip   = std::max<sint32>(0, destRect.right - clipRect->right);
	sint32  bottomClip  = std::max<sint32>(0, destRect.bottom - clipRect->bottom);

	destRect.left -= leftClip;
	destRect.top -= topClip;
	destRect.right -= rightClip;
	destRect.bottom -= bottomClip;

	if ( destRect.left >= destRect.right
	||   destRect.top >= destRect.bottom )
		return AUI_ERRCODE_OK;

	srcRect.left -= leftClip;
	srcRect.top -= topClip;
	srcRect.right -= rightClip;
	srcRect.bottom -= bottomClip;

	Assert(16 == destSurf->BitsPerPixel());
	if (16 != destSurf->BitsPerPixel()) return AUI_ERRCODE_INVALIDPARAM;

	return RenderGlyph16(destSurf, &destRect, gi->surface, &srcRect, color);
}




AUI_ERRCODE aui_BitmapFont::RenderGlyph16(
	aui_Surface *destSurf,
	RECT *destRect,
	aui_Surface *srcSurf,
	RECT *srcRect,
	COLORREF color )
{
	AUI_ERRCODE		retval    = AUI_ERRCODE_OK;
	bool			wasLocked = (NULL != destSurf->Buffer());

	uint16			*destBuf;
	AUI_ERRCODE		errcode;

    if (wasLocked)
    {
		destBuf = (uint16 *)(destSurf->Buffer() +
								destRect->left * 2 +
								destRect->top * destSurf->Pitch());
    }
    else
    {
		errcode = destSurf->Lock( destRect, (LPVOID *)&destBuf, 0 );
		Assert( AUI_SUCCESS(errcode) );
		if ( !AUI_SUCCESS(errcode) ) {
			retval = AUI_ERRCODE_SURFACELOCKFAILED;
			return retval;
		}
    }

	uint16 *origDestBuf = destBuf;

	uint8 *srcBuf;
	errcode = srcSurf->Lock( srcRect, (LPVOID *)&srcBuf, 0 );
	Assert( AUI_SUCCESS(errcode) );
	if ( !AUI_SUCCESS(errcode) )
		retval = AUI_ERRCODE_SURFACELOCKFAILED;
	else
	{
		uint8 *origSrcBuf = srcBuf;

		const sint32 srcPitch = srcSurf->Pitch();
		const sint32 scanWidth = srcRect->right - srcRect->left;
		const sint32 srcDiff = srcPitch - scanWidth;
		const sint32 destDiff = ( destSurf->Pitch() / 2 ) - scanWidth;

		uint8 *stopHorizontal = srcBuf + scanWidth;
		const uint8 *stopVertical = srcBuf +
			srcPitch * ( srcRect->bottom - srcRect->top );

		const uint16 pixelColor = aui_Pixel::Get16BitRGB(
			GetRValue(color),
			GetGValue(color),
			GetBValue(color) );

		if ( destSurf->PixelFormat() == AUI_SURFACE_PIXELFORMAT_555 )
		{
			do
			{
				do
				{
					if ( *srcBuf )
					{
						if ( *srcBuf == 255 )
							*destBuf = pixelColor;
						else
							*destBuf = aui_Pixel::Blend555(
								pixelColor,
								*destBuf,
								*srcBuf >> 3 );
					}
					destBuf++;
				}
				while ( ++srcBuf != stopHorizontal );

				stopHorizontal += srcPitch;

				destBuf += destDiff;
			} while ( (srcBuf += srcDiff) != stopVertical );
		}
		else
		{
			do
			{
				do
				{
					if ( *srcBuf )
					{
						if ( *srcBuf == 255 )
							*destBuf = pixelColor;
						else
							*destBuf = aui_Pixel::Blend565(
								pixelColor,
								*destBuf,
								*srcBuf >> 3 );
					}
					destBuf++;
				}
				while ( ++srcBuf != stopHorizontal );

				stopHorizontal += srcPitch;

				destBuf += destDiff;
			} while ( (srcBuf += srcDiff) != stopVertical );
		}

		errcode = srcSurf->Unlock( (LPVOID)origSrcBuf );
		Assert( AUI_SUCCESS(errcode) );
		if ( !AUI_SUCCESS(errcode) )
			retval = AUI_ERRCODE_SURFACEUNLOCKFAILED;
	}

	if (!wasLocked) {
		destSurf->Unlock( (LPVOID)origDestBuf );
		Assert( AUI_SUCCESS(errcode) );
		if ( !AUI_SUCCESS(errcode) )
			retval = AUI_ERRCODE_SURFACEUNLOCKFAILED;
	}

	return retval;
}

bool aui_BitmapFont::TruncateString( MBCHAR *name, sint32 width )
{
	const MBCHAR *string = name;
	POINT penPos = { 0, 0 };
	RECT wrap = { 0, 0, width, 0 };
	const MBCHAR *stop = string + strlen( string );
	GetLineInfo(
		&wrap,
		&penPos,
		NULL,
		NULL,
		&string,
		stop,
		true,
		true );

	if ( string != stop )
	{
		// Reserve room for the dots in both pixels and the original buffer.
		const sint32 dots = GetStringWidth("...");
		if (width < dots || stop - name < 3)
		{
			*name = 0;
			return true;
		}

		wrap.right = width - dots;
		penPos.x = 0;
		string = name;
		GetLineInfo(&wrap, &penPos, NULL, NULL, &string, stop, true, true);
		const size_t limit = std::min(string, stop - 3) - name;
		const size_t used = Utf8::FitGraphemes(name, stop, limit, Utf8::Overflow::Truncate);
		strcpy(name + used, "...");

		return true;
	}

	return false;
}






#ifdef _DEBUG

void aui_BitmapFont::DumpCachedSurfaces( aui_Surface *destSurf )
{

	if ( !destSurf ) destSurf = g_ui->Secondary();

	Assert( destSurf->BitsPerPixel() == 16 );
	if ( destSurf->BitsPerPixel() != 16 ) return;

	uint16 *destBuf;
	AUI_ERRCODE errcode = destSurf->Lock( NULL, (LPVOID *)&destBuf, 0 );
	Assert( AUI_SUCCESS(errcode) );
	if ( !AUI_SUCCESS(errcode) ) return;

	uint16 *origDestBuf = destBuf;

	ListPos position = m_surfaceList->GetHeadPosition();
	for ( size_t i = m_surfaceList->L(); i; i-- )
	{
		aui_Surface *srcSurf = m_surfaceList->GetNext( position );

		uint8 *srcBuf;
		errcode = srcSurf->Lock( NULL, (LPVOID *)&srcBuf, 0 );
		Assert( AUI_SUCCESS(errcode) );
		if ( !AUI_SUCCESS(errcode) ) break;

		uint8 *origSrcBuf = srcBuf;

		sint32 srcDiff = srcSurf->Pitch() - srcSurf->Width();
		sint32 destDiff = ( destSurf->Pitch() / 2 ) -
			k_AUI_BITMAPFONT_SURFACEWIDTH;

		for ( sint32 y = m_maxHeight; y; y-- )
		{
			for ( sint32 x = k_AUI_BITMAPFONT_SURFACEWIDTH; x; x-- )
			{
				*destBuf =
					aui_Pixel::Get16BitRGB( *srcBuf, *srcBuf, *srcBuf );
				destBuf++;
				srcBuf++;
			}

			srcBuf += srcDiff;
			destBuf += destDiff;
		}

		errcode = srcSurf->Unlock( (LPVOID)origSrcBuf );
		Assert( AUI_SUCCESS(errcode) );
		if ( !AUI_SUCCESS(errcode) ) break;
	}

	destSurf->Unlock( (LPVOID)origDestBuf );
}
#endif
