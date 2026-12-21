//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Happiness handling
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
// - Standardised min/max usage.
// - Reimplemented m_timedChanges as std::list, to prevent Asserts
// - Added Copy method to copy data from another instance into this
//   instance, savely. - Jul 7th 2005 Martin Gühmann
// - Added happiness boni for players civilisation and city's city style.
//   (Oct 7th 2005 Martin Gühmann)
// - Added GoodHappinessIncrease if a good give a happy bonus then if the city
//   is buying or collecting then it will add to that city's happiness (4-27-2006 by E)
// - Aded SectarianHappiness modifier by E 5-24-2006
// - Added difficulty setting eliminating unhappiness for ai cities overlimit
// - Added profile option for NoAICityLimit and NoCityLimit
// - Added comment for wonders
// - Outcommented sectarian happiness
// - Replaced old const database by new one. (5-Aug-2007 Martin Gühmann)
// - Wages, rations, and work day give now happiness boni as supposed. (07-Sep-2008 Martin Gühmann)
//
//----------------------------------------------------------------------------

#include "c3.h"                 // Pre-compiled header
#include "Happy.h"              // Own declarations: consistency check

#include "civarchive.h"
#include "player.h"             // g_player
#include "ConstRecord.h"        // g_theConstDB
#include "UnitPool.h"
#include "citydata.h"
#include "SelItem.h"            // g_theSelectedItem
#include "TurnCnt.h"
#include "MapPoint.h"

#include "World.h"              // g_theWorld
#include "BuildingRecord.h"
#include "cellunitlist.h"
#include "WonderRecord.h"
#include "HappyTracker.h"
#include "Diffcly.h"
#include "SlicEngine.h"
#include "SlicObject.h"
#include "SlicSegment.h"
#include "PlayHap.h"
#include "gamefile.h"
#include "buildingutil.h"

#include "UnitData.h"
#include "Cell.h"
#include "GovernmentRecord.h"

#include "wonderutil.h"
#include "FeatTracker.h"
#include "DifficultyRecord.h"   //EMOD
#include "GameSettings.h"
#include "profileDB.h"





Happy::Happy()
:	m_happiness             (0.0),
	m_last_captured         (1000000000.0),
	m_base                  (0.0),
	m_size                  (0.0),
	m_pollution             (0.0),
	m_conquest_distress     (0.0),
	m_empire_dist           (0.0),
	m_enemy_action          (0.0),
	m_peace                 (0.0),
	m_starvation            (0.0),
	m_workday               (0.0),
	m_wages                 (0.0),
	m_rations               (0.0),
	m_martial_law           (0.0),
	m_pop_ent               (0.0),
	m_improvement           (0.0),
	m_wonders               (0.0),
	m_dist_to_capitol       (0.0),
	m_cost_to_capitol       (0),
	m_fullHappinessTurns    (0),
	m_pad                   (0),
	m_too_many_cities       (0.0),
	m_timed                 (0.0),
	m_crime                 (0.0),
	m_timedChanges          (0),
	m_tracker               (new HappyTracker())
{ ; }

Happy::Happy(Happy const & copyme)
:	m_happiness             (copyme.m_happiness),
	m_last_captured         (copyme.m_last_captured),
	m_base                  (copyme.m_base),
	m_size                  (copyme.m_size),
	m_pollution             (copyme.m_pollution),
	m_conquest_distress     (copyme.m_conquest_distress),
	m_empire_dist           (copyme.m_empire_dist),
	m_enemy_action          (copyme.m_enemy_action),
	m_peace                 (copyme.m_peace),
	m_starvation            (copyme.m_starvation),
	m_workday               (copyme.m_workday),
	m_wages                 (copyme.m_wages),
	m_rations               (copyme.m_rations),
	m_martial_law           (copyme.m_martial_law),
	m_pop_ent               (copyme.m_pop_ent),
	m_improvement           (copyme.m_improvement),
	m_wonders               (copyme.m_wonders),
	m_dist_to_capitol       (copyme.m_dist_to_capitol),
	m_cost_to_capitol       (copyme.m_cost_to_capitol),
	m_fullHappinessTurns    (copyme.m_fullHappinessTurns),
	m_pad                   (copyme.m_pad),
	m_too_many_cities       (copyme.m_too_many_cities),
	m_timed                 (copyme.m_timed),
	m_crime                 (copyme.m_crime),
	m_timedChanges          (copyme.m_timedChanges),
	m_tracker               (new HappyTracker())
{
	for (size_t i = 0; i < static_cast<size_t>(HAPPY_REASON_MAX); ++i)
	{
		double      data;
		StringId    name;
		copyme.m_tracker->GetHappiness(static_cast<HAPPY_REASON>(i), data, name);
		m_tracker->SetHappiness(static_cast<HAPPY_REASON>(i), data);
	}
}

