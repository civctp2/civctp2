//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : part of the World class implementation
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
// _DEBUG
// Generate debug version when set.
//
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - Added second World::GetGood method, usefull if you already have a Cell
//   pointer. - May 18th 2005 Martin Gühmann
// - Moved some stuff from the old global earming database. (July 15th 2006 Martin Gühmann)
// - GobalWarming and OzoneDepletion are now event handled. (29-Oct-2007 Martin Gühmann)
//
//----------------------------------------------------------------------------

#ifdef HAVE_PRAGMA_ONCE
#pragma once
#endif

#ifndef WORLD_H__
#define WORLD_H__

class Terrain;
class World;

enum WORLD_RADIUS_OP
{
	WORLD_RADIUS_OP_SET_RADIUS,
	WORLD_RADIUS_OP_IRRIGATION_CHECK,
	WORLD_RADIUS_OP_CITY_SEARCH,
};

enum MAP_GENERATOR
{
	MAP_GENERATOR_ORIGINAL,
	MAP_GENERATOR_PLUGIN
};

#define GROUND_Z 0
#define SPACE_Z 1

#define k_WORLD_VERSION_MAJOR	0
#define k_WORLD_VERSION_MINOR	0

#include "MapPoint.h"
#include "CityRadius.h"
#include "StartingPosition.h"
#include "dbtypes.h"
#include "gstypes.h"
#include "Cell.h"
#include "MoveFlags.h"
#include "GlobalWarmingRecord.h"
#include <vector>

class MapPoint;
class CivArchive ;
class TileInfo;
class Installation;
class TerrainImprovement;
class Unit;
class UnitDynamicArray;
class GoodyHut;
class CellUnitList;
class Army;
class TerrainRecord;
union Cookie;

typedef Cell * CellPtr;
typedef CellPtr * CellYarray;
typedef CellYarray * CellXarray;

typedef bool (FindDistanceCellCallback) (const MapPoint &pos, Cell *cell, Cookie cookie);

template <class T> class PQueue;
struct DistItem;

#if defined(USE_COM_REPLACEMENT)
#include "IMapGen.h"
#include <dlfcn.h>
#else
interface IMapGenerator;
#endif

struct MapPointNode;
namespace ContinentsGen { struct Map; }

template <class T> class DynamicArray;
typedef DynamicArray<sint32> DAsint32;

class Terrain
{
public:
    Terrain(TerrainRecord const * a_Terrain)
    :
        m_Terrain   (a_Terrain)
    { };

    sint32 GetFood() const;
    sint32 GetGold() const;
    sint32 GetShield() const;

private:
    TerrainRecord const *   m_Terrain;
};

class World : public CityRadiusCallback
{
    sint32 m_isYwrap;
    sint32 m_isXwrap;
    BOOL m_continents_are_numbered;
    BOOL m_continents_dirty;

    MAP_GENERATOR m_mapGenerator;

    MapPoint m_size;

    // One plane's cell storage. Every plane has the world's size and wrap.
    struct PlaneStorage
    {
        CellXarray   map;       // map[x][y], padded by k_MAP_WRAPAROUND for wrapping
        CellYarray * columns;   // allocation base of map
        Cell *       cells;     // m_size.x * m_size.y cells, index y * m_size.x + x
        TileInfo *   tileInfo;  // one TileInfo per cell, same index as cells
    };

    // Planes of this game, 1..k_MAX_MAP_PLANES; fixed at creation or load (ADR-004).
    sint32       m_numPlanes;
    PlaneStorage m_planes[k_MAX_MAP_PLANES];
    // The working plane's grid: always m_planes[0].map. Two-coordinate access
    // and the generation code read it. Plane 0 except while GeneratePlane runs.
    CellXarray	m_map;

    sint16 m_water_continent_max;
    sint16 m_land_continent_max;
    DynamicArray<DAsint32> *m_water_next_too_land;
    DynamicArray<DAsint32> *m_land_next_too_water;
    DynamicArray<sint32> *m_water_size;
    DynamicArray<sint32> *m_land_size;

    sint32			m_player_start_list[8][2];
    double          *m_goodValue;

