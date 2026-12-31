//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Empire manager main tab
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
// - Use the same science percentage everywhere.
// - Added optimize sliders button and according callback function to allow
//   the player to optimize sliders, automaticly. - April 8th 2005 Martin Gühmann
// - Backwards compatibility crash prevention
// - All food, production and gold values are now updated, when a single
//   slider is moved, because happiness modifies crime, crime modifies
//   losses and production modifies pollution and pollution modifies crime.
//   This means all the values are modified even if only a single slider
//   is moved. Jul 7th 2005 Martin Gühmann
// - Added preparations for city resource calculation replacement. (Aug 12th 2005 Martin Gühmann)
// - Added SupportGold and CommodityGold to totalsaving calculation
// - TODO: need to expand this window and break down income (add franchises, advertsing etc)
// - Added more information to empire manager domestic tab. (22-Jul-2009 Maq)
// - Production received from own franchises in foreign cities is shown in
//   the production column; conversion gold is included in the savings sub
//   total (#189).
//
//----------------------------------------------------------------------------

#include "c3.h"

#include "CauseAndEffectTab.h"

#include "aui_ldl.h"
#include "AgreementMatrix.h"            // HasAgreement (Trade Pact / Research Pact)
#include "ctpai.h"                             // CtpAi::s_maxPlayers
#include "aui_region.h"
#include "aui_control.h"
#include "aui_tipwindow.h"
#include "aui_uniqueid.h"
#include "buildingutil.h"
#include "c3math.h"                     // AsPercentage
#include "ConstRecord.h"                // g_theConstDB
#include "c3slider.h"
#include "colorset.h"                   // g_colorSet
#include "ctp2_button.h"
#include "ctp2_spinner.h"
#include "ctp2_Static.h"
#include "ctp2_Tab.h"
#include "DomesticManagementDialog.h"
#include "FeatTracker.h"                // g_featTracker
#include "GameSettings.h"
#include "governor.h"                   // To allow automatic slider optimization
#include "GovernmentRecord.h"
#include "Happy.h"
#include "network.h"
#include "pixelutils.h"
#include "player.h"
#include "PopRecord.h"                  // g_thePopDB
#include "primitives.h"
#include "SelItem.h"
#include "Sci.h"                        // Science::ComputeScienceFromResearchPacts
#include "TradeRoute.h"                 // TradeRoute::GetSourceResource
#include "TradeRouteData.h"             // TradeRouteData::IsBeingPirated
#include "tradeutil.h"                  // tradeutil_GetTradeValue
#include "StrDB.h"
#include "UnitData.h"
#include "UnitDynArr.h"
#include "WonderRecord.h"
#include "wonderutil.h"
#include "TradePool.h"

// Guard: the hover texts are format strings loaded from the string DB (i.e. from
// translation files). Only accept the exact conversion sequence the caller supplies;
// otherwise fall back to the built-in English format.
static bool PactFormatMatches(const MBCHAR *fmt, const char *specs)
{
	if (fmt == NULL)
	{
		return false;
	}
	size_t n = 0;
	size_t const count = strlen(specs);
	for (const MBCHAR *p = fmt; *p != 0; ++p)
	{
		if (*p != '%')
		{
			continue;
		}
		++p;
		if (*p == '%')
		{
			continue;
		}
		if (n >= count || *p != specs[n])
		{
			return false;
		}
		++n;
	}
	return n == count;
}

static aui_TipWindow *RowTipWindow(aui_Control *control)
{
	if (control == NULL)
	{
		return NULL;
	}
	aui_TipWindow *tipwin = static_cast<aui_TipWindow *>(control->GetTipWindow());
	if (tipwin == NULL)
	{
		AUI_ERRCODE errcode = AUI_ERRCODE_OK;
		tipwin = new aui_TipWindow(&errcode, aui_UniqueId(), "DefaultTipWindow");
		if (!AUI_NEWOK(tipwin, errcode))
		{
			return NULL;
		}
		aui_Ldl::Remove(tipwin);
		control->SetTipWindow(tipwin);
	}
	return tipwin;
}

// Turn a one-line hover text into a readable popup: the row label is the
// title line, the body is word-wrapped to about 62 bytes per line.
// Explicit newlines in the body are kept (used for the per-wonder lists).
static void RowTipText(const MBCHAR *title, const MBCHAR *body, MBCHAR *out, size_t outSize)
{
	if (outSize == 0)
	{
		return;
	}
	out[0] = 0;
	size_t pos = 0;
	if (title != NULL && *title != 0)
	{
		char const *bodyText = (body != NULL) ? body : "";
		size_t titleLen = strlen(title);
		size_t cmpLen = titleLen;
		if (cmpLen > 0 && title[cmpLen - 1] == ':')
		{
			--cmpLen;
		}
		if (cmpLen == 0 || strncmp(bodyText, title, cmpLen) != 0)
		{
			if (titleLen > outSize - 2)
			{
				titleLen = outSize - 2;
			}
			memcpy(out, title, titleLen);
			pos = titleLen;
			out[pos++] = '\n';
			out[pos] = 0;
		}
	}
	size_t lineLen = 0;
	bool atLineStart = true;
	const MBCHAR *p = (body != NULL) ? body : "";
	bool truncated = false;
	while (*p != 0)
	{
		if (*p == '\n')
		{
			if (pos + 2 >= outSize)
			{
				truncated = true;
				break;
			}
			out[pos++] = '\n';
			out[pos] = 0;
			lineLen = 0;
			atLineStart = true;
			++p;
			continue;
		}
		if (*p == ' ')
		{
			++p;
			continue;
		}
		const MBCHAR *word = p;
		if (*p == '(')
		{
			// Keep a parenthesised phrase together so it is not split across lines.
			while (*p != 0 && *p != ')' && *p != '\n')
			{
				++p;
			}
			if (*p == ')')
			{
				++p;
			}
		}
		else
		{
			while (*p != 0 && *p != ' ' && *p != '\n')
			{
				++p;
			}
		}
		size_t const wordLen = static_cast<size_t>(p - word);
		if (!atLineStart && lineLen + 1 + wordLen > 62)
		{
			if (pos + 2 >= outSize)
			{
				truncated = true;
				break;
			}
			out[pos++] = '\n';
			out[pos] = 0;
			lineLen = 0;
			atLineStart = true;
		}
		size_t const needed = (atLineStart ? 0 : 1) + wordLen;
		if (pos + needed + 1 >= outSize)
		{
			truncated = true;
			break;
		}
		if (!atLineStart)
		{
			out[pos++] = ' ';
			++lineLen;
		}
		memcpy(out + pos, word, wordLen);
		pos += wordLen;
		lineLen += wordLen;
		atLineStart = false;
	}
	if (truncated && pos + 3 < outSize)
	{
		out[pos++] = '.';
		out[pos++] = '.';
		out[pos++] = '.';
	}
	out[pos] = 0;
}

static void SetRowTips(aui_Control *label, aui_Control *value, const MBCHAR *title, const MBCHAR *body)
{
	MBCHAR tip[2048];
	RowTipText(title, body, tip, sizeof(tip));
	aui_Control *const controls[2] = { label, value };
	for (int i = 0; i < 2; ++i)
	{
		aui_TipWindow *const tipwin = RowTipWindow(controls[i]);
		if (tipwin != NULL)
		{
			tipwin->SetTipText(tip);
		}
	}
}

static void AppendTipLine(MBCHAR *out, size_t outSize, const MBCHAR *line)
{
	if (outSize == 0)
		return;
	size_t pos = strlen(out);
	if (pos >= 3 && strcmp(out + pos - 3, "...") == 0)
		return; // already marked as truncated
	size_t const len = strlen(line);
	bool const needNl = (pos > 0);
	if (pos + (needNl ? 1 : 0) + len > outSize - 1)
	{
		if (pos + (needNl ? 1 : 0) + 3 < outSize)
		{
			if (needNl)
				out[pos++] = '\n';
			out[pos++] = '.';
			out[pos++] = '.';
			out[pos++] = '.';
			out[pos] = 0;
		}
		return;
	}
	if (needNl)
		out[pos++] = '\n';
	memcpy(out + pos, line, len);
	pos += len;
	out[pos] = 0;
}

static void AppendTipNone(MBCHAR *out, size_t outSize)
{
	MBCHAR const *none = g_theStringDB->GetNameStr("str_ldl_DD_FW_NONE");
	AppendTipLine(out, outSize,
	              (none != NULL) ? none : "Nothing currently contributes here.");
}

static const MBCHAR *RowTipFormat(const MBCHAR *key, const char *specs, const MBCHAR *fallback)
{
	MBCHAR const *fmt = g_theStringDB->GetNameStr(key);
	if (!PactFormatMatches(fmt, specs))
	{
		return fallback;
	}
	return fmt;
}

static void AppendWonderTipLine(MBCHAR *out, size_t outSize, sint32 wonder,
                                sint32 value, bool percent)
{
	WonderRecord const *rec = (g_theWonderDB != NULL) ? g_theWonderDB->Get(wonder) : NULL;
	MBCHAR const *name = (rec != NULL) ? rec->GetNameText() : NULL;
	if (name == NULL)
	{
		name = "?";
	}
	MBCHAR line[256];
	if (percent)
	{
		snprintf(line, sizeof(line), "%s: +%d%%", name, value);
	}
	else
	{
		snprintf(line, sizeof(line), "%s: +%d", name, value);
	}
	AppendTipLine(out, outSize, line);
}

static void SetRowTipByPath(const MBCHAR *ldlBlock, const char *rowPath,
                            aui_Control *value, const MBCHAR *title, const MBCHAR *body)
{
	MBCHAR path[256];
	snprintf(path, sizeof(path), "%s.Label", rowPath);
	aui_Control *label = static_cast<aui_Control*>(aui_Ldl::GetObject(ldlBlock, path));
	SetRowTips(label, value, title, body);
}

static void SetRowExplanation(const MBCHAR *ldlBlock, const char *rowPath,
                              aui_Control *value, const MBCHAR *labelKey,
                              const MBCHAR *tipKey, const MBCHAR *fallback)
{
	MBCHAR const *title = g_theStringDB->GetNameStr(labelKey);
	MBCHAR const *body = g_theStringDB->GetNameStr(tipKey);
	if (body == NULL)
	{
		body = fallback;
	}
	SetRowTipByPath(ldlBlock, rowPath, value, title, body);
}

static void BuildFeatsWondersFoodTip(Player *player, sint32 percent, sint32 cityCount,
                                     sint32 total, MBCHAR *out, size_t outSize)
{
	out[0] = 0;
	MBCHAR const *fmt = RowTipFormat("str_ldl_DD_FW_FOOD_TIP", "ddd",
		"Wonders increase the harvest by %d%% across %d cities (+%d food in total).");
	snprintf(out, outSize, fmt, percent, cityCount, total);
	bool any = false;
	uint64 const mask = player->m_builtWonders;
	for (sint32 w = 0; w < 64 && w < g_theWonderDB->NumRecords(); ++w)
	{
		if (((mask >> w) & 1) == 0 || wonderutil_IsObsolete(w))
		{
			continue;
		}
		sint32 const value = wonderutil_GetIncreaseFoodAllCities((uint64)1 << w);
		if (value != 0)
		{
			AppendWonderTipLine(out, outSize, w, value, true);
			any = true;
		}
	}
	if (!any)
	{
		AppendTipNone(out, outSize);
	}
}

static void BuildFeatsWondersPercentTip(const MBCHAR *fmtKey, const MBCHAR *fallback,
                                        sint32 featPercent, sint32 wonderPercent,
                                        Player *player, MBCHAR *out, size_t outSize,
                                        bool production)
{
	out[0] = 0;
	MBCHAR const *fmt = RowTipFormat(fmtKey, "dd", fallback);
	snprintf(out, outSize, fmt, featPercent, wonderPercent);
	bool any = false;
	uint64 const mask = player->m_builtWonders;
	for (sint32 w = 0; w < 64 && w < g_theWonderDB->NumRecords(); ++w)
	{
		if (((mask >> w) & 1) == 0 || wonderutil_IsObsolete(w))
		{
			continue;
		}
		uint64 const bit = (uint64)1 << w;
		sint32 const value = production
			? wonderutil_GetIncreaseProduction(bit)
			: wonderutil_GetIncreaseKnowledgePercentage(bit);
		if (value != 0)
		{
			AppendWonderTipLine(out, outSize, w, value, true);
			any = true;
		}
	}
	if (!any && featPercent == 0)
	{
		AppendTipNone(out, outSize);
	}
}

static void BuildFeatsWondersGoldTip(Player *player, sint32 featPercent, sint32 featGoldTotal,
                                     sint32 wonderGoldTotal, MBCHAR *out, size_t outSize)
{
	out[0] = 0;
	MBCHAR const *fmt = RowTipFormat("str_ldl_DD_FW_GOLD_TIP", "ddd",
		"Feats +%d%% of city gold (+%d gold); wonders +%d gold empire-wide.");
	snprintf(out, outSize, fmt, featPercent, featGoldTotal, wonderGoldTotal);

	sint32 waterRoutes = 0;
	sint32 intlRoutes = 0;
	TradeDynamicArray const &routes = g_theTradePool->GetAllRoutes();
	for (sint32 i = 0; i < routes.Num(); ++i)
	{
		TradeRoute route = routes.Get(i);
		if (!route.IsActive())
		{
			continue;
		}
		Unit source(route.GetSource());
		sint32 const srcOwner = source.GetOwner();
		if (route.CrossesWater())
		{
			++waterRoutes;
		}
		Unit dest(route.GetDestination());
		if (dest.GetOwner() != srcOwner)
		{
			++intlRoutes;
		}
	}

	sint32 tvPop = 0;
	if (wonderutil_GetGoldPerTelevision(player->m_builtWonders) > 0)
	{
		for (sint32 p = 0; p < k_MAX_PLAYERS; ++p)
		{
			if (p == player->GetOwner() || g_player[p] == NULL)
			{
				continue;
			}
			UnitDynamicArray *cities = g_player[p]->GetAllCitiesList();
			for (sint32 i = 0; i < cities->Num(); ++i)
			{
				CityData *cd = (*cities)[i].GetData()->GetCityData();
				if (buildingutil_GetTelevision(cd->GetEffectiveBuildings(), p))
				{
					tvPop += cd->PopCount();
				}
			}
		}
	}

	bool any = false;
	uint64 const mask = player->m_builtWonders;
	for (sint32 w = 0; w < 64 && w < g_theWonderDB->NumRecords(); ++w)
	{
		if (((mask >> w) & 1) == 0 || wonderutil_IsObsolete(w))
		{
			continue;
		}
		uint64 const bit = (uint64)1 << w;
		sint32 contribution = wonderutil_GetBonusGold(bit);
		contribution += wonderutil_GetGoldPerWaterTradeRoute(bit) * waterRoutes;
		contribution += wonderutil_GetGoldPerInternationalTradeRoute(bit) * intlRoutes;
		contribution += wonderutil_GetGoldPerTelevision(bit) * tvPop;
		sint32 const perBuilding = wonderutil_GetGoldPerBuildingAnywhere(bit);
		if (perBuilding > 0)
		{
			WonderRecord const *rec = wonderutil_Get(w, player->GetOwner());
			if (rec != NULL)
			{
				sint32 popSum = 0;
				for (sint32 h = 0; h < rec->GetNumBuildingAnywhere(); ++h)
				{
					sint32 const bidx = rec->GetBuildingAnywhereIndex(h);
					for (sint32 p = 0; p < k_MAX_PLAYERS; ++p)
					{
						if (p == player->GetOwner() || g_player[p] == NULL)
						{
							continue;
						}
						UnitDynamicArray *cities = g_player[p]->GetAllCitiesList();
						for (sint32 i = 0; i < cities->Num(); ++i)
						{
							CityData *cd = (*cities)[i].GetData()->GetCityData();
							if (cd->HasBuilding(bidx))
							{
								popSum += cd->PopCount();
							}
						}
					}
				}
				contribution += perBuilding * popSum;
			}
		}
		if (contribution != 0)
		{
			AppendWonderTipLine(out, outSize, w, contribution, false);
			any = true;
		}
	}
	if (!any && featGoldTotal == 0)
	{
		AppendTipNone(out, outSize);
	}
}

