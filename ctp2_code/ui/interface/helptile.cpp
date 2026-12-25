//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Info/status tile window handling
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
// - Does not show anymore the current terrain stats but those from
//   the last visit. - Dec. 23rd 2004 Martin Gühmann
// - Add in food, shields, and gold from any good that is present. PFT 3 apr 05
// - Moved Peter's last modification to Cell.cpp and UnseenCell.cpp, ideally
//   such code should only be put at one place. - April 12th 2005 Martin Gühmann
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "tileset.h"     // g_tileScale
#include "aui.h"
#include "aui_ldl.h"
#include "aui_uniqueid.h"
#include "aui_stringtable.h"
#include "c3window.h"
#include "c3ui.h"
#include "c3_static.h"
#include "ctp2_button.h"
#include "c3_listbox.h"
#include "c3_listitem.h"
#include "c3_popupwindow.h"
#include "MapPoint.h"
#include "maputils.h"
#include "tilecontrol.h"

#include "Cell.h"
#include "World.h"
#include "TerrainRecord.h"
#include "StrDB.h"
#include "TerrImprove.h"
#include "TerrImprovePool.h"
#include "Civilisation.h"

#include "c3_dropdown.h"
#include "spnewgamewindow.h"

#include "helptile.h"

#include "ResourceRecord.h"

#include "UnseenCell.h" //Unseen cell info is needed
#include "tiledmap.h"
#include "SelItem.h"
#include "player.h"
#include "TileInfo.h"            // TileInfo::GoodViewer, IsHiddenGood
#include "TradeRoute.h"
#include "Unit.h"
#include "citydata.h"

#include <algorithm>
#include <string>

#include "installation.h"
#include "installationtree.h"
#include "TerrainImprovementRecord.h"
#include "terrainutil.h"
#include "colorset.h"

#include <vector>
#include <cmath>

extern sint32 g_fog_toggle;
extern sint32 g_god;

extern C3UI                      * g_c3ui;
extern World                     * g_theWorld;
extern StringDB                  * g_theStringDB;
extern UnfinishedImprovementPool * g_theUnfinishedImprovementPool;

c3_PopupWindow * g_helpTileWindow  = NULL;

static c3_Static * s_tileRout      = NULL;
static c3_Static * s_tileRoutValue = NULL;
static c3_Static * s_tileFood      = NULL;
static c3_Static * s_tileFoodValue = NULL;
static c3_Static * s_tileProd      = NULL;
static c3_Static * s_tileProdValue = NULL;
static c3_Static * s_tileMove      = NULL;
static c3_Static * s_tileMoveValue = NULL;
static c3_Static * s_tileGood      = NULL;
static c3_Static * s_tileGoodValue = NULL;
static c3_Static * s_tileSale      = NULL;
static c3_Static * s_tileSaleValue = NULL;
static c3_Static * s_tileGold      = NULL;
static c3_Static * s_tileGoldValue = NULL;
static c3_ListBox * s_tileRoutList = NULL;
static c3_Static * s_tileWork      = NULL;
static c3_Static * s_tileWorkValue = NULL;

static aui_StringTable * s_stringTable = NULL;
static bool s_helptileIsShown = false;

enum {
	STR_SALE_VALUE = 0,
	STR_NONE       = 1
};

static TileControl * s_tileImage   = NULL;
static c3_Static   * s_tileITop    = NULL;
static c3_Static   * s_tileIBottom = NULL;
static c3_Static   * s_tileITL     = NULL;
static c3_Static   * s_tileITR     = NULL;
static c3_Static   * s_tileIBL     = NULL;
static c3_Static   * s_tileIBR     = NULL;

// Improvements / owner / cost / sphere of influence rows:
static c3_Static * s_tileImp        = NULL;
static c3_Static * s_tileImpValue   = NULL;
static c3_Static * s_tileCost       = NULL;
static c3_Static * s_tileCostValue  = NULL;
static c3_Static * s_tileOwner      = NULL;
static c3_Static * s_tileOwnerValue = NULL;
static c3_Static * s_tileSphere     = NULL;
static c3_Static * s_tileSphereValue = NULL;
static c3_Static * s_tileYieldsFood     = NULL;
static c3_Static * s_tileYieldsFoodValue = NULL;
static c3_Static * s_tileYieldsProd     = NULL;
static c3_Static * s_tileYieldsProdValue = NULL;
static c3_Static * s_tileYieldsGold     = NULL;
static c3_Static * s_tileYieldsGoldValue = NULL;
static c3_Static * s_tileUnits      = NULL;
static c3_Static * s_tileUnitsValue = NULL;

// Tiles highlighted on the main map while the tile info window is open
// (sphere of influence of installations on the selected tile).
struct TileInfoHighlight {
	MapPoint pos;
	Pixel16  color;
};

static void TileInfoSetText(c3_Static *field, const char *text)
{
	if (field) {
		field->SetText(text ? text : "");
	}
}

// Localized string for the tile info window. Returns an empty string when the
// language file has no entry, so it can always be passed to snprintf.
static const char *TileInfoString(const char *id)
{
	const MBCHAR *str = g_theStringDB ? g_theStringDB->GetNameStr(id) : NULL;
	return str ? str : "";
}
static std::vector<TileInfoHighlight> s_tileHighlights;

#define HELPTILE_WINDOWldl "HelpTileWindow"

AUI_ERRCODE newC3Static(const MBCHAR * parent, const MBCHAR * name, c3_Static ** c3Static)
{
	AUI_ERRCODE errcode = AUI_ERRCODE_OK;

	MBCHAR textBlock[k_AUI_LDL_MAXBLOCK + 1];
	sprintf(textBlock, "%s.%s", parent, name);
	*c3Static = new c3_Static(&errcode, aui_UniqueId(), textBlock);
	Assert(AUI_NEWOK(*c3Static, errcode));
	return errcode;
}

