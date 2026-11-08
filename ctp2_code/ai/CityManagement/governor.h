//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ header
// Description  : AI and automated governor handling.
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
// - Generate debug version when set.
//
// CTP1_HAS_RISEN_FROM_THE_GRAVE
// - When defined, does not use the CTP2 worker utilisation style.
//
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - Added terrain boni arguments to FindBestTileImprovement to record the
//   already given terrain boni for that city, by Martin Gühmann
// - Added GetBestTerraformImprovement function to find the best terraform
//   improvement. - Sep. 21st 2004 Martin Gühmann
// - Cleaned up GetBestTerraformImprovement function. - Oct. 6th 2004 Martin Gühmann
// - Replaced ComputeMinimumFoodWorkers by ComputeMinimumWorkers function.
//   - April 4th 2005 Martin Gühmann
// - Made some methods const. - April 15th 2005 Martin Gühmann
// - Added Cleanup to reduce memory leak reports.
// - Merged with linux changes.
// - Improved import structure, removed debug allocator versions.
// - Added copy constructor to bypass a problem concerning memory
//   allocation. - June 18th 2005 Martin Gühmann
// - Added no test sliders struct.
// - Added OptimizeSliders method to have a better routine for AI sliders
//   optimisation. - Jul 18th 2005 Martin Gühmann
// - Added code for new city resource calculation. (Aug 12th 2005 Martin Gühmann)
// - GetDBUnitRec added to get government dependent unit recs. (June 5th 2006 Martin Gühmann)
// - AIs now consider path between more than one city. (17-Jan-2008 Martin Gühmann)
// - Corrected iterator problems (detected with _HAS_ITERATOR_DEBUGGING).
// - If the AI loses its Capitol it builds a new one in its most productive
//   city. (08-Sep-2008 Martin Gühmann)
// - Initialzed all members of BuildUnitList. (02-Jan-2019 Martin Gühmann)
//
//----------------------------------------------------------------------------

#ifdef HAVE_PRAGMA_ONCE
#pragma once
#endif

#ifndef GOVERNOR_H_
#define GOVERNOR_H_

//----------------------------------------------------------------------------
// Library dependencies
//----------------------------------------------------------------------------

#include <unordered_map>
#include <vector>

//----------------------------------------------------------------------------
// Export overview
//----------------------------------------------------------------------------

class Governor;

//----------------------------------------------------------------------------
// Project dependencies
//----------------------------------------------------------------------------

#include "citydata.h"
#include "player.h"         // PLAYER_INDEX, PLAYER_UNASSIGNED
#include "StrategyRecord.h" // StrategyRecord
#include "settlemap.h"
#include "TerrainImprovementRecord.h" // TerrainImprovementRecord::Effect

class Path;
class CivArchive;
class CityData;
class Cell;
class BuildingBuildListRecord;
class BuildListSequenceRecord;
class WonderBuildListRecord;
class UnitBuildListRecord;
class SlicContext;

//----------------------------------------------------------------------------
// Class declarations
//----------------------------------------------------------------------------

class Governor {
public:
	typedef std::vector<Governor>   GovernorVector;
	typedef std::vector<sint16>     UnitCountVector;


	static void ResizeAll(const PLAYER_INDEX & newMaxPlayerId);
	static void Cleanup(void);

	static Governor & GetGovernor(const PLAYER_INDEX & playerId);

	static Governor const &         INVALID;


	enum BUILD_UNIT_LIST {
		BUILD_UNIT_LIST_AIR,
		BUILD_UNIT_LIST_SEA,
		BUILD_UNIT_LIST_FREIGHT,
		BUILD_UNIT_LIST_SEA_TRANSPORT,
		BUILD_UNIT_LIST_AIR_TRANSPORT,
		BUILD_UNIT_LIST_SETTLER,
		BUILD_UNIT_LIST_SEA_SETTLER,
		BUILD_UNIT_LIST_SLAVERY,
		BUILD_UNIT_LIST_SPY,
		BUILD_UNIT_LIST_DIPLOMAT,
		BUILD_UNIT_LIST_MISSIONARY,
		BUILD_UNIT_LIST_SPECIAL,

		BUILD_UNIT_LIST_RANGED,
		BUILD_UNIT_LIST_OFFENSE,
		BUILD_UNIT_LIST_DEFENSE,
		BUILD_UNIT_LIST_FLANKERS,
		BUILD_UNIT_LIST_MAX
	};

	Governor(PLAYER_INDEX const & playerId = PLAYER_UNASSIGNED);
	Governor(Governor const &copyme);
	~Governor();

