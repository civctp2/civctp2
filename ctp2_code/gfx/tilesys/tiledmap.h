//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ header
// Description  : Tile map handling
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
// - Debug version when set.
//
// _SMALL_MAPPOINTS
// - Use 2D world when set, add 3rd dimension (CTP1 space layer) when not set.
//
// __SPRITETEST__
// - ?
//
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - pragma commented out
// - unused function commmented out
// - Repaired funny combination of protected data with non-virtual destructor.
//
//----------------------------------------------------------------------------

#ifdef HAVE_PRAGMA_ONCE
#pragma once
#endif

#ifndef TILEDMAP_H__
#define TILEDMAP_H__

#include <string>
#include <vector>

//----------------------------------------------------------------------------
// Library dependencies
//----------------------------------------------------------------------------

// BOOL, MBCHAR, RECT, etc.

//----------------------------------------------------------------------------
// Export overview
//----------------------------------------------------------------------------

class   TiledMap;
struct  TILEHITMASK;

#define k_BORDER_SOLID              0
#define k_BORDER_DASHED             1
#define k_BORDER_SMOOTH             2

#define k_FOW_COLOR                 0x0000
#define k_FOW_BLEND_VALUE           16

#define k_MEDIUM_KEY                0x4208

#define k_OVERLAY_FLAG_NORMAL       0x00000000
#define k_OVERLAY_FLAG_SHADOWSONLY  0x00000001
#define k_OVERLAY_FLAG_NOSHADOWS    0x00000002

#define k_MAX_ZOOM_LEVELS           7
#define k_ZOOM_NORMAL               6
#define k_ZOOM_SMALLEST             0
#define k_ZOOM_LARGEST              6
#define k_MAX_SUPER_ZOOM            4    // map pixels drawn up to 4x past 1:1

extern TiledMap *   g_tiledMap;

//----------------------------------------------------------------------------
// Project dependencies
//----------------------------------------------------------------------------

#ifndef __SPRITETEST__
#include "aui.h"
#include "aui_mouse.h"
#else
#include "mouse.h"
#endif
#include "colorset.h"
#include "controlpanelwindow.h" // g_controlPanel
#include "MapPoint.h"           // MapPoint
#include "pixelutils.h"         // Pixel types
#include "SelItem.h"
#include "tileset.h"            // TileSet
#include "tileutils.h"
#include "Vision.h"
#include "World.h"

class Army;
class aui_BitmapFont;
class aui_DirtyList;
class aui_Surface;
class ChatText;
class BaseTile;
class CellUnitList;
class CivArchive;
class CityData;
class EffectActor;
class GoodActor;
class Path;
class TerrainImprovementRecord;
class TileInfo;
class Unit;
class UnitActor;

//----------------------------------------------------------------------------
// Declarations
//----------------------------------------------------------------------------

//----------------------------------------------------------------------------
// Class declarations
//----------------------------------------------------------------------------

struct TILEHITMASK
{
	uint16      start;
	uint16      end;
	double      d_start;
	double      d_end;
};

class TiledMap
{
public:
	TiledMap(MapPoint &size);
	virtual ~TiledMap();

	sint32 GetViewPlane() const { return m_viewPlane; }
	void SetViewPlane(sint32 plane);

	void			AllocateTileInfoStorage(MapPoint *size);
	void			DisposeTileInfoStorage(void);
	TileInfo		*GetTileInfoStoragePtr(MapPoint &pos);
	sint32			Initialize(RECT *rect);

	void			InitGrid(sint32 maxPixelsPerGridRectX,sint32 maxPixelsPerGridRectY);
	void			DeleteGrid(void);
	void			CheckRectAgainstGrid(RECT &rect, aui_DirtyList *list);
	void			ClearGrid(void);

	void			AddDirty(sint32 left, sint32 top, sint32 width, sint32 height, aui_DirtyList *list);
	void			AddDirtyRect(const RECT & rect, aui_DirtyList *a_List);
	void			AddDirtyTile(MapPoint &pos, aui_DirtyList *list);

	void			AddDirtyToMap(sint32 left, sint32 top, sint32 width, sint32 height);
	void			AddDirtyRectToMap(RECT &rect);
	void			AddDirtyTileToMap(MapPoint &pos);