Happy::~Happy()
{
	m_timedChanges.clear();
	delete m_tracker;
}

void Happy::Serialize (CivArchive &archive)
{
	CHECKSERIALIZE

	if (archive.IsStoring())
	{
		archive.StoreChunk((uint8 *)&m_happiness, ((uint8 *)&m_crime)+sizeof(m_crime));

		archive << static_cast<uint32>(m_timedChanges.size());
		for
		(
			std::list<HappyTimer>::iterator p = m_timedChanges.begin();
			p != m_timedChanges.end();
			++p
		)
		{
			p->Serialize(archive);
		}
		m_tracker->Serialize(archive);
	}
	else
	{
		archive.LoadChunk((uint8 *)&m_happiness, ((uint8 *)&m_crime)+sizeof(m_crime));

		uint32 num;
		archive >> num;

		m_timedChanges.clear();
		HappyTimer	item;
		for (uint32 i = 0; i < num; ++i)
		{
			item.Serialize(archive);
			m_timedChanges.push_back(item);
		}

		delete m_tracker;
		m_tracker = new HappyTracker(archive);
	}
}

double Happy::CalcBase(Player *p)
{
	m_base = p->GetBaseContentment();
	return m_base;
}


double Happy::CalcSize(CityData &cd, Player *p)
{
	m_size	= p->GetBigCityScale() * std::min<double>(p->GetBigCityOffset(), 0.0);
	m_tracker->SetHappiness(HAPPY_REASON_CITY_SIZE, m_size);
	return m_size;
}

double Happy::CalcTooManyCities(Player *p, bool showWarning)
{
	sint32 i;
	sint32 gov_type = p->GetGovernmentType();

	double t = double (g_theGovernmentDB->Get(gov_type)->GetTooManyCitiesThreshold());
	double s = g_theGovernmentDB->Get(gov_type)->GetTooManyCitiesCoefficient();
	double n = p->m_all_cities->Num();

	sint32 num_cities = 0;
	for (i=0; i<n; i++) {
		Unit *city = &(p->m_all_cities->Access(i));
		sint32 pop;
		if (!city->IsValid())
			continue;

		city->GetPop(pop); //So city size 0 does not count against threshold
		if (pop < 1)
			continue;

		num_cities++;
	}

	num_cities = std::max(1, num_cities);

	double res;
	if (num_cities <= t
		|| g_theDifficultyDB->Get(g_theGameSettings->GetDifficulty())->GetAINoCityLimit() && p->IsRobot()
		|| g_theGameSettings->IsNoCityLimit())
	{
		res = 0.0;
		//add option for flexible city limits (set to map size?)
		//add wonder that reduces coefficient?
		//add wonder that increases threshold?
	}
	else
	{
		res = -s * (num_cities - t);

		if (showWarning && g_slicEngine->GetSegment("28IAMaxCitiesReached")->TestLastShown(p->m_owner, 10)) {
			SlicObject *so = new SlicObject("28IAMaxCitiesReached");
			so->AddRecipient(p->m_owner);
			g_slicEngine->Execute(so);
		}
	}
	m_tracker->SetHappiness(HAPPY_REASON_NUM_CITIES, res);
	m_too_many_cities = res;

	return m_too_many_cities;
}

