//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Behaviour of the National Management dialog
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
// - Added extra checks on the rush buy code to fix the infinite rush buy bug,
//   and also altered the code that adds up the total rush buy cost so that
//   it displays the correct value.  John Bytheway, late 2003
// - Disabled rush buy button when it is not the players turn by John Bytheway.
// - No rush buy costs are displayed if all selected items are capitalization
//   or infrastructure, by Martin Gühmann.
// - No turn numbers aren't shown anymore in the listbox if the build item is
//   infrastructure or capitalization, by Martin Gühmann.
// - Rush buy button is disabled when it is not the players turn,
//   by Martin Gühmann.
// - #01 Added a third tab to the dialog that shows the number of experts and
//   military units in each city.
//   (L. Hirth 6/2004)
// - #02 // #02 Fixed sorting sequence for governor type in status tab
//   (L. Hirth 7/2004)
// - Net food and net production are now displayed instead of gross food and
//   gross production. So it is done for science and gold. This helps the
//   player better to know how much food is needed, as a negative amount is
//   displayed if the city starves. Gold is now displayed in red if it is
//   critical. - April 6th 2005 Martin Gühmann
// - Added City Manager button and functions callback. - July 24th 2005 Martin Gühmann
// - National Manager window will always be displayed on top of other
//   windows when activated. - July 24th 2005 Martin Gühmann
// - Corrected crashes with mods.
// - Replaced old const database by new one. (5-Aug-2007 Martin Gühmann)
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "NationalManagementDialog.h"

#include <climits>

#include "aui_ldl.h"
#include "aui_bitmapfont.h"
#include <algorithm>
#include <cwctype>
#if defined(__AUI_USE_SDL__)
#include <SDL2/SDL.h>
#endif
#include "BuildingRecord.h"
#include "BuildListSequenceRecord.h"
#include "c3ui.h"
#include "CityControlPanel.h"
#include "citydata.h"
#include "ctp2_button.h"
#include "ctp2_dropdown.h"
#include "ctp2_listbox.h"
#include "ctp2_listitem.h"
#include "ctp2_Static.h"
#include "ctp2_Window.h"
#include "ctp2_Tab.h"

#include "GameEventManager.h"
#include "MessageBoxDialog.h"
#include "player.h"
#include "SelItem.h"
#include "StrDB.h"
#include "UnitRecord.h"
#include "WonderRecord.h"
#include "EditQueue.h"
#include "citywindow.h"

#include "colorset.h"                   // g_colorSet
#include "ConstRecord.h"                // g_theConstDB
#include "director.h"
#include "network.h"
#include "Globals.h"

extern C3UI *g_c3ui;

class BuildQueueDropdownItem {
public:

	BuildQueueDropdownItem(uint32 category, sint32 type) {
		m_category = category;
		m_type = type;
	}

	uint32 m_category;

	sint32 m_type;
};

static const sint32 k_NMD_RES_CITY_NAME     = 0;
static const sint32 k_NMD_RES_POPULATION    = 1;
static const sint32 k_NMD_RES_HAPPINESS     = 2;
static const sint32 k_NMD_RES_FOOD          = 3;
static const sint32 k_NMD_RES_PRODUCTION    = 4;
static const sint32 k_NMD_RES_GOLD          = 5;
static const sint32 k_NMD_RES_SCIENCE       = 6;
static const sint32 k_NMD_RES_POLLUTION     = 7;
static const sint32 k_NMD_RES_CRIME         = 8;
static const sint32 k_NMD_RES_CONVERSION    =  9;
static const sint32 k_NMD_RES_FRANCHISE     = 10;
static const sint32 k_NMD_STAT_CITY_NAME    = 0;
static const sint32 k_NMD_STAT_MAYOR        = 1;
static const sint32 k_NMD_STAT_PRIORITY     = 2;
static const sint32 k_NMD_STAT_BUILDING     = 3;
static const sint32 k_NMD_STAT_TIME         = 4;
static const sint32 k_NMD_STAT_RUSH_COST    = 5;
static const sint32 k_NMD_STAT_DEPTH        = 6;
static const sint32 k_NMD_SPEC_CITY_NAME    = 0;
static const sint32 k_NMD_SPEC_POPULATION   = 1;
static const sint32 k_NMD_SPEC_WORKER       = 2;
static const sint32 k_NMD_SPEC_SLAVE        = 3;
static const sint32 k_NMD_SPEC_ENTERTAINER  = 4;
static const sint32 k_NMD_SPEC_FARMER       = 5;
static const sint32 k_NMD_SPEC_LABORER      = 6;
static const sint32 k_NMD_SPEC_MERCHANT     = 7;
static const sint32 k_NMD_SPEC_SCIENTIST    = 8;
static const sint32 k_NMD_SPEC_COMBAT_UNITS = 9;

NationalManagementDialog *g_nationalManagementDialog = NULL;

// A selected row can outlive its city or a change of ownership.
static CityData *GetOwnedCityData(const Unit &city)
{
	if (!city.IsValid() || !city.IsCity() || city.GetOwner() != g_selected_item->GetVisiblePlayer()) {
		return NULL;
	}
	return city.GetCityData();
}

static sint32 GetQueueDepth(CityData &city)
{
	sint32 const count = city.GetBuildQueue()->GetLen();
	// These orders run indefinitely only while there is no order behind them.
	if (count == 1 && (city.IsBuildingCapitalization() || city.IsBuildingInfrastructure()))
		return INT_MAX;

	return count;
}

static sint32 GetRushBuyCost(const Unit &city)
{
	CityData *data = GetOwnedCityData(city);
	if (!data || !data->GetBuildQueue()->GetHead() || data->AlreadyBoughtFront()
	    || data->IsBuildingCapitalization() || data->IsBuildingInfrastructure())
		return 0;

	sint32 const cost = data->GetOvertimeCost();
	return cost > 0 ? cost : 0;
}

void NationalManagementDialog::Open()
{

	if(!g_nationalManagementDialog) {
		g_nationalManagementDialog = new NationalManagementDialog;
	}

	g_nationalManagementDialog->Show();

	g_nationalManagementDialog->UpdateResourceList();
	g_nationalManagementDialog->UpdateStatusList();
	g_nationalManagementDialog->UpdateSpecialistList();
	g_nationalManagementDialog->UpdateBuildQueue();
	g_nationalManagementDialog->UpdateGovernor();
	g_nationalManagementDialog->UpdateRushBuy();

	if (!g_nationalManagementDialog->m_resourceList->IsHidden()) {
		g_nationalManagementDialog->UpdateMainButtons(g_nationalManagementDialog->m_resourceList);
	} else if (!g_nationalManagementDialog->m_statusList->IsHidden()) {
		g_nationalManagementDialog->UpdateMainButtons(g_nationalManagementDialog->m_statusList);
	} else if (g_nationalManagementDialog->m_specialistList &&
			   !g_nationalManagementDialog->m_specialistList->IsHidden()
			  )
	{
		g_nationalManagementDialog->UpdateMainButtons(g_nationalManagementDialog->m_specialistList);
	}
}

void NationalManagementDialog::Close()
{

	if(g_nationalManagementDialog)
		g_nationalManagementDialog->Hide();
}

void NationalManagementDialog::Cleanup()
{

	if(g_nationalManagementDialog) {
		if(!g_nationalManagementDialog->m_window->IsHidden())
			g_nationalManagementDialog->Hide();

		aui_Ldl::DeleteHierarchyFromRoot("CityStatusWin");
	}

	delete g_nationalManagementDialog;
	g_nationalManagementDialog = NULL;
}

bool NationalManagementDialog::IsShown()
{
	if (!g_nationalManagementDialog) {
		return false;
	} else {
		return  !g_nationalManagementDialog->m_window->IsHidden();
	}
}

//----------------------------------------------------------------------------
//
// Name       : NationalManagementDialog::NationalManagementDialog()
//
// Description: Creates the National Management Window (Constructor)
//
//
// Parameters : -
//
// Globals    : -
//
// Returns    : -
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
NationalManagementDialog::NationalManagementDialog() :
//
// Create the Elements of the dialog
//
m_window(static_cast<ctp2_Window*>(aui_Ldl::BuildHierarchyFromRoot(
	"CityStatusWin"))),
m_closeButton(static_cast<ctp2_Button*>(aui_Ldl::GetObject(
	"CityStatusWin.CloseButton"))),
m_resourceList(static_cast<ctp2_ListBox*>(aui_Ldl::GetObject(
	"CityStatusWin.TabGroup.Tab1.TabPanel.ResourceList"))),
m_statusList(static_cast<ctp2_ListBox*>(aui_Ldl::GetObject(
	"CityStatusWin.TabGroup.Tab2.TabPanel.StatusList"))),