	sint32 m_num_civ_starts;
	StartingPosition m_civ_starts[k_MAX_START_POINTS];

    sint32			m_insertCityOwner;
    WORLD_RADIUS_OP m_radiusOp;
    BOOL            m_tempIrrigation;
#ifndef USE_COM_REPLACEMENT
    HINSTANCE       m_current_plugin;
#else
    void*           m_current_plugin;
#endif
	BOOL            m_isInsideRadius;
	uint32          m_ignoreCity;
	sint32          m_cityOwnerCheck;
	PQueue<DistItem> *m_distanceQueue;

	sint32			m_playerLandArea[k_MAX_PLAYERS+1];
	uint32			m_capitolDistanceDirtyFlags;

	friend class NetGameSettings;
	friend class NetWorld;

public:
	void SetCapitolDistanceDirtyFlags(uint32 flags) {m_capitolDistanceDirtyFlags |= flags;}

    World(const MapPoint & m, const int xw, const int yw, const sint32 numPlanes = 1);
    World(CivArchive &archive, BOOL fromMapFile = FALSE);
    void CreateTheWorld(MapPoint player_start_list[k_MAX_PLAYERS],
						sint32 player_start_score[k_MAX_PLAYERS]);
    virtual ~World();

    // Plane count for a new world: Const.txt MAP_PLANES clamped to
    // 1..k_MAX_MAP_PLANES, and 1 for a network game (ADR-004).
    static sint32 PlaneCountForNewGame();
    sint32 GetNumPlanes() const { return m_numPlanes; }

    void FreeMap();
    void AllocateMap();
    void Reset(sint16 x, sint16 y, BOOL yWrap, BOOL xWrap);

    bool IsYwrap() const { return m_isYwrap != 0; }
    bool IsXwrap() const { return m_isXwrap != 0; }

	void SetXWrap(bool on) {m_isXwrap = on;};
	void SetYWrap(bool on) {m_isYwrap = on;};

    sint32 GetXWidth() const { return m_size.x; }
    sint32 GetYHeight() const { return m_size.y; }

    // ctp2-redux: a position outside the map (from a packet, a map file or a
    // bug) no longer reads a cell pointer from behind the map in release
    // builds; the Asserts still report it in debug builds. x always runs
    // around (the map array has a wraparound margin of k_MAP_WRAPAROUND
    // pointing at the cells of the other side, this gives the same cells and
    // has no end), y runs around on a y-wrap map and is held at the edge
    // otherwise, z is held at the edge. Inside the map it is one compare.
    sint32 InMapX(sint32 x) const
    {
        if (static_cast<uint32>(x) < static_cast<uint32>(m_size.x) || m_size.x <= 0) return x;
        x %= m_size.x;
        return x < 0 ? x + m_size.x : x;
    }
    sint32 InMapY(sint32 y) const
    {
        if (static_cast<uint32>(y) < static_cast<uint32>(m_size.y) || m_size.y <= 0) return y;
        if (!m_isYwrap) return y < 0 ? 0 : m_size.y - 1;
        y %= m_size.y;
        return y < 0 ? y + m_size.y : y;
    }
    sint32 InMapZ(sint32 z) const
    {
        if (static_cast<uint32>(z) < static_cast<uint32>(m_numPlanes) || m_numPlanes <= 0) return z;
        return z < 0 ? 0 : m_numPlanes - 1;
    }

    // The cell of the position's plane (DM-ENG-REQ-009).
    Cell * GetCell(const MapPoint &p) const {
        Assert(0 <= p.x);  Assert(p.x < m_size.x);
        Assert(0 <= p.y);  Assert(p.y < m_size.y);
        Assert(0 <= p.z);  Assert(p.z < m_numPlanes);

        return m_planes[InMapZ(p.z)].map[InMapX(p.x)][InMapY(p.y)];
    };

    // Two coordinates address the working plane, plane 0 outside generation (DM-ENG-REQ-010).
    Cell * GetCell(const size_t x, const size_t y)  const {
        Assert(x < static_cast<size_t>(m_size.x));
        Assert(y < static_cast<size_t>(m_size.y));
        return m_map[InMapX(static_cast<sint32>(x))][InMapY(static_cast<sint32>(y))];
    };