void Happy::ResetConquestDistress(double new_distress)
{
	m_conquest_distress = new_distress;
}

double Happy::CalcConquestDistress(CityData &cd, Player *p)
{

	m_conquest_distress -= m_conquest_distress * p->GetConquestDistressDecay();
	m_tracker->SetHappiness(HAPPY_REASON_CONQUEST_DISTRESS, m_conquest_distress);
	return m_conquest_distress;
}

double Happy::CalcDistanceFromCapitol(CityData & cd, Player * p)
{
	if (cd.IsCapitol() || p->m_first_city)
	{
		m_dist_to_capitol   = 0.0;
		m_empire_dist       = 0.0;
	}
	else
	{
		/// @ToDo: Check whether CityAstar::FindCityDist is better for distance calculation
		double      cost = p->GetMaxEmpireDistance();
		MapPoint    start;
		if(p->GetCapitolPos(start)) // If we have a capitol otherwise max distance
		{
			MapPoint    dest;
			cd.m_home_city.GetPos(dest);
			cost = std::min(cost,
			                m_cost_to_capitol + // <-- Calculated in World Distances, ugly design
			                    p->m_difficulty->GetDistanceFromCapitolAdjustment() // 0 in DifficultyDB
			               );
		}

		m_dist_to_capitol =
		    std::max<double>(0.0,
		             cost - g_theGovernmentDB->Get(p->GetGovernmentType())->
		                        GetMinEmpireDistance()
		            );

		m_empire_dist = -p->GetEmpireDistanceScale() * m_dist_to_capitol;
		sint32 wonderDistanceModifier = wonderutil_GetDecreaseEmpireSize(p->m_builtWonders);
		if (wonderDistanceModifier > 0)
		{
			m_empire_dist -= m_empire_dist * (double(wonderDistanceModifier) / 100.0);
		}
	}

	m_tracker->SetHappiness(HAPPY_REASON_DISTANCE_FROM_CAPITOL, m_empire_dist);
	return m_empire_dist;
}

double Happy::CalcEnemyAction()
{
	m_enemy_action = 0.0;
	m_tracker->SetHappiness(HAPPY_REASON_ENEMY_ACTION, m_enemy_action);
	return m_enemy_action;
}

double Happy::CalcPeaceMovement(CityData &cd, Player *p)
{
	double overseas_defeat, home_defeat, overseas;
	double prev_peace = m_peace;

	p->GetPeaceMovement(overseas_defeat, home_defeat, overseas);

	sint32 numCities = std::max<sint32>(1, p->m_all_cities->Num());

	overseas_defeat /= numCities;
	home_defeat /= numCities;
	overseas /= numCities;

	m_peace = -overseas_defeat + home_defeat - overseas;


	if (((m_peace <= -1.0) && (prev_peace > -1.0)) || (m_peace <= -2.0)) {
		if (g_slicEngine->GetSegment("27IAWarDiscontentRising")->TestLastShown(p->m_owner, 10)) {
			SlicObject *so = new SlicObject("27IAWarDiscontentRising") ;
			so->AddRecipient(p->m_owner) ;
			so->AddCivilisation(p->m_owner) ;
			g_slicEngine->Execute(so) ;
		}
	}

	m_peace -= p->m_global_happiness->GetWarDiscontent();

	m_peace += m_peace * buildingutil_GetLowerPeaceMovement(cd.GetEffectiveBuildings(), cd.GetOwner());

	m_tracker->SetHappiness(HAPPY_REASON_PEACE_MOVEMENT, m_peace);
	return m_peace;
}

double Happy::CalcPollution(CityData &cd, Player *p)
{
	if(wonderutil_GetNoPollutionUnhappiness(p->m_builtWonders)) {
		m_pollution = 0;
	} else {
		m_pollution = - p->GetPollutionUnhappyCoef() * cd.m_total_pollution;
	}
	m_tracker->SetHappiness(HAPPY_REASON_POLLUTION, m_pollution);
	return m_pollution;
}