m_specialistList(static_cast<ctp2_ListBox*>(aui_Ldl::GetObject(
	"CityStatusWin.TabGroup.Tab3.TabPanel.SpecialistList"))),

m_governorToggle(static_cast<ctp2_Button*>(aui_Ldl::GetObject(
	"CityStatusWin.TabGroup.Tab2.TabPanel.GovernorSelect.Toggle"))),
m_governorDropDown(static_cast<ctp2_DropDown*>(aui_Ldl::GetObject(
	"CityStatusWin.TabGroup.Tab2.TabPanel.GovernorSelect.Pulldown"))),

m_rushBuyButton(static_cast<ctp2_Button*>(aui_Ldl::GetObject(
	"CityStatusWin.TabGroup.Tab2.TabPanel.RushBuyButton"))),
m_rushBuyValue(static_cast<ctp2_Static*>(aui_Ldl::GetObject(
	"CityStatusWin.TabGroup.Tab2.TabPanel.RushBuyValue"))),
m_buildQueueButton(static_cast<ctp2_Button*>(aui_Ldl::GetObject(
	"CityStatusWin.BuildQueueButton"))),
m_cityManagerButton(static_cast<ctp2_Button*>(aui_Ldl::GetObject(
	"CityStatusWin.CityManagerButton"))),
m_disbandButton(static_cast<ctp2_Button*>(aui_Ldl::GetObject(
	"CityStatusWin.DisbandButton"))),
m_statusTab(static_cast<ctp2_Tab*>(aui_Ldl::GetObject(
	"CityStatusWin.TabGroup.Tab2"))),
m_resourceTab(static_cast<ctp2_Tab*>(aui_Ldl::GetObject(
	"CityStatusWin.TabGroup.Tab1"))),
m_specialistTab(static_cast<ctp2_Tab*>(aui_Ldl::GetObject(
	"CityStatusWin.TabGroup.Tab3"))),
m_searchButton(static_cast<ctp2_Button*>(aui_Ldl::GetObject("CityStatusWin.SearchButton"))),
m_titleBar(static_cast<ctp2_Static*>(aui_Ldl::GetObject("CityStatusWin.Background.TitleBar"))),
m_searching(false)
{
	g_c3ui->AddWindow(m_window);

	Assert(m_closeButton);
	Assert(m_resourceList);
	Assert(m_statusList);
	Assert(m_governorToggle);
	Assert(m_governorDropDown);

	Assert(m_rushBuyButton);
	Assert(m_rushBuyValue);
	m_rushBuyColor = m_rushBuyValue->GetTextColor();
	Assert(m_buildQueueButton);
	Assert(m_disbandButton);

	m_resourceList->SetFollowSelectionOnSort(true);
	m_statusList->SetFollowSelectionOnSort(true);
	m_resourceList->SetMultiSelect(true);       // Allow the selection of multiple
	m_statusList->SetMultiSelect(true);         // items in the lists

	m_resourceList->RestoreSortPreference("SortCityResources");
	m_statusList->RestoreSortPreference("SortCityStatus");

	if (m_searchButton && m_titleBar)
	{
		m_searchButton->TextReloadFont();
		m_searchButton->SetActionFuncAndCookie(SearchCallback, this);
	}

	m_closeButton->SetActionFuncAndCookie(CloseButtonActionCallback, this);
	m_statusList->SetActionFuncAndCookie(StatusListSelectActionCallback, this);
	m_governorToggle->SetActionFuncAndCookie(ToggleGovernorButtonActionCallback, this);
	m_governorDropDown->SetActionFuncAndCookie(SelectGovernorActionCallback, this);

	m_rushBuyButton->SetActionFuncAndCookie(RushBuyButtonActionCallback, this);
	m_buildQueueButton->SetActionFuncAndCookie(BuildQueueButtonActionCallback, this);
	if(m_cityManagerButton){
		m_cityManagerButton->SetActionFuncAndCookie(CityManagerButtonActionCallback, this);
	}
	m_disbandButton->SetActionFuncAndCookie(DisbandButtonActionCallback, this);
	m_resourceList->SetActionFuncAndCookie(ResourceListSelectActionCallback, this);

	m_resourceTab->SetActionFuncAndCookie(TabActionCallback, this);
	m_statusTab->SetActionFuncAndCookie(TabActionCallback, this);

	// The new specialist Tab may not be present in Mods.
	if (m_specialistList)
	{
		m_specialistList->SetFollowSelectionOnSort(true);
		m_specialistList->SetMultiSelect(true);
		m_specialistList->RestoreSortPreference("SortCitySpecialists");
		m_specialistList->SetActionFuncAndCookie(SpecialistListSelectActionCallback, this);
	}

	if (m_specialistTab)
	{
		m_specialistTab->SetActionFuncAndCookie(TabActionCallback, this);
	}

	m_governorDropDown->Clear();

	for(sint32 governorIndex = 0; governorIndex <
		g_theBuildListSequenceDB->NumRecords(); governorIndex++) {

		ctp2_ListItem *listItem = static_cast<ctp2_ListItem*>(
			aui_Ldl::BuildHierarchyFromRoot("NationalGovernorListItem"));

		ctp2_Static *label = static_cast<ctp2_Static*>(
			listItem->GetChildByIndex(0));
		label->SetText(
			g_theBuildListSequenceDB->Get(
			governorIndex)->GetNameText());

		m_governorDropDown->AddItem(listItem);
	}
	m_mirroring = false;
}

//----------------------------------------------------------------------------
//
// Name       : NationalManagementDialog::Show
//
// Description: Shows the National Manager window
//
// Parameters : -
//
// Globals    : -
//
// Returns    : -
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
void NationalManagementDialog::Show()
{
	g_c3ui->AddWindow(m_window);
	if(m_window->Show() == AUI_ERRCODE_OK){
		g_c3ui->BringWindowToTop(m_window);
	}
}

void NationalManagementDialog::Hide()
{
	if (m_searching)
	{
		m_searching = false;
		m_search.clear();
		m_originalSelection.clear();
		UpdateSearchTitle();
	}
	m_window->Hide();
	g_c3ui->RemoveWindow(m_window->Id());
}

void NationalManagementDialog::UpdateCity(const Unit & city)
{
	// Open rebuilds the city lists after the manager has been hidden.
	if (IsShown()) {
		NationalManagementDialog * dialog = g_nationalManagementDialog;
		for (sint32 i = 0; i < dialog->m_statusList->NumItems(); i++) {
			Unit listCity = GetCityAtIndex(dialog->m_statusList, i);
			if (listCity == city) {
				dialog->UpdateStatusItem(
						reinterpret_cast<ctp2_ListItem*>(dialog->m_statusList->GetItemByIndex(i)), city);
			}
		}
		g_nationalManagementDialog->UpdateRushBuy();
	}
}

void NationalManagementDialog::RefreshBuildQueues()
{
	if (!IsShown() || !g_selected_item)
		return;

	// The Build Manager can edit several cities before returning to this list.
	// Keep the rows so the selected cities survive the refresh.
	NationalManagementDialog *dialog = g_nationalManagementDialog;
	ctp2_ListBox *list = dialog->m_statusList;
	for (sint32 i = 0; i < list->NumItems(); ++i)
	{
		Unit const city = GetCityAtIndex(list, i);
		if (!GetOwnedCityData(city))
			return;

		dialog->UpdateStatusItem(static_cast<ctp2_ListItem *>(list->GetItemByIndex(i)), city);
	}

	if (list->GetSortColumn() == k_NMD_STAT_DEPTH)
	{
		list->SortByColumn(k_NMD_STAT_DEPTH, list->GetSortAscending());
		if (list->GetSelectedList()->L() == 1)
			list->EnsureItemVisible(list->GetSelectedItemIndex());
	}
	dialog->UpdateRushBuy();
}

void NationalManagementDialog::Update()
{
	UpdateResourceList();
	UpdateStatusList();
	UpdateSpecialistList();

}

ctp2_ListBox *NationalManagementDialog::VisibleCityList() const
{
	if (!m_resourceList->IsHidden()) return m_resourceList;
	if (!m_statusList->IsHidden()) return m_statusList;
	return m_specialistList && !m_specialistList->IsHidden() ? m_specialistList : NULL;
}

std::vector<uint32> NationalManagementDialog::SelectedCities() const
{
	std::vector<uint32> cities;
	ctp2_ListBox *list = VisibleCityList();
	if (list)
	{
		tech_WLList<sint32> *selection = list->GetSelectedList();
		for (uint32 i = 0; i < selection->L(); ++i)
			cities.push_back(GetCityAtIndex(list, selection->GetAtIndex(i)).m_id);
	}
	return cities;
}