static sint32 RoundToNearestInt(double v)
{
	return (v >= 0.0) ? static_cast<sint32>(v + 0.5)
	                  : static_cast<sint32>(v - 0.5);
}

static void BuildGovernmentTip(Player *player, sint32 baseBeforeGov, double coef,
                               sint32 rowValue, MBCHAR *out, size_t outSize,
                               bool roundDown = false)
{
	out[0] = 0;
	GovernmentRecord const *gov = g_theGovernmentDB->Get(player->GetGovernmentType());
	MBCHAR const *govName = (gov != NULL) ? gov->GetNameText() : "?";
	MBCHAR const *cur = g_theStringDB->GetNameStr("str_ldl_DD_GOV_CURRENT");
	MBCHAR line[256];
	snprintf(line, sizeof(line), "%s: %s",
	         (cur != NULL) ? cur : "Current Government", govName);
	AppendTipLine(out, outSize, line);

	sint32 const coefPct = static_cast<sint32>(100.0 * coef + 0.5);

	MBCHAR const *baseFmt = RowTipFormat("str_ldl_DD_GOV_TIP_BASE", "d",
		"Before government: %d");
	snprintf(line, sizeof(line), baseFmt, baseBeforeGov);
	AppendTipLine(out, outSize, line);

	MBCHAR const *coefFmt = RowTipFormat("str_ldl_DD_GOV_TIP_COEF", "d",
		"Coefficient: %d%%");
	snprintf(line, sizeof(line), coefFmt, coefPct);
	AppendTipLine(out, outSize, line);

	MBCHAR const *rowFmt = RowTipFormat(
		roundDown ? "str_ldl_DD_GOV_TIP_ROW_GOLD" : "str_ldl_DD_GOV_TIP_ROW", "ddd",
		roundDown
			? "Row = sum over cities of (base x %d%%, rounded down) - %d = %d"
			: "At %d%% of a base harvest of %d, the change in food is %d.");
	snprintf(line, sizeof(line), rowFmt, coefPct, baseBeforeGov, rowValue);
	AppendTipLine(out, outSize, line);
}

static sint32 k_ONE_FIVE__NEG_TWO_TWO_CONVERSION = 3;
static sint32 k_ZERO_FOUR__NEG_TWO_TWO_CONVERSION = 2;

CauseAndEffectTab::CauseAndEffectTab(const MBCHAR *ldlBlock) :
m_tabPanel(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock))),
m_detailsButton(static_cast<ctp2_Button*>(aui_Ldl::GetObject(
	"DomesticDialog.DetailsButton"))),
m_optimizeSliderButton(static_cast<ctp2_Button*>(aui_Ldl::GetObject(
	"DomesticDialog.OptimizeSlidersButton"))), // Added by Martin Gühmann
m_numberOfCities(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"CitiesValue"))),
m_population(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"PopulationValue"))),

m_happinessValue(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"HappinessValue"))),
m_happinessBar(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"HappinessBar"))),

m_government(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"CurrentGovernment"))),
m_foodRationsSpinner(static_cast<C3Slider*>(aui_Ldl::GetObject(ldlBlock,
	"Food.Modify.Primary.Slider"))),
