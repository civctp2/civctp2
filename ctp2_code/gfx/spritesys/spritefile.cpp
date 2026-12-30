//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Sprite file handling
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
// __MAKESPR__
// __SPRITETEST__
//
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - Crash prevention, small clean-ups.
// - Removed unused local variables. (Sep 9th 2005 Martin Gühmann)
// - Fixed crashes when zooming out and exiting the program.
//
//----------------------------------------------------------------------------

#include "c3.h"

#include <vector>

#include "SpriteFile.h"

#include "pixelutils.h"
#include "tiffutils.h"
#include "spriteutils.h"
#include "c3files.h"
#include "c3errors.h"

#include "Sprite.h"
#include "FacedSprite.h"
#include "FacedSpriteWshadow.h"
#include "SpriteGroup.h"
#include "UnitSpriteGroup.h"
#include "GoodSpriteGroup.h"
#include "CitySpriteGroup.h"

#include "EffectSpriteGroup.h"
#include "Anim.h"
#include "CivPaths.h"               // g_civPaths
#include "tileset.h"                // g_tileScale
#include "profileDB.h"              // g_theProfileDB

#ifdef __MAKESPR__
unsigned char g_compression_buff[COM_BUFF_SIZE];
#else
unsigned char *g_compression_buff=NULL;
#endif

SpriteFile::SpriteFile(MBCHAR const * name)
:
    m_version           (k_SPRITEFILE_VERSION0),
	m_spr_compression   (SPRDATA_REGULAR),
	m_file              (NULL)
{
	strcpy(m_filename, name);
}

SpriteFile::~SpriteFile()
{
    if (m_file)
    {
        c3files_fclose(m_file);
    }
}

void SpriteFile::WriteSpriteData(Sprite *s)
{
	WriteData(static_cast<uint16>(s->GetType()));
	WriteData(static_cast<uint16>(s->GetWidth()));
	WriteData(static_cast<uint16>(s->GetHeight()));
	WriteData(static_cast<sint32>(s->GetHotPoint().x));
	WriteData(static_cast<sint32>(s->GetHotPoint().y));
	WriteData(static_cast<uint16>(s->GetFirstFrame()));
	WriteData(static_cast<uint16>(s->GetNumFrames()));

	long      frame_offset_pos = GetFilePos();

	std::vector<uint32>	normal_ssizes(s->GetNumFrames());
	std::vector<uint32>	normal_msizes(s->GetNumFrames());
	uint16		i;
	for (i=0; i<s->GetNumFrames(); i++)
	{
		normal_ssizes[i] = static_cast<sint32>(s->GetFrameDataSize(i));
		normal_msizes[i] = static_cast<sint32>(s->GetMiniFrameDataSize(i));
	}

	WriteData((uint8 *)&normal_ssizes[0],s->GetNumFrames()*sizeof(uint32));
	WriteData((uint8 *)&normal_msizes[0],s->GetNumFrames()*sizeof(uint32));

	std::vector<uint32>	compressed_ssizes(s->GetNumFrames());
	for (i=0; i<s->GetNumFrames(); i++)
	{
		spriteutils_ConvertPixelFormatForFile(s->GetFrameData(i), s->GetWidth(), s->GetHeight(), s->GetFrameDataSize(i));

		size_t          size            = s->GetFrameDataSize(i);
		uint8 *         CompressedData  = CompressData((void *)s->GetFrameData(i), size);
		size_t const    compressed_size = size;

		if (m_version>k_SPRITEFILE_VERSION1)
		{
			size += sizeof(uint32);
			WriteData((uint32)normal_ssizes[i]);
		}

		WriteData(CompressedData, compressed_size);
		compressed_ssizes[i] = static_cast<sint32>(compressed_size);

		delete [] CompressedData;
	}

	if(m_version>k_SPRITEFILE_VERSION1)
	{
		long const    current_pos = GetFilePos();
		SetFilePos(frame_offset_pos);
		WriteData((uint8 *)&compressed_ssizes[0],s->GetNumFrames()*sizeof(uint32));
		SetFilePos(current_pos);
	}

	for (i=0; i<s->GetNumFrames(); i++)
	{
		spriteutils_ConvertPixelFormatForFile
		    (s->GetMiniFrameData(i), s->GetWidth()/2, s->GetHeight()/2, s->GetMiniFrameDataSize(i));
		WriteData((uint8 *)s->GetMiniFrameData(i), s->GetMiniFrameDataSize(i));
	}
}

void SpriteFile::WriteFacedSpriteData(FacedSprite *s)
{
	uint16      num_frames = static_cast<uint16>(s->GetNumFrames());

	WriteData(static_cast<uint16>(s->GetType()));
	WriteData(static_cast<uint16>(s->GetWidth()));
	WriteData(static_cast<uint16>(s->GetHeight()));
	WriteData((uint8 *)s->GetHotPoints(), sizeof(POINT) * k_NUM_FACINGS);
	WriteData(static_cast<uint16>(s->GetFirstFrame()));
	WriteData(static_cast<uint16>(num_frames));

	long  		frame_offsets[k_MAX_FACINGS];
	std::vector<uint32>	normal_ssizes[k_MAX_FACINGS];
	std::vector<uint32>	normal_msizes[k_MAX_FACINGS];
	uint16	i, j;

	for (j=0; j<k_NUM_FACINGS; j++)
	{
		frame_offsets[j] = GetFilePos();

		normal_ssizes[j].resize(num_frames);
		normal_msizes[j].resize(num_frames);
		for (i=0; i<num_frames; i++)
		{
			normal_ssizes[j][i] = static_cast<uint32>(s->GetFrameDataSize(j, i));
			normal_msizes[j][i] = static_cast<uint32>(s->GetMiniFrameDataSize(j, i));
		}

		WriteData((uint8 *)&normal_ssizes[j][0],sizeof(uint32) * s->GetNumFrames());
		WriteData((uint8 *)&normal_msizes[j][0],sizeof(uint32) * s->GetNumFrames());
	}

	std::vector<uint32>	compressed_ssizes[k_MAX_FACINGS];
	for (j=0; j<k_NUM_FACINGS; j++)
	{
		compressed_ssizes[j].resize(num_frames);
		for (i=0; i<num_frames; i++)
		{
			spriteutils_ConvertPixelFormatForFile(s->GetFrameData(j,i),
													s->GetWidth(), s->GetHeight(), s->GetFrameDataSize(j,i));

			size_t  size            = normal_ssizes[j][i];
			uint8 * CompressedData  = CompressData((void *)s->GetFrameData(j,i),size);
			size_t  compressed_size = size;

			if(m_version>k_SPRITEFILE_VERSION1)
				WriteData(static_cast<uint32>(normal_ssizes[j][i]));

			WriteData(CompressedData, compressed_size);

			compressed_ssizes[j][i] = static_cast<uint32>(size);

			delete [] CompressedData;
		}

		for (i=0; i<num_frames; i++) {

			spriteutils_ConvertPixelFormatForFile(s->GetMiniFrameData(j,i),
													s->GetWidth()/2, s->GetHeight()/2, s->GetMiniFrameDataSize(j,i));
			WriteData((uint8 *)s->GetMiniFrameData(j,i), normal_msizes[j][i]);
		}
	}

	if (m_version>k_SPRITEFILE_VERSION1)
	{
        long const    current_pos = GetFilePos();

        for (j=0; j<k_NUM_FACINGS; j++)
        {
            SetFilePos(frame_offsets[j]);
            WriteData((uint8 *)&compressed_ssizes[j][0],num_frames*sizeof(uint32));
        }

        SetFilePos(current_pos);
	}
}

void SpriteFile::WriteFacedSpriteWshadowData(FacedSpriteWshadow *s)
{
	WriteData(static_cast<uint16>(s->GetType()));
	WriteData(static_cast<uint16>(s->GetWidth()));
	WriteData(static_cast<uint16>(s->GetHeight()));
	WriteData((uint8 *)s->GetHotPoints(), sizeof(POINT) * k_NUM_FACINGS);
	WriteData(static_cast<uint16>(s->GetFirstFrame()));
	WriteData(static_cast<uint16>(s->GetNumFrames()));
	WriteData(static_cast<uint16>(s->GetHasShadow()));

	uint16	i, j;

	for (j=0; j<k_NUM_FACINGS; j++)
	{
		for (i=0; i<s->GetNumFrames(); i++)
		{
			size_t size;
			if(s->GetFrameData(j, i) == NULL)
			{
				size = 0;
			}
			else
			{
				size = s->GetFrameDataSize(j, i);
			}
			WriteData((uint32)size);
		}


		for (i=0; i<s->GetNumFrames(); i++)
		{
			size_t size;
			if(s->GetMiniFrameData(j, i) == NULL)
			{
				size = 0;
			}
			else
			{
				size = s->GetMiniFrameDataSize(j, i);
			}
			WriteData((uint32)size);
		}

		if(s->GetHasShadow())
		{

			for (i=0; i<s->GetNumFrames(); i++)
			{
				size_t size;
				if(s->GetShadowFrameData(j, i) == NULL)
				{
					size = 0;
				}
				else
				{
					size = s->GetShadowFrameDataSize(j, i);
				}
				WriteData((uint32)size);
			}

			for (i=0; i<s->GetNumFrames(); i++)
			{
				size_t size;
					if(s->GetMiniShadowFrameData(j, i) == NULL)
					{
						size = 0;
					}
					else
					{
						size = s->GetMiniShadowFrameDataSize(j, i);
					}
				WriteData((uint32)size);
			}
		}
	}

	for (j=0; j<k_NUM_FACINGS; j++)
	{

		for (i=0; i<s->GetNumFrames(); i++)
		{
			size_t size;
			if(s->GetFrameData(j, i) != NULL)
			{
				size = s->GetFrameDataSize(j, i);
				WriteData((uint8 *)s->GetFrameData(j,i), size);
			}
		}

		for (i=0; i<s->GetNumFrames(); i++)
		{
			size_t size;
			if(s->GetMiniFrameData(j, i) != NULL)
			{
				size = s->GetMiniFrameDataSize(j, i);
				WriteData((uint8 *)s->GetMiniFrameData(j,i), size);
			}
		}
		if(s->GetHasShadow())
		{

			for (i=0; i<s->GetNumFrames(); i++)
			{
				if (s->GetShadowFrameData(j, i) != NULL)
				{
					WriteData((uint8 *)s->GetShadowFrameData(j,i),
                              s->GetShadowFrameDataSize(j, i)
                             );
				}
			}

			for (i=0; i<s->GetNumFrames(); i++)
			{
				if (s->GetMiniShadowFrameData(j, i) != NULL)
				{
					WriteData((uint8 *)s->GetMiniShadowFrameData(j,i),
                              s->GetMiniShadowFrameDataSize(j, i)
                             );
				}
			}
		}
	}
}