static wchar_t FoldCityLetter(wchar_t letter)
{
#ifdef WIN32
	CharLowerBuffW(&letter, 1);
	return letter;
#else
	return std::towlower(letter);
#endif
}

bool NationalManagementDialog::MatchesSearch(const Unit &city) const
{
	if (m_search.empty()) return true;
	const MBCHAR *name = city.GetCityData()->GetName();
	const MBCHAR *end = name + strlen(name);
	aui_BitmapFont *font = m_searchButton->GetTextFont();
	return std::search(name, end, m_search.begin(), m_search.end(),
		[font](uint8 a, uint8 b) {
			return FoldCityLetter(font->GetCharacterCode(a)) == FoldCityLetter(font->GetCharacterCode(b));
		}) != end;
}

void NationalManagementDialog::SearchCallback(aui_Control *, uint32 action, uint32, Cookie cookie)
{
	NationalManagementDialog *dialog = static_cast<NationalManagementDialog *>(cookie.m_voidPtr);
	if (action == AUI_BUTTON_ACTION_EXECUTE && dialog->m_searchButton->GetTextFont())
		dialog->ToggleSearch();
}

void NationalManagementDialog::ToggleSearch()
{
	if (!m_searching)
	{
		m_originalSelection = SelectedCities();
		m_searching = true;
		UpdateSearchTitle();
	}
	else
	{
		m_searching = false;
		m_search.clear();
		UpdateSearch();
		m_originalSelection.clear();
	}
}

void NationalManagementDialog::UpdateSearchTitle()
{
	const MBCHAR *label = g_theStringDB->GetNameStr("str_ldl_Search");
	m_searchButton->SetText(m_searching ? g_theStringDB->GetNameStr("str_ldl_Clear") : label);
	if (m_searching)
	{
		char count[48];
		snprintf(count, sizeof(count), "|   (%d / %d)", m_resourceList->NumItems(),
		         g_player[g_selected_item->GetVisiblePlayer()]->GetAllCitiesList()->Num());
		std::string text = std::string(label) + "   " + m_search + count;
		aui_BitmapFont *font = m_titleBar->GetTextFont();
		for (size_t start = 1; font && start < m_search.size()
		     && font->GetStringWidth(text.c_str()) > m_titleBar->Width() - 32; ++start)
			text = std::string(label) + "   ..." + m_search.substr(start) + count;
		m_titleBar->SetText(text.c_str());
	}
	else
		m_titleBar->SetText(g_theStringDB->GetNameStr("str_ldl_NATIONAL_DIALOG_TITLE"));

	// The title is transparent. Repaint the marble underneath the previous query.
	m_window->ShouldDraw();
}

void NationalManagementDialog::UpdateSearch()
{
	// Row numbers change with each edit and each tab has its own sort order.
	const std::vector<uint32> selection = m_search.empty() ? m_originalSelection : SelectedCities();
	m_mirroring = true;
	Update();
	ctp2_ListBox *list = VisibleCityList();
	if (list)
	{
		for (sint32 i = 0; i < list->NumItems(); ++i)
		{
			const uint32 id = GetCityAtIndex(list, i).m_id;
			if (std::find(selection.begin(), selection.end(), id) != selection.end())
				list->SelectItem(i);
		}
		if (!list->GetSelectedItem() && !m_search.empty() && list->NumItems())
			list->SelectItem(static_cast<sint32>(0));
	}
	m_mirroring = false;
	if (list)
	{
		if (list->GetSelectedItem())
		{
			list->EnsureItemVisible(list->GetSelectedItemIndex());
			MirrorSelectedCities();
		}
		UpdateMainButtons(list);
	}
	UpdateGovernor();
	UpdateBuildQueue();
	UpdateRushBuy();
	UpdateSearchTitle();
}

void NationalManagementDialog::SelectResult(sint32 index)
{
	ctp2_ListBox *list = VisibleCityList();
	if (!list || index < 0 || index >= list->NumItems())
		return;

	m_mirroring = true;
	const BOOL force = list->SetForceSelect(FALSE);
	while (list->GetSelectedList()->L())
		list->DeselectItem(list->GetSelectedItemIndex());
	list->SetForceSelect(force);
	m_mirroring = false;
	list->SelectItem(index);
	list->EnsureItemVisible(index);
	UpdateGovernor();
	UpdateBuildQueue();
	UpdateRushBuy();
}

bool NationalManagementDialog::HandleSearchKey(const aui_Window *window, uint32 key, bool textInput)
{
	NationalManagementDialog *dialog = g_nationalManagementDialog;
	// Older layouts need not have the optional search control.
	if (!dialog || !window || window != dialog->m_window || window->IsHidden() || window->IsDisabled()
	    || !dialog->m_searchButton || !dialog->m_titleBar || !dialog->m_searchButton->GetTextFont())
		return false;

	// Rebuilding a list while a row owns the mouse would delete the active row.
	if (aui_Control::GetMouseOwnership())
		return dialog->m_searching;

	if ((!textInput && key == '\t' + 128) || (dialog->m_searching && key == VK_ESCAPE))
	{
		dialog->ToggleSearch();
		return true;
	}
	if (!dialog->m_searching)
		return false;

	ctp2_ListBox *list = dialog->VisibleCityList();
	if (!list) return true;
	if (!textInput)
	{
#if defined(__AUI_USE_SDL__)
		if (key == SDLK_UP + 256) key = VK_UP + 256;
		if (key == SDLK_DOWN + 256) key = VK_DOWN + 256;
#endif
		if (key == VK_UP + 256 || key == VK_DOWN + 256)
		{
			const sint32 current = list->GetSelectedItemIndex();
			const sint32 step = key == VK_UP + 256 ? -1 : 1;
			dialog->SelectResult(current < 0 ? (step < 0 ? list->NumItems() - 1 : 0) : current + step);
			return true;
		}
		if (key == '\r' + 128)
		{
			if (list->GetSelectedList()->L() == 1 && !(g_network.IsClient() && g_network.GetSensitiveUIBlocked()))
			{
				Unit city = GetSelectedCity();
				if (city.IsValid() && city.IsCity() && city.GetOwner() == g_selected_item->GetVisiblePlayer())
					CityWindow::Display(city);
			}
			return true;
		}
		if (key == VK_BACK || key == VK_BACK + 128)
		{
			if (!dialog->m_search.empty())
			{
				dialog->m_search.pop_back();
				dialog->UpdateSearch();
			}
			return true;
		}
		// SDL sends digits on key down when text input is inactive.
		if (key < '0' || key > '9') return true;
	}

	if (key < ' ' || key == 127 || dialog->m_search.size() >= 32)
		return true;
#if defined(__AUI_USE_DIRECTX__)
	const char byte = static_cast<char>(key);
	wchar_t ch;
	if (MultiByteToWideChar(CP_ACP, 0, &byte, 1, &ch, 1) != 1)
		return true;
	key = ch;
#endif
	// SDL delivers Unicode. Match the bytes the player actually sees in this language.
	aui_BitmapFont *font = dialog->m_searchButton->GetTextFont();
	for (uint32 i = 32; i < 256; ++i)
	{
		if (font->GetCharacterCode(static_cast<uint8>(i)) == key)
		{
			dialog->m_search.push_back(static_cast<char>(i));
			dialog->UpdateSearch();
			break;
		}
	}
	return true;
}

void NationalManagementDialog::UpdateResourceList()
{

	m_resourceList->Clear();
	m_resourceList->BuildListStart();

	UnitDynamicArray *cityList =
		g_player[g_selected_item->GetVisiblePlayer()]->GetAllCitiesList();

	for(sint32 cityIndex = 0; cityIndex < cityList->Num(); cityIndex++) {

		Unit city = cityList->Get(cityIndex);

		if (MatchesSearch(city))
			m_resourceList->AddItem(CreateResourceItem(city));
	}

	m_resourceList->BuildListEnd();
}

void NationalManagementDialog::UpdateStatusList()
{

	m_statusList->Clear();
	m_statusList->BuildListStart();

	UnitDynamicArray *cityList =
		g_player[g_selected_item->GetVisiblePlayer()]->GetAllCitiesList();

	for(sint32 cityIndex = 0; cityIndex < cityList->Num(); cityIndex++) {

		Unit city = cityList->Get(cityIndex);

		if (MatchesSearch(city))
			m_statusList->AddItem(CreateStatusItem(city));
	}

	m_statusList->BuildListEnd();
}