sint32 removeTileWindow(uint32 action)
{
	if (action != (uint32)AUI_BUTTON_ACTION_EXECUTE) {
		return 0;
	}

	helptile_closeWindow();
	return 1;
}

void bExitPress(aui_Control * control, uint32 action, uint32 data, Cookie cookie)
{
	removeTileWindow(action);
}

sint32 helptile_Initialize()
{
	AUI_ERRCODE errcode = AUI_ERRCODE_OK;

	MBCHAR windowBlock[k_AUI_LDL_MAXBLOCK + 1];
	MBCHAR buttonBlock[k_AUI_LDL_MAXBLOCK + 1];

	if (g_helpTileWindow) {
		return 0;
	}

	strcpy(windowBlock, HELPTILE_WINDOWldl);
	g_helpTileWindow = new c3_PopupWindow(&errcode, aui_UniqueId(), windowBlock, 16, AUI_WINDOW_TYPE_FLOATING,false);
	Assert(AUI_NEWOK(g_helpTileWindow, errcode));
	if (!AUI_NEWOK(g_helpTileWindow, errcode)) {
		return -1;
	}

	g_helpTileWindow->AddClose(bExitPress);
	g_helpTileWindow->AddTitle();

	// Let the window be dragged by its title strip. The title controls are
	// decoration only, so they must not swallow the grab (same trick as
	// ctp2_Window, which disables its title bar for dragging).
	g_helpTileWindow->SetDraggable(TRUE);
	if (g_helpTileWindow->Title())     g_helpTileWindow->Title()->IgnoreEvents(TRUE);
	if (g_helpTileWindow->TitleText()) g_helpTileWindow->TitleText()->IgnoreEvents(TRUE);

	if (newC3Static(windowBlock, "RoutN", &s_tileRout)      != AUI_ERRCODE_OK) return -1;
	if (newC3Static(windowBlock, "FoodN", &s_tileFood)      != AUI_ERRCODE_OK) return -1;
	if (newC3Static(windowBlock, "ProdN", &s_tileProd)      != AUI_ERRCODE_OK) return -1;
	if (newC3Static(windowBlock, "MoveN", &s_tileMove)      != AUI_ERRCODE_OK) return -1;
	if (newC3Static(windowBlock, "GoodN", &s_tileGood)      != AUI_ERRCODE_OK) return -1;
	if (newC3Static(windowBlock, "SaleN", &s_tileSale)      != AUI_ERRCODE_OK) return -1;
	if (newC3Static(windowBlock, "RoutV", &s_tileRoutValue) != AUI_ERRCODE_OK) return -1;
	if (newC3Static(windowBlock, "FoodV", &s_tileFoodValue) != AUI_ERRCODE_OK) return -1;
	if (newC3Static(windowBlock, "ProdV", &s_tileProdValue) != AUI_ERRCODE_OK) return -1;
	if (newC3Static(windowBlock, "MoveV", &s_tileMoveValue) != AUI_ERRCODE_OK) return -1;
	if (newC3Static(windowBlock, "GoodV", &s_tileGoodValue) != AUI_ERRCODE_OK) return -1;
	if (newC3Static(windowBlock, "SaleV", &s_tileSaleValue) != AUI_ERRCODE_OK) return -1;
	if (newC3Static(windowBlock, "GoldN", &s_tileGold)      != AUI_ERRCODE_OK) return -1;
	if (newC3Static(windowBlock, "GoldV", &s_tileGoldValue) != AUI_ERRCODE_OK) return -1;
	if (newC3Static(windowBlock, "WorkN", &s_tileWork)      != AUI_ERRCODE_OK) return -1;
	if (newC3Static(windowBlock, "WorkV", &s_tileWorkValue) != AUI_ERRCODE_OK) return -1;

	// One row per trade route passing the tile.
	sprintf(buttonBlock, "%s.%s", windowBlock, "RoutList");
	s_tileRoutList = new c3_ListBox(&errcode, aui_UniqueId(), buttonBlock);
	Assert(AUI_NEWOK(s_tileRoutList, errcode));
	if (!AUI_NEWOK(s_tileRoutList, errcode)) {
		return -1;
	}

	s_stringTable = spNewStringTable(&errcode, "HelpTileStringTable");
	if (!s_stringTable) {
		return -1;
	}

	if (newC3Static(windowBlock, "TileITop",    &s_tileITop)    != AUI_ERRCODE_OK) return -1;
	if (newC3Static(windowBlock, "TileITL",     &s_tileITL)     != AUI_ERRCODE_OK) return -1;
	if (newC3Static(windowBlock, "TileITR",     &s_tileITR)     != AUI_ERRCODE_OK) return -1;
	if (newC3Static(windowBlock, "TileIBL",     &s_tileIBL)     != AUI_ERRCODE_OK) return -1;
	if (newC3Static(windowBlock, "TileIBR",     &s_tileIBR)     != AUI_ERRCODE_OK) return -1;
	if (newC3Static(windowBlock, "TileIBottom", &s_tileIBottom) != AUI_ERRCODE_OK) return -1;

	if (newC3Static(windowBlock, "ImpN",  &s_tileImp)         != AUI_ERRCODE_OK) return -1;
	if (newC3Static(windowBlock, "ImpV",  &s_tileImpValue)    != AUI_ERRCODE_OK) return -1;
	if (newC3Static(windowBlock, "CstN",  &s_tileCost)        != AUI_ERRCODE_OK) return -1;
	if (newC3Static(windowBlock, "CstV",  &s_tileCostValue)   != AUI_ERRCODE_OK) return -1;
	if (newC3Static(windowBlock, "OwnN",  &s_tileOwner)       != AUI_ERRCODE_OK) return -1;
	if (newC3Static(windowBlock, "OwnV",  &s_tileOwnerValue)  != AUI_ERRCODE_OK) return -1;
	if (newC3Static(windowBlock, "InfN",  &s_tileSphere)       != AUI_ERRCODE_OK) return -1;
	if (newC3Static(windowBlock, "InfV",  &s_tileSphereValue) != AUI_ERRCODE_OK) return -1;
	if (newC3Static(windowBlock, "YldFN", &s_tileYieldsFood)      != AUI_ERRCODE_OK) return -1;
	if (newC3Static(windowBlock, "YldFV", &s_tileYieldsFoodValue) != AUI_ERRCODE_OK) return -1;
	if (newC3Static(windowBlock, "YldPN", &s_tileYieldsProd)      != AUI_ERRCODE_OK) return -1;
	if (newC3Static(windowBlock, "YldPV", &s_tileYieldsProdValue) != AUI_ERRCODE_OK) return -1;
	if (newC3Static(windowBlock, "YldCN", &s_tileYieldsGold)      != AUI_ERRCODE_OK) return -1;
	if (newC3Static(windowBlock, "YldCV", &s_tileYieldsGoldValue) != AUI_ERRCODE_OK) return -1;
	if (newC3Static(windowBlock, "UntN",  &s_tileUnits)           != AUI_ERRCODE_OK) return -1;
	if (newC3Static(windowBlock, "UntV",  &s_tileUnitsValue)      != AUI_ERRCODE_OK) return -1;

	sprintf(buttonBlock, "%s.%s", windowBlock, "TileImage");
	s_tileImage = new TileControl(&errcode, aui_UniqueId(), buttonBlock);
	Assert(AUI_NEWOK(s_tileImage, errcode));
	if (!AUI_NEWOK(s_tileImage, errcode)) {
		return -1;
	}

	errcode = aui_Ldl::SetupHeirarchyFromRoot(windowBlock);
	Assert(AUI_SUCCESS(errcode));
	if (!AUI_SUCCESS(errcode)) {
		return -1;
	}

	return 0;
}