    Cell * AccessCell(const MapPoint &p)  {
        return GetCell(p);
    };

    Cell * AccessCell(const size_t x, const size_t y)  {
        Assert(x < static_cast<size_t>(m_size.x));
        Assert(y < static_cast<size_t>(m_size.y));
        return m_map[InMapX(static_cast<sint32>(x))][InMapY(static_cast<sint32>(y))];
    };

    void RandTilePoint(MapPoint &r);
    void FillBox (const MapPoint r, const sint32 radius, sint32 c, sint32 &landCount);
    sint32 IsNearCon(MapPoint r, const sint32 radius,  const sint32 conCount);
    void GenerateRandMap(MapPoint player_start_list[k_MAX_PLAYERS]);
//    void GenerateContinents(const sint32 tot);
//    void GenerateIslands(const sint32 tot);
//    void GenerateHumidity();
//    void GenerateHills();
//    void GenerateSpace();

	void CalcRmap(sint32 ** m, sint32 rmapRadius, sint32 rmapCycle,
        sint32 hmin[k_NUM_MERIDIANS+1], sint32 hmax[k_NUM_MERIDIANS+1]);

    void GenerateMountains(const sint32 totalLand);
    void PostMountains();
    void PostMountains2();

    void GenerateHills(const sint32 totalHill);
    void GenerateGlacier();
    void Mdump(FILE *fout);
    void Dump(FILE *fout);
	void MapDump(MBCHAR *mapName, sint8 *mapData, sint16 width, sint16 height);
	void TerrainDump (MBCHAR *mapName, sint8 *mapData, sint16 width,
		sint16 height, sint32 waterLevel, sint32 mountainLevel, sint32 hillLevel);

    BOOL pick_start_cell(sint32 **c, sint32 xcell, sint32 ycell, sint32 cellsize,
        sint32 &startxcell, sint32 &startycell,  MapPoint &pos);
    BOOL can_put_mt(const MapPoint &pos, sint32 cellsize, sint32 startxcell, sint32 startycell);
    void flip_dir (WORLD_DIRECTION &direction);
    void rand_dir(WORLD_DIRECTION &direction);
    void rand4dir(WORLD_DIRECTION &direction);
    void num_mountain (sint32 &nm);

    bool IsNextToLand(const sint32 i, const sint32 j);
    bool IsNextToWater(const sint32 x, const sint32 y) ;
    bool IsNextToWaterNotDiagonals(const sint32 x, const sint32 y);
    bool IsNextTo (const sint32 t, const sint32 i, const sint32 j);
    bool IsSurroundedByWater(const sint32 x, const sint32 y) ;
    bool IsSurroundedByWater(MapPoint const & pos);
    bool HasAdjacentFreeLand(MapPoint const & pos, const sint32 player) const;
    void GenerateShallowWater();
    void GenerateDeepWater();
    void NewGenerateDeepWater();

    bool GetAdjacentLand(MapPoint const & pos, MapPoint & land) const;
    bool GetAdjacentOcean(MapPoint const & pos, sint32 & water_cont) const;

    void GenerateTrenches();
    void GenerateVolcano();

    sint32 IsMinama(const sint32 i, const sint32 j);
    void GenerateGoods();
	void ComputeGoodsValues();
    void GenerateContinentsMap();
    std::vector<sint32> PlaceSignatureGoods(ContinentsGen::Map const & m);
    void ContinentsMapDump(ContinentsGen::Map const & m, std::vector<sint32> const & signature);
    void GenerateGoodyHuts();

    void CalcRawScore(const sint32 x, const sint32 y, float &score);
    void CalcCumScore(sint32 d, const sint32 x, const sint32 y, float &cum_score, float **raw_score);
    BOOL FindMaxCumScore(sint32 d, float **cum_score, sint32 &maxx, sint32 &maxy,
						 MapPoint player_start[k_MAX_PLAYERS], sint32 index,
						 sint32 minDist, sint32 maxDist,
						 BOOL ignoreTutorialRules);
#if 0 // Unused
    void FlattenCumScore(sint32 d, float **cum_score, const sint32 maxx, const sint32 maxy);
#endif
    sint32 CalcStartNiceness(const sint32 x, const sint32 y, const sint32 d, sint32 **con);

