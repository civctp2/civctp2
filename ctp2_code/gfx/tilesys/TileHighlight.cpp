//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Tile map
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
// - Draw paths in unexplored territory red for land and water based armies,
//   to not give away land and/or water locations.
// - Added comments and cleaned up the code somewhat.
// - Standardised min/max usage.
// - Added some bombard code (PFT)
// - Repaired crash when no order is active.
// - Corrected turn box computation for ship paths through cities.
// - Added debug pathing for the city astar. (17-Jan-2008 Martin Gühmann)
// - Added check if only movebonus units are in an army, and it returns the
//	 highest movebonus value of the army for entry cost (17-Mar-2009 Maq).
//
//----------------------------------------------------------------------------

#include "c3.h"

#include "aui.h"
#include "dynarr.h"
#include "SelItem.h"        // g_selected_item
#include "MapPoint.h"
#include "Path.h"
#include "World.h"          // g_theWorld
#include "ID.h"
#include "Army.h"
#include "Order.h"
#include "cellunitlist.h"
#include "player.h"         // g_player
#include "controlpanelwindow.h"
#include "OrderRecord.h"
#include "aui_surface.h"
#include "aui_bitmapfont.h"
#include "maputils.h"
#include "primitives.h"
#include "tiledmap.h"
#include "colorset.h"       // g_colorSet
#include "director.h"
#include "textutils.h"
#include "ArmyData.h"
#include "TerrainRecord.h"
#include "UnitData.h"
#include "ConstRecord.h"     // g_theConstDB

#define k_TURN_BOX_SIZE_MINIMUM     4
#define k_TURN_BOX_SIZE             8
#define k_TURN_XOFFSET              2
#define k_TURN_YOFFSET              4
#define k_TURN_POINTSIZE            8

#define k_TURN_COLOR                COLOR_BLACK
#define k_TURN_COLOR_GO             COLOR_GREEN
#define k_TURN_COLOR_WAIT           COLOR_YELLOW
#define k_TURN_COLOR_STOP           COLOR_RED
#define k_TURN_COLOR_UNFINISHED     COLOR_GRAY
#define k_TURN_COLOR_SPECIAL        COLOR_GREEN
#define k_TURN_COLOR_PROJECTILE     COLOR_WHITE

#define k_DASH_LENGTH               4
#define k_DOT_LENGTH                2  //PFT 07 Mar 05

namespace // unnamed = static
{

//----------------------------------------------------------------------------
//
// Name       : GetEntryCost
//
// Description: Determines entry cost of a tile for an army.
//
// Parameters : a_Army          : army to enter with
//              a_Place         : tile to enter
//
// Globals    : g_theWorld      : world map information
//
// Returns    : double          : entry cost
//
// Remark(s)  : Will return the entry cost, even when the player officially
//              may not know it.
//
//----------------------------------------------------------------------------
double GetEntryCost
(
	Army const &		a_Army,
	MapPoint const &	a_Place
)
{
	double	cost	= a_Army.GetMovementTypeAir()
					  ? g_theConstDB->Get(0)->GetMoveAirCost()
					  : g_theWorld->GetMoveCost(a_Place);

	if ((a_Army.IsAtLeastOneMoveShallowWater() ||
	     a_Army.IsAtLeastOneMoveWater()
	    ) &&
	    (!a_Army.IsAtLeastOneMoveLand())
	   )
	{
		// Army without land units: do not use roads/tunnels etc.
		TerrainRecord::Modifiers const * bareTerrainProperties  =
		    (g_theWorld->HasCity(a_Place) && g_theWorld->GetTerrain(a_Place)->HasEnvCity())
		    ? g_theWorld->GetTerrain(a_Place)->GetEnvCityPtr()
		    : g_theWorld->GetTerrain(a_Place)->GetEnvBase();

		sint32	icost = 0;
		if (bareTerrainProperties->GetMovement(icost))
		{
			cost = icost;
		}
	}

	sint32 highestbonus;
	if (a_Army.GetMoveBonusUnits(highestbonus))
	{
		cost = highestbonus;
	}

	return cost;
}

//----------------------------------------------------------------------------
//
// Name       : IsKnownEntryCost
//
// Description: Determines whether a player may know the entry cost.
//
// Parameters : a_Army          : army to enter with
//              a_Place         : tile to enter
//
// Globals    : g_player        : player information
//
// Returns    : double          : entry cost
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
bool IsKnownEntryCost
(
	Army const &		a_Army,
	MapPoint const &	a_Place
)
{
	return g_player[a_Army.GetOwner()]->IsExplored(a_Place) ||
		   a_Army.GetMovementTypeAir();
}

// The city segment represents an action from the approach tile, not entry
// into the city. Keep its colour consistent with both the route and the
// movement still available to a unit capable of the selected action.
COLOR GetSpecialMoveColor(const Army &army, const OrderRecord *order,
                          const MapPoint &target, double approachCost,
                          bool approachReady, bool approachReachable)
{
	if (!order || !order->GetTargetPretestEnemyCity())
		return k_TURN_COLOR_SPECIAL;

	const ORDER_TEST test = army->TestOrderHere(order, target);
	if (!approachReachable || (test != ORDER_TEST_OK && test != ORDER_TEST_NO_MOVEMENT))
		return k_TURN_COLOR_STOP;
	if (!approachReady || test == ORDER_TEST_NO_MOVEMENT)
		return k_TURN_COLOR_WAIT;
	if (approachCost == 0.0)
		return k_TURN_COLOR_SPECIAL; // Preserve the first-action exception.

	for (sint32 i = 0; i < army.Num(); ++i)
	{
		const double movement = army[i].GetMovementPoints();
		if (army[i].UnitValidForOrder(order) && army[i].CanPerformSpecialAction() &&
		    movement - approachCost >= g_theConstDB->Get(0)->GetSpecialActionMoveCost())
			return k_TURN_COLOR_SPECIAL;
	}
	return k_TURN_COLOR_WAIT;
}

} // namespace