template <typename T>
static void cleanup(T * & pointer)
{
	delete pointer;
	pointer = NULL;
}

void helptile_Cleanup()
{
	if (g_helpTileWindow && g_c3ui) {
		g_c3ui->RemoveWindow(g_helpTileWindow->Id());
	}

	cleanup(s_tileRout);
	cleanup(s_tileFood);
	cleanup(s_tileProd);
	cleanup(s_tileGood);
	cleanup(s_tileMove);
	cleanup(s_tileSale);
	cleanup(s_tileRoutValue);
	cleanup(s_tileFoodValue);
	cleanup(s_tileProdValue);
	cleanup(s_tileGoodValue);
	cleanup(s_tileMoveValue);
	cleanup(s_tileSaleValue);
	cleanup(s_tileGold);
	cleanup(s_tileGoldValue);
	cleanup(s_tileRoutList);
	cleanup(s_tileWork);
	cleanup(s_tileWorkValue);
	cleanup(s_stringTable);
	cleanup(s_tileImage);
	cleanup(s_tileITop);
	cleanup(s_tileIBottom);
	cleanup(s_tileITL);
	cleanup(s_tileITR);
	cleanup(s_tileIBL);
	cleanup(s_tileIBR);
	cleanup(s_tileImp);
	cleanup(s_tileImpValue);
	cleanup(s_tileCost);
	cleanup(s_tileCostValue);
	cleanup(s_tileOwner);
	cleanup(s_tileOwnerValue);
	cleanup(s_tileSphere);
	cleanup(s_tileSphereValue);
	cleanup(s_tileYieldsFood);
	cleanup(s_tileYieldsFoodValue);
	cleanup(s_tileYieldsProd);
	cleanup(s_tileYieldsProdValue);
	cleanup(s_tileYieldsGold);
	cleanup(s_tileYieldsGoldValue);
	cleanup(s_tileUnits);
	cleanup(s_tileUnitsValue);
	s_tileHighlights.clear();
	cleanup(g_helpTileWindow);
}

// --------------------------------------------------------------------------
// Sphere-of-influence highlight helpers
// --------------------------------------------------------------------------

static void TileInfoCivName(sint32 player, MBCHAR *buf, size_t bufSize)
{
	if (player >= 0 && player < k_MAX_PLAYERS &&
	    g_player[player] && g_player[player]->m_civilisation) {
		g_player[player]->m_civilisation->GetSingularCivName(buf);
	} else if (s_stringTable) {
		strncpy(buf, s_stringTable->GetString(STR_NONE), bufSize - 1);
		buf[bufSize - 1] = '\0';
	} else {
		buf[0] = '\0';
	}
}

static void TileInfoAddCircleTile(const MapPoint &p, Pixel16 color, bool skipExisting)
{
	if (skipExisting) {
		for (size_t i = 0; i < s_tileHighlights.size(); ++i) {
			if (s_tileHighlights[i].pos == p) return;
		}
	}

	TileInfoHighlight t;
	t.pos   = p;
	t.color = color;
	s_tileHighlights.push_back(t);
}