	void			AddDirtyToMix(sint32 left, sint32 top, sint32 width, sint32 height);
	void			AddDirtyRectToMix(const RECT & rect);
	void			AddDirtyTileToMix(MapPoint &pos);

	void			ClearMixDirtyRects(void);
	void			CopyMixDirtyRects(aui_DirtyList *dest);
	void			InvalidateMap(void);
	void			ValidateMap(void);
	void			InvalidateMix(void);
	void			ValidateMix(void);
	void			RestoreMixFromMap(aui_Surface *destSurf);
	void			UpdateMixFromMap(aui_Surface *mixSurf);
	void			OffsetMixDirtyRects(sint32 deltaX, sint32 deltaY);

	void			LoadTileset(void);

	sint16			TryRiver(BOOL c, BOOL n, BOOL ne, BOOL e, BOOL se, BOOL s, BOOL sw, BOOL w, BOOL nw, BOOL cwater, sint32 plane = 0);
	bool			TryTransforms(MapPoint &pos, uint16 c, uint16 n, uint16 ne, uint16 e, uint16 se, uint16 s,
									uint16 sw, uint16 w, uint16 nw, uint16 *newIndex);
	void			TryMegaTiles(MapPoint &pos, BOOL regenTilenum);
	void			PostProcessTile(MapPoint &pos, TileInfo *theTileInfo,
									BOOL regenTilenum = TRUE);
	void			PostProcessMap(BOOL regenTilenums = TRUE, sint32 firstPlane = 0);
	void			RepairPlaneTileInfo();

	void			BreakMegaTile(MapPoint &pos);
	void			TileChanged(MapPoint &pos);

	void			ReloadGoodActors(void);

	void			GenerateHitMask(void);
	void			DrawHitMask(aui_Surface *surf, const MapPoint &pos);
	void			DrawHitMaskColor(aui_Surface *surf, const MapPoint &pos, Pixel16 color);
	void			DrawColoredHitMask(aui_Surface *surf, const MapPoint &pos, COLOR color);
	void			DrawColoredHitMaskEdge(aui_Surface *surf, const MapPoint &pos, Pixel16 color, WORLD_DIRECTION d);
	void			DrawHitMask(aui_Surface *surf, const MapPoint &pos, RECT *mapViewRect, RECT *destRect);
	void			SetHiliteMouseTile(MapPoint &pos);
	void			DrawHiliteMouseTile(aui_Surface *destSurf);

	void			SetTerrainOverlay(TerrainImprovementRecord *rec,MapPoint &pos,Pixel16 color);
	void			DrawTerrainOverlay(aui_Surface *destSurf);

	sint32			RecalculateViewRect(RECT &myRect);
	sint32			CalculateMetrics(void);
	void			DrawBorderIcon(aui_Surface *surf, const MapPoint &pos);  //test

	void            GetMapMetrics(sint32 *width,sint32 *height) const
	{
		*width = g_theWorld->GetWidth();
		*height = g_theWorld->GetHeight();
	}

	sint32          GetMapWidth() const
	{
		return g_theWorld->GetWidth();
	}
	sint32          GetMapHeight() const
	{
		return g_theWorld->GetHeight();
	}

	sint32			CalculateWrap(aui_Surface *surface, sint32 i, sint32 j);
	sint32			CalculateWrapClipped(aui_Surface *surface, sint32 i, sint32 j);
	struct TerrainHat { Pixel16 *data; bool fog; };
	BaseTile *GetKnownBaseTile(const MapPoint &pos);
	sint32 GetTerrainHats(const MapPoint &pos, TerrainHat hats[4]);
	void DrawTerrainHats(aui_Surface *surface, const MapPoint &pos, sint32 x, sint32 y, bool scaled);
	sint32			CalculateHatWrap(aui_Surface *surface, sint32 i, sint32 j);

	sint32			DrawImprovements(aui_Surface *surface, sint32 i, sint32 j, bool clip=false);

	void			RepaintTiles(const RECT & repaintRect);
	void			RepaintTilesClipped(const RECT & repaintRect);

