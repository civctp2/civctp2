//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ header
// Description  : Map file handling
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
// Modifications from the original Activision code:
// - Added comments, updated dependencies, made items private
//
//----------------------------------------------------------------------------
//
/// \file   gs/utility/MapFile.h
/// \brief  Map file handling (declarations)

#ifdef HAVE_PRAGMA_ONCE
#pragma once
#endif

#ifndef __MAPFILE_H__
#define __MAPFILE_H__

//----------------------------------------------------------------------------
// Library dependencies
//----------------------------------------------------------------------------

#include <cstdio>       // FILE
#include <cstring>      // strlen

//----------------------------------------------------------------------------
// Export overview
//----------------------------------------------------------------------------

class MapFile;

//----------------------------------------------------------------------------
// Project dependencies
//----------------------------------------------------------------------------

#include "c3types.h"        // MBCHAR, uintN, sintN
#include "civarchive.h"	    // CivArchive
#include "SavePath.h"
#include "MapText.h"
#include "dbtypes.h"
#include "StrDB.h"          // g_theStringDB

template <class T> class CTPDatabase;

//----------------------------------------------------------------------------
// Class declarations
//----------------------------------------------------------------------------

class MapFile
{
public:
	bool Load(const MBCHAR * filename);
	bool Save(const MBCHAR *filename, const SavePath::Stamp *confirmed = nullptr);

private:
    /// Common part for all information blocks: type and size
    class Chunk
    {
    public:
	    uint32 m_id;
	    uint32 m_size;

	    bool Save(FILE * outfile);
    };

	Chunk       m_chunk;

	bool LoadMap(FILE * infile);
	void LoadCities(const std::vector<MapText::City> &cities);
	void LoadCivilizations(const std::vector<MapText::Civilisation> &civs);

	bool SaveMap(FILE * outfile);
	bool SaveTerrain(FILE *);
	bool SaveTerrainEnv(FILE *);
	bool SaveCities(FILE *);
	bool SaveUnits(FILE *);
	bool SaveImprovements(FILE *);
	bool SaveVision(FILE *file);
	bool SaveAdvances(FILE *file);
	bool SaveHuts(FILE *file);
	bool SaveCivilizations(FILE *file);

	template <class T> bool SaveDBNames(FILE *outfile, uint32 chunkId, CTPDatabase<T> *theDB)
	{
		CivArchive archive;
		archive.SetStore();
		archive.PutSINT32(theDB->NumRecords());

		for (sint32 i = 0; i < theDB->NumRecords(); i++)
        {
			// A translated label cannot identify an object in another language.
			const StringId id = theDB->Get(i)->GetName();
			const char *key = id < 0 ? theDB->Get(i)->GetNameText() : g_theStringDB->GetIdStr(id);
			if (!key || !*key || strlen(key) >= k_MAX_NAME_LEN || !Utf8::Valid(key, strlen(key)))
				return false;
			const uint16 len = static_cast<uint16>(strlen(key));
			archive << len;
			archive.Store((uint8 *)key, len);
		}

		m_chunk.m_id = chunkId;
		m_chunk.m_size = static_cast<uint32>(archive.StreamLen());

		return m_chunk.Save(outfile) &&
               (fwrite(archive.GetStream(), 1, archive.StreamLen(), outfile) ==
                    archive.StreamLen()
               );
	}

};

#endif