//m_foodRequired(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
//	"Food.Modify.Secondary.Value"))),
m_foodHappinessValue(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Food.Modify.Primary.Value"))),
m_foodCurValue(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Food.Modify.Primary.CurValue"))),
m_foodHappinessIcon(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Food.Modify.Primary.Icon"))),

m_detailsFoodTotal(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Food.InformationDetails.Collected.Value"))),
m_detailsFoodTerrainTotal(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Food.InformationDetails.Terrain.Value"))),
m_detailsFoodFromBuildings(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Food.InformationDetails.Buildings.Value"))),
m_detailsFoodFarmers(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Food.InformationDetails.Farmers.Value"))),
m_detailsFoodFeatWonder(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Food.InformationDetails.FeatsWonders.Value"))),
m_detailsFoodGovBonus(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Food.InformationDetails.FoodGovBonus.Value"))),
m_detailsFoodCrime(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Food.InformationDetails.Crime.Value"))),
m_detailsFoodConsumed(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Food.InformationDetails.Consumed.Value"))),
m_detailsFoodStored(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Food.InformationDetails.Remainder.Value"))),
m_summaryFoodTotal(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Food.InformationSummary.Collected.Value"))),
m_summaryFoodConsumed(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Food.InformationSummary.Consumed.Value"))),
m_summaryFoodCrime(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Food.InformationSummary.Crime.Value"))),
m_summaryFoodStored(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Food.InformationSummary.Remainder.Value"))),

m_productionWorkdaySpinner(static_cast<C3Slider*>(aui_Ldl::GetObject(ldlBlock,
	"Production.Modify.Primary.Slider"))),
m_productionPublicWorksSpinner(static_cast<ctp2_Spinner*>(aui_Ldl::GetObject(ldlBlock,
	"PWSpinner"))),

m_productionHappinessValue(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Production.Modify.Primary.Value"))),
m_productionCurValue(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Production.Modify.Primary.CurValue"))),
m_productionHappinessIcon(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Production.Modify.Primary.Icon"))),

m_detailsProductionTotal(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Production.InformationDetails.Collected.Value"))),
m_detailsProdTerrainTotal(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Production.InformationDetails.Terrain.Value"))),
m_detailsProdWorkdayTotal(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Production.InformationDetails.Workday.Value"))),
m_detailsProdFromBuildingsTotal(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Production.InformationDetails.ProdBuildings.Value"))),
m_detailsProductionLaborersTotal(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Production.InformationDetails.Laborers.Value"))),
m_detailsProductionFeatWonderTotal(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Production.InformationDetails.FeatsWonders.Value"))),
m_detailsProductionFranchises(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Production.InformationDetails.Franchises.Value"))),
m_detailsProductionGovBonusTotal(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Production.InformationDetails.ProdGovBonus.Value"))),
m_detailsProductionFranchiseBioLoss(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Production.InformationDetails.Enemy.Value"))),
m_detailsProductionCrime(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Production.InformationDetails.Crime.Value"))),
m_detailsProductionUnitUpkeep(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Production.InformationDetails.Upkeep.Value"))),
m_detailsProductionPublicWorks(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Production.InformationDetails.PublicWorks.Value"))),
m_detailsProductionCityUse(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Production.InformationDetails.CityUse.Value"))),
m_summaryProductionTotal(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Production.InformationSummary.Collected.Value"))),
m_summaryProductionFranchiseBioLoss(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Production.InformationSummary.Enemy.Value"))),
m_summaryProductionFranchises(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Production.InformationSummary.Franchises.Value"))),
m_summaryProductionUnitUpkeep(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Production.InformationSummary.Upkeep.Value"))),
m_summaryProductionCrime(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Production.InformationSummary.Crime.Value"))),
m_summaryProductionPublicWorks(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Production.InformationSummary.PublicWorks.Value"))),
m_summaryProductionCityUse(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Production.InformationSummary.CityUse.Value"))),

m_commerceWagesSpinner(static_cast<C3Slider*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.Modify.Primary.Slider"))),
m_commerceScienceTaxSpinner(static_cast<ctp2_Spinner*>(aui_Ldl::GetObject(ldlBlock,
	"ScieTaxSpinner"))),
m_commerceHappinessValue(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.Modify.Primary.Value"))),
m_commerceCurValue(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.Modify.Primary.CurValue"))),
m_commerceHappinessIcon(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.Modify.Primary.Icon"))),

m_detailsCommerceTerrain(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationDetails.Terrain.Value"))),
m_detailsCommerceWages(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationDetails.Wages.Value"))),
m_detailsCommerceBuildingUpkeep(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationDetails.Upkeep.Value"))),
m_detailsCommerceTotal(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationDetails.Collected.Value"))),
m_detailsCommerceScieCrime(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationDetails.Crime.Value"))),
m_detailsCommerceGoldCrime(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationDetails.GoldCrime.Value"))),
m_detailsCommerceScienceBasic(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationDetails.BasicScience.Value"))),
m_detailsGoldFromCommerce(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationDetails.BasicGold.Value"))),
m_detailsCommerceScienceBuildings(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationDetails.ScienceBuildings.Value"))),
m_detailsCommerceGoldBuildings(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationDetails.GoldBuildings.Value"))),
m_detailsCommerceScientistsScie(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationDetails.Scientists.Value"))),
m_detailsCommerceFeatWonderScie(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationDetails.FeatsWondersScie.Value"))),
m_detailsCommerceMerchantsGold(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationDetails.Merchants.Value"))),
m_detailsCommerceFeatWonderGold(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationDetails.FeatsWondersGold.Value"))),
m_detailsCommerceTradeGold(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationDetails.TradeGold.Value"))),
m_detailsCommerceResearchPacts(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationDetails.ResearchPacts.Value"))),
m_detailsCommerceTradePacts(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationDetails.TradePacts.Value"))),
m_detailsCommerceResearchPactsLabel(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationDetails.ResearchPacts.Label"))),
m_detailsCommerceTradePactsLabel(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationDetails.TradePacts.Label"))),
m_detailsCommercePiracy(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationDetails.Piracy.Value"))),
m_detailsCommercePiracyLabel(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationDetails.Piracy.Label"))),
m_detailsCommerceCommodity(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationDetails.CommodityMarket.Value"))),
m_detailsCommerceCommodityLabel(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationDetails.CommodityMarket.Label"))),
m_detailsCommerceAdjust(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationDetails.Adjustment.Value"))),
m_detailsCommerceAdjustLabel(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationDetails.Adjustment.Label"))),
m_detailsCommercePollutionPact(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationDetails.PollutionPact.Value"))),
m_detailsCommercePollutionPactLabel(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationDetails.PollutionPact.Label"))),
m_detailsCommerceConversionsGold(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationDetails.ConversionsGold.Value"))),
m_detailsProductionAdvertisements(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Production.InformationDetails.Adverts.Value"))),
m_detailsCommerceScienceGov(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationDetails.ScieGovBonus.Value"))),
m_detailsCommerceGoldGov(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationDetails.GoldGovBonus.Value"))),
m_detailsCommerceScieSubTotal(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationDetails.ScieSubTotal.Value"))),
m_detailsCommerceGoldSubTotal(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationDetails.GoldSubTotal.Value"))),
m_detailsCommerceConvGoldLoss(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationDetails.Enemy.Value"))),
m_detailsCommerceUnitWages(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationDetails.UnitWages.Value"))),
m_detailsCommerceScience(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationDetails.Science.Value"))),
m_detailsCommerceSavings(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationDetails.Savings.Value"))),
m_summaryCommerceTotal(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationSummary.Collected.Value"))),
m_summaryCommerceScieSubTotal(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationSummary.ScieSubTotal.Value"))),
m_summaryCommerceGoldSubTotal(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationSummary.GoldSubTotal.Value"))),
m_summaryCommerceConvGoldLoss(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationSummary.Enemy.Value"))),
m_summaryCommerceUnitWages(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationSummary.UnitWages.Value"))),
m_summaryCommerceScieCrime(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationSummary.ScieCrime.Value"))),
m_summaryCommerceGoldCrime(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationSummary.GoldCrime.Value"))),
m_summaryCommerceScience(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationSummary.Science.Value"))),
m_summaryCommerceSavings(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationSummary.Savings.Value"))),
m_summaryCommerceConversionsGold(static_cast<ctp2_Static*>(aui_Ldl::GetObject(ldlBlock,
	"Commerce.InformationSummary.ConversionsGold.Value")))
{

	Assert(m_numberOfCities);
	m_numberOfCitiesColor = m_numberOfCities->GetTextColor();
	Assert(m_population);
	Assert(m_happinessValue);
	Assert(m_happinessBar);
	Assert(m_government);
	Assert(m_foodRationsSpinner);
	Assert(m_foodHappinessValue);
	Assert(m_foodCurValue);
	Assert(m_foodHappinessIcon);
	Assert(m_detailsFoodTotal);
	Assert(m_detailsFoodTerrainTotal);
	Assert(m_detailsFoodFromBuildings);
	Assert(m_detailsFoodFarmers);
	Assert(m_detailsFoodFeatWonder);
	Assert(m_detailsFoodGovBonus);
	Assert(m_detailsFoodCrime);
	Assert(m_detailsFoodConsumed);
	Assert(m_detailsFoodStored);
	Assert(m_summaryFoodTotal);
	Assert(m_summaryFoodConsumed);
	Assert(m_summaryFoodCrime);
	Assert(m_summaryFoodStored);
	Assert(m_productionWorkdaySpinner);
	Assert(m_productionPublicWorksSpinner);
	Assert(m_productionHappinessValue);
	Assert(m_productionHappinessIcon);
	Assert(m_detailsProductionTotal);
	Assert(m_detailsProdTerrainTotal);
	Assert(m_detailsProdWorkdayTotal);
	Assert(m_detailsProdFromBuildingsTotal);
	Assert(m_detailsProductionLaborersTotal);
	Assert(m_detailsProductionFeatWonderTotal);
	Assert(m_detailsProductionFranchises);
	Assert(m_detailsProductionGovBonusTotal);
	Assert(m_detailsProductionFranchiseBioLoss);
	Assert(m_detailsProductionCrime);
	Assert(m_detailsProductionUnitUpkeep);
	Assert(m_detailsProductionPublicWorks);
	Assert(m_detailsProductionCityUse);
	Assert(m_summaryProductionTotal);
	Assert(m_summaryProductionFranchiseBioLoss);
	Assert(m_summaryProductionFranchises);
	Assert(m_summaryProductionUnitUpkeep);
	Assert(m_summaryProductionCrime);
	Assert(m_summaryProductionPublicWorks);
	Assert(m_summaryProductionCityUse);
	Assert(m_commerceWagesSpinner);
	Assert(m_commerceScienceTaxSpinner);
	Assert(m_commerceHappinessValue);
	Assert(m_commerceHappinessIcon);
	Assert(m_detailsCommerceTerrain);
	Assert(m_detailsCommerceWages);
	Assert(m_detailsCommerceBuildingUpkeep);
	Assert(m_detailsCommerceTotal);
	Assert(m_detailsCommerceScieCrime);
	Assert(m_detailsCommerceGoldCrime);
	Assert(m_detailsCommerceScienceBasic);
	Assert(m_detailsGoldFromCommerce);
	Assert(m_detailsCommerceScienceBuildings);
	Assert(m_detailsCommerceGoldBuildings);
	Assert(m_detailsCommerceScientistsScie);
	Assert(m_detailsCommerceFeatWonderScie);
	Assert(m_detailsCommerceMerchantsGold);
	Assert(m_detailsCommerceFeatWonderGold);
	Assert(m_detailsCommerceTradeGold);
	Assert(m_detailsCommerceResearchPacts);
	Assert(m_detailsCommerceTradePacts);
	Assert(m_detailsCommerceResearchPactsLabel);
	Assert(m_detailsCommerceTradePactsLabel);
	Assert(m_detailsCommercePiracy);
	Assert(m_detailsCommercePiracyLabel);
	Assert(m_detailsCommerceCommodity);
	Assert(m_detailsCommerceCommodityLabel);
	Assert(m_detailsCommerceAdjust);
	Assert(m_detailsCommerceAdjustLabel);
	Assert(m_detailsCommercePollutionPact);
	Assert(m_detailsCommercePollutionPactLabel);
	Assert(m_detailsCommerceConversionsGold);
	Assert(m_detailsProductionAdvertisements);
	Assert(m_detailsCommerceScienceGov);
	Assert(m_detailsCommerceGoldGov);
	Assert(m_detailsCommerceScieSubTotal);
	Assert(m_detailsCommerceGoldSubTotal);
	Assert(m_detailsCommerceConvGoldLoss);
	Assert(m_detailsCommerceUnitWages);
	Assert(m_detailsCommerceScience);
	Assert(m_detailsCommerceSavings);
	Assert(m_summaryCommerceTotal);
	Assert(m_summaryCommerceScieSubTotal);
	Assert(m_summaryCommerceGoldSubTotal);
	Assert(m_summaryCommerceConvGoldLoss);
	Assert(m_summaryCommerceUnitWages);
	Assert(m_summaryCommerceScieCrime);
	Assert(m_summaryCommerceGoldCrime);
	Assert(m_summaryCommerceScience);
	Assert(m_summaryCommerceSavings);
	Assert(m_summaryCommerceConversionsGold);

	m_tab = (static_cast<ctp2_Tab*>(aui_Ldl::GetObject("DomesticDialog.TabGroup.Tab1")));

	strcpy(m_ldlBlock,ldlBlock);

	DisplayDetails(false);

	m_tabPanel->SetShowCallback(DetailsShowCallback, this);
	m_detailsButton->SetActionFuncAndCookie(
		DetailsButtonActionCallback, this);

	if (m_optimizeSliderButton)
	{
		m_optimizeSliderButton->SetActionFuncAndCookie(OptimizeSlidersButtonActionCallback, this);
	}
	m_happinessBar->SetDrawCallbackAndCookie(
		HappinessBarActionCallback, this, false);
	m_foodRationsSpinner->SetActionFuncAndCookie(
		RationsSpinnerActionCallback, this);
	m_productionWorkdaySpinner->SetActionFuncAndCookie(
		WorkdaySpinnerActionCallback, this);
	m_productionPublicWorksSpinner->SetSpinnerCallback(
		PublicWorksSpinnerActionCallback, this);
	m_commerceWagesSpinner->SetActionFuncAndCookie(
		WagesSpinnerActionCallback, this);
	m_commerceScienceTaxSpinner->SetSpinnerCallback(
		ScienceTaxSpinnerActionCallback, this);

	m_tab->SetActionFuncAndCookie(CauseAndEffectTabActionCallback, this);
}

void CauseAndEffectTab::Update(bool recalculateCities)
{
	if(g_network.GetSensitiveUIBlocked())
		return;

	if (recalculateCities)
		UpdateCities();

	UpdateGeneral();

	UpdateFoodSpinners();
	UpdateProductionSpinners();
	UpdateCommerceSpinners();

	UpdateFoodValues();
	UpdateProductionValues();
	UpdateCommerceValues();
}

void CauseAndEffectTab::DisplayDetails(bool flag)
{
	m_displayDetails = flag;

	if(m_tabPanel->IsHidden())
		return;

	if(m_displayDetails)
	{
		static_cast<ctp2_Static*>(aui_Ldl::GetObject(m_ldlBlock,
			"Food.InformationDetails"))->Show();
		static_cast<ctp2_Static*>(aui_Ldl::GetObject(m_ldlBlock,
			"Production.InformationDetails"))->Show();
		static_cast<ctp2_Static*>(aui_Ldl::GetObject(m_ldlBlock,
			"Commerce.InformationDetails"))->Show();
		static_cast<ctp2_Static*>(aui_Ldl::GetObject(m_ldlBlock,
			"Food.InformationSummary"))->Hide();
		static_cast<ctp2_Static*>(aui_Ldl::GetObject(m_ldlBlock,
			"Production.InformationSummary"))->Hide();
		static_cast<ctp2_Static*>(aui_Ldl::GetObject(m_ldlBlock,
			"Commerce.InformationSummary"))->Hide();
	}
	else
	{
		static_cast<ctp2_Static*>(aui_Ldl::GetObject(m_ldlBlock,
			"Food.InformationDetails"))->Hide();
		static_cast<ctp2_Static*>(aui_Ldl::GetObject(m_ldlBlock,
			"Production.InformationDetails"))->Hide();
		static_cast<ctp2_Static*>(aui_Ldl::GetObject(m_ldlBlock,
			"Commerce.InformationDetails"))->Hide();
		static_cast<ctp2_Static*>(aui_Ldl::GetObject(m_ldlBlock,
			"Food.InformationSummary"))->Show();
		static_cast<ctp2_Static*>(aui_Ldl::GetObject(m_ldlBlock,
			"Production.InformationSummary"))->Show();
		static_cast<ctp2_Static*>(aui_Ldl::GetObject(m_ldlBlock,
			"Commerce.InformationSummary"))->Show();
	}
}

void CauseAndEffectTab::UpdateGeneral()
{
	Player *player = g_player[g_selected_item->GetVisiblePlayer()];

	const GovernmentRecord *government = g_theGovernmentDB->Get(player->GetGovernmentType());
	const bool hasCityPenalty = government->GetTooManyCitiesCoefficient() > 0.0 &&
	                            Happy::GetExcessCityCount(*player) > 0;
	m_numberOfCities->SetTextColor(hasCityPenalty ? g_colorSet->GetColorRef(COLOR_RED) : m_numberOfCitiesColor);

	static char stringBuffer[16];
	sprintf(stringBuffer, "%d", player->GetNumCities());
	m_numberOfCities->SetText(stringBuffer);
	sprintf(stringBuffer, "%d", player->GetTotalPopulation()*k_PEOPLE_PER_POPULATION+player->GetPartialPopulation());
	m_population->SetText(stringBuffer);

	sint32 happiness;
	happiness=player->GetAverageHappiness();
	sprintf(stringBuffer, "%d", happiness);
	m_happinessValue->SetText(stringBuffer);

	m_government->SetText(government->GetNameText());
}

void CauseAndEffectTab::UpdateFoodSpinners()
{
	Player *player = g_player[g_selected_item->GetVisiblePlayer()];

	m_foodRationsSpinner->SetValue(static_cast<sint32>(player->GetUnitlessRations()) +
	    k_ZERO_FOUR__NEG_TWO_TWO_CONVERSION, 0);
}

void CauseAndEffectTab::UpdateProductionSpinners()
{
	Player *player = g_player[g_selected_item->GetVisiblePlayer()];

	m_productionWorkdaySpinner->SetValue(static_cast<sint32>(-player->GetUnitlessWorkday()) +
		k_ZERO_FOUR__NEG_TWO_TWO_CONVERSION, 0);

	m_productionPublicWorksSpinner->SetValue(
		static_cast<sint32>((player->m_materialsTax * 100.0) + 0.5), 0);
}

void CauseAndEffectTab::UpdateCommerceSpinners()
{
	Player *player = g_player[g_selected_item->GetVisiblePlayer()];

	m_commerceWagesSpinner->SetValue(static_cast<sint32>(player->GetUnitlessWages()) +
		k_ZERO_FOUR__NEG_TWO_TWO_CONVERSION, 0);

	double currentScienceTax = 0.0;
	player->GetScienceTaxRate(currentScienceTax);
	double const maxScienceTax =
	    g_theGovernmentDB->Get(player->GetGovernmentType())->GetMaxScienceRate();
	m_commerceScienceTaxSpinner->SetMaximum(AsPercentage(maxScienceTax), 0);
	m_commerceScienceTaxSpinner->SetValue(AsPercentage(currentScienceTax), 0);
}

void CauseAndEffectTab::UpdateFoodValues()
{
	double totalFoodRequired = 0.0, totalFood = 0.0,
		totalFoodCrime = 0.0, totalFoodConsumed = 0.0,
		totalTerrainFood = 0.0, totalFoodFromBuildings = 0.0,
		totalFoodGovBonus = 0.0, totalFoodFarmers = 0.0;
	sint32 totalFarmerCount = 0;

	Player *player = g_player[g_selected_item->GetVisiblePlayer()];
	const sint32 foodWonderPercent = wonderutil_GetIncreaseFoodAllCities(player->m_builtWonders);

	UnitDynamicArray *cityList = player->GetAllCitiesList();
	for(sint32 cityIndex = 0; cityIndex < cityList->Num(); cityIndex++)
	{
		CityData *cityData = (*cityList)[cityIndex].GetData()->GetCityData();

		// Required.
		double foodRequired = cityData->GetFoodRequired();

		// Gross food.
		double food = cityData->GetGrossCityFood();
		double noBonusesGrossFood = cityData->GetGrossCityFoodBeforeBonuses();

		// Buildings.
		double foodBonus;
		buildingutil_GetFoodPercent(cityData->GetEffectiveBuildings(), foodBonus, cityData->GetOwner());

		// Farmers add food before the city applies its building modifiers.
		const double farmersFood = cityData->GetSpecialistsResources(POP_FARMER) * cityData->FarmerCount();
		totalFarmerCount += cityData->FarmerCount();
		const double foodBuildingBonus = (noBonusesGrossFood + farmersFood) * foodBonus;

		// Food modifiers add to a single coefficient. Keep fractional food
		// until the empire total is formatted, just as the harvest does.
		const double foodGovBonus = (noBonusesGrossFood + farmersFood)
			* (g_theGovernmentDB->Get(player->m_government_type)->GetFoodCoef() - 1.0);

		// Crime.
		double foodCrime = cityData->GetFoodCrime();

		// Consumed.
		double foodConsumed = cityData->GetConsumedFood();

		// TOTALS
		totalTerrainFood += noBonusesGrossFood;
		totalFoodFromBuildings += foodBuildingBonus;
		totalFoodFarmers += farmersFood;
		totalFoodGovBonus += foodGovBonus;
		totalFoodRequired += foodRequired;
		totalFood += food;
		totalFoodCrime += foodCrime;
		totalFoodConsumed += foodConsumed;
	}

	// Apply the percentage once to avoid adding rounded fractions from each city.
	const double totalFeatWonderFood = (totalTerrainFood + totalFoodFarmers) * foodWonderPercent / 100.0;

	double subTotal = totalFoodCrime + totalFoodConsumed;
	double totalFoodStored = totalFood - subTotal;

	static char stringBuffer[16];
	static char formatBuffer[64];

	//sprintf(stringBuffer, "%d", totalFoodRequired);
	//m_foodRequired->SetText(stringBuffer);

	sprintf(stringBuffer, "%.0f", totalTerrainFood);
	m_detailsFoodTerrainTotal->SetText(stringBuffer);

	sprintf(stringBuffer, "%.0f", totalFoodFromBuildings);
	m_detailsFoodFromBuildings->SetText(stringBuffer);

	sprintf(stringBuffer, "%.0f", totalFoodFarmers);
	m_detailsFoodFarmers->SetText(stringBuffer);

	sprintf(stringBuffer, "%.0f", totalFeatWonderFood);
	m_detailsFoodFeatWonder->SetText(stringBuffer);

	sprintf(stringBuffer, "%.0f", totalFoodGovBonus);
	m_detailsFoodGovBonus->SetText(stringBuffer);

	sprintf(stringBuffer, "%.0f", totalFood);
	m_detailsFoodTotal->SetText(stringBuffer);
	m_summaryFoodTotal->SetText(stringBuffer);

	sprintf(stringBuffer, "%.0f", totalFoodCrime);
	m_detailsFoodCrime->SetText(stringBuffer);
	m_summaryFoodCrime->SetText(stringBuffer);

	sprintf(stringBuffer, "%.0f", totalFoodConsumed);
	m_detailsFoodConsumed->SetText(stringBuffer);
	m_summaryFoodConsumed->SetText(stringBuffer);

	sprintf(stringBuffer, "%.0f", totalFoodStored);
	m_detailsFoodStored->SetText(stringBuffer);
	m_summaryFoodStored->SetText(stringBuffer);

	sint32 happiness = static_cast<sint32>(
		Happy::CalcCityIndependentRations(player));
	sprintf(stringBuffer, "%d", happiness);
	m_foodHappinessValue->SetText(stringBuffer);
	SetHappinessIcon(m_foodHappinessIcon, happiness);

	sprintf(formatBuffer, "EMPIRE_RATIONS_AMOUNT_%i",
		(int) player->GetUnitlessRations()+k_ZERO_FOUR__NEG_TWO_TWO_CONVERSION);
	sprintf(stringBuffer, "%s%s", g_theStringDB->GetNameStr(formatBuffer),
		g_theStringDB->GetNameStr("EMPIRE_RATIONS_AMOUNT_UNIT"));
	m_foodCurValue->SetText(stringBuffer);

	// Hover popups: per-row explanations and breakdowns.
	MBCHAR infoTip[2048];

	BuildFeatsWondersFoodTip(player, foodWonderPercent, cityList->Num(),
	                         RoundToNearestInt(totalFeatWonderFood), infoTip, sizeof(infoTip));
	SetRowTipByPath(m_ldlBlock, "Food.InformationDetails.FeatsWonders",
	                m_detailsFoodFeatWonder,
	                g_theStringDB->GetNameStr("str_ldl_DD_FEATS_AND_WONDERS_LABEL"),
	                infoTip);

	BuildGovernmentTip(player, RoundToNearestInt(totalTerrainFood + totalFoodFarmers),
	                   g_theGovernmentDB->Get(player->GetGovernmentType())->GetFoodCoef(),
	                   RoundToNearestInt(totalFoodGovBonus),
	                   infoTip, sizeof(infoTip));
	SetRowTipByPath(m_ldlBlock, "Food.InformationDetails.FoodGovBonus",
	                m_detailsFoodGovBonus,
	                g_theStringDB->GetNameStr("str_ldl_DD_GOVERNMENT_LABEL"), infoTip);

	{
		MBCHAR const *fmt = RowTipFormat("str_ldl_DD_FARMERS_TIP", "dd",
			"%d specialists produce %d food.");
		snprintf(infoTip, sizeof(infoTip), fmt, totalFarmerCount,
		         static_cast<sint32>(totalFoodFarmers + 0.5));
		SetRowTipByPath(m_ldlBlock, "Food.InformationDetails.Farmers",
		                m_detailsFoodFarmers,
		                g_theStringDB->GetNameStr("str_ldl_DD_FARMERS_LABEL"), infoTip);
	}

	SetRowExplanation(m_ldlBlock, "Food.InformationDetails.Terrain",
	                  m_detailsFoodTerrainTotal, "str_ldl_DD_TERRAIN_LABEL",
	                  "str_ldl_DD_FOOD_TERRAIN_TIP",
	                  "Food from the tiles your citizens work, before bonuses.");
	SetRowExplanation(m_ldlBlock, "Food.InformationDetails.Buildings",
	                  m_detailsFoodFromBuildings, "str_ldl_DD_BUILDINGS_LABEL",
	                  "str_ldl_DD_FOOD_BLDG_TIP",
	                  "Bonus food from buildings, as a percentage of base food.");
	SetRowExplanation(m_ldlBlock, "Food.InformationDetails.Collected",
	                  m_detailsFoodTotal, "str_ldl_DD_SUBTOTAL_LABEL",
	                  "str_ldl_DD_FOOD_TOTAL_TIP",
	                  "Total food produced this turn, after bonuses and government.");
	SetRowExplanation(m_ldlBlock, "Food.InformationDetails.Consumed",
	                  m_detailsFoodConsumed, "str_ldl_DD_CONSUMED_LABEL",
	                  "str_ldl_DD_FOOD_CONSUMED_TIP",
	                  "Food eaten by your population this turn.");
	SetRowExplanation(m_ldlBlock, "Food.InformationDetails.Crime",
	                  m_detailsFoodCrime, "str_ldl_DD_CRIME_LABEL",
	                  "str_ldl_DD_FOOD_CRIME_TIP",
	                  "Food lost to crime this turn.");
	SetRowExplanation(m_ldlBlock, "Food.InformationDetails.Remainder",
	                  m_detailsFoodStored, "str_ldl_DD_STORED_LABEL",
	                  "str_ldl_DD_FOOD_STORED_TIP",
	                  "Net change to your food stores this turn.");
}

void CauseAndEffectTab::UpdateProductionValues()
{
	double totalProduction = 0.0, totalProductionCrime = 0.0,
		totalTerrainProd = 0.0, totalProdFromBuildings = 0.0,
		totalLaborersProd = 0.0, totalProdGovBonus = 0.0,
		totalFranchiseBioLoss = 0.0, totalFeatWonderProd = 0.0,
		totalWorkdayBonus = 0.0;
	sint32 totalLaborerCount = 0;
	sint32 totalBioLossInt = 0;
	sint32 totalVictimFranchiseLoss = 0;
	sint32 enemyCityCount = 0;
	MBCHAR enemyLines[1024];
	enemyLines[0] = 0;

	Player *player = g_player[g_selected_item->GetVisiblePlayer()];

	UnitDynamicArray *cityList = player->GetAllCitiesList();
	for(sint32 cityIndex = 0; cityIndex < cityList->Num(); cityIndex++)
	{
		CityData *cityData = (*cityList)[cityIndex].GetData()->GetCityData();

		// Gross production.
		double production = static_cast<double>(cityData->GetGrossCityProduction());

		// Terrain (raw terrain values).
		double prodNoBonuses = cityData->GetGrossCityProdBeforeBonuses();

		// CityData::ProcessProduction includes laborers before applying the
		// combined production coefficient. Show the change in whole shields
		// at each step, with the workday compared to a normal day.
		const double laborersProd = cityData->GetSpecialistsResources(POP_LABORER) * cityData->LaborerCount();
		totalLaborerCount += cityData->LaborerCount();
		const double base = prodNoBonuses + laborersProd;
		double bonus = g_theGovernmentDB->Get(player->m_government_type)->GetProductionCoef() - 1.0;
		const sint32 withGovernment = static_cast<sint32>(base * (bonus + 1.0));
		const double prodGovBonus = withGovernment - base;

		double buildingPercent;
		buildingutil_GetProductionPercent(cityData->GetEffectiveBuildings(), buildingPercent, cityData->GetOwner());
		bonus += buildingPercent;
		const sint32 withBuildings = static_cast<sint32>(base * (bonus + 1.0));
		const sint32 prodBuildingBonus = withBuildings - withGovernment;

		bonus += g_featTracker->GetAdditiveEffect(FEAT_EFFECT_INCREASE_PRODUCTION, cityData->GetOwner()) / 100.0;
		bonus += wonderutil_GetIncreaseProduction(player->m_builtWonders) * 0.01;
		const sint32 normalDay = static_cast<sint32>(base * (bonus + 1.0));
		const sint32 featWonderProd = normalDay - withBuildings;

		const sint32 workdayBonus = static_cast<sint32>(base * (bonus + player->GetWorkdayPerPerson())) - normalDay;

		// Franchise and bio infection losses.
		sint32 tmpProduction = 0, crimeLoss = 0, franchiseLoss = 0;
		tmpProduction = static_cast<sint32>(production);

		double franchiseBioLoss = 0.0;
		sint32 bioLoss = 0;
#if defined(NEW_RESOURCE_PROCESS)
		franchiseLoss = cityData->GetProductionLostToFranchise();
		bioLoss = cityData->GetProductionLostToBioinfection();
		franchiseBioLoss = bioLoss + franchiseLoss;
		if(franchiseBioLoss < 0)
		{
			franchiseBioLoss = 0;
		}
#else
		//  Production is returned with only bio infection removed, crimeLoss and franchiseLoss are filled:
		sint32 const beforeEnemyLoss = cityData->ComputeProductionLosses(tmpProduction, crimeLoss, franchiseLoss);
		// This now leaves bio infection loss:
		bioLoss = tmpProduction - beforeEnemyLoss;
		// Now add franchise loss:
		franchiseBioLoss = bioLoss + franchiseLoss;
		if(franchiseBioLoss < 0)
		{
			franchiseBioLoss = 0;
		}
#endif
		if (bioLoss > 0)
		{
			totalBioLossInt += bioLoss;
		}
		if (franchiseLoss > 0)
		{
			totalVictimFranchiseLoss += franchiseLoss;
			++enemyCityCount;
			MBCHAR ownerName[128];
			ownerName[0] = 0;
			sint32 const fo = cityData->GetFranchiseOwner();
			if (fo >= 0 && fo < k_MAX_PLAYERS && g_player[fo] != NULL)
			{
				g_player[fo]->GetSingularCivName(ownerName);
			}
			MBCHAR eline[256];
			snprintf(eline, sizeof(eline), "%s (%s): -%d",
			         (cityData->GetName() != NULL) ? cityData->GetName() : "?",
			         ownerName, franchiseLoss);
			AppendTipLine(enemyLines, sizeof(enemyLines), eline);
		}

		// Crime.
		sint32 productionCrime = cityData->GetProdCrime();

		totalTerrainProd += prodNoBonuses;
		totalWorkdayBonus += workdayBonus;
		totalProdFromBuildings += prodBuildingBonus;
		totalLaborersProd += laborersProd;
		totalFeatWonderProd += featWonderProd;
		totalProdGovBonus += prodGovBonus;
		totalProduction += production;// "sub total"
		totalFranchiseBioLoss += franchiseBioLoss;
		totalProductionCrime += productionCrime;
	}

	// Franchise income: franchised foreign cities + installation franchise effects.
	sint32 totalFranchiseIncome = 0;
	sint32 franchiseCityCount = 0;
	sint32 installationFranchise = 0;
	MBCHAR franchiseLines[1024];
	franchiseLines[0] = 0;
	for (sint32 p = 0; p < k_MAX_PLAYERS; ++p)
	{
		if (g_player[p] == NULL)
		{
			continue;
		}
		UnitDynamicArray *franchiseCities = g_player[p]->GetAllCitiesList();
		for (sint32 i = 0; i < franchiseCities->Num(); ++i)
		{
			CityData *cd = (*franchiseCities)[i].GetData()->GetCityData();
			if (cd->GetFranchiseOwner() != player->GetOwner())
			{
				continue;
			}
			sint32 const amt = cd->GetProductionLostToFranchise();
			if (amt <= 0)
			{
				continue;
			}
			totalFranchiseIncome += amt;
			++franchiseCityCount;
			MBCHAR civName[128];
			civName[0] = 0;
			g_player[p]->GetSingularCivName(civName);
			MBCHAR fline[256];
			snprintf(fline, sizeof(fline), "%s (%s): +%d",
			         (cd->GetName() != NULL) ? cd->GetName() : "?",
			         civName, amt);
			if (strlen(franchiseLines) + strlen(fline) + 2 < sizeof(franchiseLines))
			{
				AppendTipLine(franchiseLines, sizeof(franchiseLines), fline);
			}
		}
	}

	installationFranchise = player->GetInstallationFranchiseProduction();
	if (installationFranchise > 0)
	{
		totalFranchiseIncome += installationFranchise;
		MBCHAR iline[128];
		MBCHAR const *ifmt = RowTipFormat("str_ldl_DD_FRANCHISE_INSTALL_LINE", "d",
			"Installations: +%d");
		snprintf(iline, sizeof(iline), ifmt, installationFranchise);
		AppendTipLine(franchiseLines, sizeof(franchiseLines), iline);
	}

	const sint32 supportCostAll = player->GetFederalSupportCost();
	const sint32 franchiseCovered = (totalFranchiseIncome < supportCostAll)
		? totalFranchiseIncome : supportCostAll;
	const sint32 franchiseSurplus = player->GetFranchiseExcess(totalFranchiseIncome);
	const sint32 totalProductionUnitUpkeep = player->GetFederalSupportPaid(totalFranchiseIncome);
	const sint32 totalProductionPublicWorks = player->GetProjectedCityPublicWorks(totalFranchiseIncome);

	// Production received from our franchises in foreign cities.
	// Player::GetProductionFromFranchises() cannot be used here: it is only
	// an accumulator that is filled while the other players process their
	// cities and is reset in Player::BeginTurnProduction, so what it holds
	// depends on the turn order. Instead sum what each franchised city
	// loses to us; that is exactly what CityData::ProcessProduction hands
	// over via Player::AddProductionFromFranchise. Franchises yield
	// production, not gold: Player::BeginTurnProduction uses it to pay the
	// unit upkeep first and puts any surplus into the public works pool.
	// It enters the empire's production before upkeep is paid, so it is
	// part of the sub total.
	sint32 totalProductionFranchises = 0;
	for(sint32 j = 0; j < k_MAX_PLAYERS; j++)
	{
		if(!g_player[j] || g_player[j] == player)
			continue;

		for(sint32 k = g_player[j]->m_all_cities->Num() - 1; k >= 0; k--)
		{
			CityData *franchisedCity = g_player[j]->m_all_cities->Access(k)->GetCityData();
			if(franchisedCity->GetFranchiseOwner() == player->GetOwner())
			{
				totalProductionFranchises += franchisedCity->GetProductionLostToFranchise();
			}
		}
	}
	totalProduction += totalProductionFranchises;

	double deductions = totalProductionCrime + totalProductionUnitUpkeep + totalFranchiseBioLoss;
	double totalProductionCityUse = totalProduction -
		(deductions + totalProductionPublicWorks);

	static char stringBuffer[16];
	static char formatBuffer[64];

	// sub total
	sprintf(stringBuffer, "%.0f", totalProduction);
	m_detailsProductionTotal->SetText(stringBuffer);
	m_summaryProductionTotal->SetText(stringBuffer);

	sprintf(stringBuffer, "%.0f", totalTerrainProd);
	m_detailsProdTerrainTotal->SetText(stringBuffer);

	sprintf(stringBuffer, "%.0f", totalWorkdayBonus);
	m_detailsProdWorkdayTotal->SetText(stringBuffer);

	sprintf(stringBuffer, "%.0f", totalProdFromBuildings);
	m_detailsProdFromBuildingsTotal->SetText(stringBuffer);

	sprintf(stringBuffer, "%.0f", totalLaborersProd);
	m_detailsProductionLaborersTotal->SetText(stringBuffer);

	sprintf(stringBuffer, "%.0f", totalFeatWonderProd);
	m_detailsProductionFeatWonderTotal->SetText(stringBuffer);

	sprintf(stringBuffer, "%.0f", totalProdGovBonus);
	m_detailsProductionGovBonusTotal->SetText(stringBuffer);

	sprintf(stringBuffer, "%.0f", totalFranchiseBioLoss);
	m_detailsProductionFranchiseBioLoss->SetText(stringBuffer);
	m_summaryProductionFranchiseBioLoss->SetText(stringBuffer);

	sprintf(stringBuffer, "%d", totalProductionFranchises);
	m_detailsProductionFranchises->SetText(stringBuffer);
	m_summaryProductionFranchises->SetText(stringBuffer);

	sprintf(stringBuffer, "%.0f", totalProductionCrime);
	m_detailsProductionCrime->SetText(stringBuffer);
	m_summaryProductionCrime->SetText(stringBuffer);

	sprintf(stringBuffer, "%d", totalProductionUnitUpkeep);
	m_detailsProductionUnitUpkeep->SetText(stringBuffer);
	m_summaryProductionUnitUpkeep->SetText(stringBuffer);

	sprintf(stringBuffer, "%d", totalProductionPublicWorks);
	m_detailsProductionPublicWorks->SetText(stringBuffer);
	m_summaryProductionPublicWorks->SetText(stringBuffer);

	sprintf(stringBuffer, "%.0f", totalProductionCityUse);
	m_detailsProductionCityUse->SetText(stringBuffer);
	m_summaryProductionCityUse->SetText(stringBuffer);

	sint32 happiness = static_cast<sint32>(
		Happy::CalcCityIndependentWorkday(player));
	sprintf(stringBuffer, "%d", happiness);
	m_productionHappinessValue->SetText(stringBuffer);
	SetHappinessIcon(m_productionHappinessIcon, happiness);

	sprintf(formatBuffer, "EMPIRE_WORKDAY_AMOUNT_%i",
		(int) (4-(player->GetUnitlessWorkday()+k_ZERO_FOUR__NEG_TWO_TWO_CONVERSION)));
	sprintf(stringBuffer, "%s%s", g_theStringDB->GetNameStr(formatBuffer),
		g_theStringDB->GetNameStr("EMPIRE_WORKDAY_AMOUNT_UNIT"));
	m_productionCurValue->SetText(stringBuffer);

	// Hover popups: per-row explanations and breakdowns.
	MBCHAR infoTip[2048];

	BuildFeatsWondersPercentTip("str_ldl_DD_FW_PROD_TIP",
		"Feats +%d%%; wonders +%d%% of production (per city).",
		g_featTracker->GetAdditiveEffect(FEAT_EFFECT_INCREASE_PRODUCTION,
		                                 player->GetOwner()),
		wonderutil_GetIncreaseProduction(player->m_builtWonders),
		player, infoTip, sizeof(infoTip), true);
	SetRowTipByPath(m_ldlBlock, "Production.InformationDetails.FeatsWonders",
	                m_detailsProductionFeatWonderTotal,
	                g_theStringDB->GetNameStr("str_ldl_DD_FEATS_AND_WONDERS_LABEL"),
	                infoTip);

	BuildGovernmentTip(player, RoundToNearestInt(totalTerrainProd + totalLaborersProd),
	                   g_theGovernmentDB->Get(player->GetGovernmentType())->GetProductionCoef(),
	                   RoundToNearestInt(totalProdGovBonus),
	                   infoTip, sizeof(infoTip), true);
	SetRowTipByPath(m_ldlBlock, "Production.InformationDetails.ProdGovBonus",
	                m_detailsProductionGovBonusTotal,
	                g_theStringDB->GetNameStr("str_ldl_DD_GOVERNMENT_LABEL"), infoTip);

	{
		MBCHAR const *fmt = RowTipFormat("str_ldl_DD_LABORERS_TIP", "dd",
			"%d specialists produce %d production.");
		snprintf(infoTip, sizeof(infoTip), fmt, totalLaborerCount,
		         static_cast<sint32>(totalLaborersProd + 0.5));
		SetRowTipByPath(m_ldlBlock, "Production.InformationDetails.Laborers",
		                m_detailsProductionLaborersTotal,
		                g_theStringDB->GetNameStr("str_ldl_DD_LABORERS_LABEL"), infoTip);
	}

	SetRowExplanation(m_ldlBlock, "Production.InformationDetails.Terrain",
	                  m_detailsProdTerrainTotal, "str_ldl_DD_TERRAIN_LABEL",
	                  "str_ldl_DD_PROD_TERRAIN_TIP",
	                  "Production from the tiles your citizens work.");
	SetRowExplanation(m_ldlBlock, "Production.InformationDetails.Workday",
	                  m_detailsProdWorkdayTotal, "str_ldl_DD_WORKDAY_LABEL",
	                  "str_ldl_DD_PROD_WORKDAY_TIP",
	                  "Production from the workday setting.");
	SetRowExplanation(m_ldlBlock, "Production.InformationDetails.ProdBuildings",
	                  m_detailsProdFromBuildingsTotal, "str_ldl_DD_BUILDINGS_LABEL",
	                  "str_ldl_DD_PROD_BLDG_TIP",
	                  "Bonus production from buildings.");
	SetRowExplanation(m_ldlBlock, "Production.InformationDetails.Collected",
	                  m_detailsProductionTotal, "str_ldl_DD_SUBTOTAL_LABEL",
	                  "str_ldl_DD_PROD_TOTAL_TIP",
	                  "Total production this turn, after bonuses and government.");
	{
		MBCHAR enemyTip[2048];
		MBCHAR const *enemyFmt = RowTipFormat("str_ldl_DD_PROD_ENEMY_TIP", "ddd",
			"Production lost in your cities to foreign franchises: %d (%d cities); bio-infection: %d.");
		snprintf(enemyTip, sizeof(enemyTip), enemyFmt,
		         totalVictimFranchiseLoss, enemyCityCount, totalBioLossInt);
		if (enemyCityCount > 0)
		{
			AppendTipLine(enemyTip, sizeof(enemyTip), enemyLines);
		}
		else
		{
			MBCHAR const *enemyNone = g_theStringDB->GetNameStr("str_ldl_DD_ENEMY_FRANCHISE_NONE");
			AppendTipLine(enemyTip, sizeof(enemyTip),
			              (enemyNone != NULL) ? enemyNone : "No city of yours is losing production to franchises.");
		}
		SetRowTipByPath(m_ldlBlock, "Production.InformationDetails.Enemy",
		                m_detailsProductionFranchiseBioLoss,
		                g_theStringDB->GetNameStr("str_ldl_DD_ENEMY_LABEL"),
		                enemyTip);
	}
	{
		MBCHAR upkeepTip[512];
		MBCHAR const *upFmt = RowTipFormat("str_ldl_DD_PROD_UPKEEP_TIP", "ddd",
			"Unit support: %d due; franchises cover %d; cities pay %d.");
		snprintf(upkeepTip, sizeof(upkeepTip), upFmt,
		         supportCostAll, franchiseCovered, totalProductionUnitUpkeep);
		SetRowTipByPath(m_ldlBlock, "Production.InformationDetails.Upkeep",
		                m_detailsProductionUnitUpkeep,
		                g_theStringDB->GetNameStr("str_ldl_DD_UNIT_UPKEEP_LABEL"),
		                upkeepTip);
	}
	SetRowExplanation(m_ldlBlock, "Production.InformationDetails.Crime",
	                  m_detailsProductionCrime, "str_ldl_DD_CRIME_LABEL",
	                  "str_ldl_DD_PROD_CRIME_TIP",
	                  "Production lost to crime.");
	SetRowExplanation(m_ldlBlock, "Production.InformationDetails.CityUse",
	                  m_detailsProductionCityUse, "str_ldl_DD_CITY_USE_LABEL",
	                  "str_ldl_DD_PROD_CITYUSE_TIP",
	                  "Production left for cities to build with.");
	SetRowExplanation(m_ldlBlock, "Production.InformationDetails.PublicWorks",
	                  m_detailsProductionPublicWorks, "str_ldl_DD_PUBLIC_WORKS_LABEL",
	                  "str_ldl_DD_PROD_PUBLICWORKS_TIP",
	                  "Production spent on public works.");

	// Franchise popup: income per city, unit-support credit, and public works effect.
	{
		MBCHAR franchiseTip[2048];
		MBCHAR const *frFmt = RowTipFormat("str_ldl_DD_FRANCHISE_TIP", "dddddd",
			"Franchise income: %d production from %d cities plus installations. Covers %d of %d unit support; cities pay %d; excess to Public Works: %d.");
		snprintf(franchiseTip, sizeof(franchiseTip), frFmt,
		         totalFranchiseIncome, franchiseCityCount,
		         franchiseCovered, supportCostAll,
		         totalProductionUnitUpkeep, franchiseSurplus);
		if (franchiseCityCount > 0 || installationFranchise > 0)
		{
			AppendTipLine(franchiseTip, sizeof(franchiseTip), franchiseLines);
		}
		else
		{
			MBCHAR const *frNone = g_theStringDB->GetNameStr("str_ldl_DD_FRANCHISE_NONE");
			AppendTipLine(franchiseTip, sizeof(franchiseTip),
			              (frNone != NULL) ? frNone : "No franchises are producing for you.");
		}
		char frBuf[16];
		snprintf(frBuf, sizeof(frBuf), "%d", totalFranchiseIncome);
		m_detailsProductionFranchises->SetText(frBuf);
		SetRowTipByPath(m_ldlBlock, "Production.InformationDetails.Franchises",
		                m_detailsProductionFranchises,
		                g_theStringDB->GetNameStr("str_ldl_DD_FRANCHISES_LABEL"),
		                franchiseTip);

		// Public Works popup: city contribution after franchise credit + direct excess.
		MBCHAR pwTip[512];
		MBCHAR const *pwFmt = RowTipFormat("str_ldl_DD_PROD_PUBLICWORKS_TIP", "dddd",
			"Public works from city production: %d (cities pay %d unit support after %d franchise credit); direct franchise excess: %d.");
		snprintf(pwTip, sizeof(pwTip), pwFmt,
		         totalProductionPublicWorks, totalProductionUnitUpkeep,
		         franchiseCovered, franchiseSurplus);
		SetRowTipByPath(m_ldlBlock, "Production.InformationDetails.PublicWorks",
		                m_detailsProductionPublicWorks,
		                g_theStringDB->GetNameStr("str_ldl_DD_PUBLIC_WORKS_LABEL"),
		                pwTip);
	}
	// Adverts: gold income from Corporate Branch advertising in foreign cities.
	// TODO(advertisements): advertising does not pay gold yet (the Advertise order
	// currently only lowers the target city's happiness). Wire the real income in
	// here when the mechanic is added.
	{
		sint32 totalAdvertisementIncome = 0;
		sint32 advertisementCityCount = 0;
		MBCHAR adTip[512];
		MBCHAR const *adFmt = RowTipFormat("str_ldl_DD_ADVERTISEMENT_TIP", "dd",
			"Advertisement income: %d gold from %d cities. Advertising in foreign cities brings gold to your treasury.");
		snprintf(adTip, sizeof(adTip), adFmt,
		         totalAdvertisementIncome, advertisementCityCount);
		if (advertisementCityCount == 0)
		{
			MBCHAR const *adNone = g_theStringDB->GetNameStr("str_ldl_DD_ADVERTISEMENT_NONE");
			AppendTipLine(adTip, sizeof(adTip),
			              (adNone != NULL) ? adNone : "No advertisements are bringing in gold.");
		}
		char adBuf[16];
		snprintf(adBuf, sizeof(adBuf), "%d", totalAdvertisementIncome);
		m_detailsProductionAdvertisements->SetText(adBuf);
		SetRowTipByPath(m_ldlBlock, "Production.InformationDetails.Adverts",
		                m_detailsProductionAdvertisements,
		                g_theStringDB->GetNameStr("str_ldl_DD_ADVERTISEMENTS_LABEL"),
		                adTip);
	}
}
void CauseAndEffectTab::UpdateCommerceValues()
{
	sint32 totalCommerce = 0, totalCommerceGoldCrime = 0,
		totalCommerceWages = 0, totalCommerceCityBuildingUpkeep = 0,
		totalCommerceScience = 0, totalCommerceSavings = 0,
		totalCommerceTerrain = 0, totalCommerceScieCrime = 0,
		// Science and Savings stuff.
		totalScienceFromBuildings = 0, totalGoldFromBuildings = 0,
		totalScienceFromCommerce = 0, totalGoldFromCommerce = 0,
		totalScientistsScie = 0, totalMerchantsGold = 0,
		totalGoldConversionLoss = 0, totalScienceGov = 0,
		totalGoldGov = 0, totalFeatWonderScie = 0,
		totalFeatWonderGold = 0, totalScieSubTotal = 0,
		totalGoldSubTotal = 0, totalUnitWages = 0,
		totalGoldTradeRoutes = 0, totalGoldConversions = 0,
		totalGoldTradePacts = 0, totalScienceFromPacts = 0,
		totalGoldLostToPiracy = 0, totalCommodityMarket = 0, totalScieAdjust = 0,
		researchPactCount = 0, tradePactCount = 0, pollutionPactCount = 0,
		pollutionPactLimit = 0;
	sint32 totalFeatGold = 0;
	sint32 totalScientistCount = 0, totalMerchantCount = 0;
	sint32 totalScieGovBase = 0, totalGoldGovBase = 0;
		sint32 tradePactBonusByPlayer[k_MAX_PLAYERS] = { 0 };
		sint32 tradePactRoutesByPlayer[k_MAX_PLAYERS] = { 0 };
		MBCHAR statusBuffer[1024];
		MBCHAR pactTip[1536];

	Player *player = g_player[g_selected_item->GetVisiblePlayer()];

	UnitDynamicArray *cityList = player->GetAllCitiesList();
	for(int cityIndex = 0; cityIndex < cityList->Num(); cityIndex++)
	{
		CityData *cityData = (*cityList)[cityIndex].GetData()->GetCityData();

		sint32 commerceTerrain = static_cast<sint32>(cityData->GetGrossCityGold());

		// Worker wages - deducted from commerce.
		sint32 commerceWages = cityData->CalcWages();

		// Building and city maintenance - deducted from commerce.
		sint32 commerceCityBuildingUpkeep = cityData->GetSupportBuildingsCost();

		// Sub Total commerce, just before splitting to science and savings.
		sint32 commerce = commerceTerrain - (commerceWages + commerceCityBuildingUpkeep);

		// These are the terrain values for science and gold.
		double s;
		player->GetScienceTaxRate(s);
		// CityData::SplitScience only taxes a surplus. A deficit is paid
		// in gold and does not subtract research from other cities.
		const sint32 scienceFromCommerce = commerce > 0
			? static_cast<sint32>(ceil(commerce * s)) : 0;
		sint32 goldFromCommerce = commerce - scienceFromCommerce;

		// Buildings also boost science from specialists and population.
		const sint32 scientistsScie = cityData->ScientistCount() * cityData->GetSpecialistsResources(POP_SCIENTIST);
		const sint32 populationScience = static_cast<sint32>(buildingutil_GetIncreaseSciencePerPop(
			cityData->GetEffectiveBuildings(), cityData->GetOwner()) * (cityData->PopCount() - cityData->SlaveCount()));
		const sint32 scienceBase = scienceFromCommerce + populationScience + scientistsScie;
		double ss;
		buildingutil_GetSciencePercent(cityData->GetEffectiveBuildings(), ss, cityData->GetOwner());
		// SplitScience truncates the city output after adding the rates.
		// Credit buildings with the extra whole points they produce.
		const double knowledge = player->GetKnowledgeCoef();
		sint32 scienceBuildingsBonus = static_cast<sint32>(scienceBase * (knowledge + ss))
			- static_cast<sint32>(scienceBase * knowledge);

		scienceBuildingsBonus += populationScience;

		sint32 commerceSavings = cityData->GetNetCityGold();// final gold savings figure

		// A shortfall paid out of the treasury earns no income bonuses.
		const sint32 terrainSavings = goldFromCommerce > 0 ? goldFromCommerce : 0;
		// Merchants, trade routes and flat gold per citizen all earn
		// the building percentage in CityData::ProcessGold.
		const sint32 merchantsGold = cityData->MerchantCount() * cityData->GetSpecialistsResources(POP_MERCHANT);
		cityData->CalculateTradeRoutes(true);
		sint32 goldLostToPiracy = 0;
		const sint32 goldTradeRoutes = cityData->CalculateGoldFromTradeRoutes(&goldLostToPiracy);
		totalGoldLostToPiracy += goldLostToPiracy;
		const sint32 populationGold = buildingutil_GetGoldPerCitizen(
			cityData->GetEffectiveBuildings(), cityData->GetOwner()) * cityData->PopCount();
		const sint32 goldBase = terrainSavings + merchantsGold + goldTradeRoutes + populationGold;
		double goldBonus;
		buildingutil_GetCommercePercent(cityData->GetEffectiveBuildings(), goldBonus, player->GetOwner());
		// The city adds percentages and truncates its output only once.
		const double goldCoef = g_theGovernmentDB->Get(player->m_government_type)->GetGoldCoef();
		const double goldWithBuildings = goldCoef + goldBonus;
		const sint32 buildingIncome = static_cast<sint32>(goldBase * goldWithBuildings);
		sint32 goldBuildingsBonus = buildingIncome - static_cast<sint32>(goldBase * goldCoef);

		// Feats and wonders add to the same coefficient as buildings.
		// Only the change in whole science points reaches the report.
		sint32 featPercent = g_featTracker->GetAdditiveEffect(FEAT_EFFECT_INCREASE_SCIENCE, player->GetOwner());
		const double beforeWonders = knowledge + ss;
		const double withWonders = beforeWonders + featPercent / 100.0
			+ 0.01 * wonderutil_GetIncreaseKnowledgePercentage(player->GetBuiltWonders());
		const sint32 featWonderScie = static_cast<sint32>(scienceBase * withWonders)
			- static_cast<sint32>(scienceBase * beforeWonders);

		// Credit each modifier with the change in whole coins.
		featPercent = g_featTracker->GetAdditiveEffect(FEAT_EFFECT_INCREASE_COMMERCE, player->GetOwner());
		const sint32 featGold = static_cast<sint32>(goldBase * (goldWithBuildings + featPercent / 100.0))
			- buildingIncome;

		goldBuildingsBonus += populationGold;

		totalScientistCount += cityData->ScientistCount();
		totalMerchantCount += cityData->MerchantCount();

		// Trade Pact bonus: the part of the route gold that the pact coefficient adds.
		// The route value already contains it - this is a breakdown for display only.
		TradeDynamicArray *tradeRoutes = cityData->GetTradeSourceList();
		if (tradeRoutes)
		{
			for (sint32 routeIndex = 0; routeIndex < tradeRoutes->Num(); routeIndex++)
			{
				TradeRoute route = (*tradeRoutes)[routeIndex];
				if (!route.IsValid() || route->IsBeingPirated())
				{
					continue;
				}
				ROUTE_TYPE routeType = ROUTE_TYPE_RESOURCE;
				sint32 routeResource = -1;
				route.GetSourceResource(routeType, routeResource);
				if (routeType != ROUTE_TYPE_RESOURCE || routeResource < 0)
				{
					continue;
				}
				Unit const destination = route->GetDestination();
				if (!destination.IsValid())
				{
					continue;
				}
				PLAYER_INDEX const partner = destination.GetOwner();
				if (partner != player->GetOwner()
				&&  AgreementMatrix::s_agreements.HasAgreement(player->GetOwner(), partner, PROPOSAL_TREATY_TRADE_PACT))
				{
					sint32 const bonus = route->GetValue()
						- tradeutil_GetTradeValue(player->GetOwner(), destination,
						                          routeResource, true);
					totalGoldTradePacts += bonus;
					tradePactBonusByPlayer[partner] += bonus;
					tradePactRoutesByPlayer[partner]++;
				}
			}
		}

		// Government modifiers to science and savings.
		const sint32 scienceGov = static_cast<sint32>(scienceBase * knowledge) - scienceBase;

		const sint32 goldGov = static_cast<sint32>(goldBase * goldCoef) - goldBase;
		totalScieGovBase += scienceBase;
		totalGoldGovBase += goldBase;

		// Gold lost to conversion.
		sint32 GoldConversionLoss = cityData->GetConvertedGold();

		// Science and savings lost to crime
		sint32 commerceScieCrime = cityData->GetScienceCrime();
		sint32 commerceGoldCrime = cityData->GetGoldCrime();

		////////////////////////////////////
		// TOTALS:
		////////////////////////////////////

		// Total commerce from terrain only.
		totalCommerceTerrain += commerceTerrain;

		// Total upkeep (buildings and cities).
		totalCommerceCityBuildingUpkeep += commerceCityBuildingUpkeep;
		// Total wages (citizens and units).
		totalCommerceWages += commerceWages;

		// Total terrain commerce minus wages and upkeep ("sub total").
		totalCommerce += commerce;

		// Totals for specialists.
		totalScientistsScie += scientistsScie;
		totalMerchantsGold += merchantsGold;

		// Totals for feats and wonder bonuses.
		totalFeatWonderScie += featWonderScie;
		totalFeatGold += featGold;
		totalFeatWonderGold += featGold;

		// Total gold from trade routes.
		totalGoldTradeRoutes += goldTradeRoutes;

		// Totals for government bonuses.
		totalScienceGov += scienceGov;
		totalGoldGov += goldGov;

		// Total gold lost to conversion.
		totalGoldConversionLoss += GoldConversionLoss;

		// Total crime deducted from science and savings.
		totalCommerceScieCrime += commerceScieCrime;
		totalCommerceGoldCrime += commerceGoldCrime;

		totalScienceFromCommerce += scienceFromCommerce;
		totalGoldFromCommerce += goldFromCommerce;
		totalScienceFromBuildings += scienceBuildingsBonus;
		totalGoldFromBuildings += goldBuildingsBonus;
		totalCommerceScience += cityData->GetScience(); //commerceScience;
		totalCommerceSavings += commerceSavings;
	}

	// Wonders - empire-wide only.
	sint32 totalWonderGold = player->CalcWonderGold();
	totalFeatWonderGold += totalWonderGold;

	// This is "commodity colonies" E added,
	// just adding it straight to savings for now
	// since there is no room in the empire manager,
	// and it's rarely used.-Maq
	totalCommodityMarket = player->CommodityMarket();
	totalCommerceSavings += totalCommodityMarket;

	// Science from Research Pacts: Player::BeginTurnScience adds it on top of the city
	// science, so add it here to make the displayed total match what actually accrues.
	totalScienceFromPacts = Science::ComputeScienceFromResearchPacts(player->GetOwner(), false);
	totalCommerceScience += totalScienceFromPacts;

	// Gold profit from conversions. Collected before the savings sub total
	// below, which includes it (it used to be summed only afterwards, so the
	// sub total always missed it).
	for(sint32 j = 0; j < k_MAX_PLAYERS; j++) {
		if(!g_player[j] || g_player[j] == player)
			continue;
		for(sint32 k = g_player[j]->m_all_cities->Num() - 1; k >= 0; k--) {
			if (g_player[j]->m_all_cities->Access(k)->GetCityData()->IsConvertedTo() ==
				player->GetOwner())
				totalGoldConversions +=
					g_player[j]->m_all_cities->Access(k)->GetCityData()->GetConvertedGold();
		}
	}

	// "Sub totals" for science and savings.
	totalScieSubTotal = totalCommerceScience + totalCommerceScieCrime;

	// The listed components are a reconstruction; show the residual so the column
	// adds up to the actual subtotal (goods/city-style bonuses, coefficient order, rounding).
	totalScieAdjust = totalScieSubTotal
	                  - (totalScienceFromCommerce + totalScienceFromBuildings
	                     + totalScientistsScie + totalFeatWonderScie + totalScienceGov
	                     + totalScienceFromPacts);
	totalGoldSubTotal = totalCommerceSavings + totalCommerceGoldCrime + totalGoldConversionLoss
		+ totalGoldConversions;

	// Gold wonders ("bonusgold") are empire wide only,
	// and not subject to losses.
	totalGoldSubTotal += totalWonderGold;
	totalCommerceSavings += totalWonderGold;

	// Total unit gold support - deducted from savings.
	if (g_theGameSettings->IsGoldPerUnitSupport()) {
		totalUnitWages += player->CalcUnitSupportGold();
		// Recalculate savings after unit gold support.
		totalCommerceSavings -= totalUnitWages;
	}

	// Gold profit from conversions.
	sint32 j, k;
	for(j = 0; j < k_MAX_PLAYERS; j++) {
		if(!g_player[j] || g_player[j] == player)
			continue;
		for(k = g_player[j]->m_all_cities->Num() - 1; k >= 0; k--) {
			if (g_player[j]->m_all_cities->Access(k)->GetCityData()->IsConvertedTo() ==
				player->GetOwner())
				totalGoldConversions +=
					g_player[j]->m_all_cities->Access(k)->GetCityData()->GetConvertedGold();
		}
	}

	// Per-partner pact details, shown as hover text (status bar) on the pact rows.
	statusBuffer[0] = 0;
	bool appendOk1 = true;
	for (PLAYER_INDEX foreigner = 1; foreigner < CtpAi::s_maxPlayers; foreigner++)
	{
		if (foreigner == player->GetOwner() || !g_player[foreigner])
		{
			continue;
		}
		if (!AgreementMatrix::s_agreements.HasAgreement(
				player->GetOwner(), foreigner, PROPOSAL_TREATY_RESEARCH_PACT))
		{
			continue;
		}
		ai::Agreement const pact = AgreementMatrix::s_agreements.GetAgreement(
			player->GetOwner(), foreigner, PROPOSAL_TREATY_RESEARCH_PACT);
		if (pact.start == -1 || pact.end != -1)
		{
			continue;
		}
		researchPactCount++;
		MBCHAR civName[128];
		g_player[foreigner]->GetSingularCivName(civName);
		snprintf(pactTip, sizeof(pactTip), "%s%s %d", statusBuffer[0] ? ", " : "", civName,
		          Science::ComputeScienceFromResearchPact(player->GetOwner(), foreigner, false));
		if (appendOk1 && strlen(statusBuffer) + strlen(pactTip) + 1 <= sizeof(statusBuffer))
		{
			strcat(statusBuffer, pactTip);
		}
		else
		{
			appendOk1 = false;
		}
	}
	if (researchPactCount > 0)
	{
		MBCHAR const *fmt = g_theStringDB->GetNameStr("str_ldl_DD_PACT_SCI_WITH");
		if (!PactFormatMatches(fmt, "ds"))
		{
			fmt = "Research Pacts (%d): %s (+105%% partner science)";
		}
		snprintf(pactTip, sizeof(pactTip), fmt, researchPactCount, statusBuffer);
	}
	else
	{
		MBCHAR const *text = g_theStringDB->GetNameStr("str_ldl_DD_PACT_SCI_NONE");
		snprintf(pactTip, sizeof(pactTip), "%s",
		         text ? text : "No Research Pacts. A pact adds 105% of the partner's city science.");
	}
	m_detailsCommerceResearchPacts->SetStatusTextCopy(pactTip);
	m_detailsCommerceResearchPactsLabel->SetStatusTextCopy(pactTip);
	SetRowTips(m_detailsCommerceResearchPactsLabel, m_detailsCommerceResearchPacts, g_theStringDB->GetNameStr("str_ldl_DD_RESEARCH_PACTS_LABEL"), pactTip);

	statusBuffer[0] = 0;
	bool appendOk2 = true;
	for (PLAYER_INDEX foreigner = 1; foreigner < CtpAi::s_maxPlayers; foreigner++)
	{
		if (foreigner == player->GetOwner() || !g_player[foreigner])
		{
			continue;
		}
		if (!AgreementMatrix::s_agreements.HasAgreement(
				player->GetOwner(), foreigner, PROPOSAL_TREATY_TRADE_PACT))
		{
			continue;
		}
		ai::Agreement const pact = AgreementMatrix::s_agreements.GetAgreement(
			player->GetOwner(), foreigner, PROPOSAL_TREATY_TRADE_PACT);
		if (pact.start == -1 || pact.end != -1)
		{
			continue;
		}
		tradePactCount++;
		MBCHAR civName[128];
		g_player[foreigner]->GetSingularCivName(civName);
		snprintf(pactTip, sizeof(pactTip), "%s%s %d", statusBuffer[0] ? ", " : "", civName,
		          tradePactBonusByPlayer[foreigner]);
		if (appendOk2 && strlen(statusBuffer) + strlen(pactTip) + 1 <= sizeof(statusBuffer))
		{
			strcat(statusBuffer, pactTip);
		}
		else
		{
			appendOk2 = false;
		}
	}
	sint32 const tradePactPct = static_cast<sint32>(
		(g_theConstDB->Get(0)->GetTradePactCoef() - 1.0) * 100.0 + 0.5);
	if (tradePactCount > 0)
	{
		MBCHAR const *fmt = g_theStringDB->GetNameStr("str_ldl_DD_PACT_TRADE_WITH");
		if (!PactFormatMatches(fmt, "dsd"))
		{
			fmt = "Trade Pacts (%d): %s (+%d%% to your own routes there)";
		}
		snprintf(pactTip, sizeof(pactTip), fmt, tradePactCount, statusBuffer, tradePactPct);
	}
	else
	{
		MBCHAR const *fmt = g_theStringDB->GetNameStr("str_ldl_DD_PACT_TRADE_NONE");
		if (!PactFormatMatches(fmt, "d"))
		{
			fmt = "No Trade Pacts. A pact adds %d%% to your own routes to the partner.";
		}
		snprintf(pactTip, sizeof(pactTip), fmt, tradePactPct);
	}
	m_detailsCommerceTradePacts->SetStatusTextCopy(pactTip);
	m_detailsCommerceTradePactsLabel->SetStatusTextCopy(pactTip);
	SetRowTips(m_detailsCommerceTradePactsLabel, m_detailsCommerceTradePacts, g_theStringDB->GetNameStr("str_ldl_DD_TRADE_PACTS_LABEL"), pactTip);

	statusBuffer[0] = 0;
	bool appendOk3 = true;
	for (PLAYER_INDEX foreigner = 1; foreigner < CtpAi::s_maxPlayers; foreigner++)
	{
		if (foreigner == player->GetOwner() || !g_player[foreigner])
		{
			continue;
		}
		if (!AgreementMatrix::s_agreements.HasAgreement(
				player->GetOwner(), foreigner, PROPOSAL_TREATY_POLLUTION_PACT))
		{
			continue;
		}
		ai::Agreement const pact = AgreementMatrix::s_agreements.GetAgreement(
			player->GetOwner(), foreigner, PROPOSAL_TREATY_POLLUTION_PACT);
		if (pact.start == -1 || pact.end != -1)
		{
			continue;
		}
		sint32 limit = 0;
		if (pact.proposal.first_type == PROPOSAL_TREATY_POLLUTION_PACT)
		{
			limit = pact.proposal.first_arg.pollution;
		}
		else if (pact.proposal.second_type == PROPOSAL_TREATY_POLLUTION_PACT)
		{
			limit = pact.proposal.second_arg.pollution;
		}
		if (limit <= 0)
		{
			continue;
		}
		pollutionPactCount++;
		if (pollutionPactLimit == 0 || limit < pollutionPactLimit)
		{
			pollutionPactLimit = limit;
		}
		MBCHAR civName[128];
		g_player[foreigner]->GetSingularCivName(civName);
		snprintf(pactTip, sizeof(pactTip), "%s%s %d", statusBuffer[0] ? ", " : "", civName, limit);
		if (appendOk3 && strlen(statusBuffer) + strlen(pactTip) + 1 <= sizeof(statusBuffer))
		{
			strcat(statusBuffer, pactTip);
		}
		else
		{
			appendOk3 = false;
		}
	}
	if (pollutionPactCount > 0)
	{
		MBCHAR const *fmt = g_theStringDB->GetNameStr("str_ldl_DD_PACT_POLL_WITH");
		if (!PactFormatMatches(fmt, "dsdd"))
		{
			fmt = "Pollution Pacts (%d): %s - ceiling %d, yours %d.";
		}
		snprintf(pactTip, sizeof(pactTip), fmt, pollutionPactCount, statusBuffer,
		           pollutionPactLimit, static_cast<sint32>(player->GetPollutionLevel()));
	}
	else
	{
		MBCHAR const *fmt = g_theStringDB->GetNameStr("str_ldl_DD_PACT_POLL_NONE");
		if (!PactFormatMatches(fmt, "d"))
		{
			fmt = "No Pollution Pacts. Your pollution: %d.";
		}
		snprintf(pactTip, sizeof(pactTip), fmt,
		           static_cast<sint32>(player->GetPollutionLevel()));
	}
	m_detailsCommercePollutionPact->SetStatusTextCopy(pactTip);
	m_detailsCommercePollutionPactLabel->SetStatusTextCopy(pactTip);
	SetRowTips(m_detailsCommercePollutionPactLabel, m_detailsCommercePollutionPact, g_theStringDB->GetNameStr("str_ldl_DD_POLLUTION_PACT_LABEL"), pactTip);

	{
		MBCHAR const *piracyTip = g_theStringDB->GetNameStr("str_ldl_DD_PIRACY_TIP");
		if (piracyTip == NULL)
		{
			piracyTip = "Piracy loss: your trade routes' gold lost to piracy (already out of Trade).";
		}
		m_detailsCommercePiracy->SetStatusTextCopy(piracyTip);
		m_detailsCommercePiracyLabel->SetStatusTextCopy(piracyTip);
		SetRowTips(m_detailsCommercePiracyLabel, m_detailsCommercePiracy, g_theStringDB->GetNameStr("str_ldl_DD_PIRACY_LABEL"), piracyTip);
		MBCHAR const *commodityTip = g_theStringDB->GetNameStr("str_ldl_DD_COMMODITY_TIP");
		if (commodityTip == NULL)
		{
			commodityTip = "Commodity market: gold from commodity colonies (already in Savings).";
		}
		m_detailsCommerceCommodity->SetStatusTextCopy(commodityTip);
		m_detailsCommerceCommodityLabel->SetStatusTextCopy(commodityTip);
		SetRowTips(m_detailsCommerceCommodityLabel, m_detailsCommerceCommodity, g_theStringDB->GetNameStr("str_ldl_DD_COMMODITY_LABEL"), commodityTip);
		MBCHAR const *adjustTip = g_theStringDB->GetNameStr("str_ldl_DD_ADJUST_TIP");
		if (adjustTip == NULL)
		{
			adjustTip = "Adjustment = listed science rows vs subtotal: goods/city-style bonus + rounding.";
		}
		m_detailsCommerceAdjust->SetStatusTextCopy(adjustTip);
		m_detailsCommerceAdjustLabel->SetStatusTextCopy(adjustTip);
		SetRowTips(m_detailsCommerceAdjustLabel, m_detailsCommerceAdjust, g_theStringDB->GetNameStr("str_ldl_DD_ADJUST_LABEL"), adjustTip);
	}

	static char stringBuffer[16];
	static char formatBuffer[64];

	sprintf(stringBuffer, "%d", totalCommerceTerrain);
	m_detailsCommerceTerrain->SetText(stringBuffer);

	sprintf(stringBuffer, "%d", totalCommerceWages);
	m_detailsCommerceWages->SetText(stringBuffer);

	sprintf(stringBuffer, "%d", totalCommerceCityBuildingUpkeep);
	m_detailsCommerceBuildingUpkeep->SetText(stringBuffer);

	sprintf(stringBuffer, "%d", totalCommerce);
	m_detailsCommerceTotal->SetText(stringBuffer);
	m_summaryCommerceTotal->SetText(stringBuffer);

	sprintf(stringBuffer, "%d", totalScienceFromCommerce);
	m_detailsCommerceScienceBasic->SetText(stringBuffer);

	sprintf(stringBuffer, "%d", totalGoldFromCommerce);
	m_detailsGoldFromCommerce->SetText(stringBuffer);

	sprintf(stringBuffer, "%d", totalCommerceScience);
	m_detailsCommerceScience->SetText(stringBuffer);
	m_summaryCommerceScience->SetText(stringBuffer);

	sprintf(stringBuffer, "%d", totalScienceFromBuildings);
	m_detailsCommerceScienceBuildings->SetText(stringBuffer);

	sprintf(stringBuffer, "%d", totalGoldFromBuildings);
	m_detailsCommerceGoldBuildings->SetText(stringBuffer);

	sprintf(stringBuffer, "%d", totalScientistsScie);
	m_detailsCommerceScientistsScie->SetText(stringBuffer);

	sprintf(stringBuffer, "%d", totalFeatWonderScie);
	m_detailsCommerceFeatWonderScie->SetText(stringBuffer);

	sprintf(stringBuffer, "%d", totalMerchantsGold);
	m_detailsCommerceMerchantsGold->SetText(stringBuffer);

	sprintf(stringBuffer, "%d", totalFeatWonderGold);
	m_detailsCommerceFeatWonderGold->SetText(stringBuffer);

	sprintf(stringBuffer, "%d", totalGoldTradeRoutes);
	m_detailsCommerceTradeGold->SetText(stringBuffer);

	sprintf(stringBuffer, "%d (%d)", totalScienceFromPacts, researchPactCount);
	m_detailsCommerceResearchPacts->SetText(stringBuffer);

	sprintf(stringBuffer, "%d (%d)", totalGoldTradePacts, tradePactCount);
	m_detailsCommerceTradePacts->SetText(stringBuffer);

	sprintf(stringBuffer, "%d", totalGoldLostToPiracy);
	m_detailsCommercePiracy->SetText(stringBuffer);

	sprintf(stringBuffer, "%d", totalCommodityMarket);
	m_detailsCommerceCommodity->SetText(stringBuffer);

	sprintf(stringBuffer, "%d", totalScieAdjust);
	m_detailsCommerceAdjust->SetText(stringBuffer);

	if (pollutionPactLimit > 0)
	{
		sprintf(stringBuffer, "%d", pollutionPactLimit);
	}
	else
	{
		strcpy(stringBuffer, "-");
	}
	m_detailsCommercePollutionPact->SetText(stringBuffer);

	sprintf(stringBuffer, "%d", totalScienceGov);
	m_detailsCommerceScienceGov->SetText(stringBuffer);

	sprintf(stringBuffer, "%d", totalGoldGov);
	m_detailsCommerceGoldGov->SetText(stringBuffer);

	sprintf(stringBuffer, "%d", totalScieSubTotal);
	m_detailsCommerceScieSubTotal->SetText(stringBuffer);
	m_summaryCommerceScieSubTotal->SetText(stringBuffer);

	sprintf(stringBuffer, "%d", totalGoldSubTotal);
	m_detailsCommerceGoldSubTotal->SetText(stringBuffer);
	m_summaryCommerceGoldSubTotal->SetText(stringBuffer);

	sprintf(stringBuffer, "%d", totalGoldConversionLoss);
	m_detailsCommerceConvGoldLoss->SetText(stringBuffer);
	m_summaryCommerceConvGoldLoss->SetText(stringBuffer);

	sprintf(stringBuffer, "%d", totalUnitWages);
	m_detailsCommerceUnitWages->SetText(stringBuffer);
	m_summaryCommerceUnitWages->SetText(stringBuffer);

	sprintf(stringBuffer, "%d", totalCommerceGoldCrime);
	m_detailsCommerceGoldCrime->SetText(stringBuffer);
	m_summaryCommerceGoldCrime->SetText(stringBuffer);

	sprintf(stringBuffer, "%d", totalCommerceScieCrime);
	m_detailsCommerceScieCrime->SetText(stringBuffer);
	m_summaryCommerceScieCrime->SetText(stringBuffer);

	sprintf(stringBuffer, "%d", totalCommerceSavings);
	m_detailsCommerceSavings->SetText(stringBuffer);
	m_summaryCommerceSavings->SetText(stringBuffer);

	sprintf(stringBuffer, "%d", totalGoldConversions);
	m_detailsCommerceConversionsGold->SetText(stringBuffer);
	m_summaryCommerceConversionsGold->SetText(stringBuffer);

	sint32 happiness = static_cast<sint32>(
		Happy::CalcCityIndependentWages(player));
	sprintf(stringBuffer, "%d", happiness);
	m_commerceHappinessValue->SetText(stringBuffer);
	SetHappinessIcon(m_commerceHappinessIcon, happiness);

	sprintf(formatBuffer, "EMPIRE_COMMERCE_AMOUNT_%i",
		(int) player->GetUnitlessWages()+k_ZERO_FOUR__NEG_TWO_TWO_CONVERSION);
	sprintf(stringBuffer, "%s%s", g_theStringDB->GetNameStr(formatBuffer),
		g_theStringDB->GetNameStr("EMPIRE_COMMERCE_AMOUNT_UNIT"));
	m_commerceCurValue->SetText(stringBuffer);

	// Hover popups: per-row explanations and breakdowns.
	MBCHAR infoTip[2048];

	BuildFeatsWondersPercentTip("str_ldl_DD_FW_SCI_TIP",
		"Feats +%d%%; wonders +%d%% of city science.",
		g_featTracker->GetAdditiveEffect(FEAT_EFFECT_INCREASE_SCIENCE,
		                                 player->GetOwner()),
		wonderutil_GetIncreaseKnowledgePercentage(player->m_builtWonders),
		player, infoTip, sizeof(infoTip), false);
	SetRowTipByPath(m_ldlBlock, "Commerce.InformationDetails.FeatsWondersScie",
	                m_detailsCommerceFeatWonderScie,
	                g_theStringDB->GetNameStr("str_ldl_DD_FEATS_AND_WONDERS_LABEL"),
	                infoTip);

	BuildFeatsWondersGoldTip(player,
		g_featTracker->GetAdditiveEffect(FEAT_EFFECT_INCREASE_COMMERCE,
		                                 player->GetOwner()),
		totalFeatGold, totalWonderGold, infoTip, sizeof(infoTip));
	SetRowTipByPath(m_ldlBlock, "Commerce.InformationDetails.FeatsWondersGold",
	                m_detailsCommerceFeatWonderGold,
	                g_theStringDB->GetNameStr("str_ldl_DD_FEATS_AND_WONDERS_LABEL"),
	                infoTip);

	BuildGovernmentTip(player, totalScieGovBase, player->GetKnowledgeCoef(),
	                   totalScienceGov, infoTip, sizeof(infoTip), true);
	SetRowTipByPath(m_ldlBlock, "Commerce.InformationDetails.ScieGovBonus",
	                m_detailsCommerceScienceGov,
	                g_theStringDB->GetNameStr("str_ldl_DD_GOVERNMENT_LABEL"), infoTip);
	BuildGovernmentTip(player, totalGoldGovBase,
	                   g_theGovernmentDB->Get(player->GetGovernmentType())->GetGoldCoef(),
	                   totalGoldGov, infoTip, sizeof(infoTip), true);
	SetRowTipByPath(m_ldlBlock, "Commerce.InformationDetails.GoldGovBonus",
	                m_detailsCommerceGoldGov,
	                g_theStringDB->GetNameStr("str_ldl_DD_GOVERNMENT_LABEL"), infoTip);

	{
		MBCHAR const *fmt = RowTipFormat("str_ldl_DD_SCIENTISTS_TIP", "dd",
			"%d specialists produce %d science.");
		snprintf(infoTip, sizeof(infoTip), fmt, totalScientistCount,
		         totalScientistsScie);
		SetRowTipByPath(m_ldlBlock, "Commerce.InformationDetails.Scientists",
		                m_detailsCommerceScientistsScie,
		                g_theStringDB->GetNameStr("str_ldl_DD_SCIENTISTS_LABEL"),
		                infoTip);
	}
	{
		MBCHAR const *fmt = RowTipFormat("str_ldl_DD_MERCHANTS_TIP", "dd",
			"%d specialists produce %d gold.");
		snprintf(infoTip, sizeof(infoTip), fmt, totalMerchantCount,
		         totalMerchantsGold);
		SetRowTipByPath(m_ldlBlock, "Commerce.InformationDetails.Merchants",
		                m_detailsCommerceMerchantsGold,
		                g_theStringDB->GetNameStr("str_ldl_DD_MERCHANTS_LABEL"),
		                infoTip);
	}

	SetRowExplanation(m_ldlBlock, "Commerce.InformationDetails.Terrain",
	                  m_detailsCommerceTerrain, "str_ldl_DD_TERRAIN_LABEL",
	                  "str_ldl_DD_COM_TERRAIN_TIP",
	                  "Gross commerce from the tiles your citizens work.");
	SetRowExplanation(m_ldlBlock, "Commerce.InformationDetails.Upkeep",
	                  m_detailsCommerceBuildingUpkeep, "str_ldl_DD_BUILDING_UPKEEP_LABEL",
	                  "str_ldl_DD_COM_UPKEEP_TIP",
	                  "Gold paid for building and city maintenance.");
	SetRowExplanation(m_ldlBlock, "Commerce.InformationDetails.Wages",
	                  m_detailsCommerceWages, "str_ldl_DD_WAGES_EFFECT_LABEL",
	                  "str_ldl_DD_COM_WAGES_TIP",
	                  "Gold paid as worker and unit wages.");
	SetRowExplanation(m_ldlBlock, "Commerce.InformationDetails.Collected",
	                  m_detailsCommerceTotal, "str_ldl_DD_SUBTOTAL_LABEL",
	                  "str_ldl_DD_COM_TOTAL_TIP",
	                  "Commerce left after wages and upkeep, split into science and gold.");
	SetRowExplanation(m_ldlBlock, "Commerce.InformationDetails.BasicScience",
	                  m_detailsCommerceScienceBasic, "str_ldl_DD_TCOMMERCE_LABEL",
	                  "str_ldl_DD_SCI_COMMERCE_TIP",
	                  "Science share of commerce after the science tax.");
	SetRowExplanation(m_ldlBlock, "Commerce.InformationDetails.ScienceBuildings",
	                  m_detailsCommerceScienceBuildings, "str_ldl_DD_BUILDINGS_LABEL",
	                  "str_ldl_DD_SCI_BLDG_TIP",
	                  "Science bonus from buildings.");
	SetRowExplanation(m_ldlBlock, "Commerce.InformationDetails.ScieSubTotal",
	                  m_detailsCommerceScieSubTotal, "str_ldl_DD_SUBTOTAL_LABEL",
	                  "str_ldl_DD_SCI_SUBTOTAL_TIP",
	                  "Science subtotal before crime.");
	SetRowExplanation(m_ldlBlock, "Commerce.InformationDetails.Crime",
	                  m_detailsCommerceScieCrime, "str_ldl_DD_CRIME_LABEL",
	                  "str_ldl_DD_SCI_CRIME_TIP",
	                  "Science lost to crime.");
	SetRowExplanation(m_ldlBlock, "Commerce.InformationDetails.Science",
	                  m_detailsCommerceScience, "str_ldl_DD_SCIENCE_LABEL",
	                  "str_ldl_DD_SCI_TOTAL_TIP",
	                  "Science gained this turn, after crime.");
	SetRowExplanation(m_ldlBlock, "Commerce.InformationDetails.BasicGold",
	                  m_detailsGoldFromCommerce, "str_ldl_DD_TCOMMERCE_LABEL",
	                  "str_ldl_DD_GOLD_COMMERCE_TIP",
	                  "Gold share of commerce after the science tax.");
	SetRowExplanation(m_ldlBlock, "Commerce.InformationDetails.GoldBuildings",
	                  m_detailsCommerceGoldBuildings, "str_ldl_DD_BUILDINGS_LABEL",
	                  "str_ldl_DD_GOLD_BLDG_TIP",
	                  "Gold bonus from buildings and gold per citizen.");
	SetRowExplanation(m_ldlBlock, "Commerce.InformationDetails.TradeGold",
	                  m_detailsCommerceTradeGold, "str_ldl_DD_TRADE_LABEL",
	                  "str_ldl_DD_TRADE_TIP",
	                  "Gold from your trade routes, net of piracy.");
	SetRowExplanation(m_ldlBlock, "Commerce.InformationDetails.GoldSubTotal",
	                  m_detailsCommerceGoldSubTotal, "str_ldl_DD_SUBTOTAL_LABEL",
	                  "str_ldl_DD_GOLD_SUBTOTAL_TIP",
	                  "Gold subtotal before losses.");
	SetRowExplanation(m_ldlBlock, "Commerce.InformationDetails.Enemy",
	                  m_detailsCommerceConvGoldLoss, "str_ldl_DD_ENEMY_LABEL",
	                  "str_ldl_DD_GOLD_ENEMY_TIP",
	                  "Gold lost from your cities to foreign conversion.");
	SetRowExplanation(m_ldlBlock, "Commerce.InformationDetails.UnitWages",
	                  m_detailsCommerceUnitWages, "str_ldl_DD_UNIT_SUPPORT_LABEL",
	                  "str_ldl_DD_GOLD_UNIT_SUPPORT_TIP",
	                  "Gold support cost for your units.");
	SetRowExplanation(m_ldlBlock, "Commerce.InformationDetails.GoldCrime",
	                  m_detailsCommerceGoldCrime, "str_ldl_DD_CRIME_LABEL",
	                  "str_ldl_DD_GOLD_CRIME_TIP",
	                  "Gold lost to crime.");
	SetRowExplanation(m_ldlBlock, "Commerce.InformationDetails.Savings",
	                  m_detailsCommerceSavings, "str_ldl_DD_SAVINGS_LABEL",
	                  "str_ldl_DD_GOLD_SAVINGS_TIP",
	                  "Gold added to your treasury this turn.");
	SetRowExplanation(m_ldlBlock, "Commerce.InformationDetails.ConversionsGold",
	                  m_detailsCommerceConversionsGold, "str_ldl_DD_CONVERSIONS_LABEL",
	                  "str_ldl_DD_GOLD_CONVERSIONS_TIP",
	                  "Gold gained from other civs' cities converted to you.");

}


void CauseAndEffectTab::SetHappinessIcon(ctp2_Static *control,
                                         sint32 happiness)
{

	if(happiness < -1)
		control->ExchangeImage(0, 0, "updi43.tga");
	else if(happiness == -1)
		control->ExchangeImage(0, 0, "updi42.tga");
	else if(happiness == 0)
		control->ExchangeImage(0, 0, "updi41.tga");
	else if(happiness == 1)
		control->ExchangeImage(0, 0, "updi40.tga");
	else if(happiness > 1)
		control->ExchangeImage(0, 0, "updi39.tga");
	else {
		Assert(false);
	}

	control->ShouldDraw();
}

void CauseAndEffectTab::UpdateCities()
{
	UnitDynamicArray *cityList =
		g_player[g_selected_item->GetVisiblePlayer()]->GetAllCitiesList();
	for(sint32 i = 0; i < cityList->Num(); i++)
	{
		CityData *cityData = (*cityList)[i].GetData()->GetCityData();

		cityData->ProcessAllResources();
		cityData->UpdateSprite();
	}
}

AUI_ERRCODE CauseAndEffectTab::HappinessBarActionCallback(ctp2_Static *control,
                                                          aui_Surface *surface,
                                                          RECT &rect,
                                                          Cookie cookie)
{
	if(g_selected_item == NULL)
		return(AUI_ERRCODE_OK);

	sint32 hapvals[3];
	g_player[g_selected_item->GetVisiblePlayer()]->CountCityHappiness(
		hapvals[0],hapvals[1],hapvals[2]);

	float total = static_cast<float>(hapvals[0]+hapvals[1]+hapvals[2]);

	RECT barRect=rect;
	barRect.top += 2;
	barRect.left += 2;
	barRect.right -= 2;
	barRect.bottom -= 2;

	if(total <= 0.0f)
		primitives_PaintRect16(surface, &barRect, g_colorSet->GetColor(COLOR_YELLOW));
	else {

		float width = static_cast<float>(barRect.right - barRect.left);

		Pixel16 colors[3] = {
			g_colorSet->GetColor(COLOR_RED),
			g_colorSet->GetColor(COLOR_YELLOW),
			g_colorSet->GetColor(COLOR_GREEN)
		};

		for (uint32 index = 0; index < 3; index++) {

			barRect.right = barRect.left +
				static_cast<sint32>(
				(static_cast<float>(hapvals[index]) /
				total) * width);

			primitives_PaintRect16(surface, &barRect, colors[index]);

			barRect.left = barRect.right;
		}
	}

	return(AUI_ERRCODE_OK);
}

void CauseAndEffectTab::RationsSpinnerActionCallback(aui_Control *control,
                                                     uint32 action,
                                                     uint32 data,
                                                     Cookie cookie)
{
	if(action != static_cast<uint32>(AUI_RANGER_ACTION_VALUECHANGE))
		return;

	CauseAndEffectTab *tab = static_cast<CauseAndEffectTab*>(cookie.m_voidPtr);
	ctp2_Spinner *spinner = static_cast<ctp2_Spinner*>(control);

	Player *player = g_player[g_selected_item->GetVisiblePlayer()];

	sint32 rationLevelSet = spinner->GetValueX() -
	    k_ZERO_FOUR__NEG_TWO_TWO_CONVERSION;
	if(rationLevelSet != player->GetUnitlessRations())
	{
		player->SetRationsLevel(rationLevelSet);
		UpdateCities();
		// Happiness is modified by this spinner and happiness modfies crime
		// and crime modifies food, production and commerce, therefore all three
		// need to be updated.
		tab->UpdateFoodValues();
		tab->UpdateProductionValues();
		tab->UpdateCommerceValues();
		tab->UpdateGeneral();
		tab->m_tabPanel->ShouldDraw(TRUE);
	}
}

void CauseAndEffectTab::WorkdaySpinnerActionCallback(aui_Control *control,
	uint32 action, uint32 data, Cookie cookie)
{
	if(action != static_cast<uint32>(AUI_RANGER_ACTION_VALUECHANGE))
		return;

	CauseAndEffectTab *tab = static_cast<CauseAndEffectTab*>(cookie.m_voidPtr);
	ctp2_Spinner *spinner = static_cast<ctp2_Spinner*>(control);

	Player *player = g_player[g_selected_item->GetVisiblePlayer()];

	sint32 workdayLevelSet = spinner->GetValueX() -
	    k_ZERO_FOUR__NEG_TWO_TWO_CONVERSION;
	if(-workdayLevelSet != player->GetUnitlessWorkday())
	{
		player->SetWorkdayLevel(-workdayLevelSet);
		UpdateCities();

		// Happiness is modified by this spinner and happiness modfies crime
		// and crime modifies food, production and commerce, therefore all three
		// need to be updated.
		tab->UpdateFoodValues();
		tab->UpdateProductionValues();
		tab->UpdateCommerceValues();
		tab->UpdateGeneral();
		tab->m_tabPanel->ShouldDraw(TRUE);
	}
}

void CauseAndEffectTab::PublicWorksSpinnerActionCallback(aui_Control *control,
	uint32 action, uint32 data, Cookie cookie)
{
	if(action != static_cast<uint32>(AUI_RANGER_ACTION_VALUECHANGE))
		return;

	CauseAndEffectTab *tab = static_cast<CauseAndEffectTab*>(cookie.m_voidPtr);
	ctp2_Spinner *spinner = static_cast<ctp2_Spinner*>(control);

	Player *player = g_player[g_selected_item->GetVisiblePlayer()];

	sint32 publicWorksLevelSet = spinner->GetValueX();
	if(publicWorksLevelSet !=
		static_cast<sint32>((player->m_materialsTax * 100.0) + 0.5))
	{
		player->SetMaterialsTax(
			static_cast<double>(publicWorksLevelSet) / 100.0);
		UpdateCities();

		tab->UpdateProductionValues();
		tab->UpdateGeneral();
		tab->m_tabPanel->ShouldDraw(TRUE);
	}
}

void CauseAndEffectTab::WagesSpinnerActionCallback(aui_Control *control,
	uint32 action, uint32 data, Cookie cookie)
{
	if(action != static_cast<uint32>(AUI_RANGER_ACTION_VALUECHANGE))
		return;

	CauseAndEffectTab *tab = static_cast<CauseAndEffectTab*>(cookie.m_voidPtr);
	ctp2_Spinner *spinner = static_cast<ctp2_Spinner*>(control);

	Player *player = g_player[g_selected_item->GetVisiblePlayer()];

	sint32 wagesLevelSet = spinner->GetValueX() -
	    k_ZERO_FOUR__NEG_TWO_TWO_CONVERSION;
	if(wagesLevelSet != player->GetUnitlessWages())
	{
		player->SetWagesLevel(wagesLevelSet);
		UpdateCities();
		// Happiness is modified by this spinner and happiness modfies crime
		// and crime modifies food, production and commerce, therefore all three
		// need to be updated.
		tab->UpdateFoodValues();
		tab->UpdateProductionValues();
		tab->UpdateCommerceValues();
		tab->UpdateGeneral();
		tab->m_tabPanel->ShouldDraw(TRUE);
	}
}

void CauseAndEffectTab::ScienceTaxSpinnerActionCallback(aui_Control *control,
	uint32 action, uint32 data, Cookie cookie)
{
	if(action != static_cast<uint32>(AUI_RANGER_ACTION_VALUECHANGE))
		return;

	CauseAndEffectTab *tab = static_cast<CauseAndEffectTab*>(cookie.m_voidPtr);
	ctp2_Spinner *spinner = static_cast<ctp2_Spinner*>(control);

	Player *player = g_player[g_selected_item->GetVisiblePlayer()];

	sint32 scienceTaxLevelSet = spinner->GetValueX();
	double currentScienceTax = 0.0;
	player->GetScienceTaxRate(currentScienceTax);
	if(scienceTaxLevelSet != AsPercentage(currentScienceTax))
	{
		player->SetTaxes(
			static_cast<double>(scienceTaxLevelSet) / 100.0);
		UpdateCities();

		tab->UpdateCommerceValues();
		tab->UpdateGeneral();
		tab->m_tabPanel->ShouldDraw(TRUE);
	}
}

void CauseAndEffectTab::DetailsButtonActionCallback(aui_Control *control,
	uint32 action, uint32 data, Cookie cookie)
{
	if(action != static_cast<uint32>(AUI_BUTTON_ACTION_EXECUTE))
		return;

	static_cast<CauseAndEffectTab*>(cookie.m_voidPtr)->DisplayDetails(
		!(static_cast<CauseAndEffectTab*>(cookie.m_voidPtr)->m_displayDetails));

	static_cast<CauseAndEffectTab*>(cookie.m_voidPtr)->m_tabPanel->ShouldDraw(TRUE);
}

//----------------------------------------------------------------------------
//
// Name       : CauseAndEffectTab::OptimizeSlidersButtonActionCallback
//
// Description: Executes action when the optimize sliders button is pressed.
//
// Parameters : control:         -
//              action:          -
//              data:            -
//              cookie:          -
//
// Globals    : g_selected_item: The currently selected item.
//
// Returns    : -
//
// Remark(s)  : Info about parameters has to be added.
//
//----------------------------------------------------------------------------
void CauseAndEffectTab::OptimizeSlidersButtonActionCallback(aui_Control *control,
	uint32 action, uint32 data, Cookie cookie)
{
	if(action != static_cast<uint32>(AUI_BUTTON_ACTION_EXECUTE))
		return;

	Governor::SlidersSetting sliders_setting;
	PLAYER_INDEX playerId = g_selected_item->GetVisiblePlayer();
	Governor & governor = Governor::GetGovernor(playerId);

	time_t t1 = GetTickCount();

	DPRINTF(k_DBG_AI, ("\n"));
	DPRINTF(k_DBG_AI, ("// ADJUST SLIDER SETTINGS -- Turn %d\n", g_player[playerId]->GetCurRound()));
	DPRINTF(k_DBG_AI, ("//                           Player %d\n", playerId));

	governor.OptimizeSliders(sliders_setting);
	governor.SetSliders(sliders_setting, g_player[playerId]->m_advances->HasAllAdvances());

	DPRINTF(k_DBG_AI, ("//  elapsed time = %d ms\n", (GetTickCount() - t1)));
	DPRINTF(k_DBG_AI, ("\n"));

	UpdateCities();

	// Update tab
	CauseAndEffectTab *tab = static_cast<CauseAndEffectTab*>(cookie.m_voidPtr);
	tab->UpdateFoodValues();
	tab->UpdateFoodSpinners();
	tab->UpdateProductionValues();
	tab->UpdateProductionSpinners();
	tab->UpdateCommerceValues();
	tab->UpdateCommerceSpinners();
	tab->UpdateGeneral();
	tab->m_tabPanel->ShouldDraw(TRUE);

#if defined(_DEBUG) || defined(USE_LOGGING)
	Governor::SliderTests slider_tests;
	slider_tests.CalcTests(playerId);
	slider_tests.Log();
#endif
}

void CauseAndEffectTab::DetailsShowCallback(aui_Region *region,
                                            void *userData)
{
	CauseAndEffectTab *dialog = static_cast<CauseAndEffectTab*>(userData);

	dialog->DisplayDetails(dialog->m_displayDetails);
}

void CauseAndEffectTab::CauseAndEffectTabActionCallback(aui_Control *control,
                                                        uint32 action,
                                                        uint32 data,
                                                        Cookie cookie)
{
	CauseAndEffectTab * tab = static_cast<CauseAndEffectTab *>(cookie.m_voidPtr);

	if (action == ctp2_Tab::ACTION_ACTIVATED)
	{
		tab->m_detailsButton->Show();
		if (tab->m_optimizeSliderButton)
		{
			tab->m_optimizeSliderButton->Show();
		}
	}
	else if (action == ctp2_Tab::ACTION_DEACTIVATED)
	{
		tab->m_detailsButton->Hide();
		if (tab->m_optimizeSliderButton)
		{
			tab->m_optimizeSliderButton->Hide();
		}
	}
}