    void FindPlayerStart(MapPoint player_start[k_MAX_PLAYERS],
						 sint32 &numStartsFound,
						 BOOL ignoreTutorialRules,
						 sint32 player_start_score[k_MAX_PLAYERS]);
    bool FindFairStarts(MapPoint player_start[k_MAX_PLAYERS],
                        sint32 &numStartsFound,
                        sint32 player_start_score[k_MAX_PLAYERS],
                        float **raw_score,
                        sint32 minDistance);
    sint32 FairStartValue(MapPoint const & start);

    sint32 IsNextToLand4(const sint32 x, const sint32 y) const;
    sint32 IsNextTo4(const sint32 t, const sint32 x, const sint32 y) const;

    sint32 PickNextRiver(sint32 v, MapPoint prev, MapPoint &pos);
    void GenerateRivers(sint32 land);
    sint32 IsRiverClear(const sint32 x, const sint32 y);
    void SetAllMoveCost();
    void ResetAllTmpFutureMoveCosts();

    sint32 GetTerrain(sint32 x, sint32 y);
    void SetTerrain(sint32 x, sint32 y, sint32 type);
    MapPoint * GetSize() { return &m_size; }
    sint32 GetWidth() const { return m_size.x; }
    sint32 GetHeight() const { return m_size.y; }




    ContinentIDs GetContinent(const MapPoint & pos) const;
    bool IsOnSameContinent(const MapPoint & pos1, const MapPoint & pos2) const;
    bool IsWaterContinent(const MapPoint & pos) const { return GetCell(pos)->IsWaterContinent(); }
    bool IsLandContinent (const MapPoint & pos) const { return GetCell(pos)->IsLandContinent();  }

    sint16 GetMinWaterContinent() const;
    sint16 GetMaxWaterContinent() const;
    sint16 GetMinLandContinent() const;
    sint16 GetMaxLandContinent() const;

    // Numbers continents of every plane in one number space, plane 0 first
    // (ADR-006, DM-ENG-REQ-022). The overload numbers planes 0 .. planes - 1
    // only; world creation uses it before the planes above 0 exist.
    void NumberContinents();
    void NumberContinents(const sint32 planes);
    void InitContinent(const sint32 planes);

    // A tunnel/canal improvement placed away from a city founding (e.g. via
    // the public-works construction queue in TerrainImprovementData::Complete,
    // or a city's own free road refresh in CityData::SetRoad) can fire many
    // times in a single turn - renumbering the whole map on every one of
    // those would be wasteful. Callers mark continents dirty instead, and
    // FlushContinentsIfDirty collapses any number of them into a single
    // recompute at the next turn boundary. City founding itself still calls
    // NumberContinents directly, since AI scheduling in the same cycle
    // depends on up to date continent data right away.
    void MarkContinentsDirty() { m_continents_dirty = TRUE; }
    void FlushContinentsIfDirty()
    {
        if(m_continents_dirty)
        {
            NumberContinents();
        }
    }

    void GrowOceans(const sint32 planes);
    bool IsNewWater(MapPoint const & p) const;
    void GrowWater(MapPoint const & start);

    bool NextPoint(MapPointNode *& search_list, MapPointNode *&finished_list,
        MapPoint & p);

    void GrowContinents(const sint32 planes);
    bool IsNewLand(MapPoint const & p) const;
    void GrowLand(MapPoint const & start);

    void FindContinentSize(const sint32 planes);
    sint32 GetLandContinentSize(sint32 cont_num) const;
    sint32 GetWaterContinentSize(sint32 cont_num) const;

    void GetContinent(const MapPoint &pos, sint16 &cont_number,
        bool &is_land) const;

    void AllocateNeighborMem();

    void FindContinentNeighbors(const sint32 planes);