void SpriteFile::WriteAnimData(Anim *a)
{
	WriteData(static_cast<uint16>(a->m_type));
	WriteData(static_cast<uint16>(a->GetNumFrames()));
	WriteData(a->GetPlaybackTime());
	WriteData(a->GetDelay());
	WriteData((uint8 *)a->m_frames, sizeof(uint16) * a->GetNumFrames());
	WriteData((uint8 *)a->m_moveDeltas, sizeof(POINT) * a->GetNumFrames());
	WriteData((uint8 *)a->m_transparencies, sizeof(uint16) * a->GetNumFrames());
}

namespace
{
	// ctp2-redux: sprites are loaded g_tileScale times as large, for the map
	// in the pixels of the frame
	void ExportFrame(Pixel16 *& frame, size_t & size, void * dir)
	{
		spriteutils_ExportFrame(frame, size, static_cast<MBCHAR const *>(dir));
	}

	void ScaleLoaded(Sprite * s)
	{
		if (g_spriteExportDir)
			s->ForEachFrame(ExportFrame, const_cast<MBCHAR *>(g_spriteExportDir));
		if (g_tileScale > 1)
			s->ScaleUp(g_tileScale);
	}

	void ScaleShieldPoints(UnitSpriteGroup * s)
	{
		if (g_tileScale <= 1) return;
		for (sint32 action = 0; action < UNITACTION_MAX; ++action)
		{
			POINT * points = s->GetShieldPoints((UNITACTION) action);
			for (sint32 facing = 0; facing < k_NUM_FACINGS; ++facing)
			{
				points[facing].x *= g_tileScale;
				points[facing].y *= g_tileScale;
			}
		}
	}
}

void SpriteFile::ReadSpriteDataBasic(Sprite *s)
{
	uint16		data16;
	ReadData((void *)&data16, sizeof(data16));
	s->SetWidth(data16);

	ReadData((void *)&data16, sizeof(data16));
	s->SetHeight(data16);

	uint32		data32;
	ReadData((void *)&data32, sizeof(data32));
	sint32 x = (sint32)data32;

	ReadData((void *)&data32, sizeof(data32));
	sint32 y = (sint32)data32;
	s->SetHotPoint(x, y);

	ReadData((void *)&data16, sizeof(data16));
	s->SetFirstFrame(data16);

	ReadData((void *)&data16, sizeof(data16));
	s->AllocateFrameArrays(data16);


	std::vector<uint32>	ssizes(s->GetNumFrames());
	ReadData((uint8 *)&ssizes[0], sizeof(uint32) * s->GetNumFrames());

	std::vector<uint32>	msizes(s->GetNumFrames());
	ReadData((uint8 *)&msizes[0], sizeof(uint32) * s->GetNumFrames());

	uint32  size            = ssizes[0];
	uint8 * CompressedData  = new uint8[size];

	uint32	actual_size;
	if(m_version>k_SPRITEFILE_VERSION1)
		ReadData((void *)&actual_size,sizeof(uint32));
	else
		actual_size = size;

	ReadData((void *)CompressedData, size);

	Pixel16	*   ActualData = (Pixel16 *) DeCompressData(CompressedData,size,actual_size);

	delete [] CompressedData;

	spriteutils_ConvertPixelFormat((Pixel16 *)ActualData, s->GetWidth(), s->GetHeight(), actual_size, m_filename);

	s->SetFrameData(0, ActualData, actual_size);

	uint16		i;
	for (i=1; i<s->GetNumFrames(); i++)
	{
		size = ssizes[i];

	    if(m_version>k_SPRITEFILE_VERSION1)
		  size += sizeof(size);

		SetFilePos(GetFilePos() + size);
	}

	size        = msizes[0];
	ActualData  = (Pixel16 *)new uint8[size];
	ReadData((void *)ActualData, size);

	spriteutils_ConvertPixelFormat((Pixel16 *)ActualData, s->GetWidth()/2, s->GetHeight()/2, size, m_filename);

	s->SetMiniFrameData(0, ActualData, size);

	for (i=1; i<s->GetNumFrames(); i++)
	{
		size = msizes[i];
		SetFilePos(GetFilePos() + size);
	}

	s->SetNumFrames(1);

	ScaleLoaded(s);
}

void SpriteFile::ReadSpriteDataFull(Sprite *s)
{
	uint16	data16;
	ReadData((void *)&data16, sizeof(data16));
	s->SetWidth(data16);

	ReadData((void *)&data16, sizeof(data16));
	s->SetHeight(data16);

	uint32	data32;
	ReadData((void *)&data32, sizeof(data32));
	sint32  x = (sint32)data32;

	ReadData((void *)&data32, sizeof(data32));
	sint32  y = (sint32)data32;
	s->SetHotPoint(x, y);

	ReadData((void *)&data16, sizeof(data16));
	s->SetFirstFrame(data16);

	ReadData((void *)&data16, sizeof(data16));
	s->AllocateFrameArrays(data16);

    std::vector<uint32>	ssizes(s->GetNumFrames());
	ReadData((uint8 *)&ssizes[0], sizeof(uint32) * s->GetNumFrames());

	std::vector<uint32>	msizes(s->GetNumFrames());
	ReadData((uint8 *)&msizes[0], sizeof(uint32) * s->GetNumFrames());

	uint32		actual_size;
	uint16		i;
	for (i=0; i<s->GetNumFrames(); i++)
	{
		uint32  size            = ssizes[i];
		uint8 * CompressedData  = new uint8[size];

		if(m_version>k_SPRITEFILE_VERSION1)
		    ReadData((void *)&actual_size,sizeof(uint32));
		else
			actual_size = size;

		ReadData((void *)CompressedData, size);

		Pixel16 * ActualData = (Pixel16 *)DeCompressData(CompressedData,size,actual_size);

		delete [] CompressedData;

		spriteutils_ConvertPixelFormat(ActualData, s->GetWidth(), s->GetHeight(), actual_size, m_filename);
		s->SetFrameData(i, ActualData, actual_size);
	}

	for (i=0; i<s->GetNumFrames(); i++)
	{
		uint32      size        = msizes[i];
		Pixel16 *   ActualData  = (Pixel16 *) new uint8[size];
		ReadData((void *)ActualData, size);
		spriteutils_ConvertPixelFormat(ActualData, s->GetWidth()/2, s->GetHeight()/2, size, m_filename);
		s->SetMiniFrameData(i, ActualData, size);
	}

	ScaleLoaded(s);
}

void SpriteFile::SkipSpriteData(void)
{
	uint16		data16;
	ReadData((void *)&data16, sizeof(data16));

	ReadData((void *)&data16, sizeof(data16));

	uint32		data32;
	ReadData((void *)&data32, sizeof(data32));

	ReadData((void *)&data32, sizeof(data32));

	ReadData((void *)&data16, sizeof(data16));

	uint16		numFrames;
	ReadData((void *)&numFrames, sizeof(numFrames));

	std::vector<uint32>	ssizes(numFrames);
	ReadData((uint8 *)&ssizes[0], sizeof(uint32) * numFrames);

	std::vector<uint32>	msizes(numFrames);
	ReadData((uint8 *)&msizes[0], sizeof(uint32) * numFrames);

	uint16		i;
	for (i=0; i<numFrames; i++)
	{
		SetFilePos(GetFilePos() + ssizes[i]);
	}

	for (i=0; i<numFrames; i++)
	{
		SetFilePos(GetFilePos() + msizes[i]);
	}
}