//----------------------------------------------------------------------------
//
// Name       : NationalManagementDialog::UpdateSpecialistList
//
// Description: Fills the list of the specialist tabs
//
// Parameters : -
//
// Globals    : -
//
// Returns    : -
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
void NationalManagementDialog::UpdateSpecialistList()
{
	if (m_specialistList)
	{
		m_specialistList->Clear();
		m_specialistList->BuildListStart();

		UnitDynamicArray * cityList =
			g_player[g_selected_item->GetVisiblePlayer()]->GetAllCitiesList();

		for (sint32 cityIndex = 0; cityIndex < cityList->Num(); cityIndex++)
		{
			Unit city = cityList->Get(cityIndex);
			if (MatchesSearch(city))
				m_specialistList->AddItem(CreateSpecialistItem(city));
		}

		m_specialistList->BuildListEnd();
	}
}

void NationalManagementDialog::UpdateGovernor()
{
	bool governorStatus = false;

	sint32 governorPriority = -1;

	tech_WLList<sint32> *selectedList = m_statusList->GetSelectedList();
	if (selectedList->L() < 1)
	{
		m_governorToggle->SetText("");
		m_governorToggle->Enable(FALSE);
		m_governorDropDown->SetSelectedItem(governorPriority);
		m_governorDropDown->Enable(FALSE);
		return;
	}
	else {
		m_governorToggle->Enable(TRUE);
	}

	for (uint32 selectIndex = 0; selectIndex < selectedList->L(); selectIndex++)
	{
		CityData * cityData = GetCityAtIndex(m_statusList, selectedList->GetAtIndex(selectIndex)).GetCityData();
		if (selectIndex == 0)
		{
			governorStatus = cityData->GetUseGovernor();
			governorPriority = cityData->GetBuildListSequenceIndex();
		}
		else
		{
			governorStatus = governorStatus && cityData->GetUseGovernor();
			if( cityData->GetBuildListSequenceIndex() != governorPriority ) {
				governorPriority = -1;
			}
		}
	}

	if (governorStatus)
	{
		m_governorDropDown->SetSelectedItem(governorPriority);
		m_governorDropDown->Enable(TRUE);
		m_governorToggle->SetText("X");
	}
	else
	{
		m_governorDropDown->SetSelectedItem(-1);
		m_governorDropDown->Enable(FALSE);
		m_governorToggle->SetText("");
	}
}

void NationalManagementDialog::UpdateBuildQueue()
{
#if 0

	for(sint32 index = 0; index <
		m_buildDropDown->GetListBox()->NumItems(); index++) {

		ctp2_ListItem *item =
			static_cast<ctp2_ListItem*>(
			m_buildDropDown->GetListBox()->GetItemByIndex(index));

		if(item) {

			delete static_cast<BuildQueueDropdownItem*>(item->GetUserDataPtr());

			item->SetUserData((void*)NULL);
		}
	}

	m_buildDropDown->BuildListStart();

	m_buildDropDown->Clear();

	for(index = 0; index < g_theUnitDB->NumRecords(); index++) {
		if(CanBuild(k_GAME_OBJ_TYPE_UNIT, index))
			m_buildDropDown->AddItem(
			CreateBuildQueueItem(k_GAME_OBJ_TYPE_UNIT, index));
	}

	for(index = 0; index < g_theBuildingDB->NumRecords(); index++) {
		if(CanBuild(k_GAME_OBJ_TYPE_IMPROVEMENT, index))
			m_buildDropDown->AddItem(
			CreateBuildQueueItem(k_GAME_OBJ_TYPE_IMPROVEMENT, index));
	}

	for(index = 0; index < g_theWonderDB->NumRecords(); index++) {
		if(CanBuild(k_GAME_OBJ_TYPE_WONDER, index))
			m_buildDropDown->AddItem(
			CreateBuildQueueItem(k_GAME_OBJ_TYPE_WONDER, index));
	}

	m_buildDropDown->BuildListEnd();

	tech_WLList<sint32> *selectedList = m_statusList->GetSelectedList();

	if(selectedList->L() < 1) {
		m_buildDropDown->Enable(FALSE);
	} else {
		m_buildDropDown->Enable(TRUE);
	}
#endif
}

//----------------------------------------------------------------------------
//
// Name       : NationalManagementDialog::UpdateRushBuy
//
// Description: Updates the status of the rush buy button, and calculates
//              the costs of all selected items.
//
// Parameters : -
//
// Globals    : -
//
// Returns    : -
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
void NationalManagementDialog::UpdateRushBuy()
{
	sint32 rushBuyTotal = 0;

	tech_WLList<sint32> * selectedList = m_statusList->GetSelectedList();

	for(uint32 selectIndex = 0; selectIndex < selectedList->L(); selectIndex++)
	{
		Unit city = GetCityAtIndex(m_statusList, selectedList->GetAtIndex(selectIndex));
		rushBuyTotal += GetRushBuyCost(city);
	}

	// Extra conditions to prevent buying out of turn.
	sint32 const player = g_selected_item->GetVisiblePlayer();

	m_rushBuyButton->Enable(
			(rushBuyTotal > 0)
			&& (rushBuyTotal <= g_player[player]->GetGold())
			&& (player == g_selected_item->GetCurPlayer()));

	m_rushBuyValue->SetTextColor(rushBuyTotal > 0 && rushBuyTotal > g_player[player]->GetGold()
		? g_colorSet->GetColorRef(COLOR_RED) : m_rushBuyColor);
	if (rushBuyTotal <= 0)
	{
		m_rushBuyValue->SetText("---");
	}
	else
	{
		static MBCHAR stringBuffer[32];
		sprintf(stringBuffer, "%d", rushBuyTotal);
		m_rushBuyValue->SetText(stringBuffer);
	}
}

ctp2_Static *NationalManagementDialog::GetListItemColumn(ctp2_ListItem *item,
														 sint32 column)
{
	return(static_cast<ctp2_Static*>(item->GetChildByIndex(column)));
}

ctp2_ListItem *NationalManagementDialog::CreateResourceItem(const Unit &city)
{

	ctp2_ListItem *item = static_cast<ctp2_ListItem*>(
		aui_Ldl::BuildHierarchyFromRoot("NationalResourceListItem"));

	Assert(item);
	if(!item)
		return(NULL);

	item->SetUserData(city.m_id);

	item->SetCompareCallback(CompareResources);

	UpdateResourceItem(item, city);

	return(item);
}

void NationalManagementDialog::UpdateResourceItem(ctp2_ListItem * item, const Unit & city)
{
	if (!city.IsValid()) {
		return;
	}
	CityData projectedCity(city.GetCityData());
	projectedCity.ProcessAllResources();
	CityData * cityData = &projectedCity;
	const COLORREF colorNorm = g_colorSet->GetColorRef(COLOR_BLACK);
	const COLORREF colorCritical = g_colorSet->GetColorRef(COLOR_RED);

	static MBCHAR stringBuffer[32];

	BOOL cityCritical = false;

	if(ctp2_Static *column = GetListItemColumn(item, k_NMD_RES_POPULATION)) {
		sint32 population = 0;
		cityData->GetPop(population);
		sprintf(stringBuffer, "%d", population);
		column->SetText(stringBuffer);
		column->SetTextColor(colorNorm);
	}

	if(ctp2_Static *column = GetListItemColumn(item, k_NMD_RES_HAPPINESS)) {
		sint32 happiness = static_cast<sint32>(cityData->GetHappiness());
		sprintf(stringBuffer, "%d", happiness);
		column->SetText(stringBuffer);
		if (happiness < g_theConstDB->Get(0)->GetRiotLevel()) {
			column->SetTextColor(colorCritical);
			cityCritical = true;
		} else
			column->SetTextColor(colorNorm);
	}

	if(ctp2_Static *column = GetListItemColumn(item, k_NMD_RES_PRODUCTION)) {
		// Use net production instead gross production. - Martin Gühmann
		sprintf(stringBuffer, "%d", cityData->GetNetCityProduction());
		column->SetText(stringBuffer);
		column->SetTextColor(colorNorm);
	}

	if(ctp2_Static *column = GetListItemColumn(item, k_NMD_RES_FOOD)) {
		// Use net food instead of gross food. - Martin Gühmann
		sint32 food = static_cast<sint32>(cityData->GetNetCityFood());
		sprintf(stringBuffer, "%d", food);
		column->SetText(stringBuffer);
		if (food < 0) { // Corrected the condition to match net food.
			column->SetTextColor(colorCritical);
			cityCritical = true;
		} else
			column->SetTextColor(colorNorm);
	}

	if(ctp2_Static *column = GetListItemColumn(item, k_NMD_RES_GOLD)) {
		sint32 gold = cityData->GetNetCityGold();
		sprintf(stringBuffer, "%d", gold);
		column->SetText(stringBuffer);
		if (gold < 0) { // Gold is critical display in red as well. - Martin Gühmann
			column->SetTextColor(colorCritical);
			cityCritical = true;
		} else
			column->SetTextColor(colorNorm);
	}

	if(ctp2_Static *column = GetListItemColumn(item, k_NMD_RES_SCIENCE)) {
		sprintf(stringBuffer, "%d", cityData->GetScience());
		column->SetText(stringBuffer);
		column->SetTextColor(colorNorm);
	}

	if(ctp2_Static *column = GetListItemColumn(item, k_NMD_RES_POLLUTION)) {
		sint32 pollution = cityData->GetPollution();
		sprintf(stringBuffer, "%d", pollution);
		column->SetText(stringBuffer);
		if (pollution > g_theConstDB->Get(0)->GetLocalPollutionLevel()) {
			column->SetTextColor(colorCritical);
			cityCritical = true;
		} else
			column->SetTextColor(colorNorm);
	}

	if(ctp2_Static *column = GetListItemColumn(item, k_NMD_RES_CRIME)) {
		sprintf(stringBuffer, "%d", (sint32)(cityData->GetHappyCrime() * 100.0));
		column->SetText(stringBuffer);
		column->SetTextColor(colorNorm);
	}

	if(ctp2_Static *column = GetListItemColumn(item, k_NMD_RES_CONVERSION)) {
		sint32 convertedGold = cityData->GetConvertedGold();
		sprintf(stringBuffer, "%d", convertedGold);
		column->SetText(stringBuffer);
		if (convertedGold > 0 && cityData->GetConvertedTo() > -1) {
			COLOR color = g_colorSet->ComputePlayerColor(cityData->GetConvertedTo());
			column->SetTextColor(g_colorSet->GetColorRef(color));
		} else
			column->SetTextColor(colorNorm);
	}

	if(ctp2_Static *column = GetListItemColumn(item, k_NMD_RES_FRANCHISE)) {
		sint32 franchise = cityData->GetProductionLostToFranchise();
		sprintf(stringBuffer, "%d", franchise);
		column->SetText(stringBuffer);
		if (franchise > 0 && cityData->GetFranchiseOwner() > -1) {
			COLOR color = g_colorSet->ComputePlayerColor(cityData->GetFranchiseOwner());
			column->SetTextColor(g_colorSet->GetColorRef(color));
		} else
			column->SetTextColor(colorNorm);
	}

	if(ctp2_Static *column = GetListItemColumn(item, k_NMD_RES_CITY_NAME)) {
		column->SetText(cityData->GetName());
		if (cityCritical)
			column->SetTextColor(colorCritical);
		else
			column->SetTextColor(colorNorm);
	}
	m_resourceList->ShouldDraw();
}