    void FindAContinentNeighbor
    (
        sint32     center_cont,
        MapPoint & test_point,
        bool is_land
    );

    void InsertWaterNextToLand(const sint32 waterc, const sint32 landc);
    void InsertLandNextToWater(const sint32 landc, const sint32 waterc);

    bool IsWaterNextToLand(const sint32 waterc, const sint32 landc) const;
    bool IsLandNextToWater(const sint32 landc, const sint32 waterc) const;

    bool LandShareWater(const sint32 land1, const sint32 land2) const;

    bool GetIsChokePoint(MapPoint const & pos) const;

    // Choke points of every plane; the overload covers planes 0 .. planes - 1
    // (ADR-006, DM-ENG-REQ-023).
    void CalcChokePoints();
    void CalcChokePoints(const sint32 planes);

    bool IsGFComputed(bool is_choke_land, MapPoint const & pos) const;
    void Grassfire8(bool is_choke_land, sint16 **tmp_map);
    void ClipGF(sint16 **tmp_map);

    void SaveGF(sint16 **water_map, sint16 **land_map);
    void DumpGF();


    const char * GetTerrainName (const MapPoint &pos);
    TERRAIN_TYPES GetTerrainType(const MapPoint &pos) const;

    bool IsGood(const MapPoint &pos) const;
    bool IsGood(const sint32 x, const sint32 y) const;
    bool GetGood(const MapPoint &pos, sint32 &good) const;
    bool GetGood(const Cell *c, sint32 &good) const;
    void SetGood(const sint32 x, const sint32 y, const sint32 g);
    void SetRandomGood(const sint32 x, const sint32 y);
    void ClearGoods(const sint32 x, const sint32 y) ;
    void SetMovementType(const sint32 x, const sint32 y, const sint32 t);
    uint32 GetMovementType(const MapPoint &pos);

    bool CanEnter(const MapPoint &pos, const uint32 flag) const;

	// @ToDo make this stuff dependent on TerrainDB or figure out whether this is already TerrainDB dependent
	bool EnvIsWater(const uint32 env) const
	{
		return (env & (k_MASK_ENV_MOVEMENT_TYPE & (k_BIT_MOVEMENT_TYPE_WATER | k_BIT_MOVEMENT_TYPE_SHALLOW_WATER))) != 0;
	}

	bool IsWater(const MapPoint &pos) const
	{
		return EnvIsWater(GetCell(pos)->m_env);
	}

	bool IsWater(const sint32 x, const sint32 y) const
	{
		return EnvIsWater(m_map[x][y]->m_env);
	}

	bool EnvIsSea(const uint32 env) const
	{
		return (env & (k_MASK_ENV_MOVEMENT_TYPE & (k_BIT_MOVEMENT_TYPE_WATER))) != 0;
	}

	bool IsSea(const MapPoint &pos) const
	{
		return EnvIsSea(GetCell(pos)->m_env);
	}

	bool IsSea(const sint32 x, const sint32 y) const
	{
		return EnvIsSea(m_map[x][y]->m_env);
	}

	bool EnvIsShallowWater(const uint32 env) const;
	bool IsShallowWater(const MapPoint &pos) const;
	bool IsShallowWater(const sint32 x, const sint32 y) const;

	bool EnvIsLand(const uint32 env) const;
	bool IsLand(const MapPoint &pos) const;
	bool IsLand(const sint32 i, const sint32 j) const;

	bool EnvIsSpace(const uint32 env) const;
	bool IsSpace(const MapPoint &pos) const;
	bool IsSpace(const sint32 i, const sint32 j) const;
	bool IsTowerTile(const MapPoint &pos) const;
	bool IsPairedTower(const MapPoint &pos, MapPoint &pairedPos) const;

	bool EnvIsMountain(const uint32 env) const;
	bool IsMountain(const sint32 x, const sint32 y) const;
	bool IsMountain(const MapPoint &pos) const;

	bool EnvIsHill(const uint32 env) const;
	bool IsHill(const MapPoint &pos) const ;
	bool IsHill(const sint32 x, const sint32 y) const ;