void SpriteFile::ReadFacedSpriteDataBasic(FacedSprite *s)
{
	uint16		data16;
	ReadData((void *)&data16, sizeof(data16));
	s->SetWidth(data16);

	ReadData((void *)&data16, sizeof(data16));
	s->SetHeight(data16);

	POINT		points[k_NUM_FACINGS];
	ReadData((void *)points, sizeof(POINT) * k_NUM_FACINGS);
	s->SetHotPoints(points);

	ReadData((void *)&data16, sizeof(data16));
	s->SetFirstFrame(data16);

	ReadData((void *)&data16, sizeof(data16));
	s->AllocateFrameArrays(data16);

	uint16		j;
	std::vector<uint32>	ssizes[k_MAX_FACINGS];
	std::vector<uint32>	msizes[k_MAX_FACINGS];

	for (j=0; j<k_NUM_FACINGS; j++)
	{
		ssizes[j].resize(s->GetNumFrames());
		msizes[j].resize(s->GetNumFrames());
		ReadData((uint8 *)&ssizes[j][0], sizeof(uint32) * s->GetNumFrames());
		ReadData((uint8 *)&msizes[j][0], sizeof(uint32) * s->GetNumFrames());
	}

	uint16		i;
	uint32		actual_size;

	for (j=0; j<k_NUM_FACINGS; j++)
	{
		// Read normal size sprites
		uint32  size            = ssizes[j][0];
		uint8 * CompressedData  = new uint8[size];

		if (m_version>k_SPRITEFILE_VERSION1)
		   ReadData((void *)&actual_size,sizeof(uint32));
		else
		   actual_size = size;

		ReadData((void *)CompressedData, size);

		Pixel16 * ActualData = (Pixel16 *)DeCompressData(CompressedData,size,actual_size);

		delete [] CompressedData;

		spriteutils_ConvertPixelFormat(ActualData, s->GetWidth(), s->GetHeight(), actual_size, m_filename);
		s->SetFrameData(j, 0, ActualData, actual_size);

		for (i=1; i<s->GetNumFrames(); i++)
		{
			size = ssizes[j][i];

			if (m_version>k_SPRITEFILE_VERSION1)
			   size += sizeof(size);

			SetFilePos(GetFilePos() + size);
			s->SetFrameData(j, i, NULL, 0);
		}

	      // Read small size sprites (zoomed out)
		size = msizes[j][0];
		ActualData = (Pixel16 *)new uint8[size];
		ReadData((void *)ActualData, size);
		spriteutils_ConvertPixelFormat((Pixel16 *)ActualData, s->GetWidth()/2, s->GetHeight()/2, size, m_filename);
		s->SetMiniFrameData(j, 0, ActualData, size);

		for (i=1; i<s->GetNumFrames(); i++)
		{
			SetFilePos(GetFilePos() +  msizes[j][i]);
			s->SetMiniFrameData(j, i, NULL, 0);
		}
	}

	s->SetNumFrames(1);

	ScaleLoaded(s);
}

void SpriteFile::ReadFacedSpriteDataFull(FacedSprite *s)
{
	uint16		data16;
	ReadData((void *)&data16, sizeof(data16));
	s->SetWidth(data16);

	ReadData((void *)&data16, sizeof(data16));
	s->SetHeight(data16);

	POINT		points[k_NUM_FACINGS];
	ReadData((void *)points, sizeof(POINT) * k_NUM_FACINGS);
	s->SetHotPoints(points);

	ReadData((void *)&data16, sizeof(data16));
	s->SetFirstFrame(data16);

	ReadData((void *)&data16, sizeof(data16));
	s->AllocateFrameArrays(data16);

	uint16		j;
	std::vector<uint32>	ssizes[k_MAX_FACINGS];
	std::vector<uint32>	msizes[k_MAX_FACINGS];

	for (j=0; j<k_NUM_FACINGS; j++)
	{
		ssizes[j].resize(s->GetNumFrames());
		msizes[j].resize(s->GetNumFrames());
		ReadData((uint8 *)&ssizes[j][0], sizeof(uint32) * s->GetNumFrames());
		ReadData((uint8 *)&msizes[j][0], sizeof(uint32) * s->GetNumFrames());
	}

	uint16		i;
	Pixel16	*   ActualData;
	uint32		actual_size;
	for (j=0; j<k_NUM_FACINGS; j++)
	{
		for (i=0; i<s->GetNumFrames(); i++)
		{
			uint32  size            = ssizes[j][i];
			uint8 * CompressedData  = new uint8[size];

			if (m_version>k_SPRITEFILE_VERSION1)
			   ReadData((void *)&actual_size,sizeof(uint32));
			else
			   actual_size = size;

			ReadData((void *)CompressedData, size);

			Pixel16 * ActualData = (Pixel16 *)DeCompressData(CompressedData,size,actual_size);

			delete [] CompressedData;

			spriteutils_ConvertPixelFormat((Pixel16 *)ActualData, s->GetWidth(), s->GetHeight(), actual_size, m_filename);
			s->SetFrameData(j, i, ActualData, actual_size);
		}

		for (i=0; i<s->GetNumFrames(); i++)
		{
			uint32 size = msizes[j][i];
			ActualData= (Pixel16 *) new uint8[size];
			ReadData((void *)ActualData, size);
			spriteutils_ConvertPixelFormat((Pixel16 *)ActualData, s->GetWidth()/2, s->GetHeight()/2, size, m_filename);
			s->SetMiniFrameData(j, i, ActualData, size);
		}
	}

	ScaleLoaded(s);
}

void SpriteFile::SkipFacedSpriteData(void)
{
	uint16		data16;
	ReadData((void *)&data16, sizeof(data16));

	ReadData((void *)&data16, sizeof(data16));

	POINT		points[k_NUM_FACINGS];
	ReadData((void *)points, sizeof(POINT) * k_NUM_FACINGS);

	ReadData((void *)&data16, sizeof(data16));

	uint16		numFrames;
	ReadData((void *)&numFrames, sizeof(numFrames));

	uint16		j;
	std::vector<uint32>	ssizes[k_NUM_FACINGS];
	std::vector<uint32>	msizes[k_NUM_FACINGS];

	for (j=0; j<k_NUM_FACINGS; j++)
	{
		ssizes[j].resize(numFrames);
		msizes[j].resize(numFrames);
		ReadData((uint8 *)&ssizes[j][0], sizeof(uint32) * numFrames);
		ReadData((uint8 *)&msizes[j][0], sizeof(uint32) * numFrames);
	}

	uint16		i;
	for (j=0; j<k_NUM_FACINGS; j++)
	{
		for (i=0; i<numFrames; i++)
		{
			SetFilePos(GetFilePos() + ssizes[j][i]);
		}

		for (i=0; i<numFrames; i++)
		{
			SetFilePos(GetFilePos() + msizes[j][i]);
		}
	}
}

void SpriteFile::ReadFacedSpriteWshadowData(FacedSpriteWshadow *s)
{
	uint16		data16;
	ReadData((void *)&data16, sizeof(data16));
	s->SetWidth(data16);

	ReadData((void *)&data16, sizeof(data16));
	s->SetHeight(data16);

	POINT		points[k_NUM_FACINGS];
	ReadData((void *)points, sizeof(POINT) * k_NUM_FACINGS);
	s->SetHotPoints(points);

	ReadData((void *)&data16, sizeof(data16));
	s->SetFirstFrame(data16);

	ReadData((void *)&data16, sizeof(data16));
	s->AllocateFrameArrays(data16);

	ReadData((void *)&data16, sizeof(data16));
	s->SetHasShadow(data16);

	uint16		j;
	std::vector<uint32>	ssizes[k_NUM_FACINGS];
	std::vector<uint32>	msizes[k_NUM_FACINGS];
	std::vector<uint32>	sh_ssizes[k_NUM_FACINGS];
	std::vector<uint32>	sh_msizes[k_NUM_FACINGS];

	for (j=0; j<k_NUM_FACINGS; j++)
	{
		ssizes[j].resize(s->GetNumFrames());
		msizes[j].resize(s->GetNumFrames());
		ReadData((uint8 *)&ssizes[j][0], sizeof(uint32) * s->GetNumFrames());
		ReadData((uint8 *)&msizes[j][0], sizeof(uint32) * s->GetNumFrames());

		if(s->GetHasShadow())
		{
			sh_ssizes[j].resize(s->GetNumFrames());
			sh_msizes[j].resize(s->GetNumFrames());
			ReadData((uint8 *)&sh_ssizes[j][0], sizeof(uint32) * s->GetNumFrames());
			ReadData((uint8 *)&sh_msizes[j][0], sizeof(uint32) * s->GetNumFrames());
		}
	}

    uint16      i;
	Pixel16	*   data;
	for (j=0; j<k_NUM_FACINGS; j++)
	{
		for (i=0; i<s->GetNumFrames(); i++)
		{
			uint32 size = ssizes[j][i];
			if(size != 0)
			{
				data = (Pixel16 *) new uint8[size];
				ReadData((void *)data, size);
				spriteutils_ConvertPixelFormat((Pixel16 *)data, s->GetWidth(), s->GetHeight(), size, m_filename);
			}
			else
			{
				data = NULL;
			}
			s->SetFrameData(j, i, data, size);
		}

		for (i=0; i<s->GetNumFrames(); i++)
		{
	        uint32  size = msizes[j][i];
			if(size != 0)
			{
				data = (Pixel16 *) new uint8[size];
				ReadData((void *)data, size);
				spriteutils_ConvertPixelFormat((Pixel16 *)data, s->GetWidth()/2, s->GetHeight()/2, size, m_filename);
			}
			else
			{
				data = NULL;
			}
			s->SetMiniFrameData(j, i, data, size);
		}
		if(s->GetHasShadow())
		{

			for (i=0; i<s->GetNumFrames(); i++)
			{
				uint32 size = sh_ssizes[j][i];
				if(size != 0)
				{
					data = (Pixel16 *) new uint8[size];
					ReadData((void *)data, size);
					spriteutils_ConvertPixelFormat((Pixel16 *)data, s->GetWidth(), s->GetHeight(), size, m_filename);
				}
				else
				{
					data = NULL;
				}
				s->SetShadowFrameData(j, i, data, size);
			}

			for (i=0; i<s->GetNumFrames(); i++)
			{
				uint32 size = sh_msizes[j][i];
				if(size != 0)
				{
					data = (Pixel16 *) new uint8[size];
					ReadData((void *)data, size);
					spriteutils_ConvertPixelFormat((Pixel16 *)data, s->GetWidth()/2, s->GetHeight()/2, size, m_filename);
				}
				else
				{
					data = NULL;
				}
				s->SetMiniShadowFrameData(j, i, data, size);
			}
		}
	}

	ScaleLoaded(s);
}