// Fill a circle measured in orthogonal map steps, exactly like Vision::FillCircle
// does for real vision: the game's distances are orthogonal (MapPoint::GetSquaredDistance
// even divides by two), so a circle drawn in raw map coordinates comes out far too wide.
static void TileInfoAddOrthoCircle(const MapPoint &center, sint32 squaredRadius,
								   Pixel16 color, bool skipExisting)
{
	// A tile improvement cannot plausibly claim more than this; anything bigger
	// is bad data and would only burn cycles in the loops below.
	if (squaredRadius <= 0 || squaredRadius > 4096) return;

	const sint32 maxDelta =
		static_cast<sint32>(sqrt(static_cast<double>(squaredRadius)) + 0.5);

	for (sint32 du = maxDelta; du >= 0; --du)
	{
		bool inCircle = false;

		for (sint32 dv = maxDelta; dv >= 0; --dv)
		{
			if (!inCircle && ((du * du) + (dv * dv)) > squaredRadius) continue;
			inCircle = true;

			OrthogonalPoint p1(center);
			p1.Move(MapPointData(+du + dv, -du + dv));
			if (p1.IsValid()) TileInfoAddCircleTile(p1.GetRC(), color, skipExisting);

			if (du != 0) {
				OrthogonalPoint p2(center);
				p2.Move(MapPointData(-du + dv, +du + dv));
				if (p2.IsValid()) TileInfoAddCircleTile(p2.GetRC(), color, skipExisting);
			}

			if (dv != 0) {
				OrthogonalPoint p3(center);
				p3.Move(MapPointData(+du - dv, -du - dv));
				if (p3.IsValid()) TileInfoAddCircleTile(p3.GetRC(), color, skipExisting);
			}

			if ((du != 0) && (dv != 0)) {
				OrthogonalPoint p4(center);
				p4.Move(MapPointData(-du - dv, +du - dv));
				if (p4.IsValid()) TileInfoAddCircleTile(p4.GetRC(), color, skipExisting);
			}
		}
	}
}

static void TileInfoComputeHighlights(const MapPoint &pos)
{
	s_tileHighlights.clear();

	if (!g_theWorld->IsInstallation(pos)) return;

	DynamicArray<Installation> instArray;
	if (!g_theInstallationTree || !g_theInstallationTree->GetAt(pos, instArray)) return;

	// Pass 1: territory claims (forts) in the owner's colour.
	for (sint32 i = 0; i < instArray.Num(); ++i) {
		const TerrainImprovementRecord *rec = instArray[i].GetDBRec();
		if (!rec) continue;

		sint32 sqRad = 0;
		if (!rec->GetSquaredBorderRadius(sqRad) || sqRad <= 0) continue;

		const sint32 owner = instArray[i].GetOwner();
		const Pixel16 color = (owner >= 0 && owner < k_MAX_PLAYERS)
			? g_colorSet->GetPlayerColor(owner)
			: g_colorSet->GetColor(COLOR_WHITE);

		TileInfoAddOrthoCircle(pos, sqRad, color, false);
	}

	// Pass 2: vision / radar coverage in the owner's colour, like the territory
	// claim above (never over a territory tile, it already carries that colour).
	for (sint32 i = 0; i < instArray.Num(); ++i) {
		const TerrainImprovementRecord *rec = instArray[i].GetDBRec();
		if (!rec) continue;

		const TerrainImprovementRecord::Effect *eff = terrainutil_GetTerrainEffect(rec, pos);
		sint32 vision = 0, radar = 0;
		const bool hasVision = eff && eff->GetVisionRange(vision);
		const bool hasRadar  = eff && eff->GetRadarRange(radar);
		if (!hasVision && !hasRadar) continue;

		sint32 r = 0;
		if (hasVision && vision > r) r = vision;
		if (hasRadar  && radar  > r) r = radar;
		if (r <= 0) continue;

		const sint32 owner = instArray[i].GetOwner();
		const Pixel16 color = (owner >= 0 && owner < k_MAX_PLAYERS)
			? g_colorSet->GetPlayerColor(owner)
			: g_colorSet->GetColor(COLOR_WHITE);

		// Vision::FillCircle uses radius + 0.5 and squares the truncated value.
		const double rr = static_cast<double>(r) + 0.5;
		TileInfoAddOrthoCircle(pos, static_cast<sint32>(rr * rr), color, true);
	}
}

void helptile_LogHighlights()
{
	for (size_t i = 0; i < s_tileHighlights.size(); ++i) {
		DPRINTF(k_DBG_GAMESTATE, ("HL (%d,%d)\n",
			s_tileHighlights[i].pos.x, s_tileHighlights[i].pos.y));
	}
}

sint32 helptile_GetHighlightCount()
{
	return static_cast<sint32>(s_tileHighlights.size());
}

void helptile_DrawTileHighlight(aui_Surface *surf)
{
	if (s_tileHighlights.empty()) return;

	for (size_t i = 0; i < s_tileHighlights.size(); ++i) {
		g_tiledMap->DrawHitMaskColor(surf, s_tileHighlights[i].pos, s_tileHighlights[i].color);
	}
}

// --------------------------------------------------------------------------
// Improvement / cost / owner / sphere text
// --------------------------------------------------------------------------

static void TileInfoAppendImprovement(std::string &text, const TerrainImprovementRecord *rec,
									  sint32 owner, bool underConstruction, sint32 percentComplete)
{
	if (!rec) return;

	if (!text.empty()) text += ", ";
	text += g_theStringDB->GetNameStr(rec->GetName());

	if (underConstruction) {
		char buf[32];
		snprintf(buf, sizeof(buf),
			TileInfoString("str_ldl_TileInfo_ImprovementPercentFormat"), percentComplete);
		text += buf;
	} else if (owner >= 0) {
		MBCHAR civName[k_MAX_NAME_LEN];
		TileInfoCivName(owner, civName, sizeof(civName));
		char buf[128];
		snprintf(buf, sizeof(buf),
			TileInfoString("str_ldl_TileInfo_ImprovementOwnerFormat"), civName);
		text += buf;
	}
}

// terrainType >= 0 resolves the effect for that terrain (last-seen tiles must not
// consult the live world); -1 resolves it for the given position.
static void TileInfoAppendCost(std::string &text, sint32 impType, const MapPoint &pos,
							   sint32 terrainType)
{
	const TerrainImprovementRecord *rec = g_theTerrainImprovementDB->Get(impType);
	if (!rec) return;

	const TerrainImprovementRecord::Effect *eff = (terrainType >= 0)
		? terrainutil_GetTerrainEffect(rec, terrainType)
		: terrainutil_GetTerrainEffect(rec, pos);
	if (!eff) return;

	char buf[64];

	if (!text.empty()) text += ", ";
	text += g_theStringDB->GetNameStr(rec->GetName());
	text += ": ";
	snprintf(buf, sizeof(buf), TileInfoString("str_ldl_TileInfo_CostProdFormat"),
		(terrainType >= 0)
			? eff->GetProductionCost()
			: terrainutil_GetProductionCost(impType, pos, 0));
	text += buf;

	sint32 gold = 0;
	if (eff->GetGoldCost(gold) && gold > 0) {
		text += ", ";
		snprintf(buf, sizeof(buf), TileInfoString("str_ldl_TileInfo_CostGoldFormat"), gold);
		text += buf;
	}
}