void Happy::RecalcPollutionHappiness(CityData &cd, Player *p)
{
	m_happiness -= m_pollution;
	m_happiness += CalcPollution(cd, p);

	m_happiness -= m_pop_ent;
	m_happiness += CalcPopEntertain(cd, p);

#if 0
	double saveHappiness = m_happiness;
	sint32 delta;

	CalcHappiness(cd, true, delta, false);
	Assert(ceil(saveHappiness) == ceil(m_happiness));
#endif

	CalcCrime(cd, p);
}

double Happy::CalcCityIndependentWorkday(Player *player)
{
	double delta = (player->GetUnitlessWorkday() -
					player->GetWorkdayExpectation());
	if(delta > 0.0)
		return(delta * player->GetPositiveWorkdayCoef());
	else
		return(delta * player->GetNegativeWorkdayCoef());
}

double Happy::CalcCityIndependentWages(Player *player)
{
	double delta = player->GetUnitlessWages() - player->GetWagesExpectation();
	if(delta > 0.0)
		return(player->GetPositiveWagesCoef() * delta);
	else
		return(player->GetNegativeWagesCoef() * delta);
}

double Happy::CalcCityIndependentRations(Player *player)
{
	double delta = player->GetUnitlessRations() - player->GetRationsExpectation();
	if(delta > 0.0)
		return(player->GetPositiveRationsCoef() * delta);
	else
		return(player->GetNegativeRationsCoef() * delta);
}

double Happy::CalcWorkday(CityData &cd, Player *p)
{
	m_workday = CalcCityIndependentWorkday(p);

	m_tracker->SetHappiness(HAPPY_REASON_WORKDAY, m_workday);
	return m_workday;
}

double Happy::CalcWages(CityData &cd, Player *p)
{
	m_wages = CalcCityIndependentWages(p);

	m_tracker->SetHappiness(HAPPY_REASON_WAGES, m_wages);
	return m_wages;
}

double Happy::CalcRations(CityData &cd, Player *p)
{
	m_rations = CalcCityIndependentRations(p);

	m_tracker->SetHappiness(HAPPY_REASON_RATIONS, m_rations);
	return m_rations;
}

double Happy::CalcMartialLaw(CityData &cd, Player *p)
{
	sint32 mu = p->GetMaxMartialLawUnits();

	if (mu < 1) {
		m_martial_law = 0.0;
	} else {
		double me = p->GetMartialLawEffect();

		MapPoint pos;
		cd.m_home_city.GetPos(pos);
		CellUnitList *a = g_theWorld->GetArmyPtr(pos);


		sint32 count = 0;

		if (a)
		{
			sint32 n = a->Num();
			for (sint32 i = 0; i < n; i++) {
				// A city cell's army list can retain a stale id for a
				// unit already removed from the pool - RecalculateZOC
				// only purges stale ids from cells without a city (see
				// github_issue_480_unitdead_trigger_revalidate memory).
				// ExertsMartialLaw() -> GetDBRec() -> GetData()->
				// GetDBRec() dereferences NULL for such an id, so check
				// validity first, same as the established fix for
				// CellUnitList::GetOwner's equivalent stale-id crash.
				if ((*a)[i].IsValid() && (*a)[i].ExertsMartialLaw()) {
					count++;
				}
			}
		}
		m_martial_law = std::min(mu, count) * me;
	}

	m_tracker->SetHappiness(HAPPY_REASON_MARTIAL_LAW, m_martial_law);
	return m_martial_law;
}

double Happy::CalcPopEntertain(CityData &cd, Player *p)
{
	m_pop_ent  = cd.GetHappinessFromPops();
	m_tracker->SetHappiness(HAPPY_REASON_ENTERTAINERS, m_pop_ent);
	return m_pop_ent;
}