void SpriteFile::ReadSpriteDataGeneralBasic(Sprite **sprite)
{
	uint16		data16;
	ReadData((void *)&data16, sizeof(data16));

	if ((SPRITETYPE)data16 == SPRITETYPE_NORMAL)
	{
		if (*sprite == NULL)
			*sprite = new Sprite;
		(*sprite)->SetType(data16);
		ReadSpriteDataBasic(*sprite);
	}
	else if ((SPRITETYPE)data16 == SPRITETYPE_FACED)
	{
		if (*sprite == NULL)
			*sprite = (Sprite *) new FacedSprite;
		(*sprite)->SetType(data16);
		ReadFacedSpriteDataBasic((FacedSprite *)*sprite);
	}
	else
		Assert(FALSE);

}

void SpriteFile::ReadSpriteDataGeneralFull(Sprite **sprite)
{
	uint16		data16;
	ReadData((void *)&data16, sizeof(data16));

	if ((SPRITETYPE)data16 == SPRITETYPE_NORMAL)
	{
		if (*sprite == NULL)
			*sprite = new Sprite;
		(*sprite)->SetType(data16);
		ReadSpriteDataFull(*sprite);
	}
	else if ((SPRITETYPE)data16 == SPRITETYPE_FACED)
	{
		if (*sprite == NULL)
			*sprite = (Sprite *) new FacedSprite;
		(*sprite)->SetType(data16);
		ReadFacedSpriteDataFull((FacedSprite *)*sprite);
	}
	else
		Assert(FALSE);

}

void SpriteFile::SkipSpriteDataGeneral(void)
{
	uint16		data16;
	ReadData((void *)&data16, sizeof(data16));

	if ((SPRITETYPE)data16 == SPRITETYPE_NORMAL)
	{
		SkipSpriteData();
	}
	else if ((SPRITETYPE)data16 == SPRITETYPE_FACED)
	{
		SkipFacedSpriteData();
	}
	else
		Assert(FALSE);

}

void SpriteFile::ReadSpriteDataGeneral(FacedSpriteWshadow **sprite)
{
	uint16		data16;
	ReadData((void *)&data16, sizeof(data16));

	if ((SPRITETYPE)data16 == SPRITETYPE_FACEDWSHADOW)
	{
		*sprite = new FacedSpriteWshadow;
		(*sprite)->SetType(data16);
		ReadFacedSpriteWshadowData((FacedSpriteWshadow *)*sprite);
	}
	else
		Assert(FALSE);

}

void SpriteFile::ReadUnitMoveDataBasic(UnitSpriteGroup &group, Sprite **sprite, Anim *anim)
{
	if (group.UsesMapMovementPose())
	{
		// Keep the movement poses available for map drawing.
		ReadSpriteDataGeneralFull(sprite);
		group.SetBasicMovementFrame(ReadAnimDataBasic(anim));
	}
	else
	{
		ReadSpriteDataGeneralBasic(sprite);
		ReadAnimDataBasic(anim);
	}
}

uint16 SpriteFile::ReadAnimDataBasic(Anim *a)
{
	ReadAnimDataFull(a);
	if (a->GetNumFrames() == 0)
		return 0;

	const uint16 firstFrame = a->GetFirstFrame();
	a->m_playbackTime = a->GetPlaybackTime() / a->GetNumFrames();
	a->m_numFrames = 1;
	a->m_frames[0] = 0;
	return firstFrame;
}

void SpriteFile::ReadAnimDataFull(Anim *a)
{
	uint16		data16;
	ReadData(&data16, sizeof(data16));
	a->m_type = (ANIMTYPE) data16;

	ReadData(&data16, sizeof(data16));
	a->m_numFrames = data16;

	ReadData(&data16, sizeof(data16));
	a->m_playbackTime = data16;

	ReadData(&data16, sizeof(data16));
	a->m_delay = data16;

	uint16 *    u = a->m_frames;
	if (u == NULL)
		u = new uint16[a->GetNumFrames()];
	ReadData((void *)u, sizeof(uint16) * a->GetNumFrames());
	a->m_frames = u;

	POINT *     p = a->m_moveDeltas;
	if (p == NULL)
		p = new POINT[a->GetNumFrames()];
	ReadData((void *)p, sizeof(POINT) * a->GetNumFrames());
	a->m_moveDeltas = p;

	u = a->m_transparencies;
	if (u == NULL)
		u = new uint16[a->GetNumFrames()];
	ReadData((void *)u, sizeof(uint16) * a->GetNumFrames());
	a->m_transparencies = u;
}

void SpriteFile::SkipAnimData(void)
{
	uint16		data16;
	ReadData(&data16, sizeof(data16));

	uint16		numFrames;
	ReadData(&numFrames, sizeof(numFrames));

	ReadData(&data16, sizeof(data16));
	ReadData(&data16, sizeof(data16));

	SetFilePos(GetFilePos() + sizeof(uint16) * numFrames);
	SetFilePos(GetFilePos() + sizeof(POINT) * numFrames);
	SetFilePos(GetFilePos() + sizeof(uint16) * numFrames);
}

SPRITEFILEERR SpriteFile::Create(SPRITEFILETYPE type,unsigned version,unsigned compression_mode)
{
	MBCHAR			path[_MAX_PATH];

#if defined(__MAKESPR__) || defined(__SPRITETEST__)
	strcpy(path, m_filename);
#else
	MBCHAR fullPath[_MAX_PATH];
	g_civPaths->GetSpecificPath(C3DIR_SPRITES, fullPath, FALSE);
	sprintf(path, "%s%s%s", fullPath, FILE_SEP, m_filename);
#endif

    if (m_file)
    {
        c3files_fclose(m_file);
    }
	m_file = c3files_fopen(C3DIR_DIRECT, path, "wb");
	Assert(m_file != NULL);

	if (m_file == NULL)
		return SPRITEFILEERR_NOCREATE;

	SPRITEFILEERR	err     = WriteData(static_cast<uint32>(k_SPRITEFILE_TAG));
	Assert(err == SPRITEFILEERR_OK);

	m_version = version;
	err  = WriteData(static_cast<uint32>(version));
	Assert(err == SPRITEFILEERR_OK);

	m_spr_compression = compression_mode;

	if (m_version>k_SPRITEFILE_VERSION1)
	{
		err  = WriteData(static_cast<uint32>(m_spr_compression));
		Assert(err == SPRITEFILEERR_OK);
	}

	err = WriteData(static_cast<uint32>(type));
	Assert(err == SPRITEFILEERR_OK);

	return SPRITEFILEERR_OK;
}

SPRITEFILEERR SpriteFile::Write(Sprite *s, Anim *anim)
{
	Anim * writeAnim = anim ? anim : new Anim();

	WriteSpriteData(s);
	WriteAnimData(writeAnim);

	if (!anim) {
		delete writeAnim;
	}

	return SPRITEFILEERR_OK;
}

SPRITEFILEERR SpriteFile::Write(FacedSprite *s, Anim *anim)
{

	WriteFacedSpriteData(s);
	WriteAnimData(anim);

	return SPRITEFILEERR_OK;
}

SPRITEFILEERR SpriteFile::Write(FacedSpriteWshadow *s, Anim *anim)
{

	WriteFacedSpriteWshadowData(s);
	WriteAnimData(anim);

	return SPRITEFILEERR_OK;
}

SPRITEFILEERR SpriteFile::Write(SpriteGroup *s, Anim *anim)
{
	return SPRITEFILEERR_OK;
}




SPRITEFILEERR
SpriteFile::Write_v13(UnitSpriteGroup *s)
{
	long const    start_of_offsets = GetFilePos();

	uint16		i;
	for (i=0; i<UNITACTION_MAX; i++)
		WriteData((uint32)0);

	uint32		offset[UNITACTION_MAX];
	for (i=0; i<UNITACTION_MAX; i++)
	{
		Sprite	* sprite = s->GetGroupSprite((GAME_ACTION) i);

		if (sprite)
		{
			WriteData((uint32)TRUE);

			offset[i] = static_cast<size_t>(GetFilePos());

			switch(sprite->GetType())
			{
			case	SPRITETYPE_NORMAL:
					WriteSpriteData(sprite);
					break;
			case	SPRITETYPE_FACED:
					WriteFacedSpriteData((FacedSprite *)sprite);
					break;
			default:
					c3errors_ErrorDialog("SpriteFile", "\"%s\": Bad Sprite Type %d at index %d.",
										 m_filename,sprite->GetType(),i);
			}
			WriteAnimData(s->GetGroupAnim((UNITACTION)i));
		}
		else
		{
			WriteData((uint32)FALSE);
			offset[i] = static_cast<uint32>(-1);
		}
	}

	WriteData((uint16)0);
    WriteData((uint16)0);

	POINT		NoData;
	for(i=0;i<k_NUM_FACINGS;i++)
  		WriteData((uint8 *)&NoData, sizeof(POINT));

	for (i=0; i<UNITACTION_MAX; i++)
		WriteData((uint8 *)s->GetShieldPoints((UNITACTION)i), sizeof(POINT) * k_NUM_FACINGS);

	WriteData((uint16)s->HasDeath());
	WriteData((uint16)s->HasDirectional());

	SetFilePos(start_of_offsets);

	for (i=0; i<UNITACTION_MAX; i++)
		WriteData(offset[i]);

	return SPRITEFILEERR_OK;
}




