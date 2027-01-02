//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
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
// Compiler flags
//
// - None
//
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - Replaced non-standard sizeof(enum) occurrences
// - Corrected invalid index in LoadAdvances
// - Repaired memory leaks
// - Replaced CIV_INDEX by sint32. (2-Jan-2008 Martin Gühmann)
//
//----------------------------------------------------------------------------
//
/// \file   gs/utility/MapFile.cpp
/// \brief  Map file handling (definitions)

#include "c3.h"
#include "MapFile.h"
#include "MapArchive.h"
#include "StrDB.h"
#include "CivilisationRecord.h"

#include "AdvanceRecord.h"              // g_theAdvanceDB
#include "TerrainRecord.h"
#include "AICause.h"
#include "Cell.h"
#include "cellunitlist.h"
#include "civarchive.h"
#include "Civilisation.h"
#include "CTPDatabase.h"
#include "dbtypes.h"                    // k_MAX_NAME_LEN
#include "director.h"                   // g_director
#include "MessageBoxDialog.h"           // MessageBoxDialog
#include "player.h"                     // g_player
#include "profileDB.h"
#include "TerrainImprovementRecord.h"
#include "TerrImprove.h"
#include "tiledmap.h"
#include "UnitData.h"
#include "UnitRecord.h"
#include "unitutil.h"
#include "Vision.h"
#include "World.h"                      // g_theWorld

namespace
{
// A single outer chunk separates UTF-8 editor maps from the old
// untagged stream. Old readers can skip its entire payload.
const char mapFormat[] = "U8M2";

bool ReadEnvelope(FILE *file, uint32 &size)
{
	char tag[4];
	if (!file || fread(tag, 1, 4, file) != 4 || memcmp(tag, mapFormat, 4) ||
	    fread(&size, sizeof(size), 1, file) != 1 || size < 8 || size > 0x7ffffff7u)
		return false;
	return fseek(file, 0, SEEK_END) == 0 && ftell(file) == static_cast<long>(size) + 8 &&
	       fseek(file, 8, SEEK_SET) == 0;
}

} // namespace

bool MapFile::Chunk::Save(FILE * outfile)
{
	bool res = true;
	if (fwrite((uint8*)&m_id, 1, sizeof(m_id), outfile) != sizeof(m_id))
		res = false;
	fflush(outfile);

	if (fwrite((uint8*)&m_size, 1, sizeof(m_size), outfile) != sizeof(m_size))
		res = false;
	fflush(outfile);

	return res;
}

bool MapFile::Load(const MBCHAR *filename)
{
	if (!filename || !*filename) return false;
	const SavePath path = SavePath::FromUtf8(filename);
	if (!path.IsRegularFile()) return false;
	FILE *infile = path.Open();
	if (!infile) return false;
	const bool loaded = LoadMap(infile);
	fclose(infile);
	if (!loaded) MessageBoxDialog::Information("LOAD_FAILED_TO_LOAD_GAME", nullptr);
	return loaded;
}

bool MapFile::Save(const MBCHAR *filename, const SavePath::Stamp *confirmed)
{
	if (!filename || !*filename) return false;
	const SavePath path = SavePath::FromUtf8(filename);
	SavePath::Stamp target;
	if (!path.Observe(target) || (confirmed && !path.Matches(*confirmed)) ||
	    (target.present && !confirmed))
	{
		MessageBoxDialog::Information("SAVE_NAME_UNAVAILABLE", nullptr);
		return false;
	}
	if (target.present)
	{
		FILE *existing = path.Open();
		uint32 size;
		const bool current = ReadEnvelope(existing, size);
		if (existing) fclose(existing);
		if (!current)
		{
			MessageBoxDialog::Information("SAVE_NAME_UNAVAILABLE", nullptr);
			return false;
		}
	}

	SavePath temporary;
	FILE *out = path.OpenTemporary(temporary);
	uint32 bytes = 0;
	bool ok = out && fwrite(mapFormat, 1, 4, out) == 4 &&
	          fwrite(&bytes, sizeof(bytes), 1, out) == 1 && SaveMap(out);
	if (out)
	{
		const long end = ftell(out);
		if (ok && end > 8 && end <= 0x7fffffffL)
		{
			bytes = static_cast<uint32>(end - 8);
			ok = fseek(out, 4, SEEK_SET) == 0 && fwrite(&bytes, sizeof(bytes), 1, out) == 1;
		}
		else ok = false;
		ok = !ferror(out) && ok;
		ok = fclose(out) == 0 && ok;
		if (ok && path.Matches(target) && temporary.Replace(path)) return true;
		temporary.Remove();
	}
	MessageBoxDialog::Information("SAVE_FAILED_TO_SAVE", nullptr);
	return false;
}