	void SetPlayerId(const PLAYER_INDEX &playerId);

	void Resize( const sint16 & xSize,
	             const sint16 & ySize,
	             const sint16 & resolution );

	sint32 ComputeBestGovernment() const;

	StringId GetGovernmentAdvice() const;

	struct SlidersSetting
	{
		SlidersSetting()
		:
		    m_deltaProduction    (0),
		    m_deltaGold          (0),
		    m_deltaFood          (0),
		    m_optimizeProduction (false),
		    m_optimizeGold       (false),
		    m_optimizeFood       (false)
		{
		}

		const SlidersSetting & operator=(const SlidersSetting & rval)
		{
			m_deltaProduction    = rval.m_deltaProduction;
			m_deltaGold          = rval.m_deltaGold;
			m_deltaFood          = rval.m_deltaFood;
			m_optimizeProduction = rval.m_optimizeProduction;
			m_optimizeGold       = rval.m_optimizeGold;
			m_optimizeFood       = rval.m_optimizeFood;
			return *this;
		}

		bool operator==(const SlidersSetting & rval) const
		{
			return (m_deltaProduction == rval.m_deltaProduction  &&
			        m_deltaGold       == rval.m_deltaGold &&
			        m_deltaFood       == rval.m_deltaFood );
		}
		bool operator!=(const SlidersSetting & rval) const
		{
			return !(*this==rval);
		}

		sint32 m_deltaProduction;
		sint32 m_deltaGold;
		sint32 m_deltaFood;

		bool m_optimizeProduction;
		bool m_optimizeGold;
		bool m_optimizeFood;

	};

	struct SliderTests
	{
		SliderTests()
		:
		    m_food           (0.0),
		    m_production     (0),
		    m_gold           (0),
		    m_happiness      (0),
		    m_productionTest (true),
		    m_goldTest       (true),
		    m_foodTest       (true),
		    m_happinessTest  (true)
		{
		}

		const SliderTests & operator=(const SliderTests & rval)
		{
			m_food           = rval.m_food;
			m_production     = rval.m_production;
			m_gold           = rval.m_gold;
			m_happiness      = rval.m_happiness;
			m_productionTest = rval.m_productionTest;
			m_goldTest       = rval.m_goldTest;
			m_foodTest       = rval.m_foodTest;
			m_happinessTest  = rval.m_happinessTest;
			return *this;
		}

		sint32 GetValue(){ return m_production + m_gold + static_cast<sint32>(m_food); }
		bool   Test()    { return m_productionTest && m_goldTest && m_foodTest && m_happinessTest; }
		void   Log()     { DPRINTF(k_DBG_GOVERNOR, ("//  Food: %i  Prod: %i Gold: %i Value: %i\n", static_cast<sint32>(m_food), m_production, m_gold, GetValue())); }
		void   CalcTests(PLAYER_INDEX playerId);

		double m_food;
		sint32 m_production;
		sint32 m_gold;
		sint32 m_happiness;

		bool m_productionTest;
		bool m_goldTest;
		bool m_foodTest;
		bool m_happinessTest;
	};

	// The sliders
	void SetSliders(const SlidersSetting & sliders_setting, bool hasAllAdvances) const;
	void OptimizeSliders(SlidersSetting & sliders_setting) const;
	void GetMaxSliderSettings(SlidersSetting & sliders_setting) const;
	bool ProdSliderReachedMin(SlidersSetting & sliders_setting) const;
	bool GoldSliderReachedMin(SlidersSetting & sliders_setting) const;
	bool FoodSliderReachedMin(SlidersSetting & sliders_setting) const;
	// End of sliders

	bool AddRoadPriority(Path & path, const double & priority_delta, const CityData * city);

	void ComputeRoadPriorities();

	typedef const TerrainImprovementRecord *(*BestInstallationFinder)(sint32 player, const MapPoint & pos);
	typedef bool (*InstallationEffectQualifier)(const TerrainImprovementRecord::Effect * effect);
	bool IsBorderTile(const MapPoint & pos) const;
	bool WouldDestroyUnrelatedImprovement(const Cell * cell, const TerrainImprovementRecord * newRec, const MapPoint & pos, InstallationEffectQualifier isSameKind) const;
	bool AddInstallationPriority(const Unit & city, BestInstallationFinder finder, InstallationEffectQualifier isSameKind, const double & utility, bool requireBorderTile = false);
	void ComputeInstallationPriorities();

	void PlaceTileImprovements();

	void AssignPopulations();

	void AssignPopulation  (CityData *city, bool hasAllAdvances) const;
	sint32 AssignEntertainers(CityData *city, bool decreaseByOne) const;