SPRITEFILEERR
SpriteFile::Write_v20(UnitSpriteGroup *s)
{
	long const    start_of_offsets = GetFilePos();

	int  			offset[ACTION_MAX+1];
	std::fill(offset, offset + ACTION_MAX + 1, -1);

	WriteData((uint8*)offset, sizeof(int) * (ACTION_MAX+1));

	size_t			i;
	for (i=0;i<ACTION_MAX; i++)
	{
		Sprite *    sprite = s->GetGroupSprite((GAME_ACTION)i);

		if (sprite)
		{
			offset[i] = static_cast<size_t>(GetFilePos());

			switch(sprite->GetType())
			{
			case	SPRITETYPE_NORMAL:
					WriteSpriteData(sprite);
					break;
			case	SPRITETYPE_FACED:
					WriteFacedSpriteData((FacedSprite *)sprite);
					break;
			default:
					c3errors_ErrorDialog("SpriteFile", "\"%s\": Bad Sprite Type %d at index %d.",
										 m_filename,sprite->GetType(),i);
			}

			WriteAnimData(s->GetGroupAnim((UNITACTION)i));
		}
	}

	offset[ACTION_MAX] = static_cast<size_t>(GetFilePos());

	for (i=0; i<UNITACTION_MAX; i++)
		WriteData((uint8 *)s->GetShieldPoints((UNITACTION)i), sizeof(POINT) * k_NUM_FACINGS);

	WriteData((uint16)s->HasDeath());
	WriteData((uint16)s->HasDirectional());

	SetFilePos(start_of_offsets);

	WriteData((uint8*)offset, sizeof(int) * (ACTION_MAX+1));

	return SPRITEFILEERR_OK;
}




SPRITEFILEERR SpriteFile::Write(UnitSpriteGroup *s)
{
	switch(m_version)
	{
	case	k_SPRITEFILE_VERSION1:
	case	k_SPRITEFILE_VERSION2:
			return Write_v20(s);

	case	k_SPRITEFILE_VERSION0:
	default:
			return Write_v13(s);
	}
}








































































SPRITEFILEERR SpriteFile::Write(EffectSpriteGroup *s)
{
	Anim		*anim;

	Sprite *    sprite = s->GetGroupSprite((GAME_ACTION)EFFECTACTION_PLAY);
	WriteData((uint32)(sprite != NULL));
	if (sprite != NULL)
	{
		WriteSpriteData(sprite);
		anim = s->GetGroupAnim((GAME_ACTION)EFFECTACTION_PLAY);
		WriteData((uint32)(anim != NULL));
		if (anim != NULL)
		{
			WriteAnimData(anim);
		}
	}

	sprite = s->GetGroupSprite((GAME_ACTION)EFFECTACTION_FLASH);
	WriteData((uint32)(sprite != NULL));
	if (sprite != NULL)
	{
		WriteSpriteData(sprite);
		anim = s->GetGroupAnim((GAME_ACTION)EFFECTACTION_FLASH);
		WriteData((uint32)(anim != NULL));
		if (anim != NULL)
		{
			WriteAnimData(anim);
		}
	}

	return SPRITEFILEERR_OK;
}

SPRITEFILEERR SpriteFile::Write(GoodSpriteGroup *s)
{
	uint16		i;
	uint32		offset[GOODACTION_MAX];

	for (i=0; i<GOODACTION_MAX; i++)
	{
		WriteData((uint32)0);
	}

	for (i=0; i<GOODACTION_MAX; i++)
	{
		Sprite *    sprite = s->GetGroupSprite((GAME_ACTION)i);
		if (sprite != NULL)
		{

			WriteData((uint32)TRUE);

			offset[i] = static_cast<size_t>(GetFilePos());

			WriteSpriteData(sprite);
			WriteAnimData(s->GetGroupAnim((GAME_ACTION)i));

		}
		else
		{

			WriteData((uint32)FALSE);
			offset[i] = static_cast<uint32>(-1);
		}

	}

	SetFilePos(k_SPRITEFILE_HEADER_SIZE);

	for (i=0; i<GOODACTION_MAX; i++)
	{
		WriteData(offset[i]);
	}

	return SPRITEFILEERR_OK;
}

SPRITEFILEERR SpriteFile::Write(CitySpriteGroup *s, Anim *anim)
{
	return SPRITEFILEERR_OK;
}

SPRITEFILEERR SpriteFile::CloseWrite()
{
	if (m_file)
    {
        c3files_fclose(m_file);
        m_file = NULL;
    }

	return SPRITEFILEERR_OK;
}


SPRITEFILEERR SpriteFile::Open(SPRITEFILETYPE *type)
{
	if (m_file)
    {
        c3files_fclose(m_file);
    }
    m_file = c3files_fopen(C3DIR_SPRITES, m_filename, "rb");

//	Assert(m_file != NULL);
	if (m_file == NULL) return SPRITEFILEERR_NOOPEN;

	uint32			data;
	SPRITEFILEERR	err = ReadData((void *)&data, sizeof(data));

	if (data != k_SPRITEFILE_TAG)
	{
		// c3errors_ErrorDialog(m_filename, "SpriteFile: BAD FILE.  Looking for valid SPR.");
		// return SPRITEFILEERR_BADTAG;
		fprintf(stderr, "%s L%d: %s SpriteFile: k_SPRITEFILE_TAG wrong!\n", __FILE__, __LINE__, m_filename);
	}

	err = ReadData((void *)&data, sizeof(data));

	m_version = data;
	switch(m_version)
	{
	   case k_SPRITEFILE_VERSION2:
			err = ReadData((void *)&data, sizeof(data));
			m_spr_compression = data;
			m_spr_compression = SPRDATA_LZW1;

	   case k_SPRITEFILE_VERSION0:
	   case k_SPRITEFILE_VERSION1:
			break;

	   default:
		c3errors_ErrorDialog("SpriteFile", "\"%s\": Bad Sprite File Version %d.%d.",
						   	 m_filename,(data >> 16), data & 0x0000FFFF);
		return SPRITEFILEERR_BADVERSION;

	}

	err = ReadData((void *)&data, sizeof(data));
	Assert(err == SPRITEFILEERR_OK);
	*type = (SPRITEFILETYPE)data;

	return SPRITEFILEERR_OK;
}

SPRITEFILEERR SpriteFile::Read(Sprite **s, Anim **anim)
{
	uint32			soffset=0, aoffset=0;

	ReadData((void *)&soffset, sizeof(soffset));
	ReadData((void *)&aoffset, sizeof(aoffset));

	*s = new Sprite;
	ReadSpriteDataFull(*s);

	*anim = new Anim;
	ReadAnimDataFull(*anim);

	return SPRITEFILEERR_OK;
}

SPRITEFILEERR SpriteFile::Read(FacedSprite **s, Anim **anim)
{
	uint32			soffset=0, aoffset=0;

	ReadData((void *)&soffset, sizeof(soffset));
	ReadData((void *)&aoffset, sizeof(aoffset));

	*s = new FacedSprite;
	ReadFacedSpriteDataFull(*s);

	*anim = new Anim;
	ReadAnimDataFull(*anim);

	return SPRITEFILEERR_OK;
}

SPRITEFILEERR SpriteFile::Read(FacedSpriteWshadow **s, Anim **anim)
{
	uint32			soffset=0, aoffset=0;

	ReadData((void *)&soffset, sizeof(soffset));
	ReadData((void *)&aoffset, sizeof(aoffset));

	*s = new FacedSpriteWshadow;
	ReadFacedSpriteWshadowData(*s);

	*anim = new Anim;
	ReadAnimDataFull(*anim);

	return SPRITEFILEERR_OK;
}

SPRITEFILEERR SpriteFile::Read(SpriteGroup **s, Anim **anim)
{
	return SPRITEFILEERR_OK;
}


SPRITEFILEERR
SpriteFile::ReadBasic_v13(UnitSpriteGroup *s)
{
	uint16	i;
	uint32	data32;

	for (i=0; i<UNITACTION_MAX; i++)
	{
		ReadData((void *)&data32, sizeof(data32));
	}

	for (i=0; i<UNITACTION_MAX; i++)
	{
		Sprite		*sprite;

		ReadData((void *)&data32, sizeof(data32));

		if (data32) {
			if (i==UNITACTION_MOVE) {
				sprite = s->GetGroupSprite((GAME_ACTION)i);
				Anim *anim = s->GetGroupAnim((GAME_ACTION)i);

				if (anim == NULL)
					anim = new Anim;

				ReadUnitMoveDataBasic(*s, &sprite, anim);
				s->SetGroupSprite((GAME_ACTION)i, sprite);
				s->SetGroupAnim((GAME_ACTION)i, anim);
			} else
			if (i==UNITACTION_IDLE) {
				if (g_theProfileDB && g_theProfileDB->IsUnitAnim()) {

					sprite = s->GetGroupSprite((GAME_ACTION)i);
					ReadSpriteDataGeneralFull(&sprite);
					s->SetGroupSprite((GAME_ACTION)i, sprite);

					Anim *anim = s->GetGroupAnim((GAME_ACTION)i);
					if (anim == NULL)
						anim = new Anim;
					ReadAnimDataFull(anim);
					s->SetGroupAnim((GAME_ACTION)i, anim);
				} else {

					sprite = s->GetGroupSprite((GAME_ACTION)i);
					ReadSpriteDataGeneralBasic(&sprite);
					s->SetGroupSprite((GAME_ACTION)i, sprite);

					Anim *anim = s->GetGroupAnim((GAME_ACTION)i);
					if (anim == NULL)
						anim = new Anim;
					ReadAnimDataBasic(anim);

					s->SetGroupAnim((GAME_ACTION)i, anim);
				}
			} else {















				SkipSpriteDataGeneral();
				s->SetGroupSprite((GAME_ACTION)i, NULL);

				SkipAnimData();
				s->SetGroupAnim((GAME_ACTION)i, NULL);
			}
		}
	}

	uint16	data16;
	ReadData((void *)&data16, sizeof(uint16));

	POINT		pointBuffer[k_NUM_FACINGS];
 	for (i=0; i<k_NUM_FIREPOINTS; i++)
 	{
 		ReadData((void *)pointBuffer, sizeof(POINT) * k_NUM_FACINGS);

 	}

	ReadData((void *)&data16, sizeof(uint16));

	for (i=0; i<k_NUM_FIREPOINTS; i++)
	{
		ReadData((void *)pointBuffer, sizeof(POINT) * k_NUM_FACINGS);

	}

	ReadData((void *)pointBuffer, sizeof(POINT) * k_NUM_FACINGS);


	for (i=0; i<UNITACTION_MAX; i++)
	{
		ReadData((void *)pointBuffer, sizeof(POINT) * k_NUM_FACINGS);
		memcpy(s->GetShieldPoints((UNITACTION)i), pointBuffer, sizeof(POINT) * k_NUM_FACINGS);
	}
	ScaleShieldPoints(s);

	ReadData((void *)&data16, sizeof(uint16));
	s->SetHasDeath(0 != data16);

	ReadData((void *)&data16, sizeof(uint16));
	s->SetHasDirectional(0 != data16);

	return SPRITEFILEERR_OK;
}