double Happy::CalcImprovementContentment(CityData &cd, Player *p)
{
	sint32 b;
	buildingutil_GetHappinessIncrement(cd.GetEffectiveBuildings(), b, cd.m_owner);
	m_improvement = b;

	m_tracker->SetHappiness(HAPPY_REASON_BUILDINGS, m_improvement);
	return m_improvement;
}

double Happy::CalcWonders(CityData &cd, Player *p)
{
	m_wonders = wonderutil_GetIncreaseHappinessEmpire(p->GetBuiltWonders());

	m_tracker->SetHappiness(HAPPY_REASON_WONDERS, m_wonders);
	return m_wonders;
}

double Happy::CalcCrime(CityData &cd, Player *p)
{
	double threshold = p->GetCrimeOffset();

	if (m_happiness > threshold)
	{
		m_crime = 0.0;
	}
	else
	{
		double base_crime = threshold - m_happiness;
		double cops = cd.GetImprovementCrimeMod() -
					  (double)(wonderutil_GetDecreaseCrimePercentage(p->GetBuiltWonders()) / 100.0);
		double total_crime = 0.01 * base_crime;
		total_crime += cops * total_crime;
		m_crime = std::min<double>(1.0, total_crime * p->GetCrimeCoef());
		if(m_crime < 0.0)
			m_crime = 0.0;
	}

	m_tracker->SetHappiness(HAPPY_REASON_CRIME, 0);
	return m_crime;
}

double Happy::CalcTimedChanges(CityData &cd, Player *p, bool projectedOnly,
                               bool isFirstPass)
{
	if (isFirstPass && !projectedOnly)
	{
		double ret = 0.0;

		m_tracker->ClearEntries(HAPPY_REASON_HAPPINESS_ATTACK,
		                        HAPPY_REASON_MAX);

		for
		(
			std::list<HappyTimer>::iterator ip	 = m_timedChanges.begin();
			ip != m_timedChanges.end();
			// p updated in loop
		)
		{
			double const	adj = ip->m_adjustment;
			ret += adj;
			m_tracker->AddTimedChange(ip->m_reason, adj);
			--ip->m_turnsRemaining;
			if (ip->m_turnsRemaining > 0)
			{
				++ip;
			}
			else
			{
				ip = m_timedChanges.erase(ip);
			}
		}

		m_timed = ret;
	}
	// else: No action: use cached value

	return m_timed;
}

double Happy::CalcStarvation(CityData &cd, Player *p)
{
	m_tracker->SetHappiness(HAPPY_REASON_STARVATION, 0.0);
	m_starvation = 0.0;

	return m_starvation;
}

void Happy::CountAffectivePop(CityData &cd)
{
}