#define FEQUAL(x,y) ((((y) - 0.00001) < x) && (x < ((y)+0.00001)))

//----------------------------------------------------------------------------
//
// Name       : TiledMap::CanDrawSpecialMove
//
// Description: Test if a selected army is either about to attack a city or
//              can unload cargo at MapPoint &dest_pos
//
// Parameters : SELECT_TYPE sType   : selection mode (what's being selected)
//              Army &sel_army      : the selected army
//              MapPoint &old_pos   : ?
//              MapPoint &dest_pos  :
//
// Globals    : g_theWorld      : world map information
//            : g_controlPanel  :
//            : g_selected_item :
//
// Returns    : bool            :
//
// Remark(s)  :
//
//----------------------------------------------------------------------------
bool TiledMap::CanDrawSpecialMove(SELECT_TYPE sType, Army &sel_army, const MapPoint &dest_pos)
{
	switch (sType)
	{
	case SELECT_TYPE_LOCAL_ARMY:
		if (g_theWorld->HasCity(dest_pos))
		{
			if(g_controlPanel->GetTargetingMode() == CP_TARGETING_MODE_ORDER_PENDING)
			{
				const OrderRecord *rec = g_controlPanel->GetCurrentOrder();
				if(rec->GetTargetPretestEnemyCity())
				{
					if(g_theWorld->GetCell(dest_pos)->GetCity().GetOwner() != g_selected_item->GetVisiblePlayer()) {
						return true;
					}
				}
			}
			return false;
		}
		else
		{
			// Ordinary movement can unload cargo on shore. Other explicit
			// actions must keep their own approach instead of showing an unload.
			if (g_controlPanel->GetTargetingMode() == CP_TARGETING_MODE_ORDER_PENDING)
			{
				const OrderRecord *rec = g_controlPanel->GetCurrentOrder();
				if (rec && !rec->GetTargetPretestMovePosition() &&
				    !rec->GetUnitPretest_CanTransport())
					return false;
			}
			return sel_army.CanAtLeastOneCargoUnloadAt(dest_pos, true);
		}
	case SELECT_TYPE_LOCAL_ARMY_UNLOADING:
		return sel_army.CanAtLeastOneCargoUnloadAt(dest_pos, true);
	default:
		return false;
	}
}

