//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Terrain improvement data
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
// - Production time calculation improved, and safeguarded against negative
//   numbers.
// - Updates the graphics of tile improvements under contruction every
//   turn, so that the process to completeness of a tile improvements is
//   visualized. - Oct. 16th 2004 Martin Gühmann
// - Moved network handling from TerrainImprovementData constructor to prevent
//   reporting the temporary when completing the tile improvement.
// - Restored save game compatibilty. (April 22nd 2006 Martin Gühmann)
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "TerrImproveData.h"

#include "World.h"
#include "Cell.h"
#include "civarchive.h"
#include "tiledmap.h"
#include "TerrainRecord.h"
#include "player.h"
#include "installation.h"
#include "Vision.h"
#include "TerrImprove.h"
#include "dynarr.h"
#include "installationtree.h"

#include "network.h"
#include "terrainutil.h"
#include "TerrainImprovementRecord.h"
#include "MaterialPool.h"

#include "GameEventManager.h"

#include "CityInfluenceIterator.h"

TerrainImprovementData::TerrainImprovementData(ID id,
											   sint32 owner,
											   MapPoint pnt,
											   sint32 type,
											   sint32 extraData)
:   GameObj             (id.m_id),
    m_owner             (owner),
    m_type              (type),
    m_point             (pnt),
	m_turnsToComplete   (terrainutil_GetProductionTime(type, pnt, extraData)),
	m_transformType     (extraData),
	m_materialCost      (terrainutil_GetProductionCost(type, pnt, extraData)),
    m_isComplete        (false),
    m_isBuilding        (false)
//	m_materialBonus     (terrainutil_GetBonusProductionExport(type, pnt, extraData)), //EMOD 4-5-2006
{
}

TerrainImprovementData::TerrainImprovementData(CivArchive &archive) : GameObj(0)
{
	Serialize(archive);
}

BOOL TerrainImprovementData::Complete(void)
{
	TerrainImprovement imp(m_id);

	Cell* theCell = g_theWorld->GetCell(m_point);

	for(sint32 p = 0; p < k_MAX_PLAYERS; p++) {
		if(!g_player[p]) continue;
		if(p == m_owner) continue;
		g_player[p]->m_vision->AddUnseen(m_point);
	}
	DPRINTF(k_DBG_GAMESTATE, ("Completed improvement %d at (%d,%d)\n",
							  m_type, m_point.x, m_point.y));

	const TerrainImprovementRecord *rec = g_theTerrainImprovementDB->Get(m_type);
	const bool changesTerrain = rec->GetClassTerraform() || rec->GetClassOceanform();
	if(!changesTerrain)
	{
		theCell->InsertBuiltImprovementType(m_type);

		if(rec->GetClassOceanRoad())
		{
			// This fires once per improvement completion anywhere in a
			// player's territory, potentially many times in one turn (a lot
			// more than the number of cities founded that turn), so defer
			// the renumber to the next turn boundary instead of doing a
			// full map recompute for every single tunnel.
			g_theWorld->MarkContinentsDirty();
		}
	}
	else
	{
		sint32 terr;
		if(rec->GetTerraformTerrainIndex(terr)) {
			g_theWorld->ClearGoods(m_point.x, m_point.y);
			g_theWorld->SmartSetTerrain(m_point, terr, 0);
		}
	}
	theCell->RemoveUnfinishedImprovement(imp);

	if(rec->GetClassTerraform() || rec->GetClassOceanform())
	{
		// Questionable, since we have the exclude classes anyway
		g_theWorld->CutImprovements(m_point);
	}

	Assert(g_player[m_owner]);
	if(!g_player[m_owner])
		return TRUE;

	DynamicArray<Installation>	instArray;
	if(g_theInstallationTree->GetAt(m_point, instArray))
	{
		for(sint32 i = instArray.Num() - 1; i >= 0; i--)
		{
			const TerrainImprovementRecord *oldRec =
				g_theTerrainImprovementDB->Get(instArray[i].GetType());
			if(oldRec->GetClass() & rec->GetExcludes())
			{
				instArray[i].Kill();
			}
		}
	}

	if (terrainutil_IsInstallation(m_type))
	{
		g_player[m_owner]->CreateInstallation( m_type, m_point );
	}

	theCell->CalcTerrainMoveCost();

	terrainutil_DoVision(m_point);

	sint32 intRad;
	sint32 sqRad;
	if (rec->GetIntBorderRadius(intRad) && rec->GetSquaredBorderRadius(sqRad))
	{
		GenerateBorders(m_point, m_owner, intRad, sqRad);
	}

	// Ordinary improvements must not reroll terrain variants or break a mountain range.
	if (changesTerrain)
	{
		g_tiledMap->PostProcessTile(m_point, g_theWorld->GetTileInfo(m_point));
		g_tiledMap->TileChanged(m_point);
	}

	MapPoint pos;

	for(WORLD_DIRECTION d = NORTH; d < NOWHERE; d = (WORLD_DIRECTION)((sint32)d + 1))
	{
		if(m_point.GetNeighborPosition(d, pos))
		{
			if (changesTerrain)
			{
				g_tiledMap->PostProcessTile(pos, g_theWorld->GetTileInfo(pos));
				g_tiledMap->TileChanged(pos);
			}
			g_tiledMap->RedrawTile(&pos);
		}
	}

	// Finishing our own work updates the remembered tile even outside unit sight.
	g_player[m_owner]->m_vision->UpdateUnseen(m_point);

	g_tiledMap->RedrawTile(&m_point);
	if(g_network.IsHost())
	{
		g_network.Enqueue(theCell, m_point.x, m_point.y);
	}

	g_theWorld->GetCell(m_point)->SetColor(1000);

	// Restored the original Kill: the illegal access is prevented in
	// Improvementevent.cpp, and the object has to be killed to enable
	// further tile improvements after terraforming.
	imp.Kill();

	return TRUE;
}