	sint32 ComputeMinEntertainers(const CityData *city) const;

	sint32 ComputeMinimumWorkers(CityData *city,
	                           sint32 &farmers,
	                           sint32 &laborers,
	                           sint32 &merchants,
	                           sint32 &scientists,
	                           sint32 &minFood,
	                           sint32 &minProd,
	                           sint32 &minGold,
#if defined(NEW_RESOURCE_PROCESS)
	                           sint32 &minScie) const;
#else
	                           sint32 &minScie,
	                           double &farmersEff,
	                           double &laborersEff,
	                           double &merchantsEff,
	                           double &scientistsEff) const;
#endif

	void ComputeDesiredUnits();

	void FillEmptyBuildQueues(bool noWarChange = false);

	double PercentUnbuilt(const BUILD_UNIT_LIST unit_list) const;

	StringId GetCityBuildQueueAdvice(const CityData *city) const;

	StringId GetUnitsAdvice(SlicContext & sc) const;

	sint32 ComputeBestMilitaryReadiness() const;

	StringId GetTacticalAdvice(SlicContext & sc) const;

	void ManageGoodsTradeRoutes();
	void ComputeNextBuildItem(CityData *city, sint32 & cat, sint32 & type)
	{
		m_canBuildLandSettlers = SettleMap::s_settleMap.HasSettleTargets(m_playerId, false);
		m_canBuildSeaSettlers  = SettleMap::s_settleMap.HasSettleTargets(m_playerId, true );
		sint32 list_num = BUILD_UNIT_LIST_MAX;
		ComputeNextBuildItem(city, cat, type, list_num);
	};