ctp2_ListItem *NationalManagementDialog::CreateStatusItem(const Unit &city)
{

	ctp2_ListItem *item = static_cast<ctp2_ListItem*>(
		aui_Ldl::BuildHierarchyFromRoot("NationalStatusListItem"));

	Assert(item);
	if(!item)
		return(NULL);

	item->SetUserData(city.m_id);
	item->SetCompareCallback(CompareStatus);

	UpdateStatusItem(item, city);

	return(item);
}

//----------------------------------------------------------------------------
//
// Name       : NationalManagementDialog::UpdateStatusItem
//
// Description: Updates the status of items including
//              the number of turns in the list box.
//
// Parameters : ctp2_ListItem *item
//              const Unit &city
//
// Globals    : -
//
// Returns    : -
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
void NationalManagementDialog::UpdateStatusItem(ctp2_ListItem *item, const Unit & city)
{
	if (!city.IsValid()) {
		return;
	}
	CityData * cityData = city.GetCityData();
	if(ctp2_Static *column = GetListItemColumn(item, k_NMD_STAT_CITY_NAME)) {
		column->SetText(cityData->GetName());
	}

	if(ctp2_Static *column = GetListItemColumn(item, k_NMD_STAT_MAYOR)) {
		column->SetText(cityData->GetUseGovernor() ?
			g_theStringDB->GetNameStr("str_ldl_ND_ON") : g_theStringDB->GetNameStr("str_ldl_ND_OFF"));

	}

	if(ctp2_Static *column = GetListItemColumn(item, k_NMD_STAT_PRIORITY)) {

		if( cityData->GetUseGovernor() )
		{
			column->SetText(g_theBuildListSequenceDB->Get(
				cityData->GetBuildListSequenceIndex())->GetNameText());
		}
		else
		{
			column->SetText("");
		}
	}

	BuildQueue *queue = cityData->GetBuildQueue();

	if (ctp2_Static *column = GetListItemColumn(item, k_NMD_STAT_DEPTH))
	{
		sint32 const depth = GetQueueDepth(*cityData);
		column->SetImage(depth == INT_MAX ? "queueinf.tga" : NULL);
		column->SetText(depth == INT_MAX ? "" : std::to_string(depth).c_str());
		column->SetTextColor(g_colorSet->GetColorRef(depth ? COLOR_BLACK : COLOR_RED));
	}

	if(ctp2_Static *column = GetListItemColumn(item, k_NMD_STAT_BUILDING)) {
		column->SetText(queue->GetLen() ?
			CityControlPanel::GetBuildName(queue->GetHead()) : g_theStringDB->GetNameStr("str_ldl_ND_EMPTY"));
	}

	if(ctp2_Static *column = GetListItemColumn(item, k_NMD_STAT_TIME)) {

		if(queue->GetLen()) {
			static MBCHAR stringBuffer[32];
			sint32 turns = cityData->HowMuchLonger();
			if (turns == 0x7fffffff
			|| cityData->AlreadyBoughtFront()
			//Added by Martin Gühmann to disable the turn display in case of capitalization and infrastructure
			|| cityData->GetBuildQueue()->GetHead()->m_category == k_GAME_OBJ_TYPE_CAPITALIZATION
			|| cityData->GetBuildQueue()->GetHead()->m_category == k_GAME_OBJ_TYPE_INFRASTRUCTURE)
				sprintf(stringBuffer, "---");
			else
				sprintf(stringBuffer, "%d", turns);
			column->SetText(stringBuffer);
		} else
			column->SetText(g_theStringDB->GetNameStr("str_ldl_ND_NA"));
	}
	if (ctp2_Static *column = GetListItemColumn(item, k_NMD_STAT_RUSH_COST)) {
		sint32 const cost = GetRushBuyCost(city);
		if (cost > 0) {
			MBCHAR price[16];
			sprintf(price, "%d", cost);
			column->SetText(price);
		} else {
			column->SetText("---");
		}
	}
	m_statusList->ShouldDraw();
}

//----------------------------------------------------------------------------
//
// Name       : NationalManagementDialog::CreateSpecialistItem
//
// Description: Creates an item of the specialist list
//
//
// Parameters : Unit:	City from which the data is taken
//
// Globals    : -
//
// Returns    : ctp2_ListItem: The item that was set up
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
ctp2_ListItem *NationalManagementDialog::CreateSpecialistItem(const Unit &city)
{

	ctp2_ListItem *item = static_cast<ctp2_ListItem*>(
		aui_Ldl::BuildHierarchyFromRoot("NationalSpecialistListItem"));

	Assert(item);
	if(!item)
		return(NULL);

	item->SetUserData(city.m_id);

	item->SetCompareCallback(CompareSpecialists);

	UpdateSpecialistItem(item, city);

	return(item);
}