SPRITEFILEERR
SpriteFile::ReadBasic_v20(UnitSpriteGroup *s)
{
	int     offsets[ACTION_MAX+1];
	ReadData((void *)offsets, sizeof(int) * (ACTION_MAX+1));

	int		i;
	for (i=0; i<ACTION_MAX; i++)
	{
	  s->SetGroupSprite((GAME_ACTION)i,NULL);
	  s->SetGroupAnim  ((GAME_ACTION)i,NULL);
	}


	Sprite		*sprite;
	Anim		*anim;

    if(offsets[UNITACTION_IDLE]>0)
	{

 		SetFilePos(offsets[UNITACTION_IDLE]);

		sprite = s->GetGroupSprite((GAME_ACTION)UNITACTION_IDLE);
		anim   = s->GetGroupAnim  ((GAME_ACTION)UNITACTION_IDLE);

		if(	anim == NULL)
			anim = new Anim;

#ifdef __MAKESPR__
	   ReadSpriteDataGeneralBasic(&sprite);
	   ReadAnimDataBasic(anim);
#else
		if (g_theProfileDB && g_theProfileDB->IsUnitAnim())
		{
			ReadSpriteDataGeneralFull(&sprite);
			ReadAnimDataFull(anim);
		}
		else
		{
			ReadSpriteDataGeneralBasic(&sprite);
			ReadAnimDataBasic(anim);
		}
#endif
	    s->SetGroupSprite((GAME_ACTION)UNITACTION_IDLE,sprite);
	    s->SetGroupAnim  ((GAME_ACTION)UNITACTION_IDLE,anim);
	}

	if(offsets[UNITACTION_MOVE]>0)
	{

 		SetFilePos(offsets[UNITACTION_MOVE]);

		sprite = s->GetGroupSprite((GAME_ACTION)UNITACTION_MOVE);
		anim   = s->GetGroupAnim  ((GAME_ACTION)UNITACTION_MOVE);

		if(	anim == NULL)
			anim = new Anim;

		 ReadUnitMoveDataBasic(*s, &sprite, anim);

	     s->SetGroupSprite((GAME_ACTION)UNITACTION_MOVE,sprite);
	     s->SetGroupAnim  ((GAME_ACTION)UNITACTION_MOVE,anim);
	}

	SetFilePos(offsets[ACTION_MAX]);

	for (i=0; i<UNITACTION_MAX; i++)
		ReadData((void *)s->GetShieldPoints((UNITACTION)i), sizeof(POINT) * k_NUM_FACINGS);
	ScaleShieldPoints(s);

	uint16	data16;
	ReadData((void *)&data16, sizeof(uint16));
	s->SetHasDeath(0 != data16);

	ReadData((void *)&data16, sizeof(uint16));
	s->SetHasDirectional(0 != data16);

	return SPRITEFILEERR_OK;
}

SPRITEFILEERR
SpriteFile::ReadBasic(UnitSpriteGroup *s)
{
	switch(m_version)
	{
	case	k_SPRITEFILE_VERSION1:
	case	k_SPRITEFILE_VERSION2:
			return ReadBasic_v20(s);
			break;

	case	k_SPRITEFILE_VERSION0:
	default:
			return ReadBasic_v13(s);
	}
}

SPRITEFILEERR SpriteFile::ReadFull_v13(UnitSpriteGroup *s)
{
	uint16	i;
	uint32	data32;

	for (i=0; i<UNITACTION_MAX; i++)
	{
		ReadData((void *)&data32, sizeof(data32));
	}

	for (i=0; i<UNITACTION_MAX; i++)
	{

		ReadData((void *)&data32, sizeof(data32));
		if (data32)
		{
		    Sprite *    sprite = s->GetGroupSprite((GAME_ACTION)i);

			ReadSpriteDataGeneralFull(&sprite);
			s->SetGroupSprite((GAME_ACTION)i, sprite);

			Anim *anim = s->GetGroupAnim((GAME_ACTION)i);

			if (anim== NULL) {
				anim = new Anim;
			}
			ReadAnimDataFull(anim);
			s->SetGroupAnim((GAME_ACTION)i, anim);
		}
	}

	uint16	data16;
	ReadData((void *)&data16, sizeof(uint16));

	POINT		pointBuffer[k_NUM_FACINGS];
	for (i=0; i<k_NUM_FIREPOINTS; i++)
	{
		ReadData((void *)pointBuffer, sizeof(POINT) * k_NUM_FACINGS);

	}

	ReadData((void *)&data16, sizeof(uint16));

	for (i=0; i<k_NUM_FIREPOINTS; i++)
	{
		ReadData((void *)pointBuffer, sizeof(POINT) * k_NUM_FACINGS);

	}

	ReadData((void *)pointBuffer, sizeof(POINT) * k_NUM_FACINGS);


	for (i=0; i<UNITACTION_MAX; i++)
	{
		ReadData((void *)pointBuffer, sizeof(POINT) * k_NUM_FACINGS);
		memcpy(s->GetShieldPoints((UNITACTION)i), pointBuffer, sizeof(POINT) * k_NUM_FACINGS);
	}
	ScaleShieldPoints(s);

	ReadData((void *)&data16, sizeof(uint16));
	s->SetHasDeath(0 != data16);

	ReadData((void *)&data16, sizeof(uint16));
	s->SetHasDirectional(0 != data16);

	return SPRITEFILEERR_OK;
}

SPRITEFILEERR SpriteFile::ReadFull_v20(UnitSpriteGroup *s)
{
	int     offsets[ACTION_MAX+1];
	ReadData((void *)offsets, sizeof(offsets));

	uint16 i;
	for(i = 0; i<ACTION_MAX; i++)
	{
		if (offsets[i]>0)
		{
			Sprite *    sprite  = s->GetGroupSprite((GAME_ACTION)i);

			ReadSpriteDataGeneralFull(&sprite);

			s->SetGroupSprite((GAME_ACTION)i, sprite);

			Anim *      anim    = s->GetGroupAnim((GAME_ACTION)i);

			if (anim== NULL) {
				anim = new Anim;
			}
			ReadAnimDataFull(anim);
			s->SetGroupAnim((GAME_ACTION)i, anim);
		}
	}

	for (i=0; i<UNITACTION_MAX; i++)
		ReadData((void *)s->GetShieldPoints((UNITACTION)i), sizeof(POINT) * k_NUM_FACINGS);
	ScaleShieldPoints(s);

	uint16 data16;
	ReadData((void *)&data16, sizeof(uint16));
	s->SetHasDeath(0 != data16);

	ReadData((void *)&data16, sizeof(uint16));
	s->SetHasDirectional(0 != data16);

	return SPRITEFILEERR_OK;
}




SPRITEFILEERR SpriteFile::ReadFull(UnitSpriteGroup *s)
{
	switch(m_version)
	{
	case	k_SPRITEFILE_VERSION1:
	case	k_SPRITEFILE_VERSION2:
			return ReadFull_v20(s);
			break;

	case	k_SPRITEFILE_VERSION0:
	default:
			return ReadFull_v13(s);
	}
}