	void			RepaintImprovements(const RECT & repaintRect, bool clip=false);
	void			RepaintCellText(const RECT & repaintRect);
	void			RepaintHats(const RECT & repaintRect, bool clip=false);
	void			RedrawRiver(sint32 row, sint32 col);
	void			RepaintRivers(const RECT &repaintRect, bool clip = false);
	void			RepaintBorders(const RECT & repaintRect, bool clip=false);
	void			RepaintEdgeX(const RECT & repaintRect);
	void			RepaintEdgeY(const RECT & repaintRect);
	void			RepaintOffMap(const RECT & repaintRect);
	void			RepaintOffMapAbove(sint32 i, sint32 j);
	void			DrawOffMapTile(sint32 i, sint32 j);
	sint32			Refresh(void);

	sint32			DrawCityRadius(const MapPoint &cpos, COLOR color,sint32 size=1);
	sint32			DrawCityRadius1(const MapPoint &cpos, COLOR color);
	sint32			PaintColoredTile(sint32 x, sint32 y, COLOR color);

	void			ProcessLayerSprites(const RECT & processRect, sint32 layer);
	void			PaintGoodActor(GoodActor *actor, bool fog = false);

	void			ProcessUnit(Unit unit);
	void			ProcessUnit(CellUnitList *list);

	void			ColorMagnitudeToRGB(uint8 col, sint32 *r, sint32 *g, sint32 *b);
	void			DrawSomeText
    (
        bool            mixingPort,
        MBCHAR const *  text,
        sint32          tx,
        sint32          ty,
        COLORREF        bgColorRef,
        COLORREF        fgColorRef
    );

	void            DrawChatText();
	sint32          DrawChatLine(aui_Surface *surface, const ChatText &line, sint32 x, sint32 y,
	                             COLORREF color);
	void            AddChatDirtyRectToMap();

#ifdef _DEBUG
	void            DrawRectMetrics();
	void            ClearRectMetrics();
	void            IncRectMetric();
	void            RectMetricNewLoop();

	float           num_loops;
	float           num_rects;

#endif

	void			PaintArmyActors(MapPoint &pos);

	void			PaintUnitActor(UnitActor *actor, bool fog = false);
	void			QueueUnitShield(const UnitActor *actor);

	sint32			RepaintLayerSprites(const RECT & paintRect, sint32 layer);
	sint32			RepaintSprites(aui_Surface *surf, const RECT & paintRect, bool scrolling);

	sint32			OffsetLayerSprites(const RECT & paintRect, sint32 deltaX, sint32 deltaY, sint32 layer);
	sint32			OffsetSprites(const RECT & paintRect, sint32 deltaX, sint32 deltaY);

	void			DrawStartingLocations(aui_Surface *surf, sint32 layer);

	bool			IsScrolling() const { return m_isScrolling;};
	void			SetScrolling(bool scroll){ m_isScrolling=scroll;};
	void			ScrollPixels(sint32 deltaX, sint32 deltaY, aui_Surface *surf);
	bool			ScrollMap(sint32 deltaX, sint32 deltaY);
	bool			ScrollMapSmooth(sint32 deltaX, sint32 deltaY);
	bool			SmoothScrollAligned() const;
	void			GetSmoothScrollOffsets(sint32 &xoff,sint32 &yoff) const
					{
						xoff = m_smoothOffsetX;
						yoff = m_smoothOffsetY;
					};
	void			SetSmoothScrollOffsets(sint32 xoff,sint32 yoff)
					{
						FlushTileRedraws();
						m_smoothOffsetX = xoff;
						m_smoothOffsetY = yoff;
					};




	sint32			RedrawHat(aui_Surface *surface, sint32 i, sint32 j,bool clip=false);
	sint32          RedrawBorders(aui_Surface *surface, sint32 i, sint32 j, bool clip = false);
	void			RedrawTile(const MapPoint *point);
	void            RedrawTileInternal(const MapPoint *point);
	void			FlushTileRedraws();
	void			RedrawTileClipped(const MapPoint *point);
	void			BlackTile(aui_Surface *surface, const MapPoint *point);

	bool			DrawImprovementsLayer(aui_Surface *surface, MapPoint &pos, sint32 x, sint32 y,bool clip=false);
	void			DrawPartiallyConstructedImprovement(aui_Surface *surface, uint32 env,
													sint32 type, sint32 x, sint32 y,
													uint16 index, bool fog, sint32 percentComplete);
													//Added by Martin Gühmann sint32 percentComplete by Martin Gühmann

	void            DrawAnImprovement(aui_Surface *surface, Pixel16 *data, sint32 x, sint32 y,bool fog,bool clip=false);