//----------------------------------------------------------------------------
//
// Name       : NationalManagementDialog::UpdateSpecialistItem
//
// Description: Updates the different columns of one item of the specialist list
//
//
// Parameters : *item:	The Item to update
//				&city	The city from which the data will be taken
//
// Globals    : -
//
// Returns    : -
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
void NationalManagementDialog::UpdateSpecialistItem(ctp2_ListItem * item, const Unit & city)
{
	if (!city.IsValid()) {
		return;
	}
	CityData * cityData = city.GetCityData();
	const COLORREF colorNorm = g_colorSet->GetColorRef(COLOR_BLACK);
	const COLORREF colorCritical = g_colorSet->GetColorRef(COLOR_RED);

	static MBCHAR stringBuffer[32];

	BOOL cityCritical = false;

	if(ctp2_Static *column = GetListItemColumn(item, k_NMD_SPEC_POPULATION)) {
		sint32 population = 0;
		cityData->GetPop(population);
		sprintf(stringBuffer, "%d", population);
		column->SetText(stringBuffer);
		column->SetTextColor(colorNorm);
	}

	if(ctp2_Static *column = GetListItemColumn(item, k_NMD_SPEC_WORKER)) {
		sprintf(stringBuffer, "%d", (sint32)(cityData->WorkerCount()));
		column->SetText(stringBuffer);
		column->SetTextColor(colorNorm);
	}

	if(ctp2_Static *column = GetListItemColumn(item, k_NMD_SPEC_SLAVE)) {
		sprintf(stringBuffer, "%d", (sint32)(cityData->SlaveCount()));
		column->SetText(stringBuffer);
		column->SetTextColor(colorNorm);
	}

	if(ctp2_Static *column = GetListItemColumn(item, k_NMD_SPEC_ENTERTAINER)) {
		sprintf(stringBuffer, "%d", (sint32)(cityData->EntertainerCount()));
		column->SetText(stringBuffer);
		column->SetTextColor(colorNorm);
	}

	if(ctp2_Static *column = GetListItemColumn(item, k_NMD_SPEC_FARMER)) {
		sprintf(stringBuffer, "%d", cityData->FarmerCount());
		column->SetText(stringBuffer);
		column->SetTextColor(colorNorm);
	}

	if(ctp2_Static *column = GetListItemColumn(item, k_NMD_SPEC_LABORER)) {
		sprintf(stringBuffer, "%d", cityData->LaborerCount());
		column->SetText(stringBuffer);
		column->SetTextColor(colorNorm);
	}

	if(ctp2_Static *column = GetListItemColumn(item, k_NMD_SPEC_MERCHANT)) {
		sprintf(stringBuffer, "%d", (sint32)(cityData->MerchantCount()));
		column->SetText(stringBuffer);
		column->SetTextColor(colorNorm);
	}

	if(ctp2_Static *column = GetListItemColumn(item, k_NMD_SPEC_SCIENTIST)) {
		sprintf(stringBuffer, "%d", (sint32)(cityData->ScientistCount()));
		column->SetText(stringBuffer);
		column->SetTextColor(colorNorm);
	}

	if(ctp2_Static *column = GetListItemColumn(item, k_NMD_SPEC_COMBAT_UNITS)) {
		sprintf(stringBuffer, "%d", (sint32)(cityData->GetCombatUnits()));
		column->SetText(stringBuffer);
		column->SetTextColor(colorNorm);
	}

	if(ctp2_Static *column = GetListItemColumn(item, k_NMD_SPEC_CITY_NAME)) {
		column->SetText(cityData->GetName());
		if (cityCritical)
			column->SetTextColor(colorCritical);
		else
			column->SetTextColor(colorNorm);
	}
	m_specialistList->ShouldDraw();
}


bool NationalManagementDialog::CanBuild(uint32 category, sint32 type)
{
	tech_WLList<sint32> *selectedList = m_statusList->GetSelectedList();

	if(!selectedList->L())
		return(false);

	bool canBuild = true;

	for(uint32 selectIndex = 0; selectIndex < selectedList->L(); selectIndex++) {

		CityData * cityData = GetCityAtIndex(m_statusList, selectedList->GetAtIndex(selectIndex)).GetCityData();

		switch(category) {
		case k_GAME_OBJ_TYPE_UNIT:
			canBuild = canBuild && cityData->CanBuildUnit(type);
			break;
		case k_GAME_OBJ_TYPE_IMPROVEMENT:
			canBuild = canBuild && cityData->CanBuildBuilding(type);
			break;
		case k_GAME_OBJ_TYPE_WONDER:
			canBuild = canBuild && cityData->CanBuildWonder(type);
			break;
		default:
			Assert(false);
			break;
		}
	}

	return canBuild;
}

ctp2_ListItem *NationalManagementDialog::CreateBuildQueueItem(uint32 category,
															  sint32 type)
{

	ctp2_ListItem *listItem = static_cast<ctp2_ListItem*>(
		aui_Ldl::BuildHierarchyFromRoot("NationalBuildQueueListItem"));

	listItem->SetUserData(new BuildQueueDropdownItem(category, type));

	ctp2_Static *label = static_cast<ctp2_Static*>(
		listItem->GetChildByIndex(0));
	switch(category) {
	case k_GAME_OBJ_TYPE_UNIT:
		label->SetText(g_theUnitDB->Get(type)->GetNameText());
		break;
	case k_GAME_OBJ_TYPE_IMPROVEMENT:
		label->SetText(g_theBuildingDB->Get(type)->GetNameText());
		break;
	case k_GAME_OBJ_TYPE_WONDER:
		label->SetText(g_theWonderDB->Get(type)->GetNameText());
		break;
	default:
		Assert(false);
		break;
	}

	return(listItem);
}

sint32 NationalManagementDialog::CompareResources(ctp2_ListItem *item1,
												  ctp2_ListItem *item2,
												  sint32 column)
{
	sint32 result = 0;

	ctp2_Static *column1 = GetListItemColumn(item1, column);
	ctp2_Static *column2 = GetListItemColumn(item2, column);

	switch(column) {
		case k_NMD_RES_CITY_NAME:
			result =(stricmp(column1->GetText(), column2->GetText()));
			break;
		case k_NMD_RES_POPULATION:
		case k_NMD_RES_HAPPINESS:
		case k_NMD_RES_PRODUCTION:
		case k_NMD_RES_FOOD:
		case k_NMD_RES_GOLD:
		case k_NMD_RES_SCIENCE:
		case k_NMD_RES_POLLUTION:
		case k_NMD_RES_CRIME:
		case k_NMD_RES_CONVERSION:
		case k_NMD_RES_FRANCHISE:
			result = atoi(column1->GetText()) - atoi(column2->GetText());
			break;

#if 0
			{
				sint32 population1 = 0, population2 = 0;
				cityData1->GetPop(population1);
				cityData2->GetPop(population2);
				result =(population1 - population2);
			}
			break;
		case k_NMD_RES_HAPPINESS:
			result =(cityData1->GetHappiness() -
				cityData2->GetHappiness());
			break;
		case k_NMD_RES_PRODUCTION:
			result =(cityData1->GetGrossCityProduction() -
				cityData2->GetGrossCityProduction());
			break;
		case k_NMD_RES_FOOD:
			result =(cityData1->GetGrossCityFood() -
				cityData2->GetGrossCityFood());
			break;
		case k_NMD_RES_GOLD:
			result =(cityData1->GetGrossCityGold() -
				cityData2->GetGrossCityGold());
			break;
		case k_NMD_RES_SCIENCE:
			result =(cityData1->GetScience() -
				cityData2->GetScience());
			break;
		case k_NMD_RES_POLLUTION:
			result =(cityData1->GetPollution() -
				   cityData2->GetPollution());
			break;
		case k_NMD_RES_CRIME:
			result =(sint32(cityData1->GetHappyCrime() * 100.0) -
				   sint32(cityData2->GetHappyCrime() * 100.0));
			break;
#endif

		default:
			Assert(false);
			result =(0);
	}

	return result;
}

sint32 NationalManagementDialog::CompareStatus(ctp2_ListItem *item1,
											   ctp2_ListItem *item2,
											   sint32 column)
{
	Unit city1(item1->GetUserDataUint32());
	Unit city2(item2->GetUserDataUint32());
	CityData * cityData1 = city1.GetCityData();
	CityData * cityData2 = city2.GetCityData();

	BuildQueue *queue1 = cityData1->GetBuildQueue();
	BuildQueue *queue2 = cityData2->GetBuildQueue();

	switch(column) {
		case k_NMD_STAT_CITY_NAME:
			return(stricmp(cityData1->GetName(), cityData2->GetName()));
		case k_NMD_STAT_MAYOR:
			return(cityData1->GetUseGovernor() ?
				(cityData2->GetUseGovernor() ? 0 : 1) :
				(cityData2->GetUseGovernor() ? -1 : 0));
		case k_NMD_STAT_PRIORITY:
			return(stricmp(
				cityData1->GetUseGovernor() ?
				g_theBuildListSequenceDB->Get(cityData1->GetBuildListSequenceIndex())->GetNameText() : " ",
				cityData2->GetUseGovernor() ?
				g_theBuildListSequenceDB->Get(cityData2->GetBuildListSequenceIndex())->GetNameText() : " "));
		case k_NMD_STAT_BUILDING:
			return(stricmp(
				queue1->GetLen() ?
				CityControlPanel::GetBuildName(queue1->GetHead()) : g_theStringDB->GetNameStr("str_ldl_ND_EMPTY"),
				queue2->GetLen() ?
				CityControlPanel::GetBuildName(queue2->GetHead()) : g_theStringDB->GetNameStr("str_ldl_ND_EMPTY")));
		case k_NMD_STAT_DEPTH:
			return GetQueueDepth(*cityData1) - GetQueueDepth(*cityData2);
		case k_NMD_STAT_RUSH_COST:
		{
			// Compare the displayed prices without recalculating production during sorting.
			ctp2_Static *left = GetListItemColumn(item1, column);
			ctp2_Static *right = GetListItemColumn(item2, column);
			if (!left || !right)
				return 0;

			sint32 const a = atoi(left->GetText());
			sint32 const b = atoi(right->GetText());
			if (!a || !b) {
				// Keep unavailable orders below prices in either direction.
				bool const descending = g_nationalManagementDialog
					&& !g_nationalManagementDialog->m_statusList->GetSortAscending();
				return descending ? (b == 0) - (a == 0) : (a == 0) - (b == 0);
			}
			return a - b;
		}
		case k_NMD_STAT_TIME:
		{
			// Empty queues use -1 and stalled orders use INT_MAX.
			const sint32 turns1 = queue1->GetLen() ? cityData1->HowMuchLonger() : -1;
			const sint32 turns2 = queue2->GetLen() ? cityData2->HowMuchLonger() : -1;
			return (turns1 > turns2) - (turns1 < turns2);
		}
		default:
			Assert(false);
			return(0);
	}
}