static void TileInfoAppendSphere(std::string &text, const MapPoint &pos,
								 const TerrainImprovementRecord *rec, sint32 terrainType)
{
	if (!rec) return;

	std::string seg;
	char buf[64];

	// The outline is drawn from the squared radius; derive the integer radius from
	// the same field when the record has no explicit IntBorderRadius.
	sint32 intRad = 0;
	sint32 sqRad  = 0;
	if (rec->GetIntBorderRadius(intRad) && intRad > 0) {
		snprintf(buf, sizeof(buf), TileInfoString("str_ldl_TileInfo_TerritoryFormat"), intRad);
		seg += buf;
	} else if (rec->GetSquaredBorderRadius(sqRad) && sqRad > 0) {
		intRad = static_cast<sint32>(sqrt(static_cast<double>(sqRad)) + 0.5);
		if (intRad > 0) {
			snprintf(buf, sizeof(buf), TileInfoString("str_ldl_TileInfo_TerritoryFormat"), intRad);
			seg += buf;
		}
	}

	const TerrainImprovementRecord::Effect *eff = (terrainType >= 0)
		? terrainutil_GetTerrainEffect(rec, terrainType)
		: terrainutil_GetTerrainEffect(rec, pos);
	sint32 vision = 0, radar = 0;
	if (eff && eff->GetVisionRange(vision) && vision > 0) {
		if (!seg.empty()) seg += ", ";
		snprintf(buf, sizeof(buf), TileInfoString("str_ldl_TileInfo_VisionFormat"), vision);
		seg += buf;
	}
	if (eff && eff->GetRadarRange(radar) && radar > 0) {
		if (!seg.empty()) seg += ", ";
		snprintf(buf, sizeof(buf), TileInfoString("str_ldl_TileInfo_RadarFormat"), radar);
		seg += buf;
	}

	if (seg.empty()) return;

	if (!text.empty()) text += "; ";
	text += g_theStringDB->GetNameStr(rec->GetName());
	text += ": ";
	text += seg;
}

// What the tile yields, split the same way the game sums it up: terrain base
// (env + river/city), the good on the tile, then each improvement's bonus.
// One line per yield type so the breakdown stays readable.
struct TileInfoYields
{
	std::string food;
	std::string prod;
	std::string gold;
};

static void TileInfoBuildYieldText(TileInfoYields &y, const Cell *tile, const MapPoint &pos)
{
	y.food.clear();
	y.prod.clear();
	y.gold.clear();

	const bool hasGood = g_theWorld->IsGood(pos);

	sint32 goodFood = 0, goodProd = 0, goodGold = 0;
	StringId goodName = 0;
	if (hasGood)
	{
		sint32 resType = 0;
		if (g_theWorld->GetGood(pos, resType))
		{
			const ResourceRecord *res = g_theResourceDB->Get(resType);
			if (res)
			{
				goodFood = res->GetFood();
				goodProd = res->GetProduction();
				goodGold = res->GetGold();
				goodName = res->GetName();
			}
		}
	}

	char buf[128];

	// GetFoodFromTerrain() already includes the good's bonus; subtract it back out.
	snprintf(buf, sizeof(buf), TileInfoString("str_ldl_TileInfo_TerrainYieldFormat"),
		tile->GetFoodFromTerrain()    - goodFood);
	y.food = buf;
	snprintf(buf, sizeof(buf), TileInfoString("str_ldl_TileInfo_TerrainYieldFormat"),
		tile->GetShieldsFromTerrain() - goodProd);
	y.prod = buf;
	snprintf(buf, sizeof(buf), TileInfoString("str_ldl_TileInfo_TerrainYieldFormat"),
		tile->GetGoldFromTerrain()    - goodGold);
	y.gold = buf;

	if (hasGood)
	{
		const char *const goodText = g_theStringDB->GetNameStr(goodName);
		if (goodFood) { snprintf(buf, sizeof(buf), TileInfoString("str_ldl_TileInfo_BonusYieldFormat"), goodText, goodFood); y.food += buf; }
		if (goodProd) { snprintf(buf, sizeof(buf), TileInfoString("str_ldl_TileInfo_BonusYieldFormat"), goodText, goodProd); y.prod += buf; }
		if (goodGold) { snprintf(buf, sizeof(buf), TileInfoString("str_ldl_TileInfo_BonusYieldFormat"), goodText, goodGold); y.gold += buf; }
	}

	for (sint32 i = 0; i < tile->GetNumBuiltImprovementTypes(); ++i)
	{
		const TerrainImprovementRecord *rec =
			g_theTerrainImprovementDB->Get(tile->GetBuiltImprovementType(i));
		if (!rec) continue;

		const TerrainImprovementRecord::Effect *eff =
			terrainutil_GetTerrainEffect(rec, tile->GetTerrainType());
		if (!eff) continue;

		const sint32 bFood = eff->HasBonusFood()       ? eff->GetBonusFood()       : 0;
		const sint32 bProd = eff->HasBonusProduction() ? eff->GetBonusProduction() : 0;
		const sint32 bGold = eff->HasBonusGold()       ? eff->GetBonusGold()       : 0;
		if (bFood == 0 && bProd == 0 && bGold == 0) continue;

		const char *const impText = g_theStringDB->GetNameStr(rec->GetName());
		if (bFood) { snprintf(buf, sizeof(buf), TileInfoString("str_ldl_TileInfo_BonusYieldFormat"), impText, bFood); y.food += buf; }
		if (bProd) { snprintf(buf, sizeof(buf), TileInfoString("str_ldl_TileInfo_BonusYieldFormat"), impText, bProd); y.prod += buf; }
		if (bGold) { snprintf(buf, sizeof(buf), TileInfoString("str_ldl_TileInfo_BonusYieldFormat"), impText, bGold); y.gold += buf; }
	}

	snprintf(buf, sizeof(buf), TileInfoString("str_ldl_TileInfo_TotalYieldFormat"), tile->GetFoodProduced());
	y.food += buf;
	snprintf(buf, sizeof(buf), TileInfoString("str_ldl_TileInfo_TotalYieldFormat"), tile->GetShieldsProduced());
	y.prod += buf;
	snprintf(buf, sizeof(buf), TileInfoString("str_ldl_TileInfo_TotalYieldFormat"), tile->GetGoldProduced());
	y.gold += buf;
}

