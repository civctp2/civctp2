#ifdef HAVE_PRAGMA_ONCE
#pragma once
#endif
#ifndef __SPRITEUTILS_H__
#define __SPRITEUTILS_H__

#include "pixeltypes.h"     // Pixel16

#define k_CHROMAKEY_PIXEL		0x0000
#define k_SHADOW_PIXEL_565		0xF81F
#define k_SHADOW_PIXEL_555		0x7C1F
#define k_SHADOWBACKGD_PIXEL	0xFFFF

#define k_CHROMAKEY_RUN_ID		0x0A
#define k_COPY_RUN_ID			0x0C
#define k_SHADOW_RUN_ID			0x0E
#define k_FEATHERED_RUN_ID		0x0F

#define k_EOLN_ID				0xF0

#define k_NO_ALPHA			0x00
#define k_ALL_ALPHA			0xFF

#define k_EMPTY_TABLE_ENTRY	0xFFFF

// ctp2-redux: a stand-in for an empty row of the given width; runs hold at
// most 255 pixels, so wide (enlarged) sprites need several
#define k_EMPTY_ROW_SIZE	8
inline void spriteutils_EmptyRow(Pixel16 * row, sint32 width)
{
	sint32 i = 0;
	do
	{
		sint32 const piece = (width > 0xFF) ? 0xFF : width;
		row[i++] = (Pixel16)((k_CHROMAKEY_RUN_ID << 8) | piece);
		width -= piece;
	} while (width > 0 && i < k_EMPTY_ROW_SIZE - 1);
	row[i] = (Pixel16)(k_EOLN_ID << 8);
}

#include "ctp2_inttypes.h"  // sint##, uint##
#include "pixeltypes.h"     // Pixel##

void spriteutils_MergeShadowMap(Pixel32 *buf, Pixel32 *shadowBuf, uint16 width, uint16 height);

void spriteutils_EncodeShadowRun(Pixel32 **inBuf, sint32 *pos, sint32 width, Pixel16 **outBufPtr);
void spriteutils_EncodeCopyRun(Pixel32 **inBuf, sint32 *pos, sint32 width, Pixel16 **outBufPtr);
char spriteutils_EncodeChromakeyRun(Pixel32 **inBuf, sint32 *pos, sint32 width, Pixel16 **outBufPtr);
void spriteutils_EncodeFeatheredRun(Pixel32 **inBuf, sint32 *pos, sint32 width, Pixel16 **outBufPtr);
char spriteutils_EncodeScanline(Pixel32 *scanline, sint32 width, Pixel16 **outBufPtr);
Pixel16 * spriteutils_RGB32ToEncoded(Pixel32 *buf, Pixel32 *shadowBuf, uint16 width, uint16 height, size_t *size = NULL);
Pixel16 * spriteutils_RGB32ToEncoded(Pixel32 *buf, uint16 width, uint16 height, size_t *size = NULL);

Pixel32 spriteutils_AveragePixel32(Pixel32 pixel1, Pixel32 pixel2, Pixel32 pixel3, Pixel32 pixel4);
void spriteutils_CreateQuarterSize(Pixel32 *srcBuf, sint32 srcWidth, sint32 srcHeight, Pixel32 **destBuf, BOOL aa);

void spriteutils_ConvertPixelFormat(Pixel16 *frame, sint32 width, sint32 height, size_t bufferSize, const MBCHAR * filename = NULL);

// ctp2-redux: a sprite frame enlarged scale times by repeating its pixels
// (new[]); NULL when it does not fit the format
Pixel16 * spriteutils_ScaleFrame(Pixel16 const *frame, sint32 scale, size_t *size);

// ctp2-redux: HD sprite frames made by the upscaling script. A frame is
// known by a hash of its data (as loaded, 565). spriteutils_ExportFrame
// writes it as a 32 bit Targa named after the hash (alpha: 255 copy, 1-254
// feathered, 0 transparent; shadow: alpha 0 with magenta) for the script;
// spriteutils_HDFrame gives its HD version from
// redux_hires/<scale>x/sprites/sprites.hd (new[]), NULL when there is none.
uint64    spriteutils_FrameHash(Pixel16 const *frame, size_t size);
// while set, every loaded sprite frame is exported there (ctp2 -spriteexport)
extern MBCHAR const * g_spriteExportDir;
bool      spriteutils_ExportFrame(Pixel16 const *frame, size_t size, const MBCHAR *dir);
Pixel16 * spriteutils_HDFrame(Pixel16 const *frame, size_t size, sint32 scale, size_t *hdSize);




void spriteutils_ConvertPixelFormatForFile(Pixel16 *frame, sint32 width, sint32 height, size_t bufferSize);


void spriteutils_DecodeToBuffer(Pixel16 *data, sint32 width, sint32 height);

sint32 spriteutils_DeltaToFacing(sint32 x, sint32 y);

class MapPoint;
sint32 spriteutils_MapToFacing(const MapPoint &from, const MapPoint &to);

#endif