//----------------------------------------------------------------------------
//
// Name       : Happy::CalcHappiness
//
// Description: Calculates the city's happiness.
//
// Parameters : CityData &cd:              The city data to calculate
//                                         the happiness for.
//              BOOL projectedOnly:        Calculate only projections.
//              sint32 &delta_martial_law: Filled with the difference
//                                         of old and ne happiness
//              BOOL isFirstPass:          Whether the method was already
//                                         called this turn.
//
// Globals    : g_slicEngine: The slic engine
//              g_player:     The list of players
//
// Returns    : -
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
void Happy::CalcHappiness(CityData &cd, bool projectedOnly,
                          sint32 &delta_martial_law,
                          bool isFirstPass)
{
	Player *p = g_player[cd.m_owner];

	CountAffectivePop(cd);

	m_happiness  = CalcBase(p);
	m_happiness += p->CityHappinessIncrease();
	m_happiness += cd.StyleHappinessIncr();
	m_happiness += cd.GoodHappinessIncr();		//EMOD 4-27-2006 to allow for luxury goods
	//m_happiness += cd.SectarianHappiness();		//EMOD 5-26-2006 affects of religious and ethnic violence
	m_happiness += cd.TileImpHappinessIncr();	//EMOD 8-29-2006 tileimps can give happiness

	if(cd.m_owner == PLAYER_INDEX_VANDALS)
	{
		SetFullHappinessTurns(0);
		return;
	}

	CalcTimedChanges(cd, p, projectedOnly, isFirstPass);

	const bool wasCelebrating = m_fullHappinessTurns > 0;
	SetFullHappinessTurns(p->m_global_happiness->GetFullHappinessTurns());
	if (m_fullHappinessTurns > 0)
		return;

	if(wonderutil_GetAllCitizensContent(p->m_builtWonders))
	{
		return;
	}

	if(buildingutil_GetNoUnhappyPeople(cd.GetEffectiveBuildings(), cd.GetOwner()))
	{
		return;
	}

	m_happiness += CalcSize(cd, p);
	// City ownership can change within a turn; projections need the current count.
	m_happiness += CalcTooManyCities(p, isFirstPass);
	if(isFirstPass)
	{
		m_happiness += CalcConquestDistress(cd, p);
	}
	else
	{
		if (wasCelebrating)
		{
			// The celebration skipped distance updates. Restore distress without decaying it twice.
			CalcDistanceFromCapitol(cd, p);
			m_tracker->SetHappiness(HAPPY_REASON_CONQUEST_DISTRESS, m_conquest_distress);
		}
		m_happiness += m_conquest_distress;
	}

	// The path cost is cached, but a wonder can change its penalty between turns.
	m_happiness += CalcDistanceFromCapitol(cd, p);
	m_happiness += CalcEnemyAction();
	m_happiness += CalcPollution(cd, p);

	m_happiness -= CalcStarvation(cd, p);

	m_happiness += CalcPeaceMovement(cd, p);

	m_happiness += CalcWorkday(cd, p);
	m_happiness += CalcWages  (cd, p);
	m_happiness += CalcRations(cd, p);

	m_happiness += p->GetTimedHappiness();
	m_happiness += m_timed;

	m_tracker->SetHappiness(HAPPY_REASON_ASSASSINATION, p->GetTimedHappiness());
	//m_tracker->SetHappiness(HAPPY_REASON_SECTHAPPY, cd.SectarianHappiness());

	double const		mlt = static_cast<double>(p->GetMartialLawThreshold());
	if(m_happiness < mlt)
	{
		double const	new_happiness =
			std::min(CalcMartialLaw(cd, p) + m_happiness,  mlt);
		delta_martial_law = sint32 (new_happiness - m_happiness + 0.5);
		m_happiness = new_happiness;
	}
	else
	{
		delta_martial_law = 0;
	}

	m_happiness += CalcPopEntertain(cd, p) +
		CalcImprovementContentment(cd, p) +
		CalcWonders(cd, p);

	m_happiness += CalcFeats(p);

	CalcCrime(cd, p);

	sint32 intHap = (sint32)m_happiness;
	sint32 newHappiness = g_slicEngine->CallMod(mod_CityHappiness, intHap, cd.GetHomeCity(), intHap);
	if(intHap != newHappiness)
		m_happiness = newHappiness;
}

void Happy::ResetCrime(CityData *cd, double target_happiness)
{
	m_happiness = target_happiness;
	CalcCrime(*cd, g_player[cd->m_owner]);
}


double Happy::GetGreedyPopHappiness(CityData &cd)
{
	double local_happiness = m_base;

	if(cd.m_owner == PLAYER_INDEX_VANDALS) {
		return local_happiness;
	}

	local_happiness += m_size;
	local_happiness += m_too_many_cities;
	local_happiness += m_empire_dist;
	local_happiness += m_pollution;
	local_happiness -= m_starvation;

	local_happiness += m_peace;

	Player *p = g_player[cd.m_owner];

	CalcWorkday(cd, p);
	CalcWages(cd, p);
	CalcRations(cd, p);

	if(m_workday + m_wages + m_rations > 0) {
		local_happiness += 2;
	} else {
	}






	double const	mlt = static_cast<double>(p->GetMartialLawThreshold());
	if (local_happiness < mlt)
	{
		local_happiness =
			std::min(CalcMartialLaw(cd, p) + local_happiness, mlt);
	}

	local_happiness +=
		CalcImprovementContentment(cd, p) +
		CalcWonders(cd, p);


	return local_happiness;

}