static void TileInfoSetValues(const MapPoint &pos, const Cell *tile, bool tileVisible,
							  const UnseenCell *unseen)
{
	if (!tile || !g_theWorld)
		return;

	std::string impText, costText, ownText, sphereText, unitText;
	TileInfoYields yields;

	if (tileVisible) {
		// Finished built improvements (road, farm, mine, ...). Installations are
		// also stored as built improvements; they are listed with their owner
		// below, so skip them here to avoid a duplicate entry.
		for (sint32 i = 0; i < tile->GetNumBuiltImprovementTypes(); ++i) {
			const sint32 impType = tile->GetBuiltImprovementType(i);
			if (terrainutil_IsInstallation(impType)) continue;
			const TerrainImprovementRecord *rec = g_theTerrainImprovementDB->Get(impType);
			if (!rec) continue;
			TileInfoAppendImprovement(impText, rec, -1, false, 0);
			TileInfoAppendCost(costText, impType, pos, -1);
		}

		// Installations (forts, listening posts, airfields):
		DynamicArray<Installation> instArray;
		if (g_theInstallationTree && g_theInstallationTree->GetAt(pos, instArray)) {
			for (sint32 i = 0; i < instArray.Num(); ++i) {
				const TerrainImprovementRecord *rec = instArray[i].GetDBRec();
				if (!rec) continue;
				TileInfoAppendImprovement(impText, rec, instArray[i].GetOwner(), false, 0);
				TileInfoAppendCost(costText, instArray[i].GetType(), pos, -1);
				TileInfoAppendSphere(sphereText, pos, rec, -1);
			}
		}

		// Improvements still under construction:
		for (sint32 i = 0; i < tile->GetNumUnfinishedImprovements(); ++i) {
			const TerrainImprovement imp = tile->GetUnfinishedImprovement(i);
			const TerrainImprovementRecord *rec =
				g_theTerrainImprovementDB->Get(imp.GetType());
			if (!rec) continue;
			TileInfoAppendImprovement(impText, rec, imp.GetOwner(), true, imp.PercentComplete());
		}

		// Tile owner (territory) and the city claiming this tile:
		const sint32 tileOwner = tile->GetOwner();
		MBCHAR civName[k_MAX_NAME_LEN];
		TileInfoCivName(tileOwner, civName, sizeof(civName));
		ownText = civName;

		const Unit claimCity = tile->GetCityOwner();
		if (claimCity.IsValid()) {
			char ownBuf[256];
			snprintf(ownBuf, sizeof(ownBuf), TileInfoString("str_ldl_TileInfo_CityFormat"),
				civName, claimCity.GetName());
			ownText = ownBuf;
		}

		TileInfoBuildYieldText(yields, tile, pos);

		// Units standing on the tile, only those this player can see. Hidden
		// nationality units are shown as Vandals, like the info bar does.
		// Cities have no unit row: the garrison is the city's business.
		if (!tile->HasCity() && g_selected_item)
		{
			struct UnitEntry { std::string key; sint32 count; };
			std::vector<UnitEntry> entries;

			const PLAYER_INDEX vPlayer = g_selected_item->GetVisiblePlayer();

			const bool havePlayer = (static_cast<sint32>(vPlayer) >= 0) &&
				(static_cast<sint32>(vPlayer) < k_MAX_PLAYERS) &&
				(static_cast<sint32>(vPlayer) < 32);
			const uint32 playerMask = havePlayer
				? (static_cast<uint32>(1) << static_cast<uint32>(vPlayer))
				: 0;

			for (sint32 i = 0; havePlayer && i < tile->GetNumUnits(); ++i) {
				const Unit u = tile->GetUnit(i);
				if (!u.IsValid()) continue;
				if (!(u.GetVisibility() & playerMask)) continue;

				sint32 owner = u.GetOwner();
				if (u.IsHiddenNationality() && owner != static_cast<sint32>(vPlayer))
					owner = PLAYER_INDEX_VANDALS;

				MBCHAR civName[k_MAX_NAME_LEN];
				TileInfoCivName(owner, civName, sizeof(civName));

				char keyBuf[256];
				snprintf(keyBuf, sizeof(keyBuf),
					TileInfoString("str_ldl_TileInfo_UnitOwnerFormat"), u.GetName(), civName);
				std::string key = keyBuf;

				bool merged = false;
				for (size_t k = 0; k < entries.size(); ++k) {
					if (entries[k].key == key) { entries[k].count++; merged = true; break; }
				}
				if (!merged) {
					UnitEntry e;
					e.key   = key;
					e.count = 1;
					entries.push_back(e);
				}
			}

			for (size_t k = 0; k < entries.size(); ++k) {
				if (!unitText.empty()) unitText += ", ";
				if (entries[k].count > 1) {
					char cntBuf[128];
					snprintf(cntBuf, sizeof(cntBuf),
						TileInfoString("str_ldl_TileInfo_UnitCountFormat"),
						entries[k].count, entries[k].key.c_str());
					unitText += cntBuf;
				} else {
					unitText += entries[k].key;
				}
			}
		}

		TileInfoComputeHighlights(pos);
	} else if (unseen) {
		// Not visible right now: show what was seen last time.
		PointerList<UnseenImprovementInfo> *imps = unseen->GetImprovements();
		if (imps) {
			PointerList<UnseenImprovementInfo>::Walker walker(imps);
			while (walker.IsValid()) {
				// Installations are listed separately below; skip them here.
				if (!terrainutil_IsInstallation(walker.GetObj()->m_type)) {
					const TerrainImprovementRecord *rec =
						g_theTerrainImprovementDB->Get(walker.GetObj()->m_type);
					if (rec) {
						TileInfoAppendImprovement(impText, rec, -1,
							walker.GetObj()->m_percentComplete < 100, walker.GetObj()->m_percentComplete);
						TileInfoAppendCost(costText, walker.GetObj()->m_type, pos,
							unseen->GetTerrainType());
					}
				}
				walker.Next();
			}
		}

		PointerList<UnseenInstallationInfo> *insts = unseen->GetInstallations();
		if (insts) {
			PointerList<UnseenInstallationInfo>::Walker walker(insts);
			while (walker.IsValid()) {
				const TerrainImprovementRecord *rec =
					g_theTerrainImprovementDB->Get(walker.GetObj()->m_type);
				if (rec) {
					TileInfoAppendImprovement(impText, rec, -1, false, 0);
					TileInfoAppendCost(costText, walker.GetObj()->m_type, pos,
						unseen->GetTerrainType());
					TileInfoAppendSphere(sphereText, pos, rec, unseen->GetTerrainType());
				}
				walker.Next();
			}
		}

		MBCHAR civName[k_MAX_NAME_LEN];
		TileInfoCivName(unseen->GetCellOwner(), civName, sizeof(civName));
		ownText = civName;
		if (unseen->GetCityName()) {
			char ownBuf[256];
			snprintf(ownBuf, sizeof(ownBuf), TileInfoString("str_ldl_TileInfo_CityFormat"),
				civName, unseen->GetCityName());
			ownText = ownBuf;
		}

		char buf[64];
		snprintf(buf, sizeof(buf), TileInfoString("str_ldl_TileInfo_LastSeenFormat"),
			unseen->GetFoodProduced());
		yields.food = buf;
		snprintf(buf, sizeof(buf), TileInfoString("str_ldl_TileInfo_LastSeenFormat"),
			unseen->GetShieldsProduced());
		yields.prod = buf;
		snprintf(buf, sizeof(buf), TileInfoString("str_ldl_TileInfo_LastSeenFormat"),
			unseen->GetGoldProduced());
		yields.gold = buf;

		// Never outline a tile that is not currently visible: the installation
		// may have been destroyed since it was last seen.
		s_tileHighlights.clear();
	} else {
		s_tileHighlights.clear();
	}

	if (impText.empty())     impText    = "-";
	if (costText.empty())    costText   = "-";
	if (sphereText.empty())  sphereText = "-";
	if (yields.food.empty()) yields.food = "-";
	if (yields.prod.empty()) yields.prod = "-";
	if (yields.gold.empty()) yields.gold = "-";
	if (unitText.empty())    unitText = "-";

	TileInfoSetText(s_tileImpValue, impText.c_str());
	TileInfoSetText(s_tileCostValue, costText.c_str());
	TileInfoSetText(s_tileOwnerValue, ownText.c_str());
	TileInfoSetText(s_tileSphereValue, sphereText.c_str());
	TileInfoSetText(s_tileYieldsFoodValue, yields.food.c_str());
	TileInfoSetText(s_tileYieldsProdValue, yields.prod.c_str());
	TileInfoSetText(s_tileYieldsGoldValue, yields.gold.c_str());
	TileInfoSetText(s_tileUnitsValue, unitText.c_str());
}