	void	DrawTransitionTileClipped(aui_Surface *surface, MapPoint &pos, sint32 x, sint32 y);
	sint32	DrawOverlayClipped(aui_Surface *surface, Pixel16 *data, sint32 x, sint32 y,sint32 flags = k_OVERLAY_FLAG_NORMAL);
	sint32	DrawBlendedTileClipped(aui_Surface *surface, const MapPoint &pos,sint32 x, sint32 y, Pixel16 color, sint32 blend);
	sint32	DrawBlendedOverlayClipped(aui_Surface *surface, Pixel16 *data, sint32 x, sint32 y,Pixel16 color, sint32 blend, sint32 flags = k_OVERLAY_FLAG_NORMAL);
	sint32	DrawDitheredTileClipped(aui_Surface *surface, sint32 x, sint32 y, Pixel16 color);
	sint32	DrawDitheredOverlayClipped(aui_Surface *surface, Pixel16 *data, sint32 x, sint32 y, Pixel16 color);

	sint32			DrawOverlay(aui_Surface *surface, Pixel16 *data, sint32 x, sint32 y,
									sint32 flags = k_OVERLAY_FLAG_NORMAL);
	sint32			DrawOverlayIntoSurface(aui_Surface *surface, Pixel16 *data, sint32 x, sint32 y);
	sint32			DrawColorBlendedOverlay(aui_Surface *surface, Pixel16 *data, sint32 x, sint32 y,
												Pixel16 color);
	void			DrawColorBlendedOverlayScaled(aui_Surface *surface, Pixel16 *data, sint32 x, sint32 y,
													sint32 destWidth, sint32 destHeight, Pixel16 color);
	sint32			DrawColorBlendedOverlay(aui_Surface *surface, Pixel16 *data, sint32 x, sint32 y, Pixel16 color, sint32 blendValue);
	void			DrawColorBlendedOverlayScaled(aui_Surface *surface, Pixel16 *data, sint32 x, sint32 y,
								 sint32 destWidth, sint32 destHeight, Pixel16 color, sint32 blendValue);
	sint32			DrawColorizedOverlay(Pixel16 *data, aui_Surface *surf, sint32 x, sint32 y, Pixel16 color=0x0000);
	sint32			DrawColorizedOverlayIntoMix(Pixel16 *data, sint32 x, sint32 y, Pixel16 color=0x0000);
	sint32			DrawColorizedOverlayIntoSurface(Pixel16 *data, aui_Surface *surf, sint32 x, sint32 y, Pixel16 color);
	sint32			DrawDitheredOverlay(aui_Surface *surface, Pixel16 *data, sint32 x, sint32 y, Pixel16 color);
	void			DrawDitheredOverlayScaled(aui_Surface *surface, Pixel16 *data, sint32 x, sint32 y, sint32 destWidth, sint32 destHeight, Pixel16 color);
	sint32			DrawBlendedOverlay(aui_Surface *surface, Pixel16 *data, sint32 x, sint32 y,
										Pixel16 color, sint32 blend, sint32 flags = k_OVERLAY_FLAG_NORMAL);
	void			DrawBlendedOverlayScaled(aui_Surface *surface, Pixel16 *data, sint32 x, sint32 y, sint32 destWidth, sint32 destHeight,
												Pixel16 color, sint32 blend, sint32 flags = k_OVERLAY_FLAG_NORMAL);
	void			DrawScaledOverlay(aui_Surface *surface, Pixel16 *data, sint32 x, sint32 y,
											sint32 destWidth, sint32 destHeight,
											sint32 flags = k_OVERLAY_FLAG_NORMAL);
	void			DrawScaledOverlayIntoMix(Pixel16 *data, sint32 x, sint32 y, sint32 destWidth, sint32 destHeight);

	sint32			DrawBlendedOverlayIntoMix(Pixel16 *data, sint32 x, sint32 y, Pixel16 color, sint32 blend);
	void			DrawBlendedOverlayScaledIntoMix(Pixel16 *data, sint32 x, sint32 y, sint32 destWidth, sint32 destHeight, Pixel16 color, sint32 blend);

	sint32			DrawDitheredOverlayIntoMix(Pixel16 *data, sint32 x, sint32 y, BOOL fogged);
	void			DrawDitheredOverlayScaledIntoMix(Pixel16 *data, sint32 x, sint32 y,
												sint32 destWidth, sint32 destHeight,
												BOOL fogged);