//----------------------------------------------------------------------------
//
// Name       : NationalManagementDialog::CompareSpecialists
//
// Description: compares a specific column of two list items
//
//
// Parameters : *item1:	The first item for the compare
//				*item2:	The second item for the compare
//				column	The column that must be compared
//
// Globals    : -
//
// Returns    : -
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
sint32 NationalManagementDialog::CompareSpecialists(ctp2_ListItem *item1,
												  ctp2_ListItem *item2,
												  sint32 column)
{
	sint32 result = 0;

	ctp2_Static *column1 = GetListItemColumn(item1, column);
	ctp2_Static *column2 = GetListItemColumn(item2, column);

	switch(column) {
		case k_NMD_RES_CITY_NAME:
			result =(stricmp(column1->GetText(), column2->GetText()));
			break;
		case k_NMD_SPEC_POPULATION:
		case k_NMD_SPEC_WORKER:
		case k_NMD_SPEC_SLAVE:
		case k_NMD_SPEC_ENTERTAINER:
		case k_NMD_SPEC_FARMER:
		case k_NMD_SPEC_LABORER:
		case k_NMD_SPEC_MERCHANT:
		case k_NMD_SPEC_SCIENTIST:
		case k_NMD_SPEC_COMBAT_UNITS:
			result = atoi(column1->GetText()) - atoi(column2->GetText());
			break;

		default:
			Assert(false);
			result =(0);
	}

	return result;
}

void NationalManagementDialog::StatusListSelectActionCallback(aui_Control *control,
	uint32 action, uint32 data, Cookie cookie)
{
	if(action == AUI_LISTBOX_ACTION_DOUBLECLICKSELECT) {
		GotoSelectedCity();
		return;
	}

	if(action != (uint32)(AUI_LISTBOX_ACTION_SELECT))
		return;

	NationalManagementDialog *dialog = static_cast<NationalManagementDialog*>(cookie.m_voidPtr);

	if(dialog->m_mirroring)
		return;

	dialog->UpdateGovernor();
	dialog->UpdateBuildQueue();
	dialog->UpdateRushBuy();
	dialog->UpdateMainButtons((ctp2_ListBox *)control);

	dialog->MirrorSelectedCities();
}

void NationalManagementDialog::CloseButtonActionCallback(aui_Control *control,
	uint32 action, uint32 data, Cookie cookie)
{

	if(action != static_cast<uint32>(AUI_BUTTON_ACTION_EXECUTE))
		return;

	static_cast<NationalManagementDialog*>(cookie.m_voidPtr)->Hide();
}

void NationalManagementDialog::BuildQueueButtonActionCallback(aui_Control *control,
	uint32 action, uint32 data, Cookie cookie)
{

	if(action != static_cast<uint32>(AUI_BUTTON_ACTION_EXECUTE))
		return;

	NationalManagementDialog *dialog = static_cast<NationalManagementDialog*>(cookie.m_voidPtr);

	ctp2_ListBox *visibleList = dialog->m_resourceList;
	if(visibleList->IsHidden())
		visibleList = dialog->m_statusList;

	tech_WLList<sint32> *selectedList = visibleList->GetSelectedList();

	UnitDynamicArray cities;

	for(uint32 selectIndex = 0; selectIndex < selectedList->L(); selectIndex++) {
		cities.Insert(GetCityAtIndex(visibleList, selectedList->GetAtIndex(selectIndex)));
	}

	if (g_network.IsClient() && g_network.GetSensitiveUIBlocked())
	{
		// No action: display is locked
	}
	else
	{
		if (cities.Num() == 1)
		{
			EditQueue::Display(cities.Access(0));
		}
		else
		{
			EditQueue::Display(cities);
		}
	}
}

//----------------------------------------------------------------------------
//
// Name       : NationalManagementDialog::CityManagerButtonActionCallback
//
// Description: Opens the City Manager when the City Manager button is clicked.
//
// Parameters : aui_Control *control
//              uint32 action
//              uint32 data
//              Cookie cookie
//
// Globals    : -
//
// Returns    : -
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
void NationalManagementDialog::CityManagerButtonActionCallback(aui_Control *control,
	uint32 action, uint32 data, Cookie cookie)
{

	if(action != static_cast<uint32>(AUI_BUTTON_ACTION_EXECUTE))
		return;

	NationalManagementDialog *dialog = static_cast<NationalManagementDialog*>(cookie.m_voidPtr);

	ctp2_ListBox *visibleList = dialog->m_resourceList;
	if(visibleList->IsHidden())
		visibleList = dialog->m_statusList;

	tech_WLList<sint32> *selectedList = visibleList->GetSelectedList();

	if(selectedList->L() == 1) {
		if(!(g_network.IsClient() && g_network.GetSensitiveUIBlocked())) {
			CityWindow::Display(GetCityAtIndex(visibleList, selectedList->GetAtIndex(0)));
		}
	}
}

void NationalManagementDialog::DisbandButtonActionCallback(aui_Control *control,
	uint32 action, uint32 data, Cookie cookie)
{

	if(action != static_cast<uint32>(AUI_BUTTON_ACTION_EXECUTE))
		return;

	MessageBoxDialog::Query("str_ldl_ND_VERIFY_DISBAND", "QueryDisbandCity", DisbandCallback,
		cookie);
}

void NationalManagementDialog::DisbandCallback(bool response, Cookie userData)
{
	if(response)
	{
		NationalManagementDialog *dialog =
			static_cast<NationalManagementDialog*>(userData.m_voidPtr);

		ctp2_ListBox *visibleList = dialog->m_resourceList;
		if(visibleList->IsHidden())
			visibleList = dialog->m_statusList;

		tech_WLList<sint32> *selectedList = visibleList->GetSelectedList();

		for(uint32 selectIndex = 0; selectIndex < selectedList->L(); selectIndex++) {

			ctp2_ListItem *item = static_cast<ctp2_ListItem*>(
				visibleList->GetItemByIndex(
				selectedList->GetAtIndex(selectIndex)));

			Unit city;
			city.m_id = item->GetUserDataUint32();

			g_gevManager->AddEvent(GEV_INSERT_Tail, GEV_DisbandCity, GEA_City, city, GEA_End);
		}

		dialog->UpdateResourceList();
		dialog->UpdateStatusList();
	}
}

void NationalManagementDialog::ToggleGovernorButtonActionCallback(aui_Control *control,
	uint32 action, uint32 data, Cookie cookie)
{

	if(action != static_cast<uint32>(AUI_BUTTON_ACTION_EXECUTE))
		return;

	NationalManagementDialog *dialog = static_cast<NationalManagementDialog*>(cookie.m_voidPtr);

	bool governorStatus = false;

	tech_WLList<sint32> *selectedList = dialog->m_statusList->GetSelectedList();

	for(uint32 selectIndex = 0; selectIndex < selectedList->L(); selectIndex++)
	{
		CityData * cityData = GetCityAtIndex(dialog->m_statusList, selectedList->GetAtIndex(selectIndex)).GetCityData();
		if(selectIndex) {
			governorStatus = governorStatus && cityData->GetUseGovernor();
		} else {
			governorStatus = cityData->GetUseGovernor();
		}
	}


	for(uint32 selectIndex2 = 0; selectIndex2 < selectedList->L(); selectIndex2++)
	{
		ctp2_ListItem *item = static_cast<ctp2_ListItem*>(
			dialog->m_statusList->GetItemByIndex(selectedList->GetAtIndex(selectIndex2)));
		Unit city(item->GetUserDataUint32());
		city.GetCityData()->SetUseGovernor(!governorStatus);
		dialog->UpdateStatusItem(item, city);
	}

	dialog->m_statusList->ShouldDraw();

	dialog->UpdateGovernor();
}