BOOL TerrainImprovementData::AddTurn(sint32 turns)
{
	if(!m_isBuilding)

		return FALSE;

// add turn here can be used to make tile imps grow?

	m_turnsToComplete -= turns;
	g_network.Block(m_owner);
	ENQUEUE();
	g_network.Unblock(m_owner);

// Added by Martin Gühmann to update the tileimprovement graphics,
// to indicate increasing completeness.
	if(m_turnsToComplete > 0){// Is more often true
		g_tiledMap->RedrawTile(&m_point);
	}
	else{

		// Finish before the build-phase autosave can retain a ready but unfinished job.
		g_gevManager->AddEvent(GEV_INSERT_AfterCurrent,
							   GEV_ImprovementComplete,
							   GEA_Improvement, TerrainImprovement(m_id),
							   GEA_End);

	}
	return FALSE;
}

void TerrainImprovementData::Serialize(CivArchive &archive)
{
	uint8 hasChild;

	if(archive.IsStoring()) {
		GameObj::Serialize(archive);
		// m_point is a MapPoint; the chunk is split around it so the plane format
		// does not change the layout of the rest.
		archive.StoreChunk((uint8 *)&m_owner, ((uint8 *)&m_type)+sizeof(m_type));
		m_point.Serialize(archive);
		archive.StoreChunk((uint8 *)&m_turnsToComplete, ((uint8 *)&m_isBuilding)+sizeof(m_isBuilding));

		hasChild = m_lesser != NULL;
		archive << hasChild;
		if (m_lesser)
			((TerrainImprovementData *)(m_lesser))->Serialize(archive) ;

		hasChild = m_greater != NULL;
		archive << hasChild;
		if (m_greater)
			((TerrainImprovementData *)(m_greater))->Serialize(archive) ;

	} else {
		GameObj::Serialize(archive);
		archive.LoadChunk((uint8 *)&m_owner, ((uint8 *)&m_type)+sizeof(m_type));
		m_point.Serialize(archive);
		archive.LoadChunk((uint8 *)&m_turnsToComplete, ((uint8 *)&m_isBuilding)+sizeof(m_isBuilding));

		archive >> hasChild;
		if(hasChild) m_lesser = new TerrainImprovementData(archive);
		else m_lesser = NULL;

		archive >> hasChild;
		if(hasChild) m_greater = new TerrainImprovementData(archive);
		else m_greater = NULL;
	}
}

//----------------------------------------------------------------------------
//
// Name       : TerrainImprovementData::PercentComplete
//
// Description: Get the completion percentage of the improvement.
//
// Parameters : -
//
// Globals    : -
//
// Returns    : sint32	: completion percentage
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
sint32 TerrainImprovementData::PercentComplete() const
{
	// Function replaced by Martin Gühmann
	// Original function always returns 10 instead of the total production turns.
	sint32 const	totalTurns =
		terrainutil_GetProductionTime(m_type, m_point, m_transformType);

	// Guard against negative numbers and division by 0.
	if ((m_turnsToComplete <= 0) || (totalTurns <= 0))
	{
		return 100;
	}
	else if (m_turnsToComplete >= totalTurns)
	{
		return 0;
	}

	return (100 * (totalTurns - m_turnsToComplete)) / totalTurns;
}

void TerrainImprovementData::StartBuilding()
{
	if(!g_player[m_owner])
		return;

	if(g_player[m_owner]->m_materialPool->GetMaterials() < m_materialCost)
		return;

	g_player[m_owner]->m_materialPool->SubtractMaterials(m_materialCost);
	m_isBuilding = true;
}