//----------------------------------------------------------------------------
//
// Name       : TiledMap::DrawLegalMove
//
// Description: Draws a projected move path at the screen.
//
// Parameters : pSurface        : screen to draw at
//
// Globals    : g_selected_item : item (army) to move
//
// Returns    : -
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
void TiledMap::DrawLegalMove
(
	aui_Surface *	pSurface
)
{
	if (!ReadyToDraw())
		return;

	// check that an army is selected
	PLAYER_INDEX	pIndex;
	ID				id;
	SELECT_TYPE		sType;
	g_selected_item->GetTopCurItem(pIndex, id, sType);

	const OrderRecord *order = g_controlPanel ? g_controlPanel->GetCurrentOrder() : NULL;
	const bool unload = g_controlPanel && g_controlPanel->IsUnloadTargeting();
	if (sType == SELECT_TYPE_LOCAL_ARMY && order &&
	    g_controlPanel->GetTargetingMode() == CP_TARGETING_MODE_ORDER_PENDING &&
	    (unload || strcmp(order->GetEventName(), "ExpelOrder") == 0))
	{
		Army army(id);
		MapPoint target;
		if (army.IsValid() && GetMouseTilePos(target) && (unload || army->RetPos().IsNextTo(target)))
		{
			MapPoint start = army->RetPos();
			if (start != target && TileIsVisible(start.x, start.y) && TileIsVisible(target.x, target.y))
			{
				sint32 x1, y1, x2, y2;
				maputils_MapXY2PixelXY(start.x, start.y, &x1, &y1);
				maputils_MapXY2PixelXY(target.x, target.y, &x2, &y2);
				const sint32 xoffset = static_cast<sint32>(k_TILE_PIXEL_WIDTH * m_scale / 2);
				const sint32 yoffset = static_cast<sint32>(k_TILE_PIXEL_HEIGHT * m_scale);
				const ORDER_TEST test = unload
				                      ? (g_controlPanel->CanUnloadAt(army, target) ? ORDER_TEST_OK : ORDER_TEST_INVALID_TARGET)
				                      : army->TestOrderHere(order, target);
				const COLOR color = test == ORDER_TEST_OK ? k_TURN_COLOR_GO
				                  : test == ORDER_TEST_NO_MOVEMENT ? k_TURN_COLOR_WAIT
				                  : k_TURN_COLOR_STOP;
				primitives_ClippedLine16(*pSurface, x1 + xoffset, y1 + yoffset,
				                        x2 + xoffset, y2 + yoffset,
				                        g_colorSet->GetColor(color), LF_ANTI_ALIASED);
				// Unload previews can span more than the two endpoint tiles.
				// Restore the whole line, including its antialiased edge.
				RECT lineRect;
				lineRect.left = std::min(x1, x2) + xoffset - 1;
				lineRect.top = std::min(y1, y2) + yoffset - 1;
				lineRect.right = std::max(x1, x2) + xoffset + 2;
				lineRect.bottom = std::max(y1, y2) + yoffset + 2;
				AddDirtyRectToMix(lineRect);
			}
			return;
		}
		if (unload)
			return;
	}

	if (!g_selected_item->GetIsPathing())
		return;

	// Probably there is a more elegant way to do it for the city pathing
	// but since it is a debug tool I leave it like this.
	if(sType == SELECT_TYPE_LOCAL_CITY)
	{
		Unit c;
		g_selected_item->GetSelectedCity(c);
		MapPoint		prevPos;
		c.GetPos(prevPos);

		Path			goodPath(g_selected_item->GetGoodPath());
		MapPoint		currPos;
		goodPath.Start(currPos);
		sint32			line_segment_count	= 0;
		COLOR			lineColor			= k_TURN_COLOR_GO;
		sint32 const	xoffset				= (sint32) ((k_TILE_PIXEL_WIDTH * m_scale) / 2);
		sint32 const	yoffset				= (sint32) (k_TILE_PIXEL_HEIGHT * m_scale);

		while (!goodPath.IsEnd())
		{
			prevPos = currPos;
			goodPath.Next(currPos);

			line_segment_count++;

			if ((prevPos != currPos) &&
				TileIsVisible(prevPos.x, prevPos.y) &&
				TileIsVisible(currPos.x, currPos.y)
			   )
			{
				sint32 x1, y1, x2, y2;

				maputils_MapXY2PixelXY(prevPos.x, prevPos.y, &x1, &y1);
				maputils_MapXY2PixelXY(currPos.x, currPos.y, &x2, &y2);

				x1 += xoffset;
				y1 += yoffset;
				x2 += xoffset;
				y2 += yoffset;

				primitives_ClippedLine16(*pSurface, x1, y1, x2, y2, g_colorSet->GetColor(lineColor), LF_ANTI_ALIASED);

				AddDirtyTileToMix(prevPos);
				AddDirtyTileToMix(currPos);
			}

		} // while goodPath
		return;
	}

	if ((sType != SELECT_TYPE_LOCAL_ARMY) &&
		(sType != SELECT_TYPE_LOCAL_ARMY_UNLOADING)
	   )
	{
		return;
	}

	// Get army information
	Army		sel_army(id);
	Assert(sel_army.IsValid());

	//PFT: handle immobile units
	for (sint32 i = 0; i < sel_army.Num(); i++)
	{
		if (sel_army[i]->IsImmobile())
			return;
	}

	double			currMovementPoints;
	sel_army.CurMinMovementPoints(currMovementPoints);
	if (currMovementPoints < 1.0)
	{
		currMovementPoints = -1.0;
	}

	bool			isFirstMove			= sel_army.GetFirstMoveThisTurn();//return Flag(k_UDF_FIRST_MOVE)

	sint32			num_tiles_to_half;//in case we need dotted path lines
	sint32			num_tiles_to_empty;
	sel_army.CalcRemainingFuel(num_tiles_to_half, num_tiles_to_empty);

	MapPoint		prevPos;
	sel_army.GetPos(prevPos);

	// Draw the colored line segments

	sint32 const	xoffset				= (sint32) ((k_TILE_PIXEL_WIDTH * m_scale) / 2);
	sint32 const	yoffset				= (sint32) (k_TILE_PIXEL_HEIGHT * m_scale);

	Path			goodPath(g_selected_item->GetGoodPath());//this will be colored green/yellow
	MapPoint		currPos;
	goodPath.Start(currPos);

	bool			draw_one_special	= true;
	sint32			line_segment_count	= 0;
	sint32			special_line_segment= -1;
	COLOR specialLineColor = k_TURN_COLOR_SPECIAL;
	double approachCost = 0.0;
	bool approachReady = true;
	bool approachKnown = true;

	COLOR			actual_line_color	= k_TURN_COLOR_GO;
	COLOR			lineColor			=
		goodPath.IsEnd() ? k_TURN_COLOR_STOP : k_TURN_COLOR_GO;

	//PFT 07 Mar 05
	MapPoint move_pos = prevPos;//move_pos will become a position to move to if trying to bombard out of range
	MapPoint target_pos = goodPath.GetEnd();

	const OrderRecord *rec = g_controlPanel->GetCurrentOrder();
	sint32 min_rge, max_rge = 0, dist = 9999;

	if (rec && rec->GetUnitPretest_CanBombard() ){//test if it's a bombard order

		sel_army.AccessData()->GetBombardRange(min_rge, max_rge);

		if(max_rge){//army can bombard

			 dist = prevPos.NormalizedDistance(target_pos);

			 if(dist > max_rge){//target is out of range
				while (!goodPath.IsEnd() )
				{
					prevPos = move_pos;
					goodPath.Next(move_pos);

					sint32 tmp_dist = move_pos.NormalizedDistance(target_pos);
					if(tmp_dist <= max_rge){ //we're now within range, and have move_pos
						//shorten goodPath to end at move_pos
						sint32 tmp_rge = max_rge;
						while(tmp_rge > 0){
							goodPath.SnipEnd();
							tmp_rge--;
						}
						goodPath.Start(currPos);//reset goodPath
						break;//exit the loop and continue
					}
				}
			}
		}
	}
	// within range, so can bombard now
	if(dist <= max_rge){

		prevPos = currPos;
		currPos=target_pos;

		sint32 x1, y1, x2, y2;

		maputils_MapXY2PixelXY(prevPos.x, prevPos.y, &x1, &y1);
		maputils_MapXY2PixelXY(currPos.x, currPos.y, &x2, &y2);

		x1 += xoffset;
		y1 += yoffset;
		x2 += xoffset;
		y2 += yoffset;

		primitives_ClippedPatternLine16(*pSurface, x1, y1, x2, y2, g_colorSet->GetColor(k_TURN_COLOR_PROJECTILE),
				LINE_PATTERN_DOT, LINE_PATTERN_DOT_LENGTH, LF_ANTI_ALIASED);
		return;
	}

	//else draw standard move path

	//start by drawing green/yellow (good) part
	while (!goodPath.IsEnd())
	{
		prevPos = currPos;
		goodPath.Next(currPos);

		line_segment_count++;
		const bool readyBeforeStep = approachReady;
		const bool knownBeforeStep = approachKnown;
		const double entryCost = GetEntryCost(sel_army, currPos);

		if (!IsKnownEntryCost(sel_army, currPos))
		{
			lineColor = k_TURN_COLOR_STOP;
			approachKnown = false;
		}

		if (currMovementPoints > 0)
		{
			currMovementPoints	   -= entryCost;
			if (isFirstMove)
			{
				currMovementPoints  = std::max<double>(currMovementPoints, 0.0);
				isFirstMove			= false;
			}
		}

		if (currMovementPoints < 0)
		{
			approachReady = false;
			if (lineColor != k_TURN_COLOR_STOP)
			{
				lineColor = k_TURN_COLOR_WAIT;
			}
		}
		else if (FEQUAL(currMovementPoints,0.0))
		{
			currMovementPoints = -1;
		}

		if ((prevPos != currPos) &&
			TileIsVisible(prevPos.x, prevPos.y) &&
			TileIsVisible(currPos.x, currPos.y)
		   )
		{
			sint32 x1, y1, x2, y2;

			maputils_MapXY2PixelXY(prevPos.x, prevPos.y, &x1, &y1);
			maputils_MapXY2PixelXY(currPos.x, currPos.y, &x2, &y2);

			x1 += xoffset;
			y1 += yoffset;
			x2 += xoffset;
			y2 += yoffset;

			if (g_player[g_selected_item->GetVisiblePlayer()]->IsExplored(currPos))
			{
				if ((sType == SELECT_TYPE_LOCAL_ARMY) ||
					((sType == SELECT_TYPE_LOCAL_ARMY_UNLOADING) && (line_segment_count == 0))
				) {
					if (draw_one_special && CanDrawSpecialMove(sType, sel_army, currPos)) {
						draw_one_special = false;
						specialLineColor = GetSpecialMoveColor(sel_army, rec, currPos,
						                                      approachCost, readyBeforeStep, knownBeforeStep);
						lineColor = specialLineColor;
						special_line_segment = line_segment_count;
					}
				}
			}

			// Share the cursor's capability check without inspecting a city garrison.
			if (sType == SELECT_TYPE_LOCAL_ARMY &&
			    (!rec || rec->GetTargetPretestMovePosition()) &&
			    g_controlPanel->GetMoveCursor(sel_army, currPos) == CURSORINDEX_NOMOVE)
				lineColor = k_TURN_COLOR_STOP;

			const Pixel16 pixelColor = g_colorSet->GetColor(lineColor);
			if (num_tiles_to_half < line_segment_count)
			{
				primitives_ClippedPatternLine16(*pSurface, x1, y1, x2, y2, pixelColor, LINE_PATTERN_DASH,
						LINE_PATTERN_DASH_LENGTH, LF_ANTI_ALIASED);
			}
			else
			{
				primitives_ClippedLine16(*pSurface, x1, y1, x2, y2, pixelColor, LF_ANTI_ALIASED);

				if( currPos == move_pos ){

					maputils_MapXY2PixelXY(currPos.x, currPos.y, &x1, &y1);
					maputils_MapXY2PixelXY(target_pos.x, target_pos.y, &x2, &y2);

					x1 += xoffset;
					y1 += yoffset;
					x2 += xoffset;
					y2 += yoffset;

					const Pixel16 pixelColor = g_colorSet->GetColor(k_TURN_COLOR_PROJECTILE);
					primitives_ClippedPatternLine16(*pSurface, x1, y1, x2, y2, pixelColor, LINE_PATTERN_DOT,
							LINE_PATTERN_DOT_LENGTH, LF_ANTI_ALIASED);
					break;
				}
			}

			AddDirtyTileToMix(prevPos);
			AddDirtyTileToMix(currPos);
		}

		if (sType == SELECT_TYPE_LOCAL_ARMY_UNLOADING)
		{
			break;
		}
		approachCost += entryCost;
	} // while goodPath
	// draw red (bad) part
	prevPos			= currPos;

	Path			badPath(g_selected_item->GetBadPath());
//	sint32			badPath_old_index	= badPath.GetNextIndex(); // ??? not used
	badPath.Start(currPos);

	if (TileIsVisible(prevPos.x, prevPos.y) &&
		TileIsVisible(currPos.x, currPos.y)
	   )
	{
		sint32 x1, y1, x2, y2;

		maputils_MapXY2PixelXY(prevPos.x, prevPos.y, &x1, &y1);
		maputils_MapXY2PixelXY(currPos.x, currPos.y, &x2, &y2);

		x1 += xoffset;
		y1 += yoffset;
		x2 += xoffset;
		y2 += yoffset;

		if (g_player[g_selected_item->GetVisiblePlayer()]->IsExplored(currPos))
		{
			if (((sType == SELECT_TYPE_LOCAL_ARMY) ||
				 ((sType == SELECT_TYPE_LOCAL_ARMY_UNLOADING) && (line_segment_count == 0))
				) &&
				(draw_one_special && CanDrawSpecialMove(sType, sel_army, currPos))
			   )
			{
				draw_one_special		= false;
				specialLineColor = GetSpecialMoveColor(sel_army, rec, currPos, approachCost,
				                                      approachReady, approachKnown && (prevPos == sel_army->RetPos() || prevPos == goodPath.GetEnd()));
				actual_line_color = specialLineColor;
				special_line_segment	= line_segment_count;
			}
			else
			{
				actual_line_color		= k_TURN_COLOR_STOP;
			}
		}
		else
		{
			actual_line_color = k_TURN_COLOR_STOP;
		}
		line_segment_count++;

		const Pixel16 pixelColor = g_colorSet->GetColor(actual_line_color);
		if (num_tiles_to_half < line_segment_count)
		{
			primitives_ClippedPatternLine16(*pSurface, x1, y1, x2, y2, pixelColor, LINE_PATTERN_DASH,
					LINE_PATTERN_DASH_LENGTH, LF_ANTI_ALIASED);
		}
		else {
			if(dist-max_rge < line_segment_count){//draw dotted line from bombard launch point to target
				primitives_ClippedPatternLine16(*pSurface, x1, y1, x2, y2, pixelColor, LINE_PATTERN_DOT,
						LINE_PATTERN_DOT_LENGTH, LF_ANTI_ALIASED);
			}
			else
			{
				primitives_ClippedLine16(*pSurface, x1, y1, x2, y2, pixelColor, LF_ANTI_ALIASED);
			}
		}

		AddDirtyTileToMix(prevPos);
		AddDirtyTileToMix(currPos);
	}

	while (!badPath.IsEnd())
	{
		prevPos = currPos;
		badPath.Next(currPos);
		line_segment_count++;

		if ((prevPos != currPos) &&
			TileIsVisible(prevPos.x, prevPos.y) &&
			TileIsVisible(currPos.x, currPos.y)
		   )
		{
			sint32 x1, y1, x2, y2;

			maputils_MapXY2PixelXY(prevPos.x, prevPos.y, &x1, &y1);
			maputils_MapXY2PixelXY(currPos.x, currPos.y, &x2, &y2);

			x1 += xoffset;
			y1 += yoffset;
			x2 += xoffset;
			y2 += yoffset;

			if (g_player[g_selected_item->GetVisiblePlayer()]->IsExplored(currPos))
			{
				if (((sType == SELECT_TYPE_LOCAL_ARMY) ||
					 ((sType == SELECT_TYPE_LOCAL_ARMY_UNLOADING) && (line_segment_count == 1))
					) &&
					(draw_one_special && CanDrawSpecialMove(sType, sel_army, currPos))
				   )
				{
					draw_one_special		= FALSE;
					specialLineColor = GetSpecialMoveColor(sel_army, rec, currPos, approachCost,
					                                      approachReady, approachKnown && (prevPos == sel_army->RetPos() || prevPos == goodPath.GetEnd()));
					actual_line_color = specialLineColor;
					special_line_segment	= line_segment_count;
				}
				else
				{
					actual_line_color = k_TURN_COLOR_STOP;
				}
			}
			else
			{
				actual_line_color = k_TURN_COLOR_STOP;
			}

			primitives_ClippedLine16(*pSurface, x1, y1, x2, y2, g_colorSet->GetColor(actual_line_color),
					LF_ANTI_ALIASED);

			AddDirtyTileToMix(prevPos);
			AddDirtyTileToMix(currPos);
		}
	}

	// Restart to add the turn count boxes.

	goodPath				= *g_selected_item->GetGoodPath();
	isFirstMove				= sel_army.GetFirstMoveThisTurn();
	line_segment_count		= -1;

	sint32 const	boxEdgeSize			=
		std::max(static_cast<sint32>(k_TURN_BOX_SIZE_MINIMUM),
				 static_cast<sint32>(k_TURN_BOX_SIZE * m_scale)
				);
	bool			special_box_done	= false;
	sint32			turn				= 0;

	double	maxMovementPoints;
	sel_army.MinMovementPoints(maxMovementPoints);
	if (maxMovementPoints < 1.0)
	{
		maxMovementPoints	= -1.0;
	}

	sel_army.CurMinMovementPoints(currMovementPoints);
	double	count			= currMovementPoints;

	if (currMovementPoints < 1.0)
	{
		currMovementPoints	= -1.0;
		count				= maxMovementPoints;
		isFirstMove			= 1;
	}

	double	prevMovementPoints	= 0.0;
	goodPath.Start(currPos);

	while (!goodPath.IsEnd())
	{
		line_segment_count++;
		prevPos = currPos;
		goodPath.Next(currPos);

		if (!IsKnownEntryCost(sel_army, currPos))
		{
			return;
		}

		double const	cost	= GetEntryCost(sel_army, currPos);

		if (currMovementPoints > 0)
		{
			prevMovementPoints	= currMovementPoints;
			currMovementPoints -= cost;

			if (isFirstMove)
			{
				currMovementPoints = std::max<double>(currMovementPoints, 0.0);
				// isFirstMove not reset yet: used for count later.
			}
		}

		COLOR		turnColor	= k_TURN_COLOR_GO;
		if (prevMovementPoints < 1.0)
		{
			turnColor = k_TURN_COLOR_WAIT;
		}
		else if (currMovementPoints <1.0)
		{
			currMovementPoints = -1;
		}

		if (count > 0)
		{
			count -= cost;
			if (isFirstMove)
			{
                count		= std::max<double>(count, 0.0);
				isFirstMove = false;
			}
		}

		bool		countWasZero	= false;
		MapPoint	drawPos			= prevPos;

		if ((-0.01 < count) && (count < 0.01))
		{
			countWasZero	= true;
			count			= -1;
			drawPos			= currPos;
			isFirstMove		= true;
		}

		if (count < 0)
		{
			count = maxMovementPoints;

			if (!countWasZero)
			{
				if (cost > count)
				{
					count = -1;
				}
				else
				{
					count -= cost;
				}
			}

			turn++;
			prevMovementPoints = 0;

			if (TileIsVisible(drawPos.x, drawPos.y))
			{
				sint32	x;
				sint32	y;

				maputils_MapXY2PixelXY(drawPos.x, drawPos.y, &x, &y);

				x += xoffset;
				y += yoffset;

				MBCHAR turnNumber[80];

				if ((!special_box_done) && (special_line_segment == line_segment_count))
				{
					special_box_done = true;
					sprintf(turnNumber, "*");
					actual_line_color = specialLineColor;
				}
				else
				{
					sprintf(turnNumber,"%d",turn);
					actual_line_color = turnColor;
				}

				dist = drawPos.NormalizedDistance(target_pos);//pft
				if(dist > max_rge)
				{
					RECT turnRect = {x - boxEdgeSize, y - boxEdgeSize, x + boxEdgeSize - 1, y + boxEdgeSize - 1};
					primitives_ClippedPaintRect16(*pSurface, turnRect, g_colorSet->GetColor(actual_line_color));
					primitives_ClippedFrameRect16(*pSurface, turnRect, g_colorSet->GetColor(COLOR_BLACK));

					sint32 const width = m_font->GetStringWidth(turnNumber);
					sint32 const height = m_font->GetMaxHeight();
					RECT rect = {0, 0, width, height};
					OffsetRect(&rect, x - width / 2, y - height / 2);
					RECT clipRect = primitives_GetScreenAdjustedRectCopy(pSurface, rect);
					m_font->DrawString(pSurface, &rect, &clipRect, turnNumber, 0, g_colorSet->GetColorRef(COLOR_BLACK), 0);
				}
			}
		}
	}

	MapPoint drawPos;
	badPath.Start(drawPos);

	if ((0 <= special_line_segment) && (!special_box_done) && !badPath.IsEnd())
	{
		if (goodPath.IsEnd() || (goodPath.Num() < 1))
		{
			badPath.Next(drawPos);
		}

		if (TileIsVisible(drawPos.x,drawPos.y))
		{
			if (!IsKnownEntryCost(sel_army, drawPos))
			{
				return;
			}

			sint32	x;
			sint32	y;

			maputils_MapXY2PixelXY(drawPos.x, drawPos.y, &x, &y);

			x += xoffset;
			y += yoffset;

			dist = drawPos.NormalizedDistance(target_pos);//pft

			if(dist > max_rge){
				MBCHAR turnNumber[80];
				sprintf(turnNumber, "*");
				actual_line_color	= specialLineColor;
				special_box_done	= true;

				RECT turnRect = {x - boxEdgeSize, y - boxEdgeSize, x + boxEdgeSize - 1, y + boxEdgeSize - 1};
				primitives_ClippedPaintRect16(*pSurface, turnRect, g_colorSet->GetColor(actual_line_color));
				primitives_ClippedFrameRect16(*pSurface, turnRect, g_colorSet->GetColor(COLOR_BLACK));

				sint32 const width = m_font->GetStringWidth(turnNumber);
				sint32 const height = m_font->GetMaxHeight();
				RECT rect = {0, 0, width, height};
				OffsetRect(&rect, x - width / 2, y - height / 2);

				RECT clipRect = primitives_GetScreenAdjustedRectCopy(pSurface, rect);
				m_font->DrawString(pSurface, &rect, &clipRect, turnNumber, 0, g_colorSet->GetColorRef(COLOR_BLACK), 0);
			}
		}
	}
}