void helptile_displayData(const MapPoint & pos)
{
	if (!g_helpTileWindow)
	{
		Assert(false);
		return;
	}

	const Cell * tile = g_theWorld->GetCell(pos);
	UnseenCellCarton ucell;

	bool tileVisible = g_tiledMap->GetLocalVision()->IsVisible(pos)
			|| g_fog_toggle
			|| g_god
			|| (g_player[g_selected_item->GetVisiblePlayer()]
				&& g_player[g_selected_item->GetVisiblePlayer()]->m_hasGlobalRadar);
	if (!tileVisible && !g_tiledMap->GetLocalVision()->GetLastSeen(pos, ucell))
	{
		if (helptile_isShown())
			helptile_closeWindow();
		return;
	}

	char name[256];
	sint32 const rawTerrainType = tileVisible ? tile->GetTerrainType()
			: ucell.m_unseenCell->GetTerrainType();
	sint32 const shownTerrainType = TileInfo::DisplayTerrainType(rawTerrainType);
	const MBCHAR *terrainName = g_theStringDB->GetNameStr(g_theTerrainDB->Get(shownTerrainType)->GetName());
	snprintf(name, sizeof(name), TileInfoString("str_ldl_TileInfo_TitleFormat"),
		terrainName ? terrainName : "", pos.x, pos.y);
	sint32 const viewer    = TileInfo::GoodViewer();   // a good it can't see yet adds nothing
	sint32 foodProduced    = tileVisible ? tile->GetFoodProduced(viewer)    : ucell.m_unseenCell->GetFoodProduced(viewer);
	sint32 shieldsProduced = tileVisible ? tile->GetShieldsProduced(viewer) : ucell.m_unseenCell->GetShieldsProduced(viewer);
	sint32 goldProduced    = tileVisible ? tile->GetGoldProduced(viewer)    : ucell.m_unseenCell->GetGoldProduced(viewer);
	double moveCost        = tileVisible ? tile->GetMoveCost()        : (double)(ucell.m_unseenCell->GetMoveCost());

	g_helpTileWindow->TitleText()->SetText(name);

	// Which of the player's cities works the tile, and how much of its food,
	// production and gold that city collects (issue #247).
	PLAYER_INDEX const visiblePlayer = g_selected_item->GetVisiblePlayer();
	Unit const         workCity = tile->GetCityOwner();
	if (workCity.IsValid() && workCity.GetOwner() == visiblePlayer && workCity.CD())
	{
		double const share   = workCity.CD()->GetTileUtilisation(pos);
		sint32       percent = static_cast<sint32>(share * 100.0 + 0.5);
		if (share > 0.0 && share < 1.0)
		{
			// Neither shown as fully nor as not worked when it is partly.
			percent = std::min<sint32>(99, std::max<sint32>(1, percent));
		}

		char workText[256];
		snprintf(workText, sizeof(workText), "%s (%d%%)", workCity.CD()->GetName(), percent);
		s_tileWorkValue->SetText(workText);
		s_tileWork->Show();
		s_tileWorkValue->Show();
	}
	else
	{
		s_tileWorkValue->SetText("");
		s_tileWork->Hide();
		s_tileWorkValue->Hide();
	}

	// Unfortunately this kind of information is not stored in the UnseenCell object.
	// One list row per trade route the player has seen: the good, where it
	// comes from and goes to, and whose route it is if it isn't the player's.
	sint32 numSeenTradeRoutes = 0;
	s_tileRoutList->Clear();
	for (sint32 i = 0; i < tile->GetNumTradeRoutes(); i++)
	{
		TradeRoute route = tile->GetTradeRoute(i);
		if (!route.IsValid() || !route.SeenBy(visiblePlayer))
			continue;

		numSeenTradeRoutes++;

		Unit const source      = route.GetSource();
		Unit const destination = route.GetDestination();

		std::string row = g_theStringDB->GetNameStr(route.GetResourceName());
		row.append(": ");
		row.append((source.IsValid() && source.GetCityData())
		           ? source.GetCityData()->GetName() : "?");
		row.append(" -> ");
		row.append((destination.IsValid() && destination.GetCityData())
		           ? destination.GetCityData()->GetName() : "?");

		PLAYER_INDEX const owner = route.GetOwner();
		if (owner != visiblePlayer && owner >= 0 && owner < k_MAX_PLAYERS
		    && g_player[owner] && g_player[owner]->m_civilisation)
		{
			MBCHAR civName[k_MAX_NAME_LEN];
			g_player[owner]->m_civilisation->GetSingularCivName(civName);
			row.append(" (");
			row.append(civName);
			row.append(")");
		}

		// SingleListItem keeps at most 255 characters.
		if (row.size() > 255)
			row.resize(255);

		AUI_ERRCODE errcode = AUI_ERRCODE_OK;
		MBCHAR itemBlock[k_AUI_LDL_MAXBLOCK + 1];
		sprintf(itemBlock, "%s.%s", HELPTILE_WINDOWldl, "RoutListItem");
		SingleListItem * item = new SingleListItem(&errcode, row.c_str(), i, itemBlock);
		if (AUI_NEWOK(item, errcode))
		{
			s_tileRoutList->AddItem(item);
		}
		else
		{
			delete item;
		}
	}

	char text[256];
	sprintf(text, "%d", numSeenTradeRoutes);
	s_tileRoutValue->SetText(text);

	sprintf(text , "%d\n", foodProduced);
	s_tileFoodValue->SetText(text);

	sprintf(text , "%d\n", shieldsProduced);
	s_tileProdValue->SetText(text);

	sprintf(text, "%d", goldProduced);
	s_tileGoldValue->SetText(text);

	sint32 good;
	bool const hasGood = tileVisible
		? (g_theWorld->GetGood(pos, good) && !TileInfo::IsHiddenGood(pos))
		: ucell.m_unseenCell->GetGood(good);
	if (hasGood)
	{
		StringId goodStrID = g_theResourceDB->Get(good)->GetName();
		sprintf(text , "%s\n", g_theStringDB->GetNameStr(goodStrID));
		s_tileGoodValue->SetText(text);
	}
	else
	{
		sprintf(text , "%s\n", s_stringTable->GetString(STR_NONE));
		s_tileGoodValue->SetText(text);
	}

	s_tileSaleValue->SetText("\0");
	s_tileSale->SetText("\0");

	sprintf(text , "%.1f\n", moveCost / 100.0);
	s_tileMoveValue->SetText(text);

	TileInfoSetValues(pos, tile, tileVisible, tileVisible ? NULL : ucell.m_unseenCell);

	if (s_tileImage) {
		s_tileImage->SetMouseTile(pos);
	}

	// The window is opened by a right-click, so ignore that click and its
	// release: otherwise the window would close again right away.
	g_helpTileWindow->SuppressRightClickCloseFor(400);

	if (g_c3ui->GetWindow(g_helpTileWindow->Id())) {
		g_helpTileWindow->ShouldDraw();
	}
	else {
		g_c3ui->AddWindow(g_helpTileWindow);
	}

	s_helptileIsShown = true;
}

void helptile_setPosition(const MapPoint & pos)
{
	sint32 x,y;
	maputils_MapXY2PixelXY(pos.x, pos.y, &x, &y);
	g_helpTileWindow->Move(x / g_tileScale, y / g_tileScale);   // ctp2-redux: map to game pixels
}

bool helptile_isShown()
{
	return s_helptileIsShown;
}

void helptile_closeWindow()
{
	Assert(s_helptileIsShown);
	if (!s_helptileIsShown) {
		return;
	}

	AUI_ERRCODE errCode = g_c3ui->RemoveWindow(g_helpTileWindow->Id());
	Assert(errCode == AUI_ERRCODE_OK);
	s_helptileIsShown = false;
	s_tileHighlights.clear();
}