void NationalManagementDialog::SelectGovernorActionCallback(aui_Control *control,
	uint32 action, uint32 data, Cookie cookie)
{

	if(action != static_cast<uint32>(AUI_DROPDOWN_ACTION_SELECT))
		return;

	NationalManagementDialog *dialog = static_cast<NationalManagementDialog*>(cookie.m_voidPtr);

	tech_WLList<sint32> *selectedList = dialog->m_statusList->GetSelectedList();

	for(uint32 selectIndex = 0; selectIndex < selectedList->L(); selectIndex++) {

		ctp2_ListItem *item = static_cast<ctp2_ListItem*>(
			dialog->m_statusList->GetItemByIndex(selectedList->GetAtIndex(selectIndex)));
		Unit city(item->GetUserDataUint32());
		city.GetCityData()->SetBuildListSequenceIndex(static_cast<ctp2_DropDown*>(control)->GetSelectedItem());
		dialog->UpdateStatusItem(item, city);
	}

	dialog->m_statusList->ShouldDraw();

	dialog->UpdateGovernor();
}

void NationalManagementDialog::RushBuyButtonActionCallback(aui_Control *control,
	uint32 action, uint32 data, Cookie cookie)
{
	if (action != static_cast<uint32>(AUI_BUTTON_ACTION_EXECUTE)) {
		return;
	}

	NationalManagementDialog *dialog = static_cast<NationalManagementDialog*>(cookie.m_voidPtr);

	tech_WLList<sint32> *selectedList = dialog->m_statusList->GetSelectedList();

	for(uint32 selectIndex = 0; selectIndex < selectedList->L(); selectIndex++) {

		ctp2_ListItem *item = static_cast<ctp2_ListItem*>(
			dialog->m_statusList->GetItemByIndex(
			selectedList->GetAtIndex(selectIndex)));

		Unit city(item->GetUserDataUint32());
		CityData *cityData = GetOwnedCityData(city);
		if (!cityData) {
			continue;
		}
		if (!cityData->AlreadyBoughtFront() && city.GetOwner() == g_selected_item->GetCurPlayer()) {
			cityData->AddBuyFront();
		}
		CityWindow::UpdateCity(city);
		EditQueue::UpdateCity(city);
		dialog->UpdateStatusItem(item, city);
	}

	dialog->m_statusList->ShouldDraw();

	dialog->UpdateRushBuy();
}

void NationalManagementDialog::ResourceListSelectActionCallback(aui_Control *control,
	uint32 action, uint32 data, Cookie cookie)
{
	if(action == AUI_LISTBOX_ACTION_DOUBLECLICKSELECT) {
		GotoSelectedCity();
		return;
	}

	if(action != AUI_LISTBOX_ACTION_SELECT) return;

	NationalManagementDialog *dialog = static_cast<NationalManagementDialog*>(cookie.m_voidPtr);

	if(dialog->m_mirroring)
		return;

	dialog->UpdateMainButtons((ctp2_ListBox *)control);

	dialog->MirrorSelectedCities();
}

//----------------------------------------------------------------------------
//
// Name       : NationalManagementDialog::SpecialistListSelectActionCallback
//
// Description: Callback function for the specialist listbox
//
//
// Parameters : *control:	Which control was activated
//				action:		Which action has happened
//				data:
//				*cookie:
//
// Globals    : -
//
// Returns    : -
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
void NationalManagementDialog::SpecialistListSelectActionCallback(aui_Control *control,
	uint32 action, uint32 data, Cookie cookie)
{
	if(action == AUI_LISTBOX_ACTION_DOUBLECLICKSELECT) {
		GotoSelectedCity();
		return;
	}

	if(action != AUI_LISTBOX_ACTION_SELECT) return;

	NationalManagementDialog *dialog = static_cast<NationalManagementDialog*>(cookie.m_voidPtr);

	if(dialog->m_mirroring)
		return;

	dialog->UpdateMainButtons((ctp2_ListBox *)control);

	dialog->MirrorSelectedCities();
}

void NationalManagementDialog::UpdateMainButtons(ctp2_ListBox *box)
{
	Assert(box);
	if(!box) return;

	if(box->GetSelectedList()->L() < 1) {
		m_disbandButton->Enable(FALSE);
		m_buildQueueButton->Enable(FALSE);
	} else {
		m_disbandButton->Enable(TRUE);
		m_buildQueueButton->Enable(TRUE);
	}

	if (m_cityManagerButton)
	{
		m_cityManagerButton->Enable(1 == box->GetSelectedList()->L());
	}
}

void NationalManagementDialog::TabActionCallback(aui_Control *control,
												 uint32 action,
												 uint32 data,
												 Cookie cookie)
{
	if(action != ctp2_Tab::ACTION_ACTIVATED)
		return;

	NationalManagementDialog *dialog = static_cast<NationalManagementDialog*>(cookie.m_voidPtr);

	ctp2_ListBox *list = NULL;
	if (control == dialog->m_resourceTab) {
		list = dialog->m_resourceList;
	} else if (control == dialog->m_statusTab) {
		dialog->UpdateRushBuy();
		list = dialog->m_statusList;
	} else if (control == dialog->m_specialistTab) {
		list = dialog->m_specialistList;
	}

	if (list) {
		dialog->UpdateMainButtons(list);
		// Each tab can place the same city on a different page.
		if (list->GetSelectedList()->L() == 1) {
			list->EnsureItemVisible(list->GetSelectedItemIndex());
		}
	}
}

Unit NationalManagementDialog::GetSelectedCity()
{
	Unit city;
	if(!g_nationalManagementDialog) return city;
	ctp2_ListBox *visList = g_nationalManagementDialog->VisibleCityList();
	Assert(visList);
	if(!visList) return city;

	ctp2_ListItem *item = (ctp2_ListItem *)visList->GetSelectedItem();

	if(!item) return city;

	city.m_id = item->GetUserDataUint32();
	return city;
}

void NationalManagementDialog::MirrorSelectedCities()
{
	if (!g_nationalManagementDialog) {
		return;
	}

	Unit city = GetSelectedCity();
	if (!city.IsValid()) {
		return;
	}

	ctp2_ListBox *visList;
	std::vector<ctp2_ListBox *> invisibleList;

	if(!g_nationalManagementDialog->m_resourceList->IsHidden())
	{
		visList = g_nationalManagementDialog->m_resourceList;
		invisibleList.push_back(g_nationalManagementDialog->m_statusList);
		if (g_nationalManagementDialog->m_specialistList) {
			invisibleList.push_back(g_nationalManagementDialog->m_specialistList);
		}
	}
	else if (!g_nationalManagementDialog->m_statusList->IsHidden())
	{
		visList = g_nationalManagementDialog->m_statusList;
		if (g_nationalManagementDialog->m_specialistList) {
			invisibleList.push_back(g_nationalManagementDialog->m_specialistList);
		}
		invisibleList.push_back(g_nationalManagementDialog->m_resourceList);

	} else if (g_nationalManagementDialog->m_specialistList
			&& !g_nationalManagementDialog->m_specialistList->IsHidden())
	{
		visList = g_nationalManagementDialog->m_specialistList;
		invisibleList.push_back(g_nationalManagementDialog->m_resourceList);
		invisibleList.push_back(g_nationalManagementDialog->m_statusList);
	}
	else {
		Assert(false);
		return;
	}

	tech_WLList<sint32> *selectedList = visList->GetSelectedList();

	if( selectedList->L() < 1 ) {
		return;
	}

	g_nationalManagementDialog->m_mirroring = true;

	for (std::vector<ctp2_ListBox *>::iterator p = invisibleList.begin(); p != invisibleList.end(); ++p)
	{
		for (sint32 i = 0; i < (*p)->NumItems(); ++i) {
			(*p)->DeselectItem(i);
		}
	}

	for (uint32 selectIndex = 0; selectIndex < selectedList->L(); selectIndex++)
	{
		uint32 cityId   =
				static_cast<ctp2_ListItem*>(visList->GetItemByIndex(selectedList->GetAtIndex(selectIndex)))
				->GetUserDataUint32();

		for(std::vector<ctp2_ListBox *>::iterator p = invisibleList.begin(); p != invisibleList.end(); ++p)
		{
			for (sint32 i = 0; i < (*p)->NumItems(); ++i)
			{
				uint32 invisibleId  = 
						static_cast<ctp2_ListItem *>((*p)->GetItemByIndex(i))->GetUserDataUint32();

				if (invisibleId == cityId) {
					(*p)->SelectItem(i);
					break;
				}
			}
		}
	}

	g_nationalManagementDialog->m_mirroring = false;
}

void NationalManagementDialog::GotoSelectedCity()
{
	Unit city = GetSelectedCity();
	if(city.IsValid()) {
		g_selected_item->SetSelectCity(city);
		if(!g_director->TileWillBeCompletelyVisible(city.RetPos().x, city.RetPos().y)) {
			g_director->AddCenterMap(city.RetPos());
		}
	}
}

Unit NationalManagementDialog::GetCityAtIndex(ctp2_ListBox * listbox, uint32 index)
{
	return Unit(static_cast<ctp2_ListItem*>(listbox->GetItemByIndex(index))->GetUserDataUint32());
}