void TiledMap::DrawUnfinishedMove(aui_Surface * surface)
{
	if (!ReadyToDraw()) {
		return;
	}

	PLAYER_INDEX playerIndex;
	ID           id;
	SELECT_TYPE  selectType;
	g_selected_item->GetTopCurItem(playerIndex, id, selectType);
	if (selectType != SELECT_TYPE_LOCAL_ARMY) {
		return;
	}

	Army army = Army(id);
	Assert(army.IsValid());
	if (!army.IsValid() || !army.GetOrder(0) || !army.GetOrder(0)->m_path) {
		return;
	}

	//PFT: handle immobile units
	for (sint32 i = 0; i < army.Num(); i++)
	{
		if (army[i].IsImmobile()) {
			return;
		}
	}

	LockThisSurface(surface);
	DrawUnfinishedPath(*surface, army);
	DrawUnfinishedTurnCount(*surface, army);
	UnlockSurface();
}

void TiledMap::DrawUnfinishedPath(aui_Surface & surface, const Army & army)
{
	Path goodPath(army.GetOrder(0)->m_path);

	sint32 num_tiles_to_half;
	sint32 num_tiles_to_empty;
	army.CalcRemainingFuel(num_tiles_to_half, num_tiles_to_empty);

	MapPoint currentPos;
	army.GetPos(currentPos);

	MapPoint pathStartPos;
	goodPath.Start(pathStartPos);
	// update line_segment_count to the army's currentPos
	sint32 line_segment_count = 0;
	while (pathStartPos != currentPos && !goodPath.IsEnd())
	{
		goodPath.Next(pathStartPos);
		line_segment_count++;
	}

	Pixel16 lineColor = g_colorSet->GetDarkColor(k_TURN_COLOR_UNFINISHED);
	sint32  xOffset   = (sint32)((k_TILE_PIXEL_WIDTH * m_scale) / 2);
	sint32  yOffset   = (sint32)(k_TILE_PIXEL_HEIGHT * m_scale);

	MapPoint previousPos;
	while (!goodPath.IsEnd())
	{
		previousPos = currentPos;

		goodPath.Next(currentPos);
		line_segment_count++;

		if (!(army.GetMovementTypeAir() || m_localVision->IsExplored(currentPos))) {
			break;
		}

		if (previousPos != currentPos)
		{
			if (TileIsVisible(previousPos.x, previousPos.y) && TileIsVisible(currentPos.x, currentPos.y))
			{
				sint32 x1, y1, x2, y2;
				maputils_MapXY2PixelXY(previousPos.x, previousPos.y, &x1, &y1);
				maputils_MapXY2PixelXY(currentPos.x, currentPos.y, &x2, &y2);

				x1 += xOffset;
				y1 += yOffset;
				x2 += xOffset;
				y2 += yOffset;

				if (num_tiles_to_half < line_segment_count)
				{
					primitives_ClippedPatternLine16(surface, x1, y1, x2, y2, lineColor, LINE_PATTERN_DASH,
					                                LINE_PATTERN_DASH_LENGTH, LF_ANTI_ALIASED);
				}
				else {
					primitives_ClippedLine16(surface, x1, y1, x2, y2, lineColor, LF_ANTI_ALIASED);
				}

				AddDirtyTileToMix(previousPos);
				AddDirtyTileToMix(currentPos);
			}
		}
	}
}

