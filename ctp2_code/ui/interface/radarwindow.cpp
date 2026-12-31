//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Radar window (mini map)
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
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - Separate creation and display of the radar window for hotseat play.
// - Added Political map button (EPW July-6th 09
//- Added View capitol button (5-Jan-10 EPW)
//-Added view relations button (7-Jan-10 EPW)
//----------------------------------------------------------------------------

#include "c3.h"

#include "radarwindow.h"

#include "aui_ldl.h"
#include "c3ui.h"
#include "ctp2_button.h"
#include "ctp2_Static.h"
#include "ctp2_Window.h"
#include "ctp2_Switch.h"
#include "radarmap.h"
#include "gameinit.h"		// g_startHotseatGame
#include <algorithm>
#include "profileDB.h"         // MinimapPercent
#include "tiledmap.h"          // g_tiledMap: the zoom buttons
extern ProfileDB * g_theProfileDB;

ctp2_Window *g_radarWindow = NULL;


extern sint32		g_ScreenHeight;
extern sint32       g_ScreenWidth;
extern C3UI			*g_c3ui;
extern RadarMap		*g_radarMap;









void UnitsToggleButtonActionCallback
(
	aui_Control *control,
	uint32 action,
	uint32 data,
	Cookie cookie
)
{
	switch (action)
	{
	case AUI_SWITCH_ACTION_ON:
		g_radarMap->DisplayUnits( true );
		break;
	case AUI_SWITCH_ACTION_OFF:
		g_radarMap->DisplayUnits( false );
		break;
	}
}

void CitiesToggleButtonActionCallback
(
	aui_Control *control,
	uint32 action,
	uint32 data,
	Cookie cookie
)
{
	switch (action)
	{
	case AUI_SWITCH_ACTION_ON:
		g_radarMap->DisplayCities( true );
		break;
	case AUI_SWITCH_ACTION_OFF:
		g_radarMap->DisplayCities( false );
		break;
	}
}

void BordersToggleButtonActionCallback
(
	aui_Control *control,
	uint32 action,
	uint32 data,
	Cookie cookie
)
{
	switch (action)
	{
	case AUI_SWITCH_ACTION_ON:
		g_radarMap->DisplayBorders( true );
		break;
	case AUI_SWITCH_ACTION_OFF:
		g_radarMap->DisplayBorders( false );
		break;
	}
}

void TradeToggleButtonActionCallback(aui_Control *control,
	uint32 action, uint32 data, Cookie cookie)
{
	switch (action)
	{
	case AUI_SWITCH_ACTION_ON:
		g_radarMap->DisplayTrade( true );
		break;
	case AUI_SWITCH_ACTION_OFF:
		g_radarMap->DisplayTrade( false );
		break;
	}
}

void TerrainToggleButtonActionCallback(aui_Control *control,
	uint32 action, uint32 data, Cookie cookie)
{
	switch (action)
	{
	case AUI_SWITCH_ACTION_ON:
		g_radarMap->DisplayTerrain( true );
		break;
	case AUI_SWITCH_ACTION_OFF:
		g_radarMap->DisplayTerrain( false );
		break;
	}
}

// The - and + buttons: the map's zoom, as the keys and a pinch. They are
// switches as the buttons beside them (to look the same): each press, on or
// off, is a zoom (both states show the same icon).
void ZoomButtonActionCallback(aui_Control *control, uint32 action, uint32 data, Cookie cookie)
{
	if ((action != static_cast<uint32>(AUI_SWITCH_ACTION_ON) &&
	     action != static_cast<uint32>(AUI_SWITCH_ACTION_OFF)) || !g_tiledMap) return;

	if (cookie.m_voidPtr != nullptr)
	{
		if (g_tiledMap->CanZoomIn()) g_tiledMap->ZoomIn();
	}
	else
	{
		if (g_tiledMap->CanZoomOut()) g_tiledMap->ZoomOut();
	}
}

void MinimizeCallback(aui_Control *control, uint32 action, uint32 data, Cookie cookie)
{
	ctp2_Static *topBorder		= static_cast<ctp2_Static*>(aui_Ldl::GetObject(
		"RadarWindow.TopBorder"));

	switch(action) {
	case AUI_SWITCH_ACTION_ON:
		g_radarWindow->Move(0, g_ScreenHeight - topBorder->Height());
		break;
	case AUI_SWITCH_ACTION_OFF:
		g_radarWindow->Move(0, g_ScreenHeight - g_radarWindow->Height());
		break;
	}
}

void PoliticalToggleButtonActionCallback(aui_Control *control,
	uint32 action, uint32 data, Cookie cookie)
{
	switch (action)
	{
	case AUI_SWITCH_ACTION_ON:
		g_radarMap->DisplayPolitical( true );
		break;
	case AUI_SWITCH_ACTION_OFF:
		g_radarMap->DisplayPolitical( false );
		break;
	}
}