	sint32			DrawBlackTile(aui_Surface *surface, sint32 x, sint32 y);
	sint32			QuickBlackBackGround(aui_Surface *surface);
	sint32			DrawDitheredTile(aui_Surface *surface, sint32 x, sint32 y, Pixel16 color);
	void			DrawDitheredTileScaled(aui_Surface *surface, const MapPoint &pos, sint32 x, sint32 y, sint32 destWidth, sint32 destHeight,Pixel16 color);

	sint32			DrawBlendedTile(aui_Surface *surface, const MapPoint &pos,sint32 x, sint32 y, Pixel16 color, sint32 blend);
	void			DrawBlendedTileScaled(aui_Surface *surface, const MapPoint &pos, sint32 x, sint32 y, sint32 destWidth, sint32 destHeight,Pixel16 color,sint32 blend);

	sint32			DrawTileBorder(aui_Surface *surface, sint32 x, sint32 y, Pixel16 color);
	void			DrawTileBorderScaled(aui_Surface *surface, const MapPoint &pos, sint32 x, sint32 y, sint32 destWidth, sint32 destHeight,Pixel16 color);
	// Darkens what is already drawn in a tile's diamond by percent (0..100),
	// at the current zoom, on the surface locked with LockThisSurface.
	void			DarkenTileScaled(sint32 x, sint32 y, sint32 destWidth, sint32 destHeight, sint32 percent);

	Pixel16			average(Pixel16 pixel1, Pixel16 pixel2, Pixel16 pixel3, Pixel16 pixel4);

	void			DrawBlackScaledLow(aui_Surface *surface, const MapPoint &pos, sint32 x, sint32 y, sint32 destWidth, sint32 destHeight);

	void			ProcessRun(Pixel16 **rowData1, Pixel16 **rowData2, Pixel16 *pix1, Pixel16 *pix2,
							sint32 pos, Pixel16 destPixel, short transparency, Pixel16 outlineColor,
							sint32 flags = k_OVERLAY_FLAG_NORMAL);
	sint32			ReadTag(sint32 *mode, Pixel16 **rowData, sint32 *alpha);

	void		Blt(aui_Surface *surf);

#if defined(_SMALL_MAPPOINTS)
	bool		TileIsVisible(sint32 mapX, sint32 mapY);
#else
	bool        TileIsVisible(sint32 mapX, sint32 mapY, sint32 mapZ = 0);
#endif
	bool		TileIsCompletelyVisible(sint32 mapX, sint32 mapY, RECT *viewRect = NULL);

	double		GetScale(void) { return m_scale; }
	void		SetScale(double s) { m_scale = s; }

	TileInfo   *GetTileInfo(const MapPoint &pos);
	const RECT & GetMapViewRect(void) { return m_mapViewRect; }

	TileSet		*GetTileSet(void) { return m_tileSet; }
	TileSet		*GetTileSetForPlane(sint32 plane) const;

	void		DrawLabel(aui_Surface *surface, sint32 color, sint32 x, sint32 y);

	void        DrawNumber(aui_Surface *surface, sint32 num, sint32 color,
	                sint32 x, sint32 y);

	void		HandleCheat(MapPoint &pos);

	bool		PointInMask(POINT hitPt) const;
	bool		MousePointToTilePos(POINT point, MapPoint &tilePos) const;
	void		AdjustForOverlappingSprite(POINT point, MapPoint &pos);

	void		MouseDrag(aui_MouseEvent *data);
	void		Click(aui_MouseEvent *data, bool doubleClick);
	void		Drop(aui_MouseEvent *data);
	void		RightDrop(aui_MouseEvent *data);
	void		Idle(void);

	bool		GetMousePos(POINT &pos) const;
	bool		GetMouseTilePos(MapPoint &pt) const;

	// Box selection of armies: Shift + left drag on the map (Background).
	// The points are the mouse in logical pixels relative to the background
	// window, as in Click. The box is drawn into the mix while dragging
	// (DrawSelectionBox); at the end the visible player's armies whose tile
	// centre lies in it go to SelectedItem::SelectArmies. A box no larger
	// than a few pixels (a Shift click) takes the armies on that tile.
	bool		CanBoxSelect() const;
	void		BeginBoxSelect(POINT logicalPoint);
	void		EndBoxSelect(POINT logicalPoint);
	void		EndBoxSelectAtMouse();
	void		CancelBoxSelect();
	bool		IsBoxSelecting() const { return m_boxSelecting; }
	void		DrawSelectionBox(aui_Surface *surface);