bool MapFile::SaveMap(FILE *outfile)
{
	if(!SaveTerrain(outfile)) return false;
	if(!SaveVision(outfile)) return false;
	if(!SaveTerrainEnv(outfile)) return false;
	if(!SaveUnits(outfile)) return false;
	if(!SaveCities(outfile)) return false;
	if(!SaveImprovements(outfile)) return false;
	if(!SaveAdvances(outfile)) return false;

	if(!SaveHuts(outfile)) return false;
	if (!SaveCivilizations(outfile)) return false;

	return true;
}

bool MapFile::SaveTerrain(FILE *outfile)
{
    Assert(g_theWorld);
    size_t const  xSize = g_theWorld->GetXWidth();
    size_t const  ySize = g_theWorld->GetYHeight();

    m_chunk.m_size      = static_cast<uint32>((xSize * ySize) + sizeof(uint16) * 2);
    m_chunk.m_id        = MapArchive::Tag("TERR");

    uint8 * terrain     = new uint8[xSize * ySize];
    uint8 * tptr        = terrain;
    for (size_t y = 0; y < ySize; ++y)
    {
        for (size_t x = 0; x < xSize; ++x)
        {
            *tptr++ = static_cast<uint8>(g_theWorld->GetCell(x, y)->GetTerrain());
        }
    }

    if (!m_chunk.Save(outfile))
    {
		MessageBoxDialog::Information("Error saving terrain.","ErrSaveTerrain");
		delete [] terrain;
		return false;
    }

    uint16 value        = static_cast<uint16>(xSize);
    if (fwrite(&value, sizeof(value), 1, outfile) != 1)
    {
		MessageBoxDialog::Information("Error saving terrain.","ErrSaveTerrain");
		delete [] terrain;
		return false;
    }

    value = static_cast<uint16>(ySize);
    if (fwrite(&value, sizeof(value), 1, outfile) != 1)
    {
		MessageBoxDialog::Information("Error saving terrain.","ErrSaveTerrain");
		delete [] terrain;
		return false;
    }

    if (fwrite(terrain, 1, xSize * ySize, outfile) != xSize * ySize)
    {
		MessageBoxDialog::Information("Error saving terrain.","ErrSaveTerrain");
		delete [] terrain;
		return false;
    }

    delete [] terrain;
    return true;
}

bool MapFile::SaveTerrainEnv(FILE *outfile)
{
	m_chunk.m_size = ((g_theWorld->GetXWidth() * g_theWorld->GetYHeight()) * sizeof(uint32)) + sizeof(sint16) * 2;
	m_chunk.m_id = MapArchive::Tag("TENV");

	uint32 *env = new uint32[m_chunk.m_size];
	uint32 *eptr = env;
	sint16 x, y;
	for(y = 0; y < g_theWorld->GetYHeight(); y++) {
		for(x = 0; x < g_theWorld->GetXWidth(); x++) {
			*eptr = g_theWorld->GetCell(x, y)->GetEnv();
			eptr++;
		}
	}

    if (!m_chunk.Save(outfile))
    {
		MessageBoxDialog::Information("Error saving terrain env.","ErrSaveTerrainEnv");
		delete [] env;
		return false;
	}

	x = (sint16)g_theWorld->GetXWidth();
	if(fwrite(&x, sizeof(x), 1, outfile) != 1)
	{
		MessageBoxDialog::Information("Error saving terrain env.","ErrSaveTerrainEnv");
		delete [] env;
		return false;
	}

	y = (sint16)g_theWorld->GetYHeight();
	if(fwrite(&y, sizeof(y), 1, outfile) != 1)
	{
		MessageBoxDialog::Information("Error saving terrain env.","ErrSaveTerrainEnv");
		delete [] env;
		return false;
	}

	if(fwrite(env, 1, x * y * sizeof(uint32), outfile) != (uint32)((x * y) * sizeof(uint32)))
    {
		MessageBoxDialog::Information("Error saving terrain env.","ErrSaveTerrainEnv");
		delete [] env;
		return false;
	}

	delete [] env;
	return true;
}