SPRITEFILEERR
SpriteFile::ReadIndexed_v13(UnitSpriteGroup *s,GAME_ACTION action)
{
	uint32		offsets[ACTION_MAX+1];
	uint32		data32 = static_cast<uint32>(GetFilePos());
	SetFilePos(offsets[action]-(action+1)*sizeof(uint32));
	ReadData((void *)&data32, sizeof(data32));

	if (data32)
	{
		Sprite * sprite = s->GetGroupSprite(action);

		ReadSpriteDataGeneralFull(&sprite);
		s->SetGroupSprite(action, sprite);

		Anim *  anim = s->GetGroupAnim(action);

		if (anim== NULL)
			anim = new Anim;

		ReadAnimDataFull(anim);
		s->SetGroupAnim(action, anim);
	}

	uint16	data16;
	ReadData((void *)&data16, sizeof(uint16));

	POINT		pointBuffer[k_NUM_FACINGS];
	uint16	i;

	for (i=0; i<k_NUM_FIREPOINTS; i++)
	{
		ReadData((void *)pointBuffer, sizeof(POINT) * k_NUM_FACINGS);

	}

	ReadData((void *)&data16, sizeof(uint16));

	for (i=0; i<k_NUM_FIREPOINTS; i++)
	{
		ReadData((void *)pointBuffer, sizeof(POINT) * k_NUM_FACINGS);

	}

	ReadData((void *)pointBuffer, sizeof(POINT) * k_NUM_FACINGS);


	for (i=0; i<UNITACTION_MAX; i++)
	{
		ReadData((void *)pointBuffer, sizeof(POINT) * k_NUM_FACINGS);
		POINT *	thePoints = s->GetShieldPoints((UNITACTION)i);
		memcpy(thePoints, pointBuffer, sizeof(POINT) * k_NUM_FACINGS);
	}
	ScaleShieldPoints(s);

	ReadData((void *)&data16, sizeof(uint16));
	s->SetHasDeath(0 != data16);

	ReadData((void *)&data16, sizeof(uint16));
	s->SetHasDirectional(0 != data16);

	return SPRITEFILEERR_OK;
}




SPRITEFILEERR
SpriteFile::ReadIndexed_v20(UnitSpriteGroup *s,GAME_ACTION action)
{
	int     offsets[ACTION_MAX];
    ReadData((void *)offsets, sizeof(int) * (ACTION_MAX+1));

    if (offsets[action]>0)
	{
		Sprite *    sprite  = s->GetGroupSprite(action);
		Anim *      anim    = s->GetGroupAnim(action);

		if (anim== NULL)
			anim = new Anim;

		ReadSpriteDataGeneralFull(&sprite);
	    ReadAnimDataFull(anim);

		s->SetGroupSprite(action, sprite);
		s->SetGroupAnim  (action, anim);
	}

	SetFilePos(offsets[ACTION_MAX]);

	for (size_t i = 0; i < UNITACTION_MAX; ++i)
	{
		ReadData((void *)s->GetShieldPoints((UNITACTION)i), sizeof(POINT) * k_NUM_FACINGS);
	ScaleShieldPoints(s);
	}

	uint16	data16;
	ReadData((void *)&data16, sizeof(uint16));
	s->SetHasDeath(0 != data16);

	ReadData((void *)&data16, sizeof(uint16));
	s->SetHasDirectional(0 != data16);

	return SPRITEFILEERR_OK;
}





SPRITEFILEERR SpriteFile::ReadIndexed(UnitSpriteGroup *s,GAME_ACTION action)
{
	switch(m_version)
	{
	case	k_SPRITEFILE_VERSION1:
	case	k_SPRITEFILE_VERSION2:
			return ReadIndexed_v20(s,action);
			break;

	case	k_SPRITEFILE_VERSION0:
	default:
			return ReadFull_v13(s);
	}
}




















































SPRITEFILEERR SpriteFile::Read(EffectSpriteGroup *s)
{
	uint32	data32;

	Sprite	*sprite = NULL;
	Anim	*anim;

	ReadData((void *)&data32, sizeof(data32));
	if (data32) {
		ReadSpriteDataGeneralFull(&sprite);
		s->SetGroupSprite((GAME_ACTION)EFFECTACTION_PLAY, sprite);

		ReadData((void *)&data32, sizeof(data32));
		if(data32) {
			anim = new Anim;
			ReadAnimDataFull(anim);
			s->SetGroupAnim((GAME_ACTION)EFFECTACTION_PLAY, anim);
		}
	}

	sprite = NULL;

	ReadData((void *)&data32, sizeof(data32));
	if (data32) {
		ReadSpriteDataGeneralFull(&sprite);
		s->SetGroupSprite((GAME_ACTION)EFFECTACTION_FLASH, sprite);

		ReadData((void *)&data32, sizeof(data32));
		if(data32) {
			anim = new Anim;
			ReadAnimDataFull(anim);
			s->SetGroupAnim((GAME_ACTION)EFFECTACTION_FLASH, anim);
		}
	}

	return SPRITEFILEERR_OK;
}

SPRITEFILEERR SpriteFile::ReadBasic(GoodSpriteGroup *s)
{
	uint16	i;
	uint32	data32;

	for (i=0; i<GOODACTION_MAX; i++)
	{
		ReadData((void *)&data32, sizeof(data32));
	}

	for (i=0; i<GOODACTION_MAX; i++)
	{
		ReadData((void *)&data32, sizeof(data32));
		if (data32)
		{
		    Sprite * sprite = s->GetGroupSprite((GAME_ACTION)i);
			ReadSpriteDataGeneralBasic(&sprite);
			s->SetGroupSprite((GAME_ACTION)i, sprite);

			Anim *anim = s->GetGroupAnim((GAME_ACTION)i);
			if (anim == NULL)
				anim = new Anim;

			ReadAnimDataBasic(anim);
			s->SetGroupAnim((GAME_ACTION)i, anim);
		}
	}

	return SPRITEFILEERR_OK;
}

SPRITEFILEERR SpriteFile::ReadFull(GoodSpriteGroup *s)
{
	uint16	i;
	uint32	data32;

	for (i=0; i<GOODACTION_MAX; i++)
	{
		ReadData((void *)&data32, sizeof(data32));
	}

	for (i=0; i<GOODACTION_MAX; i++)
	{
		ReadData((void *)&data32, sizeof(data32));
		if (data32)
		{
    		Sprite * sprite = s->GetGroupSprite((GAME_ACTION)i);
			ReadSpriteDataGeneralFull(&sprite);
			s->SetGroupSprite((GAME_ACTION)i, sprite);

			Anim *anim = s->GetGroupAnim((GAME_ACTION)i);
			if (anim == NULL)
				anim = new Anim;

			ReadAnimDataFull(anim);
			s->SetGroupAnim((GAME_ACTION)i, anim);
		}
	}

	return SPRITEFILEERR_OK;
}


SPRITEFILEERR SpriteFile::ReadIndexed(GoodSpriteGroup *s,GAME_ACTION index)
{
	uint32 	offsets[GOODACTION_MAX];
	for (int i = 0; i < GOODACTION_MAX; i++)
		ReadData((void *)&(offsets[i]), sizeof(uint32));

	SetFilePos(GetFilePos()+offsets[index]);

	uint32	data32;
	ReadData((void *)&data32, sizeof(data32));

	if (data32)
	{
		Sprite * sprite = s->GetGroupSprite(index);
		ReadSpriteDataGeneralFull(&sprite);
		s->SetGroupSprite(index, sprite);

		Anim *anim = s->GetGroupAnim(index);

		if (anim == NULL)
			anim = new Anim;

		ReadAnimDataFull(anim);
		s->SetGroupAnim(index, anim);
	}

	return SPRITEFILEERR_OK;
}




SPRITEFILEERR SpriteFile::Read(CitySpriteGroup **s, Anim **anim)
{
	return SPRITEFILEERR_OK;
}

SPRITEFILEERR SpriteFile::CloseRead()
{
	if (m_file)
    {
        c3files_fclose(m_file);
        m_file = NULL;
    }

	return SPRITEFILEERR_OK;
}

SPRITEFILEERR SpriteFile::WriteData(uint8 *data, size_t bytes)
{
	size_t	countWritten = c3files_fwrite(data, 1, bytes, m_file);
	Assert(countWritten == bytes);

    return (countWritten == bytes) ? SPRITEFILEERR_OK : SPRITEFILEERR_WRITEERR;
}

SPRITEFILEERR SpriteFile::WriteData(sint16 data)
{
	size_t  countWritten = c3files_fwrite((void *)&data, 1, 2, m_file);
	Assert(countWritten == 2);

    return (countWritten == 2) ? SPRITEFILEERR_OK : SPRITEFILEERR_WRITEERR;
}

SPRITEFILEERR SpriteFile::WriteData(uint16 data)
{
	size_t	countWritten = c3files_fwrite((void *)&data, 1, 2, m_file);
	Assert(countWritten == 2);

    return (countWritten == 2) ? SPRITEFILEERR_OK : SPRITEFILEERR_WRITEERR;
}

SPRITEFILEERR SpriteFile::WriteData(sint32 data)
{
	size_t	countWritten = c3files_fwrite((void *)&data, 1, 4, m_file);
	Assert(countWritten == 4);

    return (countWritten == 4) ? SPRITEFILEERR_OK : SPRITEFILEERR_WRITEERR;
}

SPRITEFILEERR SpriteFile::WriteData(uint32 data)
{
	size_t	countWritten = c3files_fwrite((void *)&data, 1, 4, m_file);
	Assert(countWritten == 4);

	return (countWritten == 4) ? SPRITEFILEERR_OK : SPRITEFILEERR_WRITEERR;
}

SPRITEFILEERR SpriteFile::ReadData(void *data, size_t bytes)
{
	size_t	countRead = c3files_fread(data, 1, bytes, m_file);
	if (countRead != bytes)
	{
		// bytes is itself derived from a size table read moments earlier
		// from the same file, so this means fewer bytes are actually on
		// disk than the file's own header claims - log which sprite file
		// so other truncated/corrupt assets can be identified too.
		DPRINTF(k_DBG_FIX,
			("SpriteFile::ReadData: short read (%u of %u bytes) - file %s\n",
			 static_cast<unsigned>(countRead), static_cast<unsigned>(bytes), m_filename));
	}
	Assert(countRead == bytes);

	return (countRead == bytes) ? SPRITEFILEERR_OK : SPRITEFILEERR_READERR;
}