void Happy::AddTimer(sint32 turns, double adjust, HAPPY_REASON reason)
{
	m_timedChanges.push_back(HappyTimer(turns, adjust, reason));
	m_tracker->AddTimedChange(reason, adjust);
}

void Happy::RemoveTimerReason(HAPPY_REASON reason)
{
	for
	(
		std::list<HappyTimer>::iterator p = m_timedChanges.begin();
		p != m_timedChanges.end();
		// p updated in loop
	)
	{
		if (reason == p->m_reason)
		{
			p = m_timedChanges.erase(p);
		}
		else
		{
			++p;
		}
	}
}

void Happy::ClearTimedChanges()
{
	m_timedChanges.clear();
	m_tracker->ClearEntries(HAPPY_REASON_HAPPINESS_ATTACK,
	                        HAPPY_REASON_MAX);

	m_timed = 0;
}










void HappyTimer::Serialize(CivArchive &archive)
{
	if(archive.IsStoring()) {
		archive << m_turnsRemaining;
		archive << m_adjustment;

		archive.PutSINT32(m_reason);
	} else {
		archive >> m_turnsRemaining;
		archive >> m_adjustment;

		m_reason = (HAPPY_REASON)archive.GetSINT32();

	}
}





















bool Happy::ShouldRevolt(const sint32 incite_bonus) const
{
	return m_happiness < (g_theConstDB->Get(0)->GetRevolutionLevel() + incite_bonus);
}














bool Happy::IsVeryHappy(void) const
{
	return m_happiness >= g_theConstDB->Get(0)->GetVeryHappyThreshold();
}












void Happy::ForceRevolt(void)
{
	m_happiness = g_theConstDB->Get(0)->GetRevolutionLevel()-10 ;
}

void Happy::SetFullHappinessTurns(sint32 turns)
{
	if (turns > 0)
	{
		if (m_fullHappinessTurns == 0)
			m_tracker->ClearEntries(HAPPY_REASON_SMOKING_CRACK, HAPPY_REASON_MAX);
		m_happiness = 100;
	}
	m_fullHappinessTurns = turns;
	m_tracker->SetHappiness(HAPPY_REASON_WONDER_TURNS_REMAINING, turns);
}













uint32 Happy_Happy_GetVersion(void)
{
	return (k_HAPPY_VERSION_MAJOR<<16 | k_HAPPY_VERSION_MINOR) ;
}

void Happy::SaveTracker()
{
	m_tracker->SaveHappiness();
}

void Happy::RestoreTracker()
{
	m_tracker->RestoreHappiness();
}

double Happy::CalcFeats(Player *p)
{
	double res = g_featTracker->GetAdditiveEffect
	                (FEAT_EFFECT_INCREASE_HAPPINESS, p->m_owner);
	m_tracker->SetHappiness(HAPPY_REASON_FEATS, res);
	return res;
}

//----------------------------------------------------------------------------
//
// Name       : Happy::Copy
//
// Description: Copies the content from a Happy into this Happy.
//
// Parameters : Happy *copy    : The instance from that data should be
//                               copied into this instance.
//
// Globals    : g_network
//
// Returns    : -
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
void Happy::Copy(Happy *copy)
{
	memcpy(&m_happiness, &copy->m_happiness, (size_t)&m_crime + sizeof(m_crime) - (size_t)&m_happiness);
	m_timedChanges = copy->m_timedChanges;

	for (size_t i = 0; i < static_cast<size_t>(HAPPY_REASON_MAX); ++i)
	{
		double      data;
		StringId    name;
		copy->m_tracker->GetHappiness(static_cast<HAPPY_REASON>(i), data, name);
		m_tracker->SetHappiness(static_cast<HAPPY_REASON>(i), data);
	}
}