	void		DrawTransitionTile(aui_Surface *surface, const MapPoint &pos, sint32 x, sint32 y);
	void		DrawTransitionTileScaled(aui_Surface *surface, const MapPoint &pos, sint32 x, sint32 y, sint32 destWidth, sint32 destHeight);

	void		DrawWater(void);

	bool        CanDrawSpecialMove(SELECT_TYPE sType, Army &sel_army, const MapPoint &dest_pos);
	void		DrawLegalMove(aui_Surface *pSurface);
	void		DrawUnfinishedMove(aui_Surface *surface);

	void		DrawPath(Path *path);

	void		DrawARoadPiece(aui_Surface *surface,
				               Pixel16     *data,
				               sint32       x,
				               sint32       y,
				               bool         fog,
				               sint32       flags = k_OVERLAY_FLAG_NORMAL
				              );

	void		DrawRoads(aui_Surface    *surface,
				          const MapPoint &pos,
				          sint32          x,
				          sint32          y,
				          uint16          roadOffset,
				          bool            fog,
				          sint32          flags = k_OVERLAY_FLAG_NORMAL
				         );

	void		DrawCityNames(aui_Surface *surf, sint32 layer);
	void		DrawTileYields(aui_Surface *surf);

	void		NextPlayer(void);
	void		CopyVision();
	void		ClearVision();
	const Vision		*GetLocalVision(void) const { return m_localVision; }
	// ctp2-redux: call before the players (and their Vision) are deleted
	void				ForgetLocalVision(void) { m_localVision = NULL; }
	void		AddVisible(MapPoint& pos, double& radius) { m_localVision->AddVisible(pos, radius); };
	void		RemoveVisible(MapPoint& pos, double& radius) { m_localVision->RemoveVisible(pos, radius); };

	aui_Surface *GetSurface(void) { return m_surface; }

	TILEHITMASK	*GetTileHitMask( void ) { return m_tileHitMask; }
	void		GetMapBounds( RECT &rect ) { rect = m_mapBounds; }

	void		RetargetTileSurface(aui_Surface *surface);

	void		LockSurface(void);
	void		LockThisSurface(aui_Surface *surface);
	void		UnlockSurface(void);
	BOOL		IsLocked(void) const { return m_surfIsLocked; }

	void		DrawHilite( BOOL drawHilite ) { m_drawHilite = drawHilite; }

	bool        ReadyToDraw() const;

	aui_BitmapFont		*GetFont(void) { return m_font; }
	MBCHAR				*GetFortifyString(void) { return m_fortifyString; }

	sint32 GetVisibleCellOwner  (const MapPoint &pos) const;
	uint32 GetVisibleCityOwner  (const MapPoint &pos) const;
	uint32 GetVisibleTerrainType(const MapPoint &pos) const;
	bool   HasVisibleCity       (const MapPoint &pos) const;

	void SetZoomLevel(sint32 level);

	void SetZoomCallback(void (*callback)()) { m_zoomCallback = callback; }

	bool CanZoomIn() const;
	bool ZoomIn();
	bool CanZoomOut() const;
	bool ZoomOut();

	// Super zoom: past the largest zoom level the map is drawn at 1:1 into a
	// smaller mix surface, which is scaled up (nearest neighbour) into the
	// background window when its dirty rectangles are copied.
	// MapFullResolution generalises it: with the interface enlarged to the
	// screen, the mix is drawn at the screen's own pixels and shown by the
	// SDL UI under the interface (aui_UI::SetMapLayer).
	sint32       GetSuperZoom() const { return m_superZoom; }
	bool         SetSuperZoom(sint32 factor);
	void         CheckMapScale();
	bool         HasMapLayer() const { return m_scaleNum != m_scaleDen; }
	aui_Surface *GetMixSurface() const;
	POINT        WindowToMapPoint(POINT point) const;
	sint32       MapToWindowLength(sint32 length) const;