long SpriteFile::GetFilePos(void)
{
	sint32	err = c3files_fgetpos(m_file, &m_filePos);
	Assert(err == 0);

#ifdef WIN32
	return static_cast<long>(m_filePos);
#elif defined(LINUX)
	return m_filePos.__pos;
#endif
}

void SpriteFile::SetFilePos(long pos)
{
	fpos_t		filePos;
	sint32		err;

#ifdef WIN32
	filePos = pos;
#elif defined(LINUX)
	err = c3files_fgetpos(m_file, &filePos);
	Assert(err == 0);
	filePos.__pos = pos;
#endif

	err = c3files_fsetpos(m_file, &filePos);
	Assert(err == 0);
}




uint8 *
SpriteFile::CompressData  (void *Data, size_t &DataLen)
{
	uint8 *ReturnVal=NULL;

	switch(m_spr_compression)
	{

	case	SPRDATA_REGULAR:
			ReturnVal = CompressData_Default(Data,DataLen);
			break;

	case	SPRDATA_LZW1:
			ReturnVal = CompressData_LZW1(Data,DataLen);
			break;

	default:

		DataLen = 0;
		c3errors_ErrorDialog("SpriteFile: ", "Bad Compression Mode %d",m_spr_compression);
	};

	return ReturnVal;
}

uint8 *
SpriteFile::DeCompressData(void *Data, size_t CompressedLen, size_t ActualLen)
{
	uint8 *ReturnVal = (uint8 *)Data;

	switch(m_spr_compression)
	{

	case	SPRDATA_REGULAR:
			ReturnVal = DeCompressData_Default(Data,CompressedLen,ActualLen);
			break;

	case	SPRDATA_LZW1:
			ReturnVal = DeCompressData_LZW1(Data,CompressedLen,ActualLen);
			break;

	default:

		c3errors_ErrorDialog("SpriteFile:", "Bad Compression Mode %d",m_spr_compression);
	};

	return ReturnVal;
}




uint8 *
SpriteFile::CompressData_Default  (void *Data, size_t &DataLen)
{
	uint8 *ReturnVal = new uint8[DataLen];

	memcpy((void *)ReturnVal,Data,DataLen);

  return ReturnVal;
}

uint8 *
SpriteFile::DeCompressData_Default(void *Data, size_t CompressedLen, size_t ActualLen)
{
  uint8 *ReturnVal = new uint8[ActualLen];

  if (ActualLen > CompressedLen)
  {
	// SPRDATA_REGULAR means uncompressed, so ActualLen should always
	// equal CompressedLen - a corrupt/truncated sprite file can claim
	// a larger decompressed size than the data it actually shipped,
	// which would read past Data (only CompressedLen bytes) here.
	DPRINTF(k_DBG_FIX,
		("SpriteFile::DeCompressData_Default: decompressed size %u exceeds compressed size %u - file %s\n",
		 static_cast<unsigned>(ActualLen), static_cast<unsigned>(CompressedLen), m_filename));
	Assert(ActualLen <= CompressedLen);
	memcpy((void *)ReturnVal,Data,CompressedLen);
	memset((void *)(ReturnVal + CompressedLen), 0, ActualLen - CompressedLen);
	return ReturnVal;
  }

  memcpy((void *)ReturnVal,Data,ActualLen);

  return ReturnVal;
}














uint8 *
SpriteFile::CompressData_LZW1(void *Data, size_t &DataLen)
{
 uint8  *p_src_first=(uint8 *)Data;
 uint8  *p_dst_first=(uint8 *)g_compression_buff;

 size_t  src_len=DataLen;
 size_t     p_dst_len=COM_BUFF_SIZE;

 uint8 *p_src=p_src_first,*p_dst=p_dst_first;
 uint8 *p_src_post=p_src_first+src_len,*p_dst_post=p_dst_first+src_len;
 uint8 *p_src_max1=p_src_post-LZW1_ITEMMAX,*p_src_max16=p_src_post-16*LZW1_ITEMMAX;
 uint8 *hash[4096],*p_control;
 uint16 control=0,control_bits=0;

 *p_dst=LZW1_FLAG_COMPRESS;
 p_dst+=LZW1_FLAG_BYTES;
 p_control=p_dst;
 p_dst+=2;

 while (true)
 {
	uint8 *p,*s;
	uint16 unroll=16,len;
	uint32 index;
	size_t offset;

	if (p_dst>p_dst_post)
		goto overrun;

	if (p_src>p_src_max16)
	{
		unroll=1;
		if (p_src>p_src_max1)
		{
			if (p_src==p_src_post)
				break;
			goto literal;
		}
	}

begin_unrolled_loop:

	index=((40543*((((p_src[0]<<4)^p_src[1])<<4)^p_src[2]))>>4) & 0xFFF;

	p=hash[index];
	hash[index]=s=p_src;
	offset=s-p;

	if ((offset>4095) || (p<p_src_first) || (offset==0) || LZW1_PS || LZW1_PS || LZW1_PS)
	{
literal:
		*p_dst++=*p_src++;
		control>>=1;
		control_bits++;
	}
	else
	{
		LZW1_PS || LZW1_PS || LZW1_PS || LZW1_PS || LZW1_PS || LZW1_PS || LZW1_PS ||
		LZW1_PS || LZW1_PS || LZW1_PS || LZW1_PS || LZW1_PS || LZW1_PS || s++;
		len = static_cast<uint16>(s - p_src - 1);
		*p_dst++=(unsigned char)(((offset&0xF00)>>4)+(len-1));
		*p_dst++=(unsigned char)(offset&0xFF);
		 p_src+=len;
		control=(control>>1)|0x8000; control_bits++;
	}


	if (--unroll)
		goto begin_unrolled_loop;

	if (control_bits==16)
	{
		*p_control++ = static_cast<uint8>(control&0xFF);
		*p_control++ = static_cast<uint8>(control>>8);
		p_control    = p_dst;
		p_dst += 2;
		control=control_bits=0;
	}
 }

 control>>=16-control_bits;
 *p_control++ = static_cast<uint8>(control&0xFF);
 *p_control++ = static_cast<uint8>(control>>8);

 if (p_control==p_dst)
	 p_dst-=2;

 p_dst_len=p_dst-p_dst_first;

 goto end_of_compression;

overrun: memcpy(p_dst_first+LZW1_FLAG_BYTES,p_src_first,src_len);

   *p_dst_first=LZW1_FLAG_COPY;
	p_dst_len=src_len+LZW1_FLAG_BYTES;

end_of_compression:

    uint8 * retval  = new uint8[p_dst_len];
    DataLen = p_dst_len;
    memcpy(retval, g_compression_buff, DataLen);

    return retval;
}


uint8 *
SpriteFile::DeCompressData_LZW1(void *Data, size_t CompressedLen, size_t ActualLen)
{
 size_t  src_len=CompressedLen;

 uint8  *ReturnVal  = new uint8[ActualLen];
 uint8  *p_src_first=(uint8 *)Data;
 uint8  *p_dst_first=ReturnVal;

 uint32 loops=0,subloops=0;

 uint16 controlbits=0, control=0;
 uint8 *p_src=p_src_first+LZW1_FLAG_BYTES, *p_dst=p_dst_first,
       *p_src_post=p_src_first+src_len,
       *p_dst_post=p_dst_first+ActualLen;

 if (*p_src_first==LZW1_FLAG_COPY)
 {
	size_t copyLen = src_len-LZW1_FLAG_BYTES;
	if (copyLen > ActualLen)
	{
		// A corrupt/truncated sprite file's raw-copy length can exceed
		// its own header's decompressed size - copying the full amount
		// anyway would write past ReturnVal and corrupt whatever heap
		// object is allocated right after it.
		DPRINTF(k_DBG_FIX,
			("SpriteFile::DeCompressData_LZW1: raw copy length %u exceeds decompressed size %u - file %s\n",
			 static_cast<unsigned>(copyLen), static_cast<unsigned>(ActualLen), m_filename));
		Assert(copyLen <= ActualLen);
		copyLen = ActualLen;
	}
	memcpy(p_dst_first,p_src_first+LZW1_FLAG_BYTES,copyLen);
  	return ReturnVal;
 }

 while (p_src<p_src_post && p_dst<p_dst_post)
 {
	subloops++;

	if(subloops>25)
	{
		loops ++;
		subloops=0;
	}
	if (controlbits==0)
	{
		control=*p_src++;
		control|=(*p_src++)<<8;
		controlbits=16;
	}
    if (control&1)
    {
		uint16  offset  = (*p_src&0xF0)<<4;
		uint16  len     = 1+(*p_src++&0xF);
		offset+=*p_src++&0xFF;
		uint8 * p       = p_dst-offset;

		while (len-- && p_dst<p_dst_post)
			*p_dst++=*p++;
	}
    else
       *p_dst++=*p_src++;

	control>>=1;
	controlbits--;
 }

 if (p_src<p_src_post)
 {
	// The compressed stream still had data once ReturnVal (sized to the
	// file header's claimed decompressed size) was full - a corrupt or
	// truncated sprite file decoded to more bytes than it said it would.
	// Without the p_dst<p_dst_post bound above, this loop would keep
	// writing past ReturnVal's end and corrupt whatever heap object
	// happens to be allocated right after it.
	DPRINTF(k_DBG_FIX,
		("SpriteFile::DeCompressData_LZW1: decompressed output exceeds the expected size %u - file %s\n",
		 static_cast<unsigned>(ActualLen), m_filename));
	Assert(FALSE);
 }

 return ReturnVal;
}