void CapitolsToggleButtonActionCallback(aui_Control *control,
	uint32 action, uint32 data, Cookie cookie)
{
	switch (action)
	{
	case AUI_SWITCH_ACTION_ON:
		g_radarMap->DisplayCapitols( true );
		break;
	case AUI_SWITCH_ACTION_OFF:
		g_radarMap->DisplayCapitols( false );
		break;
	}
}

void RelationsToggleButtonActionCallback(aui_Control *control,
	uint32 action, uint32 data, Cookie cookie)
{
	switch (action)
	{
	case AUI_SWITCH_ACTION_ON:
		g_radarMap->DisplayRelations( true );
		break;
	case AUI_SWITCH_ACTION_OFF:
		g_radarMap->DisplayRelations( false );
		break;
	}
}

// Not a persistent toggle: clicking it performs the reset immediately,
// then the switch snaps back off (GitHub #429).
void ResetCenterButtonActionCallback(aui_Control *control,
	uint32 action, uint32 data, Cookie cookie)
{
	if (action == AUI_SWITCH_ACTION_ON)
	{
		g_radarMap->ResetDisplayOffset();
		static_cast<ctp2_Switch *>(control)->SetState(false);
	}
}

sint32 radarwindow_Initialize()
{

	if(g_radarWindow)
		return(0);

	g_radarWindow = static_cast<ctp2_Window*>(
		 aui_Ldl::BuildHierarchyFromRoot("RadarWindow"));

	g_radarWindow->SetType(AUI_WINDOW_TYPE_SINKING);

	g_radarMap = static_cast<RadarMap*>(aui_Ldl::GetObject(
		"RadarWindow.RadarMap"));

	ctp2_Static *topBorder		= static_cast<ctp2_Static*>(aui_Ldl::GetObject(
		"RadarWindow.TopBorder"));

	radarwindow_Layout();
#if 0 // the layout, now radarwindow_Layout
	sint32 radarSize = g_ScreenHeight / 3;
	ctp2_Static *leftBorder		= static_cast<ctp2_Static*>(aui_Ldl::GetObject(
		"RadarWindow.LeftBorder"));
	ctp2_Static *rightBorder	= static_cast<ctp2_Static*>(aui_Ldl::GetObject(
		"RadarWindow.RightBorder"));
	ctp2_Static *bottomBorder	= static_cast<ctp2_Static*>(aui_Ldl::GetObject(
		"RadarWindow.BottomBorder"));

	sint32 topSize		= topBorder->Height();
	sint32 leftSize		= leftBorder->Width();
	sint32 rightSize	= rightBorder->Width();
	sint32 bottomSize	= bottomBorder->Height();

	if(g_ScreenWidth <= 800) {
		radarSize = 198 - (leftSize + rightSize);
	}

	g_radarWindow->Resize(leftSize + radarSize + rightSize,
		topSize + radarSize + bottomSize);


	g_radarWindow->Move(0, g_ScreenHeight - g_radarWindow->Height());

	topBorder->Resize(leftSize + radarSize + rightSize, topSize);
	leftBorder->Resize(leftSize, radarSize);
	rightBorder->Resize(rightSize, radarSize);
	bottomBorder->Resize(leftSize + radarSize + rightSize, bottomSize);

	leftBorder->Move(0, topSize);
	rightBorder->Move(leftSize + radarSize, topSize);
	bottomBorder->Move(0, topSize + radarSize);

	g_radarMap->Resize(radarSize, radarSize);
	g_radarMap->Move(leftSize, topSize);




#define k_RADAR_BUTTONS_PER_ROW 7

	sint32 childWidth = radarSize / k_RADAR_BUTTONS_PER_ROW;

	sint32 col = 0;
	sint32 row = 0;


	for(size_t childIndex = 0; childIndex < topBorder->NumChildren(); childIndex++) {

		aui_Region *child = topBorder->GetChildByIndex(childIndex);

		child->Resize(childWidth, child->Height());

		child->Move(leftSize + (childWidth * col), child->Y() + row * child->Height());
		col++;
		if(col >= k_RADAR_BUTTONS_PER_ROW) {
			col = 0;
			row++;
		}
	}
#endif

	ctp2_Switch *unitsButton	= static_cast<ctp2_Switch*>(aui_Ldl::GetObject(
		"RadarWindow.TopBorder.Button1"));
	ctp2_Switch *citiesButton	= static_cast<ctp2_Switch*>(aui_Ldl::GetObject(
		"RadarWindow.TopBorder.Button2"));
	ctp2_Switch *bordersButton	= static_cast<ctp2_Switch*>(aui_Ldl::GetObject(
		"RadarWindow.TopBorder.Button3"));
	ctp2_Switch *capitolsButton = static_cast<ctp2_Switch *>(aui_Ldl::GetObject(
		"RadarWindow.TopBorder.Button4"));
	ctp2_Switch *tradeButton = static_cast<ctp2_Switch *>(aui_Ldl::GetObject(
		"RadarWindow.TopBorder.Button5"));
	ctp2_Switch *terrainButton = static_cast<ctp2_Switch *>(aui_Ldl::GetObject(
	 	"RadarWindow.TopBorder.Button6"));
	ctp2_Switch *minimizeButton = static_cast<ctp2_Switch *>(aui_Ldl::GetObject(
		"RadarWindow.TopBorder.Button7"));
	ctp2_Switch *politicalButton = static_cast<ctp2_Switch *>(aui_Ldl::GetObject(
		"RadarWindow.TopBorder.Button8"));
	ctp2_Switch *relationsButton = static_cast<ctp2_Switch *>(aui_Ldl::GetObject(
		"RadarWindow.TopBorder.Button9"));
	ctp2_Switch *resetCenterButton = static_cast<ctp2_Switch *>(aui_Ldl::GetObject(
		"RadarWindow.TopBorder.Button10"));

	Assert(unitsButton);
	Assert(citiesButton);
	Assert(bordersButton);

	unitsButton->SetState( g_radarMap->IsDisplayUnits() );
	citiesButton->SetState( g_radarMap->IsDisplayCities() );
	bordersButton->SetState( g_radarMap->IsDisplayBorders() );
	tradeButton->SetState( g_radarMap->IsDisplayTrade());
	terrainButton->SetState( g_radarMap->IsDisplayTerrain());
	politicalButton->SetState( g_radarMap->IsDisplayPolitical());
	capitolsButton->SetState( g_radarMap->IsDisplayCapitols());
	relationsButton->SetState( g_radarMap->IsDisplayRelations());
	resetCenterButton->SetState( false ); // One-shot action, not a persisted toggle.

	unitsButton->SetActionFuncAndCookie(UnitsToggleButtonActionCallback, nullptr);
	citiesButton->SetActionFuncAndCookie(CitiesToggleButtonActionCallback, nullptr);
	bordersButton->SetActionFuncAndCookie(BordersToggleButtonActionCallback, nullptr);
	tradeButton->SetActionFuncAndCookie(TradeToggleButtonActionCallback, nullptr);
	terrainButton->SetActionFuncAndCookie(TerrainToggleButtonActionCallback, nullptr);
	minimizeButton->SetActionFuncAndCookie(MinimizeCallback, nullptr);
	politicalButton->SetActionFuncAndCookie(PoliticalToggleButtonActionCallback, nullptr);
	capitolsButton->SetActionFuncAndCookie(CapitolsToggleButtonActionCallback, nullptr);
	relationsButton->SetActionFuncAndCookie(RelationsToggleButtonActionCallback, nullptr);
	resetCenterButton->SetActionFuncAndCookie(ResetCenterButtonActionCallback, nullptr);

	ctp2_Switch *zoomOutButton = static_cast<ctp2_Switch *>(aui_Ldl::GetObject("RadarWindow.TopBorder.ZoomOut"));
	ctp2_Switch *zoomInButton  = static_cast<ctp2_Switch *>(aui_Ldl::GetObject("RadarWindow.TopBorder.ZoomIn"));
	if (zoomOutButton) zoomOutButton->SetActionFuncAndCookie(ZoomButtonActionCallback, nullptr);
	if (zoomInButton)  zoomInButton->SetActionFuncAndCookie(ZoomButtonActionCallback, (void *) 1);

	g_c3ui->AddWindow(g_radarWindow);

	if (g_startHotseatGame)
	{
		// Do not display map information before the user has pressed Ready.
		g_radarWindow->Hide();
	}

	return(0);
}