bool MapFile::SaveCities(FILE *outfile)
{
	m_chunk.m_id = MapArchive::Tag("NCTY");
	CivArchive archive;
	archive.SetStore();
	sint32 cityCount = 0;

	sint16 x, y;
	for(y = 0; y < g_theWorld->GetYHeight(); y++) {
		for(x = 0; x < g_theWorld->GetXWidth(); x++) {
			Cell *cell = g_theWorld->GetCell(x, y);
			if (cell->HasCity())
            {
				archive << x;
				archive << y;
				const Unit city = cell->GetCity();
				const char *name = city.GetName();
				if (!name || strlen(name) >= k_MAX_NAME_LEN || !Utf8::Valid(name, strlen(name)))
					return false;
				const uint32 length = static_cast<uint32>(strlen(name) + 1);
				archive << static_cast<sint32>(city.PopCount());
				archive << static_cast<uint64>(city.GetImprovements());
				archive << static_cast<uint64>(city.CD()->GetBuiltWonders());
				archive << static_cast<uint8>(city.GetOwner());
				StringId source = city.CD()->NameSource();
				g_theStringDB->SerializeReference(archive, source);
				archive << length;
				archive.Store((uint8 *)name, length);
				cityCount++;
			}
		}
	}
	if(cityCount < 1) {

		return true;
	}
	m_chunk.m_size = static_cast<uint32>(archive.StreamLen() + sizeof(cityCount));
	if(!m_chunk.Save(outfile))
	{

		MessageBoxDialog::Information("Error saving cities.","ErrSaveCities");
		return false;
	}

	if(fwrite(&cityCount, sizeof(cityCount), 1, outfile) != 1)
	{

		MessageBoxDialog::Information("Error saving cities.","ErrSaveCities");
		return false;
	}

	if(fwrite(archive.GetStream(), 1, archive.StreamLen(), outfile) != archive.StreamLen())
	{

		MessageBoxDialog::Information("Error saving cities.","ErrSaveCities");
		return false;
	}

	return true;
}

bool MapFile::SaveUnits(FILE *outfile)
{
	// Problem with MapArchive::Tag("UTYP") on BigEdian machines
	if(!(SaveDBNames(outfile, MapArchive::Tag("UTYP"), g_theUnitDB)))
	{

		MessageBoxDialog::Information("Error saving units.","ErrSaveUnits");
		return false;
	}

	sint32 numCellsWithUnits = 0;
	CivArchive archive;
	archive.SetStore();

	for (int y = 0; y < g_theWorld->GetYHeight(); y++)
	{
		for (int x = 0; x < g_theWorld->GetXWidth(); x++)
		{
			Cell *cell = g_theWorld->GetCell(x, y);
			CellUnitList *units = cell->UnitArmy();
			if(units)
			{
				archive << static_cast<uint16>(x);
				archive << static_cast<uint16>(y);
				archive << static_cast<uint32>(units->Num());
				for (sint32 i = 0; i < units->Num(); i++)
				{
					archive.PutUINT8((uint8)units->Access(i).GetOwner());
					archive << static_cast<sint32>(units->Access(i).GetType());
				}
				numCellsWithUnits++;
			}
		}
	}

	m_chunk.m_id = MapArchive::Tag("UNIT");
	m_chunk.m_size = static_cast<uint32>(archive.StreamLen() + sizeof(numCellsWithUnits));
	if(!m_chunk.Save(outfile))
	{

		MessageBoxDialog::Information("Error saving units.","ErrSaveUnits");
		return false;
	}

	if(fwrite(&numCellsWithUnits, sizeof(numCellsWithUnits), 1, outfile) != 1)
	{

		MessageBoxDialog::Information("Error saving units.","ErrSaveUnits");
		return false;
	}

	if(fwrite(archive.GetStream(), 1, archive.StreamLen(), outfile) != archive.StreamLen())
	{

		MessageBoxDialog::Information("Error saving units.","ErrSaveUnits");
		return false;
	}

	return true;
}