	sint32 IsNextToScratch(const sint32 prev, const sint32 i, const sint32 j);
	void CalcDistToWater(sint32 &maxd);
	sint32 IsCurrent(const MapPoint &pos);
	sint32 IsCurrent(const sint32 x, const sint32 y);

	bool EnvIsRiver(const uint32 env) const;
	bool IsRiver(const MapPoint &pos) const;
	bool IsRiver(const sint32 x, const sint32 y) const;

	void SetCurrent(const MapPoint &pos);
	void SetCurrent(const sint32 x, const sint32 y);
	void SetRiver(const MapPoint &pos);
	void UnsetRiver(const sint32 x, const sint32 y);

	BOOL CanBeIrrigated(const MapPoint &pos);

	const TerrainRecord *GetTerrain(const MapPoint &pos);

	bool IsCity(const MapPoint &pos) const;

	bool IsCanal(const MapPoint &pos) const;
	bool EnvIsTunnel(const uint32 env) const;
	bool IsTunnel(const MapPoint &pos) const;
	void SetCanalTunnel(MapPoint &pos, sint32 level);

	bool EnvIsRoad(const sint32 i, const uint32 env) const;
	bool EnvIsAnyRoad(const uint32 env) const;
	bool IsRoad(const sint32 i, const MapPoint &pos) const;
	bool IsAnyRoad(const MapPoint &pos) const;

	bool EnvIsIrrigation(const sint32 i, const uint32 env) const;
	bool IsIrrigation(const sint32 i, const MapPoint &pos) const;

	bool EnvIsMine(const sint32 i, const uint32 env) const;
	bool IsMine(const sint32 i, const MapPoint &pos) const;

	bool IsInstallation(const MapPoint &pos) const;

	double CalcTerrainFreightCost(const MapPoint &pos);

	bool HasCity(const MapPoint &pos) const;

	BOOL IsConnectedToCity(const MapPoint &pos, sint32 owner, uint8* array = NULL) const;
	BOOL IsOnOrNextToOwner(const MapPoint &pos, sint32 owner);

	bool IsContinentSharedWithOthers(const MapPoint &pnt,
	    sint32 owner,
	    uint8* array) const;
	BOOL IsContinentBiggerThan(uint32 size,
	    const MapPoint &pnt,
	    uint8 *array = NULL,
	    uint32 *cursize = NULL) const;
#if defined(_DEBUG) && defined(CELL_COLOR)
	sint32 GetColor(const MapPoint &pos) const;
#endif

	bool InsertUnit (const MapPoint &pos, Unit &id, UnitDynamicArray *revealedUnits = NULL);

    sint32 RemoveUnitReference(const MapPoint &pos, const Unit &id);

    double GetMoveCost(const MapPoint &pos) const;
    sint32 GetEnvFlags(const MapPoint &pos) const;

    sint32 GetEmptyTransports(const MapPoint pos, CellUnitList &transports, const PLAYER_INDEX &owner);

    void GetArmy(const MapPoint &pos, CellUnitList &army);
    void GetNeighborUnits(const MapPoint &pos, UnitDynamicArray &n);
    void ClearArmies();

    BOOL IsCellZoc(const PLAYER_INDEX &owner, const MapPoint &pos, const BOOL is_check_only_visible);
    BOOL IsMoveZOC(PLAYER_INDEX owner, const MapPoint &start, const MapPoint &dest,
        const BOOL is_check_only_visible);
    bool IsNextToForeigner(const MapPoint &pos, PLAYER_INDEX owner) const;
    bool IsOccupiedByForeigner(const MapPoint &pos, PLAYER_INDEX owner) const;



    CellUnitList * GetArmyPtr(const MapPoint &pos);

    void CityRadiusFunc(const MapPoint &pos);
    bool InsertCity(const MapPoint &pos, Unit u);
    void MoveUnitToCitySlot(Unit newCity, const MapPoint &pos);
    Unit GetCity(const MapPoint &pos);

    void CityXOff(const MapPoint &pos, sint32 &startx, sint32 &endx);
    void CityYOff(sint32 x, const MapPoint &pos, sint32 &starty, sint32 &endy);