void TiledMap::DrawUnfinishedTurnCount(aui_Surface & surface, const Army & army)
{
	sint32 turn = -1;

	sint32 boxEdgeSize = (sint32) ((double) k_TURN_BOX_SIZE * m_scale);
	if (boxEdgeSize < k_TURN_BOX_SIZE_MINIMUM) {
		boxEdgeSize = k_TURN_BOX_SIZE_MINIMUM;
	}

	Pixel16 turnColor      = g_colorSet->GetColor(k_TURN_COLOR_UNFINISHED);
	Pixel16 turnFrameColor = g_colorSet->GetColor(k_TURN_COLOR);
	Pixel16 turnTextColor  = turnFrameColor;

	sint32 xOffset = (sint32) ((k_TILE_PIXEL_WIDTH * m_scale) / 2);
	sint32 yOffset = (sint32) (k_TILE_PIXEL_HEIGHT * m_scale);

	double currentMovementPoints = 0.0;
	double maxMovementPoints     = 0.0;
	army.CurMinMovementPoints(currentMovementPoints);
	army.MinMovementPoints(maxMovementPoints);

	Path goodPath(army.GetOrder(0)->m_path);

	MapPoint armyPos;
	army.GetPos(armyPos);

	MapPoint currentPos;
	goodPath.Start(currentPos);
	// move down goodPath to reach currentPos
	while (currentPos != armyPos && !goodPath.IsEnd()) {
		goodPath.Next(currentPos);
	}

	MapPoint previousPos;
	while (!goodPath.IsEnd())
	{
		previousPos = currentPos;
		goodPath.Next(currentPos);

		if (!(army.GetMovementTypeAir() || m_localVision->IsExplored(currentPos))) {
			break;
		}

		double cost = GetEntryCost(army, currentPos);
		if (cost <= currentMovementPoints)
		{
			currentMovementPoints -= cost;
			continue;
		}
		currentMovementPoints = maxMovementPoints;
		currentMovementPoints -= cost;

		// Draw turn-count
		turn++;
		if (turn <= 0) { // skip drawing of current turn
			continue;
		}

		const MapPoint & drawPos = previousPos;

		sint32 x, y;
		maputils_MapXY2PixelXY(drawPos.x, drawPos.y, &x, &y);

		x += xOffset;
		y += yOffset;

		RECT turnRect = { x - boxEdgeSize, y - boxEdgeSize, x + boxEdgeSize, y + boxEdgeSize };
		if (TileIsVisible(drawPos.x, drawPos.y))
		{
			primitives_ClippedPaintRect16(surface, turnRect, turnColor);
			primitives_ClippedFrameRect16(surface, turnRect, turnFrameColor);

			MBCHAR turnNumber[80];
			sprintf(turnNumber, "%d", turn);

			sint32 width  = m_font->GetStringWidth(turnNumber);
			sint32 height = m_font->GetMaxHeight();
			RECT   rect   = { 0, 0, width, height };
			OffsetRect(&rect, x - width / 2, y - height / 2);
			RECT clipRect = primitives_GetScreenAdjustedRectCopy(&surface, rect);
			m_font->DrawString(&surface, &rect, &clipRect, turnNumber, 0, turnTextColor, 0);
		}
	}
}