bool MapFile::SaveImprovements(FILE *outfile)
{

	if(!SaveDBNames(outfile, MapArchive::Tag("ITYP"), g_theTerrainImprovementDB))
	{

		MessageBoxDialog::Information("Error saving improvements.","ErrSaveImprovements");
		return false;
	}

	sint32 numCells = 0;
	CivArchive archive;
	archive.SetStore();

	for (int y = 0; y < g_theWorld->GetYHeight(); y++)
	{
		for (int x = 0; x < g_theWorld->GetXWidth(); x++)
		{
			Cell *cell = g_theWorld->GetCell(x, y);
			if (cell->GetNumBuiltImprovementTypes() > 0)
			{
				archive << static_cast<uint16>(x);
				archive << static_cast<uint16>(y);
				archive.PutUINT8((uint8)cell->GetNumBuiltImprovementTypes());
				for (sint32 i = 0; i < cell->GetNumBuiltImprovementTypes(); i++)
				{
					archive << static_cast<sint32>(cell->GetBuiltImprovementType(i));
				}
				numCells++;
			}
		}
	}

	m_chunk.m_id = MapArchive::Tag("IMPS");
	m_chunk.m_size = static_cast<uint32>(archive.StreamLen() + sizeof(numCells));
	if(!m_chunk.Save(outfile))
	{
		MessageBoxDialog::Information("Error saving improvements.","ErrSaveImprovements");
		return false;
	}

	if(fwrite(&numCells, sizeof(numCells), 1, outfile) != 1)
	{

		MessageBoxDialog::Information("Error saving improvements.","ErrSaveImprovements");
		return false;
	}

	if(fwrite(archive.GetStream(), 1, archive.StreamLen(), outfile) != archive.StreamLen())
	{

		MessageBoxDialog::Information("Error saving improvements.","ErrSaveImprovements");
		return false;
	}

	return true;
}

bool MapFile::SaveVision(FILE *outfile)
{
	m_chunk.m_size = (g_theWorld->GetXWidth() * g_theWorld->GetYHeight() * sizeof(uint16)) + sizeof(sint16) * 2 + sizeof(sint8);
	m_chunk.m_id = MapArchive::Tag("VISN");
	for (uint8 p = 0; p < k_MAX_PLAYERS; p++)
	{
		if(!g_player[p]) continue;

		if(!m_chunk.Save(outfile))
		{

			MessageBoxDialog::Information("Error saving vision.","ErrSaveVision");
			return false;
		}

		if(fwrite(&p, sizeof(uint8), 1, outfile) != 1)
		{

			MessageBoxDialog::Information("Error saving vision.","ErrSaveVision");
			return false;
		}

		sint16 w = (sint16)g_theWorld->GetXWidth();
		sint16 h = (sint16)g_theWorld->GetYHeight();
		if(fwrite(&w, sizeof(sint16), 1, outfile) != 1)
		{

			MessageBoxDialog::Information("Error saving vision.","ErrSaveVision");
			return false;
		}

		if(fwrite(&h, sizeof(sint16), 1, outfile) != 1)
		{

			MessageBoxDialog::Information("Error saving vision.","ErrSaveVision");
			return false;
		}

		for(int x = 0; x < w; x++)
        {
			for(int y = 0; y < h; y++)
            {
				// Scenario map files hold plane 0 vision only (DM-ENG-REQ-018).
				if(fwrite(&g_player[p]->m_vision->Grid(0)[x][y], 1, sizeof(uint16), outfile) != sizeof(uint16))
				{

					MessageBoxDialog::Information("Error saving vision.","ErrSaveVision");
					return false;
				}
			}
		}
	}
	return true;
}