    sint32 GetFoodProduced(const MapPoint &pos) const;
    sint32 GetShieldsProduced(const MapPoint &pos) const;

    void InsertUnfinishedImprovement(const TerrainImprovement &imp, MapPoint const & point);
    void RemoveUnfinishedImprovement(const TerrainImprovement &imp, const MapPoint &point);

    void InsertInstallation(Installation &inst, MapPoint const & point);
    void RemoveInstallation(Installation &inst, MapPoint const & point);
	sint32 CountImprovements(const MapPoint & pos);

	static sint32 GetMaxFoodFromTerrain();
	static sint32 GetMaxShieldsFromTerrain();
	static sint32 GetMaxGoldFromTerrain();
	static sint32 GetAvgFoodFromTerrain();
	static sint32 GetAvgShieldsFromTerrain();
	static sint32 GetAvgGoldFromTerrain();

    void GamestateDebug();
    void SetColor(const MapPoint &pos, sint32 c);

    bool GetTopVisibleUnit (const MapPoint &pos, Unit &top) const;
    bool GetTopVisibleUnitNotCity(const MapPoint &pos, Unit &top) const;
    bool GetTopVisibleUnit (const sint32 looking_player, const MapPoint &pos, Unit &top, bool includeCities = true) const;

    bool GetTopRadarUnit(const MapPoint &pos, Unit &top) const;

    bool GetSecondUnit (const MapPoint &pos, Unit &second) const;

    void GlobalWarming     (const sint32 phase);
    void GlobalWarmingEvent(const sint32 phase);
    void GWPhase0(void) ;
    void GWPhase1(void) ;
    void RaiseWaters(void) ;
    void MakeBeaches(void) ;
    void FloodCell(sint32 x, sint32 y, Cell *c) ;
    void FloodEverythingInCell(sint32 x, sint32 y, Cell *c) ;
    void FloodImprovements(sint32 x, sint32 y, Cell *c) ;
    void FloodGoodyHut(Cell *c) ;
    void FloodCity(Cell *c) ;
    void FloodPopulation(Cell *c) ;
    void FloodArmies(Cell *c) ;
    void ConvertToShallowWater(sint32 x, sint32 y, Cell *c) ;
    void ConvertToBeach(sint32 x, sint32 y, Cell *c) ;

    void RemoveBeaches(void) ;
    void FloodRivers(void) ;
    void InformPlayersOfFloodingCatastrophe(void) ;

    void ChangeOwner(const MapPoint &point, sint32 fromOwner, sint32 toOwner);
    void SyncInstallationOwners(const MapPoint &point, sint32 toOwner);
    void CutImprovements(const MapPoint &point);
    double GetDefenseBonus(const MapPoint &point) const;
    bool IsAirfield(const MapPoint &point) const;

    bool IsListeningPost(const MapPoint &point) const;

    bool IsSafeFromNukes(const MapPoint &point) const;
    bool IsRadar(const MapPoint &point) const;
    bool IsHealUnits(const MapPoint &point) const;
    bool IsFort(const MapPoint &point) const;
	bool IsUrban(const MapPoint &point) const; //added by E
	bool IsWonder(const MapPoint &point) const; //added by E

    void Serialize(CivArchive &archive) ;
    void SerializeJustMap(CivArchive &archive);

    TileInfo *GetTileInfo(const MapPoint &pos) { return GetTileInfoStoragePtr(pos); }


    GoodyHut *GetGoodyHut(const MapPoint & pos);

    void AllocateTileInfoStorage(void);
    void DisposeTileInfoStorage(void);
    TileInfo *GetTileInfoStoragePtr(const MapPoint &pos);

    PLAYER_INDEX GetOwner(const MapPoint &pos) const;

