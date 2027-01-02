//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : ?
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
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - Corrected wrap handling.
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "MapCopyBuffer.h"
#include "MessageBoxDialog.h"
#include <vector>
#include "MapPoint.h"
#include "Cell.h"
#include "World.h"
#include "CityRadius.h"

MapCopyBuffer::MapCopyBuffer()
{
	m_width = m_height = 0;
	m_cells = NULL;
}

MapCopyBuffer::~MapCopyBuffer()
{
	if(m_cells) {
		sint32 x;
		for(x = 0; x < m_width; x++) {
			delete [] m_cells[x];
		}
		delete [] m_cells;
	}
}

void MapCopyBuffer::SetSize(sint32 w, sint32 h)
{
	sint32 x;
	if(m_cells) {
		for(x = 0; x < m_width; x++) {
			delete [] m_cells[x];
		}
		delete [] m_cells;
	}

	m_width = w;
	m_height = h;

	m_cells = new CellInfo *[m_width];
	for(x = 0; x < m_width; x++) {
		m_cells[x] = new CellInfo[m_height];
	}
}

void MapCopyBuffer::Copy(MapPoint &pos, sint32 w, sint32 h)
{
	if(w == 0 || h == 0) return;

	SetSize(w, h);
	Assert(m_cells);
	if(!m_cells) return;

	// x and y are orthogonal coordinates now
	for (sint32 y = 0; y < h; ++y)
	{
		for (sint32 x = (y & 1); x < (2 * w); x += 2)
		{
			OrthogonalPoint	cur(pos);
			cur.Move(MapPointData((sint16) x, (sint16) y));
			if (cur.IsValid())
			{
				Cell * cell = g_theWorld->GetCell(cur.GetRC());
				m_cells[x][y].m_terrain = (uint8) cell->GetTerrain();
				m_cells[x][y].m_env		= cell->GetEnv();
			}
		}
	}
}

void MapCopyBuffer::Paste(MapPoint &pos)
{
	Assert(m_cells);
	if(!m_cells) return;

	// x and y are orthogonal coordinates now
	for (sint32 y = 0; y < m_height; ++y)
	{
		for (sint32 x = (y & 1); x < (2 * m_width); x += 2)
		{
			OrthogonalPoint	cur(pos);
			cur.Move(MapPointData((sint16) x, (sint16) y));
			if (cur.IsValid())
			{
				MapPoint	wrapped = cur.GetRC();
				Cell * cell = g_theWorld->GetCell(wrapped);
				cell->SetEnv(m_cells[x][y].m_env);
				g_theWorld->SmartSetTerrain(wrapped, m_cells[x][y].m_terrain, 0);
			}
		}
	}
}

namespace
{
	bool ClipHeader(FILE *file)
	{
		char header[16];
		return file && fgets(header, sizeof(header), file) &&
		       (!strcmp(header, "CTP2CLIP\n") || !strcmp(header, "CTP2CLIP\r\n"));
	}
}

void MapCopyBuffer::Save(const MBCHAR *filename, const SavePath::Stamp &confirmed)
{
	const SavePath path = SavePath::FromUtf8(filename);
	if (!path.Matches(confirmed)) return;
	if (confirmed.present)
	{
		FILE *current = path.Open();
		const bool clip = ClipHeader(current);
		if (current) fclose(current);
		if (!clip)
		{
			MessageBoxDialog::Information("SAVE_NAME_UNAVAILABLE", nullptr);
			return;
		}
	}
	SavePath temporary;
	FILE *file = path.OpenTemporary(temporary);
	if (file)
	{
		bool ok = fprintf(file, "CTP2CLIP\n%d,%d\n", m_width, m_height) > 0;
		for (sint32 x = 0; ok && x < m_width; ++x)
			ok = fwrite(m_cells[x], sizeof(CellInfo), m_height, file) == static_cast<size_t>(m_height);
		ok = fclose(file) == 0 && ok;
		if (ok && path.Matches(confirmed) && temporary.Replace(path)) return;
		temporary.Remove();
	}
	MessageBoxDialog::Information("SAVE_FAILED_TO_SAVE", nullptr);
}

void MapCopyBuffer::Load(const MBCHAR *filename)
{
	const SavePath path = SavePath::FromUtf8(filename);
	SavePath::Stamp seen;
	if (!path.Observe(seen) || !seen.present) return;
	FILE *file = path.Open();
	char line[64];
	int w, h;
	// Do not consume a leading space or line break in binary cell data.
	bool ok = ClipHeader(file) && fgets(line, sizeof(line), file) &&
	          sscanf(line, "%d,%d", &w, &h) == 2 && w > 0 && h > 0;
	std::vector<CellInfo> cells;
	if (ok)
	{
		const long start = ftell(file);
		const uint64 count = static_cast<uint64>(w) * h;
		ok = start >= 0 && seen.bytes >= static_cast<uint64>(start) &&
		     count <= (seen.bytes - start) / sizeof(CellInfo) &&
		     count * sizeof(CellInfo) == seen.bytes - start && count <= cells.max_size();
		if (ok)
		{
			cells.resize(static_cast<size_t>(count));
			ok = fread(cells.data(), sizeof(CellInfo), cells.size(), file) == cells.size();
		}
	}
	if (file) fclose(file);
	if (!ok)
	{
		MessageBoxDialog::Information("LOAD_FAILED_TO_LOAD_GAME", nullptr);
		return;
	}
	SetSize(w, h);
	for (sint32 x = 0; x < m_width; ++x)
		memcpy(m_cells[x], cells.data() + static_cast<size_t>(x) * h, sizeof(CellInfo) * h);
}