bool MapFile::SaveAdvances(FILE *outfile)
{
    if (!SaveDBNames(outfile, MapArchive::Tag("ATYP"), g_theAdvanceDB))
    {
        MessageBoxDialog::Information("Error saving advances.","ErrSaveAdvances");
        return false;
    }

    m_chunk.m_size = sizeof(uint8) + sizeof(uint16) + g_theAdvanceDB->NumRecords();
    m_chunk.m_id = MapArchive::Tag("PADV");

    uint16 na = static_cast<uint16>(g_theAdvanceDB->NumRecords());

    for (uint8 p = 0; p < k_MAX_PLAYERS; p++)
    {
		if (!g_player[p]) continue;

		if (!m_chunk.Save(outfile))
		{
			MessageBoxDialog::Information("Error saving advances.","ErrSaveAdvances");
			return false;
		}

		if (fwrite(&p, sizeof(uint8), 1, outfile) != 1)
		{
			MessageBoxDialog::Information("Error saving advances.","ErrSaveAdvances");
			return false;
		}

		if (fwrite(&na, sizeof(uint16), 1, outfile) != 1)
		{
			MessageBoxDialog::Information("Error saving advances.","ErrSaveAdvances");
			return false;
		}

            for (sint32 a = 0; a < static_cast<sint32>(na); a++)
            {
			uint8 hasAdv = g_player[p]->HasAdvance(a);
			if (fwrite(&hasAdv, sizeof(uint8), 1, outfile) != 1)
			{
				MessageBoxDialog::Information("Error saving advances.","ErrSaveAdvances");
				return false;
			}
		}
	}

	return true;
}


bool MapFile::SaveHuts(FILE *outfile)
{
	m_chunk.m_size = g_theWorld->GetXWidth() * g_theWorld->GetYHeight() * sizeof(uint8) + sizeof(sint16) * 2;
	m_chunk.m_id = MapArchive::Tag("HUTS");

	uint8 *terrain = new uint8[m_chunk.m_size];
	uint8 *tptr = terrain;
	sint16 x, y;
	MapPoint mappoint;
	uint8 zero = 0;
	uint8 one = 1;
	for (y = 0; y < g_theWorld->GetYHeight(); y++)
    {
		for (x = 0; x < g_theWorld->GetXWidth(); x++)
        {
			mappoint.Set(x,y);
            *tptr++ = g_theWorld->GetGoodyHut(mappoint) ? one : zero;
		}
	}

	if(!m_chunk.Save(outfile)) {
		MessageBoxDialog::Information("Error saving huts.","ErrSaveHuts");
		delete [] terrain;
		return false;
	}

	x = (sint16)g_theWorld->GetXWidth();
	if(fwrite(&x, sizeof(x), 1, outfile) != 1)
	{
		MessageBoxDialog::Information("Error saving huts.","ErrSaveHuts");
		delete [] terrain;
		return false;
	}

	y = (sint16)g_theWorld->GetYHeight();
	if(fwrite(&y, sizeof(y), 1, outfile) != 1)
	{
		MessageBoxDialog::Information("Error saving huts.","ErrSaveHuts");
		delete [] terrain;
		return false;
	}

	if(fwrite(terrain, 1, x * y, outfile) != (uint32)x * y) {
		MessageBoxDialog::Information("Error saving huts.","ErrSaveHuts");
		delete [] terrain;
		return false;
	}

	delete [] terrain;
	return true;
}