	sint32 GetZoomLevel() const { return m_zoomLevel; }
	sint32 GetZoomTilePixelWidth() const { return m_zoomTilePixelWidth[m_zoomLevel];}
	sint32 GetZoomTilePixelHeight() const { return m_zoomTilePixelHeight[m_zoomLevel];}
	sint32 GetZoomTileGridHeight() const { return m_zoomTileGridHeight[m_zoomLevel]; }
	sint32 GetZoomTileHeadroom() const { return m_zoomTileHeadroom[m_zoomLevel]; }
	double GetZoomScale(sint32 level) const { return m_zoomTileScale[level]; }

	void UpdateAndClipMapViewRect(const RECT & rect);

protected:
    struct GridRect
    {
	    RECT		rect;
	    BOOL		dirty;
    };

	RECT   EnsureRectOverlapMap(const RECT & rect) const;
	void   CalculateZoomViewRectangle(sint32 zoomLevel, RECT &rectangle) const;
	sint32 GetZoomDisplayWidth() const;
	sint32 GetZoomDisplayHeight() const;

	void ZoomHitMask();

	void     ZoomUpdate(sint32 zoomLevel);
	COLORREF GetCityNameColorRef(bool fog, bool isRioting, bool drawQueueEmpty);
	RECT     DrawCityName(aui_Surface & surf, const MBCHAR * const name, const POINT & position, COLORREF colorRef,
				uint8 alpha);
	RECT     DrawCityIsCapitol(aui_Surface & surf, const POINT & position, Pixel16 color, uint8 alpha);
	RECT     DrawCitySleepingUnits(aui_Surface & surf, const POINT & position, Pixel16 color, uint8 alpha);
	RECT     DrawCityIsWatchful(aui_Surface & surf, const POINT & position, Pixel16 color, uint8 alpha);
	RECT     DrawCityPopulation(aui_Surface & surf, sint32 population, const RECT & rect, Pixel16 color, uint8 alpha);
	RECT     DrawCityNextPopulation(aui_Surface & surf, sint32 nextPopulation, const RECT & rect, Pixel16 color,
				uint8 alpha);
	RECT     DrawCityProductionIcon(aui_Surface & surf, sint32 population, const POINT & position, Pixel16 color,
				uint8 alpha);
	RECT     DrawCityBuildItemName(aui_Surface  & surf, const MBCHAR * const name, const POINT & position,
				COLORREF colorRef, uint8 alpha);
	RECT     DrawCityBuildItemTime(aui_Surface & surf, sint32 nextPopulation, const RECT & rect, Pixel16 color,
				uint8 alpha);
	RECT     DrawCityIcons(aui_Surface & surf, sint32 owner, bool fog, const RECT & outerCityRect, bool isBioInfected,
				bool isNanoInfected, bool isConverted, bool isFranchised, bool isInjoined, bool wasHappinessAttacked,
				sint32 bioInfectedOnwer, sint32 nanoInfectedOwner, sint32 convertedOwner, sint32 convertedLoss,
				sint32 franchiseOwner, sint32 franchiseLoss, sint32 injoinedOwner, sint32 happinessAttackOwner,
				bool hasAirport, bool isPollutionRisk, uint8 alpha);
	RECT     DrawCityEnslaved(aui_Surface & surf, const RECT & outerCityRect, uint32 slaveBits, bool unknown,
				uint8 alpha);
	//EMOD to add Civ4 Style Icons
	RECT     DrawCityReligionIcons(aui_Surface & surf, const MapPoint & pos, sint32 owner, const RECT & rect,
				bool hasReligionIcon, uint8 alpha);
	RECT     DrawCitySpecialIcons (aui_Surface & surf, const MapPoint & pos, sint32 owner, const RECT & rect,
				bool hasSpecialIcon, uint8 alpha);

	void     DrawClippedColorizedOverlay(Pixel16 * data, aui_Surface & surface, sint32 x, sint32 y, Pixel16 color,
				uint8 alpha);

	void     DrawNationalBorders(aui_Surface & surf, const MapPoint & pos);
	void     DrawColoredBorderEdge(aui_Surface & surf, const MapPoint & pos, Pixel16 color, uint32 borders,
				sint32 dashMode, sint32 indent);

	sint32 m_viewPlane;
	sint32	m_zoomLevel;
	sint32	m_zoomTilePixelWidth[k_MAX_ZOOM_LEVELS];
	sint32	m_zoomTilePixelHeight[k_MAX_ZOOM_LEVELS];
	sint32	m_zoomTileGridHeight[k_MAX_ZOOM_LEVELS];
	sint32	m_zoomTileHeadroom[k_MAX_ZOOM_LEVELS];
	double	m_zoomTileScale[k_MAX_ZOOM_LEVELS];
	void	(*m_zoomCallback)();

