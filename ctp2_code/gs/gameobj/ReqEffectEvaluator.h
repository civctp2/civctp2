//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ header
// Description  : Requirement-vector effect modifier table and evaluator (ENG-4)
//
//----------------------------------------------------------------------------

#ifdef HAVE_PRAGMA_ONCE
#pragma once
#endif
#ifndef __REQ_EFFECT_EVALUATOR_H__
#define __REQ_EFFECT_EVALUATOR_H__

#include <string>
#include <vector>
#include "Unit.h"

struct ReqEffectRule
{
	std::string          effect_name;
	sint32               value;
	std::vector<sint32>  req_advances;
	std::vector<sint32>  req_exclude_advances;
	std::vector<sint32>  req_buildings;
	sint32               req_gov;
	sint32               req_min_pop;

	ReqEffectRule()
	:	value(0),
		req_gov(-1),
		req_min_pop(-1)
	{}
};

class ReqEffectEvaluator
{
public:
	static ReqEffectEvaluator &Instance();

	void Clear();
	sint32 AddRule(const ReqEffectRule &rule);
	sint32 NumRules() const { return static_cast<sint32>(m_rules.size()); }

	bool MatchesPlayer(const ReqEffectRule &rule, sint32 player) const;
	bool MatchesCity(const ReqEffectRule &rule, sint32 player, const Unit &city) const;

	sint32 EvaluatePlayer(sint32 player, const char *effect_name) const;
	sint32 EvaluateCity(sint32 player, const Unit &city, const char *effect_name) const;

private:
	ReqEffectEvaluator() {}
	std::vector<ReqEffectRule> m_rules;
};

#endif // __REQ_EFFECT_EVALUATOR_H__