private:

	static GovernorVector s_theGovernors;

	struct BuildUnitList
	{
		BuildUnitList()
		:
		    m_bestType             (-1),
		    m_desiredCount         (-1),
		    m_maximumCount         (-1),
		    m_garrisonCount        (-1),
		    m_maximumGarrisonCount (-1),
		    m_perCityGarrison      (-1)
		{
		}

		sint32 m_bestType;
		sint16 m_desiredCount;
		sint16 m_maximumCount;
		sint16 m_garrisonCount;
		sint16 m_maximumGarrisonCount;
		sint16 m_perCityGarrison;
	};

	sint32 m_maximumUnitShieldCost;

	sint32 m_currentUnitShieldCost;

	void TestSliderSettings
	(
		SlidersSetting const &  sliders_setting,
		SliderTests &           slider_tests,
		bool                    hasAllAdvances
	) const;

	void ComputeNextBuildItem(CityData *city, sint32 & cat, sint32 & type, sint32 & list_num) const;

	const BuildListSequenceRecord * GetMatchingSequence(const CityData *city, const bool human_city, StringId & advice, bool & noUnits) const;

	// The BuildListSequenceElement GetMatchingSequence would resolve into a
	// BuildListSequenceRecord for this city - exposed on its own so callers
	// that need the element itself (e.g. its per-element tile-improvement
	// bonuses) don't have to re-run the same matching loop. NULL for a
	// human-governed city (GetMatchingSequence's own early-return path,
	// which never goes through element matching at all).
	const StrategyRecord::BuildListSequenceElement * GetMatchingSequenceElement(const CityData *city, bool isBuildDecision = false) const;

	bool HasStopBuildings(const StrategyRecord::BuildListSequenceElement* elem, const CityData* cd) const;

	sint32 GetNeededUnitType(const CityData *city, sint32 & list_num) const;

	const UnitBuildListRecord * GetBuildListRecord(const StrategyRecord & strategy, const BUILD_UNIT_LIST list_type) const;

	sint32 GetNeededGarrisonUnitType(const CityData * city, sint32 & list_num) const;

	sint32 GetNeededBuildingType(const CityData *city, const BuildingBuildListRecord *build_list_rec ) const;

	sint32 GetNeededWonderType(const CityData *city, const WonderBuildListRecord *build_list_rec ) const;

	sint32 GetNeededFreightType(sint32 & list_num) const;

	sint32 ComputeBestUnitType(const UnitBuildListRecord *build_list_rec, const CityData *city = NULL) const;

	const StrategyRecord::PopAssignmentElement *GetMatchingPopAssignment(const CityData *city) const;

	struct TiGoal
	{
		TiGoal() { utility = -1.0; }
		bool operator>(const TiGoal & rval) const { return utility > rval.utility; }
		MapPoint pos;
		double utility;
		sint32 type;
	};

	typedef std::vector<TiGoal> TiGoalQueue;

	struct CityDist
	{
		CityDist(Unit city, sint32 dist) : m_city(city), m_dist(dist) {}
		bool   operator<(const CityDist & rval) const { return m_dist < rval.m_dist; }
		Unit   m_city;
		sint32 m_dist;
	};

	typedef std::vector<CityDist> CityDistQueue;
	/// @todo Check whether this causes the same kind of problems as s_tiQueue did
	static CityDistQueue s_CityDistQueue;

	struct CityPair
	{
		CityPair(sint32 city, sint32 neighborCity) : m_city(city), m_neighborCity(neighborCity) {}
		sint32 m_city;
		sint32 m_neighborCity;
	};

	typedef std::vector<CityPair> CityPairList;
	/// @todo Check whether this causes the same kind of problems as s_tiQueue did
	static CityPairList s_CityPairList;
	bool IsInCityPairList(sint32 city, sint32 neighborCity) const;

	// A candidate buyer city for one good, for ManageGoodsTradeRoutes - lets the real (A*-based)
	// trade distance search be skipped for an offer that can't win even at its cheapest possible
	// cost. A nested type (like TiGoal above) rather than an anonymous-namespace one in the .cpp,
	// so m_goodsOffers below can be a Governor member instead of a per-good local.
	struct GoodsOffer
	{
		Unit    m_city;
		sint32  m_index;              // its place in the order offers were compared in
		sint32  m_price;              // gold
		sint32  m_minCost;            // caravans, at least
		double  m_maxValuePerCaravan; // m_price / m_minCost - an upper bound on the real value

		bool operator < (const GoodsOffer & other) const
		{
			return m_maxValuePerCaravan > other.m_maxValuePerCaravan;
		}
	};

	// One trade distance (tradeutil_GetTradeDistance, an A* path) kept by
	// TradeSearches below, with the tiles the search looked at.
	struct TradeSearch
	{
		MapPoint             m_from;
		MapPoint             m_to;
		std::vector<uint64>  m_tiles;    // a bit per tile, as TradeAstar::GetSearchedTiles
		sint32               m_distance;
		sint32               m_lastUsed; // TradeSearches::m_calls when last looked up
	};

	// This player's trade distances, kept from one ManageGoodsTradeRoutes call to the
	// next along with the tile costs they were found on. A search only ever reads the
	// costs of the tiles it looks at and is otherwise deterministic, so a kept distance
	// still holds as long as none of those tiles changed since. Idea and mechanism from
	// Brian Malley (bmalley) - adapted into a Governor member (one per player, already
	// the natural unit of "kept across turns" in this class) instead of his own
	// file-static array indexed by player id.
	struct TradeSearches
	{
		TradeSearches() : m_width(0), m_height(0), m_xWrap(false), m_yWrap(false), m_calls(0) {}

		sint32                                   m_width;
		sint32                                   m_height;
		bool                                     m_xWrap;
		bool                                     m_yWrap;
		sint32                                   m_calls;
		std::vector<float>                       m_tileCosts;
		std::unordered_map<uint64, TradeSearch>  m_searches; // keyed by (source, destination) city id

		// Forgets the searches whose tiles changed cost since the last call
		// (or that haven't been looked up in a while - a city gone, or no
		// longer a buyer).
		void Update(std::vector<float> const & tileCosts);

		// tradeutil_GetTradeDistance(from, to), reusing a kept search when possible.
		sint32 GetTradeDistance(Unit const & from, Unit const & to);
	};

	bool FindBestTileImprovement(const MapPoint &pos, TiGoal &goal) const;

	// Each returns the tile's added food/production/gold from that
	// candidate (0 if unavailable/inapplicable) - the goal itself is set
	// in place via goal.type/goal.utility.
	sint32 ScoreGrowthImprovement(TiGoal & goal, const MapPoint & pos, sint32 best_growth_improvement, double terr_food_rank, double growth_rank, const StrategyRecord & strategy, const StrategyRecord::BuildListSequenceElement * elem) const;

	sint32 ScoreProductionImprovement(TiGoal & goal, const MapPoint & pos, sint32 best_production_improvement, double terr_prod_rank, double production_rank, const StrategyRecord & strategy, const StrategyRecord::BuildListSequenceElement * elem) const;

	sint32 ScoreGoldImprovement(TiGoal & goal, const MapPoint & pos, sint32 best_gold_improvement, double terr_gold_rank, double gold_rank, const StrategyRecord & strategy, const StrategyRecord::BuildListSequenceElement * elem) const;

	sint32 ScoreFoodTerraform(TiGoal & goal, const MapPoint & pos, sint32 food_ter, sint32 terrain_type, double terr_food_rank, double growth_rank, const StrategyRecord & strategy, const StrategyRecord::BuildListSequenceElement * elem) const;

	sint32 ScoreGoldTerraform(TiGoal & goal, const MapPoint & pos, sint32 gold_ter, sint32 terrain_type, double terr_gold_rank, double gold_rank, const StrategyRecord & strategy, const StrategyRecord::BuildListSequenceElement * elem) const;

	// Not wired into FindBestTileImprovement yet - prod_ter currently has
	// no dedicated branch there. See the definition's comment.
	sint32 ScoreProductionTerraform(TiGoal & goal, const MapPoint & pos, sint32 prod_ter, sint32 terrain_type, double terr_prod_rank, double production_rank, const StrategyRecord & strategy, const StrategyRecord::BuildListSequenceElement * elem) const;

	// Last resort, only reached when nothing else claimed the tile: Dead-
	// tile reclamation, then bad-terrain (Glacier/Swamp/Tundra/Desert)
	// cleanup terraform.
	void ScoreFallbackTerraform(TiGoal & goal, const MapPoint & pos, sint32 terrain_type, sint32 food_ter, sint32 prod_ter, sint32 gold_ter, double growth_rank, double production_rank, const StrategyRecord & strategy, const StrategyRecord::BuildListSequenceElement * elem, Player * player_ptr) const;

	void ScaleUtilityForCitySize(TiGoal & goal, CityData * city, const MapPoint & pos, sint32 terrain_type, const StrategyRecord & strategy, sint32 ringImprovedCount, sint32 ringTotalCount) const;

	sint32 GetBestRoadImprovement(const MapPoint & pos) const;

	bool HasUnfinishedFoodProdOrGoldImprovement(const MapPoint & pos) const;
	bool HasFoodProdOrGoldImprovement(const MapPoint & pos) const;
	void GetBestFoodProdGoldImprovement(const MapPoint & pos, sint32 & food_imp, sint32 & prod_imp, sint32 & gold_imp) const;

	void GetBestTerraformImprovement(const MapPoint & pos, sint32 & food_imp, sint32 & prod_imp, sint32 & gold_imp, bool pwPerBonus) const;
	double MaxiumGarrisonDefence(const MapPoint & pos) const;

	void RebuildCapitol() const;