    IMapGenerator *LoadMapPlugin(sint32 pass);
    void FreeMapPlugin();
	void GetHeightMap(IMapGenerator *gen, sint8 *&map,
					  const double *settings, sint32 numSettings);
	void GetHistogram(sint8 *&map, sint32 *&histogram);
    void GetMapAndHistogram(IMapGenerator *gen, sint8 *&map, sint32 *&histogram,
							const double *settings, sint32 numSettings);
    void FlatToIso(const MapPoint &flat, MapPoint &iso);
    bool IsNextToOldRiver
    (
        const MapPoint &    newpoint,
        const MapPoint &    lastpoint
    ) const;
    void NewGenerateRivers(sint8 *map, sint8 *wetmap);

	bool IsNextToCity(const MapPoint &pos) const;

	void GWPhase(const sint32 phase);

//	void OzoneDepletion     (const sint32 phase); // This should be reimplemented to use the phase dependent boni of the ozone database.
	void OzoneDepletion     (void);
	void OzoneDepletionEvent(void);

	void AddZOC(const MapPoint &pos, sint32 player);
	void RemoveZOC(const MapPoint &pos, sint32 player);
	void AddOtherArmyZOC(const MapPoint &pos, sint32 player, const Army &a,
						 const Unit &notThisCity);
	BOOL AdjacentToZOCUnit(const MapPoint &pos, sint32 player, const Army &notThisArmy,
						   const Unit &notThisCity);
	void GetAdjacentUnits(UnitDynamicArray &units, const MapPoint &pnt);
	void GetAdjacentCities(UnitDynamicArray &units, const MapPoint &cpos);

	void RegisterPlayerDead(sint32 owner);

	BOOL IsInsideCityRadiusOfPlayerOtherThan(const MapPoint &pos, sint32 owner, const Unit &ignoreThisCity);

	void FindCityDistances(sint32 player, const MapPoint &start);
	void CDMove(sint32 costSoFar, const sint32 x, const sint32 y,
				sint32 player, sint32 &numCitiesToVisit);
	void FindDistances(sint32 player, const MapPoint &start, sint32 numHits,
					   FindDistanceCellCallback *cb, Cookie cookie);
	void FDMove(sint32 costSoFar, const sint32 x, const sint32 y,
				sint32 player, sint32 &numHitsNeeded, FindDistanceCellCallback *cb,
				Cookie cookie);

	void ClearScratch();

	void RecalculateZOC();
	void RecalculateZOC(const MapPoint &p);

	void RegenerateRivers();
	void RemoveIsolatedWater();

	sint32 GetNumStartingPositions();
	MapPoint GetStartingPoint(sint32 index);
	sint32 GetStartingPointCiv(sint32 index);
	void SetStartingPoint(sint32 index, MapPoint &point, sint32 civ);

	void ClearStartingPoints();
	void AddStartingPoint(MapPoint &point, sint32 civ);
	void DeleteStartingPoint(sint32 index);

#ifdef _DEBUG
	void DebugUpdatePopColor();
	void ShowCellOwners();
#endif

	bool ExportMap(MBCHAR const * filename);
	bool ImportMap(MBCHAR const * filename);

	void SmartSetTerrain(const MapPoint &pos, sint32 terr, sint32 radius);
	void SmartSetOneCell(const MapPoint &pos, sint32 terr);

	double GetGoodValue(sint32 good);
	const GlobalWarmingRecord* GetGlobalWarmingDBRec() const;
	sint32 ChangeType(const double baseProb, const sint32 terrain) const;
	sint32 GetTerrainChangeType(bool (TerrainRecord::*terrainFunc)() const) const;
	sint32 GetTerrainChangeToType(const GlobalWarmingRecord::ChangeTypeProbability* ctprec) const;
#ifdef _DEBUG
	void WholePlayerLandArea(int *array) const;
#endif

private:
    void AddToLandSearch(MapPointNode *& search_list, MapPoint const & pos);
    void AddToWaterSearch(MapPointNode *& search_list, MapPoint const & pos);

    // Exchanges plane 0 and plane `plane` storage and refreshes m_map, so plane
    // `plane` becomes the working plane. Calling it twice restores the order.
    void SwapWorkingPlane(const sint32 plane);
    // Generates the terrain of plane `plane` (> 0) with the plane-0 generator.
    void GeneratePlane(const sint32 plane);
};

extern World *g_theWorld;

uint32 World_World_GetVersion(void);

#endif