bool MapFile::SaveCivilizations(FILE *outfile)
{
	CivArchive archive;
	archive.SetStore();
	for (sint32 i = 0; i < k_MAX_PLAYERS; ++i)
	{
		const Civilisation *civ = g_player[i] ? g_player[i]->m_civilisation : nullptr;
		const uint32 index = civ ? civ->GetCivilisation() : 0;
		const char *leader = civ ? civ->GetData()->LeaderOverride() : "";
		const size_t length = strlen(leader);
		if (length >= k_MAX_NAME_LEN || !Utf8::Valid(leader, length)) return false;
		archive << index;
		archive << static_cast<uint16>(length);
		if (length) archive.Store((uint8 *)leader, static_cast<uint32>(length));
	}
	m_chunk.m_id = MapArchive::Tag("CIVS");
	m_chunk.m_size = static_cast<uint32>(archive.StreamLen());
	return m_chunk.Save(outfile) &&
	       fwrite(archive.GetStream(), 1, m_chunk.m_size, outfile) == m_chunk.m_size;
}

extern sint32 g_isCheatModeOn;
extern void gameinit_ResetMapSize();

namespace
{
template<class T>
std::vector<sint32> ResolveTypes(CTPDatabase<T> *db, const std::vector<std::string> &keys)
{
	std::vector<sint32> result(keys.size(), CTPRecord::INDEX_INVALID);
	for (size_t i = 0; i < keys.size(); ++i)
		db->GetNamedItem(keys[i].c_str(), result[i]);
	return result;
}

void ClearMap()
{
	const sint16 w = g_theWorld->GetXWidth();
	const sint16 h = g_theWorld->GetYHeight();
	sint16 x, y;
	const sint32 wasCheatMode = g_isCheatModeOn;
	g_isCheatModeOn = TRUE;

	for(y = 0; y < h; y++) {
		for(x = 0; x < w; x++) {
			Cell *cell = g_theWorld->GetCell(x,y);
			while(cell->GetNumUnits() > 0) {
				cell->AccessUnit(0).Kill(CAUSE_REMOVE_ARMY_UNKNOWN, -1);
			}

			if(cell->GetCity().m_id != 0) {
				cell->GetCity().Kill(CAUSE_REMOVE_ARMY_UNKNOWN, -1);
			}

			while(cell->GetNumUnfinishedImprovements() > 0) {
				cell->AccessUnfinishedImprovement(0).Kill();
			}

			while(cell->GetNumBuiltImprovementTypes() > 0) {
				cell->RemoveBuiltImprovementType(cell->GetBuiltImprovementType(0));
			}
		}
	}

	sint32 i;
	for(i = 0; i < k_MAX_PLAYERS; i++) {
		if(g_player[i]) {
			g_player[i]->m_vision->SetTheWholeWorldUnexplored();
		}

	}
	g_director->AddCopyVision();
	g_director->CatchUp();

	g_isCheatModeOn = wasCheatMode;
}
} // namespace