#if defined(NEW_RESOURCE_PROCESS)
	sint32 GetMinNumOfFieldWorkers(const CityData *city, double resourceFraction) const;
#endif

	const UnitRecord * GetDBUnitRec(sint32 type) const;

	PLAYER_INDEX        m_playerId;
	BuildUnitList       m_buildUnitList[BUILD_UNIT_LIST_MAX];
	UnitCountVector     m_currentUnitCount;
	sint32              m_neededFreight;
	/// Currently considered tile improvements
	TiGoalQueue         m_tileImprovementGoals;
	/// Scratch buffer for one city's gathered tile-improvement candidates
	/// within PlaceTileImprovements - a Governor member (like
	/// m_tileImprovementGoals) rather than a per-city local so its heap
	/// buffer is grown once and reused turn after turn, city after city,
	/// instead of being allocated and freed from empty every single time.
	TiGoalQueue         m_cityTileImpGoals;
	/// This player's kept trade-distance searches for ManageGoodsTradeRoutes
	/// (see TradeSearches above) - persists turn after turn, the same way
	/// m_tileImprovementGoals/m_cityTileImpGoals do.
	TradeSearches       m_tradeSearches;
	/// Scratch buffer for ManageGoodsTradeRoutes: this player's per-tile
	/// freight cost (or -1 for an unexplored tile), index x * mapHeight + y,
	/// fed to TradeAstar::SetCostGrid so a path search doesn't recompute a
	/// tile's cost once per search. A Governor member rather than a local so
	/// the buffer is grown once (map size doesn't change mid-game) and
	/// reused call after call instead of being allocated and freed from
	/// empty every single turn.
	std::vector<float> m_tileFreight;
	/// Scratch buffer for ManageGoodsTradeRoutes: the candidate buyer
	/// cities for the good currently being considered. A Governor member
	/// rather than a per-good local (same reasoning as
	/// m_tileImprovementGoals/m_cityTileImpGoals above) - cleared and
	/// refilled once per good instead of being allocated and freed from
	/// empty every single good, source city, and turn.
	std::vector<GoodsOffer> m_goodsOffers;
	bool                m_canBuildLandSettlers;
	bool                m_canBuildSeaSettlers;
};

#endif