//----------------------------------------------------------------------------
// The minimap's size and layout: the map a MinimapPercent of the screen
// height (Graphics options; 33, a third, was the only size), its borders
// and buttons around it, at the bottom left, or only its title bar there
// when minimized. Called again when the size changes.
//----------------------------------------------------------------------------
void radarwindow_Layout()
{
	if (!g_radarWindow || !g_radarMap) return;

	ctp2_Static *topBorder		= static_cast<ctp2_Static*>(aui_Ldl::GetObject("RadarWindow.TopBorder"));
	ctp2_Static *leftBorder		= static_cast<ctp2_Static*>(aui_Ldl::GetObject("RadarWindow.LeftBorder"));
	ctp2_Static *rightBorder	= static_cast<ctp2_Static*>(aui_Ldl::GetObject("RadarWindow.RightBorder"));
	ctp2_Static *bottomBorder	= static_cast<ctp2_Static*>(aui_Ldl::GetObject("RadarWindow.BottomBorder"));
	ctp2_Switch *minimizeButton = static_cast<ctp2_Switch*>(aui_Ldl::GetObject("RadarWindow.TopBorder.Button7"));
	if (!topBorder || !leftBorder || !rightBorder || !bottomBorder) return;

	sint32 const topSize		= topBorder->Height();
	sint32 const leftSize		= leftBorder->Width();
	sint32 const rightSize		= rightBorder->Width();
	sint32 const bottomSize		= bottomBorder->Height();

	sint32 percent = g_theProfileDB ? g_theProfileDB->GetMinimapPercent() : 33;
	percent = std::min<sint32>(std::max<sint32>(percent, 15), 60);
	sint32 radarSize = g_ScreenHeight * percent / 100;
	if (g_ScreenWidth <= 800 && percent == 33) {
		radarSize = 198 - (leftSize + rightSize);
	}

	g_radarWindow->Resize(leftSize + radarSize + rightSize,
		topSize + radarSize + bottomSize);

	topBorder->Resize(leftSize + radarSize + rightSize, topSize);
	leftBorder->Resize(leftSize, radarSize);
	rightBorder->Resize(rightSize, radarSize);
	bottomBorder->Resize(leftSize + radarSize + rightSize, bottomSize);

	leftBorder->Move(0, topSize);
	rightBorder->Move(leftSize + radarSize, topSize);
	bottomBorder->Move(0, topSize + radarSize);

	g_radarMap->Resize(radarSize, radarSize);
	g_radarMap->Move(leftSize, topSize);

#define k_RADAR_BUTTONS_PER_ROW 7

	// The buttons in rows of seven over the map's width; the first row
	// where the ldl put the first button (remembered: the layout runs again).
	static sint32 s_buttonTop = -1;
	if (s_buttonTop < 0 && topBorder->NumChildren() > 0)
	{
		s_buttonTop = topBorder->GetChildByIndex(0)->Y();
	}
	sint32 const childWidth = radarSize / k_RADAR_BUTTONS_PER_ROW;
	sint32 col = 0;
	sint32 row = 0;
	for (size_t childIndex = 0; childIndex < topBorder->NumChildren(); childIndex++)
	{
		aui_Region *child = topBorder->GetChildByIndex(childIndex);
		child->Resize(childWidth, child->Height());
		child->Move(leftSize + (childWidth * col), s_buttonTop + row * child->Height());
		col++;
		if (col >= k_RADAR_BUTTONS_PER_ROW) {
			col = 0;
			row++;
		}
	}

	if (minimizeButton)
	{
		minimizeButton->Move(topBorder->Width() - minimizeButton->Width() - 15, minimizeButton->Y());
	}

	// - and + at the right of the second row, under the minimize button.
	aui_Region *zoomOut = static_cast<aui_Region *>(aui_Ldl::GetObject("RadarWindow.TopBorder.ZoomOut"));
	aui_Region *zoomIn  = static_cast<aui_Region *>(aui_Ldl::GetObject("RadarWindow.TopBorder.ZoomIn"));
	if (zoomOut && zoomIn)
	{
		sint32 const y = s_buttonTop + zoomIn->Height();
		zoomIn->Move(leftSize + childWidth * (k_RADAR_BUTTONS_PER_ROW - 1), y);
		zoomOut->Move(leftSize + childWidth * (k_RADAR_BUTTONS_PER_ROW - 2), y);
	}

	bool const minimized = minimizeButton && minimizeButton->GetState() != 0;
	g_radarWindow->Move(0, g_ScreenHeight - (minimized ? topSize : g_radarWindow->Height()));
	g_radarWindow->ShouldDraw(TRUE);
}

void radarwindow_Display(void)
{

	Assert(g_radarWindow != NULL);
	if(!g_radarWindow)
		return;

	g_radarWindow->Show();
}

sint32 radarwindow_Cleanup( void )
{

	if(g_radarWindow) {
		g_c3ui->RemoveWindow(g_radarWindow->Id());
		aui_Ldl::DeleteHierarchyFromRoot("RadarWindow");
	}

	g_radarWindow = NULL;
	g_radarMap = NULL;

	return(0);
}

void    radarwindow_Hide()
{
	if(!g_radarWindow->IsHidden()) {
		g_radarWindow->Hide();
	}
}

void    radarwindow_Show()
{
	if(g_radarWindow->IsHidden()) {
		g_radarWindow->Show();
	}
}

void radarwindow_Toggle()
{
	if(g_radarWindow->IsHidden()) {
		g_radarWindow->Show();
	} else {
		g_radarWindow->Hide();
	}
}