	void	CreateViewSurfaces(const RECT & viewRect);
	void	DeleteViewSurfaces();
	void	ScaleMixRect(const RECT & rect, aui_Surface * dest, aui_DirtyList * destList);
	void	RebuildView(sint32 factor, sint32 num, sint32 den);
	// Mix pixels per background window pixel: MixNum() / MixDen()
	sint32	MixNum() const { return m_scaleNum; }
	sint32	MixDen() const { return m_scaleDen * m_superZoom; }
	bool	IsMixScaled() const { return MixNum() != MixDen(); }

	sint32		m_superZoom;
	sint32		m_scaleNum;          // output pixels per interface pixel,
	sint32		m_scaleDen;          // 1/1 without the map layer
	aui_Surface	*m_superMix;
	RECT		m_fullViewRect;      // background window rect at super zoom 1
	RECT		m_fullViewport;      // g_backgroundViewport at super zoom 1

	bool				 m_isScrolling;

	aui_Surface		*m_surface;
	aui_Surface		*m_mapSurface;

	aui_Surface		*m_lockedSurface;
	uint8			*m_surfBase;
	sint32			m_surfWidth;
	sint32			m_surfHeight;
	sint32			m_surfPitch;
	BOOL			m_surfIsLocked;

	RECT			m_displayRect;
	RECT			m_surfaceRect;

	RECT			m_mapBounds;

private:
	// m_mapViewRect is const so that it can only be updated by UpdateAndClipMapViewRect
	const RECT		m_mapViewRect;

protected:
	double			m_scale;
	sint32			m_smoothOffsetX,m_smoothOffsetY;
	sint32			m_smoothLastX,m_smoothLastY;

	bool						m_overlayActive;
	TerrainImprovementRecord	*m_overlayRec;
	MapPoint					m_overlayPos;
	Pixel16						m_overlayColor;

	TILEHITMASK		m_tileHitMask[k_TILE_GRID_HEIGHT_1X * k_TILE_SCALE_MAX];

	TileSet			*m_tileSet;
	TileSet			*m_planeTileSets[k_MAX_MAP_PLANES];

	MapPoint		m_hiliteMouseTile;
	BOOL			m_drawHilite;

	void RedrawTileRegion();
	std::vector<RECT> m_tileRedrawRegions;

	aui_DirtyList	*m_mapDirtyList;
	aui_DirtyList	*m_mixDirtyList;
	aui_DirtyList	*m_oldMixDirtyList;
	Vision			*m_localVision;
	BOOL			m_nextPlayer;

	PLAYER_INDEX    m_oldPlayer;
	aui_BitmapFont	*m_font;
	MBCHAR			m_fortifyString[4];

	sint32			m_gridWidth;
	sint32			m_gridHeight;

	float			m_one_over_gridWidth;
	float			m_one_over_gridHeight;

	GridRect		**m_gridRects;

	RECT m_chatRect;

	// Box selection in progress (BeginBoxSelect): its start in logical
	// pixels relative to the background window.
	bool                  m_boxSelecting;
	POINT                 m_boxStart;

private:
	std::vector<const UnitActor *> m_unitShields;

	struct ArmyCaption
	{
		sint32 x, y;
		std::string text;
	};
	std::vector<ArmyCaption> m_armyCaptions;
	std::string MapLabel(const MBCHAR *name) const;

	void DrawUnfinishedPath(aui_Surface & surface, const Army & army);
	void DrawUnfinishedTurnCount(aui_Surface & surface, const Army & army);

	sint32 GetMinMapLeft()   const { return m_mapBounds.left   - (m_mapViewRect.right  - m_mapViewRect.left) / 2; }
	sint32 GetMaxMapRight()  const { return m_mapBounds.right  + (m_mapViewRect.right  - m_mapViewRect.left) / 2; }
	sint32 GetMinMapTop()    const { return m_mapBounds.top    - (m_mapViewRect.bottom - m_mapViewRect.top)  / 2; }
	sint32 GetMaxMapBottom() const { return m_mapBounds.bottom + (m_mapViewRect.bottom - m_mapViewRect.top)  / 2; }
};

#endif
