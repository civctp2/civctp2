//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Requirement-vector effect modifier table and evaluator (ENG-4)
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "ReqEffectEvaluator.h"

#include "citydata.h"
#include "player.h"

ReqEffectEvaluator &ReqEffectEvaluator::Instance()
{
	static ReqEffectEvaluator s_instance;
	return s_instance;
}

void ReqEffectEvaluator::Clear()
{
	m_rules.clear();
}

sint32 ReqEffectEvaluator::AddRule(const ReqEffectRule &rule)
{
	m_rules.push_back(rule);
	return static_cast<sint32>(m_rules.size() - 1);
}

bool ReqEffectEvaluator::MatchesPlayer(const ReqEffectRule &rule, sint32 player) const
{
	if (player < 0 || player >= k_MAX_PLAYERS || !g_player[player])
		return false;

	const Player *p = g_player[player];

	if (rule.req_gov >= 0 && p->GetGovernmentType() != rule.req_gov)
		return false;

	for (size_t i = 0; i < rule.req_advances.size(); ++i)
	{
		if (rule.req_advances[i] >= 0 && !p->HasAdvance(rule.req_advances[i]))
			return false;
	}

	for (size_t i = 0; i < rule.req_exclude_advances.size(); ++i)
	{
		if (rule.req_exclude_advances[i] >= 0 && p->HasAdvance(rule.req_exclude_advances[i]))
			return false;
	}

	return true;
}

bool ReqEffectEvaluator::MatchesCity(const ReqEffectRule &rule, sint32 player, const Unit &city) const
{
	if (!MatchesPlayer(rule, player))
		return false;

	if (!city.IsValid() || !city.IsCity())
		return rule.req_buildings.empty() && rule.req_min_pop < 0;

	const CityData *cd = city.GetCityData();
	if (!cd)
		return false;

	if (rule.req_min_pop >= 0 && cd->PopCount() < rule.req_min_pop)
		return false;

	for (size_t i = 0; i < rule.req_buildings.size(); ++i)
	{
		sint32 bld = rule.req_buildings[i];
		if (bld >= 0 && (bld >= 64 || !cd->HasBuilding(bld)))
			return false;
	}

	return true;
}

sint32 ReqEffectEvaluator::EvaluatePlayer(sint32 player, const char *effect_name) const
{
	if (!effect_name || effect_name[0] == '\0')
		return 0;

	sint32 total = 0;
	for (size_t i = 0; i < m_rules.size(); ++i)
	{
		const ReqEffectRule &r = m_rules[i];
		if (r.effect_name == effect_name && r.req_buildings.empty() && r.req_min_pop < 0)
		{
			if (MatchesPlayer(r, player))
				total += r.value;
		}
	}
	return total;
}

sint32 ReqEffectEvaluator::EvaluateCity(sint32 player, const Unit &city, const char *effect_name) const
{
	if (!effect_name || effect_name[0] == '\0')
		return 0;

	sint32 total = 0;
	for (size_t i = 0; i < m_rules.size(); ++i)
	{
		const ReqEffectRule &r = m_rules[i];
		if (r.effect_name == effect_name && MatchesCity(r, player, city))
			total += r.value;
	}
	return total;
}