bool MapFile::LoadMap(FILE *infile)
{
	// Import edits the current world in place. Decode every block and
	// resolve the keys used by this map before removing a single object.
	MapArchive::Data map;
	{
		uint32 bytes;
		if (!ReadEnvelope(infile, bytes)) return false;
		std::vector<uint8> payload(bytes);
		if (fread(payload.data(), 1, bytes, infile) != bytes) return false;
		const MapArchive::Limits limits = {
			k_MAX_PLAYERS, size_t(g_theCivilisationDB->NumRecords()),
			size_t(g_theTerrainDB->NumRecords()), k_MAX_NAME_LEN, 2 * k_MAP_WRAPAROUND
		};
		if (!map.Read(MapText::Reader(payload.data(), bytes), limits)) return false;
	}

	const auto units = ResolveTypes(g_theUnitDB, map.unitTypes);
	const auto improvements = ResolveTypes(g_theTerrainImprovementDB, map.improvementTypes);
	const auto advances = ResolveTypes(g_theAdvanceDB, map.advanceTypes);
	for (const auto &piece : map.units)
		if (units[piece.type] < 0) return false;
	for (const auto &piece : map.improvements)
		if (improvements[piece.type] < 0) return false;
	for (const auto &list : map.advances)
		for (size_t i = 0; i < list.values.size(); ++i)
			if (list.values[i] && advances[i] < 0) return false;
	for (auto &city : map.cities)
		if (!g_theStringDB->ResolveReference(city.source.data(), city.source.size(), city.localSource))
			return false;

	ClearMap();
	const sint16 w = map.width, h = map.height;
	g_theWorld->Reset(w, h, h % w == 0 ? g_theProfileDB->IsYWrap() : FALSE, g_theProfileDB->IsXWrap());
	for (sint16 y = 0; y < h; ++y)
		for (sint16 x = 0; x < w; ++x)
			g_theWorld->GetCell(x, y)->SetTerrain(map.terrain[y * w + x]);
	gameinit_ResetMapSize();

	// Scenario maps store exploration on plane 0 in column order.
	for (const auto &view : map.vision)
	{
		if (!g_player[view.player]) continue;
		auto grid = g_player[view.player]->m_vision->Grid(0);
		for (sint16 x = 0; x < w; ++x)
			for (sint16 y = 0; y < h; ++y)
				grid[x][y] = view.values[x * h + y] & 0x8000;
		g_director->AddCopyVision();
		g_director->CatchUp();
	}

	for (sint16 y = 0; y < h; ++y)
		for (sint16 x = 0; x < w; ++x)
			g_theWorld->GetCell(x, y)->SetEnv(map.environment[y * w + x] &
			                               ~(k_MASK_ENV_CITY | k_MASK_ENV_CITY_RADIUS));
	for (sint16 y = 0; y < h; ++y)
		for (sint16 x = 0; x < w; ++x)
		{
			Cell *cell = g_theWorld->GetCell(x, y);
			cell->CalcMovementType();
			cell->CalcTerrainMoveCost();
		}
	g_theWorld->NumberContinents();

	for (const auto &piece : map.units)
	{
		Player *owner = g_player[piece.owner];
		if (!owner) continue;
		MapPoint pos(piece.x, piece.y);
		owner->CreateUnit(units[piece.type], pos, Unit(), FALSE, CAUSE_NEW_ARMY_CHEAT);
	}
	LoadCities(map.cities);
	for (const auto &piece : map.improvements)
		g_theWorld->GetCell(piece.x, piece.y)->InsertBuiltImprovementType(improvements[piece.type]);

	for (const auto &list : map.advances)
	{
		Player *player = g_player[list.player];
		if (!player) continue;
		const BOOL disabled = player->m_disableChooseResearch;
		player->m_disableChooseResearch = TRUE;
		for (size_t i = 0; i < list.values.size(); ++i)
			if (list.values[i]) player->m_advances->SetHasAdvance(advances[i]);
		player->m_disableChooseResearch = disabled;
	}
	for (sint16 y = 0; y < h; ++y)
		for (sint16 x = 0; x < w; ++x)
			if (map.huts[y * w + x]) g_theWorld->GetCell(x, y)->CreateGoodyHut();
	LoadCivilizations(map.civilisations);
	return true;
}

void MapFile::LoadCities(const std::vector<MapText::City> &cities)
{
	for (const MapText::City &entry : cities)
	{
		Player *owner = g_player[entry.owner];
		if (!owner) continue;
		const sint32 type = g_theWorld->IsLand(entry.x, entry.y)
		                  ? unitutil_GetLandCity() : unitutil_GetSeaCity();
		MapPoint pos(entry.x, entry.y);
		Unit city = owner->CreateCity(type, pos, CAUSE_NEW_CITY_CHEAT, NULL, -1);
		city.CD()->ChangePopulation(entry.population - city.CD()->PopCount());
		city.CD()->SetImprovements(entry.improvements);
		city.CD()->SetWonders(entry.wonders);
		city.CD()->SetName(entry.name.c_str(), entry.localSource);
		owner->m_builtWonders |= entry.wonders;
	}
}

void MapFile::LoadCivilizations(const std::vector<MapText::Civilisation> &civs)
{
	for (sint32 i = 0; i < k_MAX_PLAYERS; ++i)
	{
		if (!g_player[i]) continue;
		Civilisation *civ = g_player[i]->m_civilisation;
		civ->ResetCiv(civs[i].record, civ->GetGender());
		civ->AccessData()->SetLeaderName(civs[i].leader.c_str());
		if (i == g_theProfileDB->GetPlayerIndex())
			g_theProfileDB->SetLeaderName(civ->GetLeaderName());
	}
}
