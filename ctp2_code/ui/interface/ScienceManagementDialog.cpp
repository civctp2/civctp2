//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Science Manager Dialog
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
// - Display the cost for the player, not the base advancement cost.
// - Start the great library with the current research project of the player.
// - Reduced the length of the generated advance effect string.
// - Added a progress bar to the advance select button. (Feb 4th 2007 Martin Gühmann)
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "ScienceManagementDialog.h"

#include "AdvanceRecord.h"
#include "aui_blitter.h"
#include "aui_ldl.h"
#include "aui_switch.h"
#include "BuildingRecord.h"
#include "c3ui.h"
#include "colorset.h"               // g_colorSet
#include "ctp2_button.h"
#include "ctp2_hypertextbox.h"
#include "ctp2_listbox.h"
#include "ctp2_listitem.h"
#include "ctp2_Static.h"
#include "ctp2_Window.h"
#include "c3_listitem.h"
#include "Globals.h"                // allocated::...
#include "GovernmentRecord.h"
#include "greatlibrary.h"           // k_MAX_GL_ENTRY
#include "IconRecord.h"
#include "player.h"
#include "prjfile.h"
#include "sci_advancescreen.h"
#include "Sci.h"
#include "screenutils.h"
#include "SelItem.h"
#include "StrDB.h"
#include "TerrainImprovementRecord.h"
#include "terrainutil.h"
#include "UnitRecord.h"
#include "WonderRecord.h"
#include "wonderutil.h"
#include "buildingutil.h"

#include <algorithm>

extern C3UI			*g_c3ui;
extern ProjectFile	*g_GreatLibPF;





ScienceManagementDialog *g_scienceManagementDialog = NULL;

#define	k_SCI_COL_ADVANCE 0

void ScienceManagementDialog::Open()
{
	if(!g_scienceManagementDialog) {
		g_scienceManagementDialog = new ScienceManagementDialog;
	}

	g_scienceManagementDialog->Update();
	g_scienceManagementDialog->Show();
}

void ScienceManagementDialog::Close()
{
	if(g_scienceManagementDialog)
		g_scienceManagementDialog->Hide();
}

void ScienceManagementDialog::Cleanup()
{
	if(g_scienceManagementDialog &&
	   g_c3ui->GetWindow(g_scienceManagementDialog->m_window->Id()) &&
	   !g_scienceManagementDialog->m_window->IsHidden())
		g_scienceManagementDialog->Hide();

    allocated::clear(g_scienceManagementDialog);
}

ScienceManagementDialog::ScienceManagementDialog() :
m_window(static_cast<ctp2_Window*>(
		 aui_Ldl::BuildHierarchyFromRoot("ScienceManagementDialog"))),
m_closeButton(static_cast<ctp2_Button*>(aui_Ldl::GetObject(
	"ScienceManagementDialog.CloseButton"))),
m_changeButton(static_cast<ctp2_Button*>(aui_Ldl::GetObject(
	"ScienceManagementDialog.ChangeResearch"))),
m_scienceLabel(static_cast<ctp2_Static*>(aui_Ldl::GetObject(
	"ScienceManagementDialog.CurrentResearch.AdvanceProgress.Title"))),
m_scienceIconButton(static_cast<ctp2_Button*>(aui_Ldl::GetObject(
	"ScienceManagementDialog.CurrentResearch.AdvanceProgress.IconBorder."
	"IconButton"))),
m_scienceTurnButton(static_cast<ctp2_Button*>(aui_Ldl::GetObject(
	"ScienceManagementDialog.CurrentResearch.AdvanceProgress.IconBorder."
	"IconButton.RadialButton"))),
m_scienceProgress(static_cast<ctp2_Static*>(aui_Ldl::GetObject(
	"ScienceManagementDialog.CurrentResearch.AdvanceProgress.IconBorder."
	"IconButton.ProgressBarParent.ProgressBar"))),
m_scienceTurnValue(static_cast<ctp2_Static*>(aui_Ldl::GetObject(
	"ScienceManagementDialog.CurrentResearch.Turn.Value"))),
m_scienceCurrentValue(static_cast<ctp2_Static*>(aui_Ldl::GetObject(
	"ScienceManagementDialog.CurrentResearch.Spent.Value"))),
m_scienceTotalValue(static_cast<ctp2_Static*>(aui_Ldl::GetObject(
	"ScienceManagementDialog.CurrentResearch.TotalCost.Value"))),
m_scienceDescription(static_cast<ctp2_HyperTextBox*>(aui_Ldl::GetObject(
	"ScienceManagementDialog.CurrentResearch.Description"))),
m_advanceList(static_cast<ctp2_ListBox*>(aui_Ldl::GetObject(
	"ScienceManagementDialog.AdvanceList"))),
m_scrollLeft(static_cast<ctp2_Button*>(aui_Ldl::GetObject(
	"ScienceManagementDialog.ScrollCivilizationsLeft"))),
m_scrollRight(static_cast<ctp2_Button*>(aui_Ldl::GetObject(
	"ScienceManagementDialog.ScrollCivilizationsRight")))
{
	g_c3ui->AddWindow(m_window);

	Assert(m_closeButton);
	Assert(m_scienceLabel);
	Assert(m_scienceIconButton);
	Assert(m_scienceTurnButton);
	Assert(m_scienceTurnValue);
	Assert(m_scienceCurrentValue);
	Assert(m_scienceTotalValue);
	Assert(m_scienceDescription);
	Assert(m_advanceList);
	if (m_scrollLeft && m_scrollRight)
	{
		m_scrollLeft->SetActionFuncAndCookie(ScrollCivilizationsCallback, this);
		m_scrollRight->SetActionFuncAndCookie(ScrollCivilizationsCallback, this);
	}

	m_closeButton->SetActionFuncAndCookie(
		CloseButtonActionCallback, this);
	m_changeButton->SetActionFuncAndCookie(
		EditResearchButtonActionCallback, this);
	m_scienceIconButton->SetActionFuncAndCookie(
		EditResearchButtonActionCallback, this);
	m_scienceTurnButton->SetActionFuncAndCookie(
		EditResearchButtonActionCallback, this);
	m_scienceProgress->SetDrawCallbackAndCookie(
		DrawScienceBar, this);
	m_scienceDescription->SetActionFuncAndCookie(
		HyperlinkActionCallback, this);

	m_advanceList->SetActionFuncAndCookie(AdvanceListCallback, this);
	m_advanceList->SetForceSelect( TRUE );





	ctp2_Button *adviceButton = (ctp2_Button *)aui_Ldl::GetObject("ScienceManagementDialog.AdvisorButton");
	if(adviceButton) {

		adviceButton->Move(-adviceButton->X(), -adviceButton->Y());
	}
}

ScienceManagementDialog::~ScienceManagementDialog()
{
	if(m_window) {
		aui_Ldl::DeleteHierarchyFromRoot("ScienceManagementDialog");
	}
}

void ScienceManagementDialog::Show()
{
	g_c3ui->AddWindow(m_window);
	m_window->Show();
}

void ScienceManagementDialog::Hide()
{
	m_window->Hide();
	g_c3ui->RemoveWindow(m_window->Id());
}

void ScienceManagementDialog::Update()
{
	UpdateScience();
	UpdateAdvanceList();
}

void ScienceManagementDialog::RefreshForecast()
{
	auto *dialog = g_scienceManagementDialog;
	if (!dialog || !g_c3ui || !g_c3ui->GetWindow(dialog->m_window->Id()) ||
	    dialog->m_window->IsHidden())
		return;

	const Player *player = g_player[g_selected_item->GetVisiblePlayer()];
	if (player && player->m_advances->GetResearching() >= 0 &&
	    !player->HasAdvance(player->m_advances->GetResearching()))
		dialog->UpdateResearchTurns(player->m_advances->TurnsToNextAdvance());
}

void ScienceManagementDialog::UpdateResearchTurns(sint32 turns)
{
	MBCHAR buffer[64];
	if (turns < 0)
		sprintf(buffer, "-");
	else
		sprintf(buffer, "%d", turns + 1);
	m_scienceTurnButton->SetText(buffer);
	m_scienceTurnValue->SetText(buffer);
}

void ScienceManagementDialog::UpdateScience()
{
	Player *player = g_player[g_selected_item->GetVisiblePlayer()];
	if(!player) {
		ClearScience();
		return;
	}

	Advances *  advances        = player->m_advances;
	AdvanceType currentAdvance  = advances->GetResearching();
	bool        alreadyHas      = player->HasAdvance(currentAdvance);

	const AdvanceRecord *currentAdvanceRecord =
		g_theAdvanceDB->Get(currentAdvance);

	if(!currentAdvanceRecord || alreadyHas) {
		ClearScience();
		return;
	}

	MBCHAR tempStr[257];
	strncpy(tempStr, currentAdvanceRecord->GetNameText(), 256);
	m_scienceLabel->GetTextFont()->TruncateString(tempStr, m_scienceLabel->Width());
	m_scienceLabel->SetText(tempStr);

	const MBCHAR *scienceIconName =
		currentAdvanceRecord->GetIcon()->GetIcon();


	if(scienceIconName && strcmp(scienceIconName, "NULL")) {

		m_scienceIconButton->SetText("");
		m_scienceIconButton->ExchangeImage(4, 0, scienceIconName);
	} else {

		m_scienceIconButton->SetText("---");
		m_scienceIconButton->ExchangeImage(4, 0, NULL);
	}

	UpdateResearchTurns(advances->TurnsToNextAdvance());

	MBCHAR buffer[64];
	sprintf(buffer, "%d", player->m_science->GetLevel());
	m_scienceCurrentValue->SetText(buffer);

	sprintf(buffer, "%d", player->GetCurrentScienceCost());
	m_scienceTotalValue->SetText(buffer);

	size_t      textLength  = 0;
	MBCHAR *    description = reinterpret_cast<MBCHAR *>
        (g_GreatLibPF->getData
            (currentAdvanceRecord->GetIcon()->GetVari(),
		     textLength
            )
        );

    if (description)
    {
	    m_scienceDescription->SetHyperText(description);
	    g_GreatLibPF->freeData(description);
    }
    else
    {
        m_scienceDescription->SetHyperText("");
    }
}

void ScienceManagementDialog::ClearScience()
{
	m_scienceLabel->SetText("");
	m_scienceIconButton->SetText("");
	m_scienceIconButton->ExchangeImage(4, 0, NULL);
	m_scienceTurnButton->SetText("");
	m_scienceTurnValue->SetText("");
	m_scienceCurrentValue->SetText("");
	m_scienceTotalValue->SetText("");
	m_scienceDescription->SetHyperText("");
}

void ScienceManagementDialog::UpdateAdvanceList()
{
	const sint32 viewer = g_selected_item->GetVisiblePlayer();
	if (viewer != m_comparisonViewer)
		m_civilizationOffset = 0;
	m_comparisonViewer = viewer;
	m_foreignCivilizations.clear();
	const Player *player = g_player[viewer];
	for (sint32 id = 1; id < k_MAX_PLAYERS; ++id)
	{
		if (id != viewer && player && player->HasEmbassyWith(id))
			m_foreignCivilizations.push_back(id);
	}
	RefreshCivilizationColumns();

	m_advanceList->BuildListStart();

	m_advanceList->Clear();

	for(sint32 advanceIndex = 0; advanceIndex <
		g_theAdvanceDB->NumRecords(); advanceIndex++) {

		ctp2_ListItem *item = CreateAdvanceItem(g_theAdvanceDB->Get(advanceIndex));
		if (item)
			m_advanceList->AddItem(item);

	}

	m_advanceList->BuildListEnd();

	m_advanceList->SortByColumn(0, true);
}

void ScienceManagementDialog::RefreshCivilizationColumns()
{
	const sint32 count = static_cast<sint32>(m_foreignCivilizations.size());
	const sint32 maxOffset = std::max<sint32>(0, count - (k_CivilizationColumns - 1));
	m_civilizationOffset = std::max<sint32>(0, std::min(m_civilizationOffset, maxOffset));
	m_columnPlayers[0] = m_comparisonViewer;
	for (sint32 slot = 1; slot < k_CivilizationColumns; ++slot)
	{
		const sint32 index = m_civilizationOffset + slot - 1;
		m_columnPlayers[slot] = index < count ? m_foreignCivilizations[index] : -1;
	}
	for (sint32 slot = 0; slot < k_CivilizationColumns; ++slot)
	{
		aui_Switch *header = m_advanceList->GetHeaderSwitchByIndex(slot + 2);
		const sint32 player = m_columnPlayers[slot];
		header->SetDrawCallbackAndCookie(player > 0 ? ColorHeaderActionCallback : NULL, player, false);
		for (sint32 state = 0; state < 3; ++state)
			header->SetImage(player > 0 ? "upic01.tga" : NULL, state);
	}
	if (m_scrollLeft && m_scrollRight)
	{
		m_scrollLeft->Enable(m_civilizationOffset > 0);
		m_scrollRight->Enable(m_civilizationOffset < maxOffset);
	}
}

void ScienceManagementDialog::ScrollCivilizationsCallback(aui_Control *control,
	uint32 action, uint32 data, Cookie cookie)
{
	if (action != AUI_BUTTON_ACTION_EXECUTE)
		return;

	auto *dialog = static_cast<ScienceManagementDialog *>(cookie.m_voidPtr);
	dialog->m_civilizationOffset += control == dialog->m_scrollLeft ? -1 : 1;
	dialog->RefreshCivilizationColumns();
	for (sint32 i = 0; i < dialog->m_advanceList->NumItems(); ++i)
	{
		auto *item = static_cast<ctp2_ListItem *>(dialog->m_advanceList->GetItemByIndex(i));
		dialog->UpdateAdvanceItem(item, g_theAdvanceDB->Get(item->GetUserDataSint32()));
	}
	dialog->m_advanceList->ShouldDraw(TRUE);
}

ctp2_ListItem *ScienceManagementDialog::CreateAdvanceItem(const AdvanceRecord *advance)
{

	const sint32 advanceId = advance->GetIndex();
	if (!g_player[m_comparisonViewer]->HasAdvance(advanceId) &&
	    std::none_of(m_foreignCivilizations.begin(), m_foreignCivilizations.end(),
	                 [advanceId](sint32 id) { return g_player[id]->HasAdvance(advanceId); }))
		return NULL;

	ctp2_ListItem *item = static_cast<ctp2_ListItem*>(
		aui_Ldl::BuildHierarchyFromRoot("ScienceAdvanceListItem"));

	Assert(item);
	if (!item)
		return NULL;

	item->SetUserData(advance->GetIndex());
	item->SetCompareCallback(CompareAdvance);

	UpdateAdvanceItem(item, advance);
	return item;
}

void ScienceManagementDialog::UpdateAdvanceItem(ctp2_ListItem *item,
	const AdvanceRecord *advance)
{
	if (ctp2_Static *column = GetListItemColumn(item, k_SCI_COL_ADVANCE))
	{
		ctp2_Static * label = (ctp2_Static *)column->GetChildByIndex(0);
		label->SetText(advance->GetNameText());
	}

	for (sint32 slot = 0; slot < k_CivilizationColumns; ++slot)
	{
		const sint32 player = m_columnPlayers[slot];
		if (ctp2_Static *column = GetListItemColumn(item, slot + 1))
		{
			const bool discovered = player > 0 && g_player[player] &&
			                        g_player[player]->HasAdvance(advance->GetIndex());
			column->SetDrawCallbackAndCookie(discovered ? ColorBoxActionCallback : NULL, player);
		}
	}
}

ctp2_Static *ScienceManagementDialog::GetListItemColumn(ctp2_ListItem *item,
														sint32 column)
{
	return(static_cast<ctp2_Static*>(item->GetChildByIndex(column)));
}

void ScienceManagementDialog::CloseButtonActionCallback(aui_Control *control,
	uint32 action, uint32 data, Cookie cookie)
{

	if(action != static_cast<uint32>(AUI_BUTTON_ACTION_EXECUTE))
		return;

	static_cast<ScienceManagementDialog*>(cookie.m_voidPtr)->Hide();
}


void ScienceManagementDialog::HyperlinkActionCallback(aui_Control *control,
	uint32 action, uint32 data, Cookie cookie)
{

	if(action != static_cast<uint32>(CTP2_HYPERLINK_ACTION_EXECUTE))
		return;

	ctp2_HyperLink *hyperlink =
		static_cast<ctp2_HyperTextBox*>(control)->GetSelectedHyperLink();

	if(hyperlink) {
		open_GreatLibrary();
		g_greatLibrary->SetLibrary(hyperlink->m_index,
			static_cast<DATABASE>(hyperlink->m_db));
	}
}

void ScienceManagementDialog::EditResearchButtonActionCallback(aui_Control *control,
	uint32 action, uint32 data, Cookie cookie)
{

	if(action != static_cast<uint32>(AUI_BUTTON_ACTION_EXECUTE))
		return;


	sci_advancescreen_displayMyWindow(NULL, k_SCI_INCLUDE_CANCEL);
}

AUI_ERRCODE ScienceManagementDialog::DrawScienceBar(ctp2_Static *control,
													aui_Surface *surface,
													RECT &rect,
													Cookie cookie )
{
	if(!g_selected_item)
		return AUI_ERRCODE_OK;

	if(g_selected_item->GetVisiblePlayer() < 0)
		return AUI_ERRCODE_OK;

	Player *player = g_player[g_selected_item->GetVisiblePlayer()];
	if(!player)
		return AUI_ERRCODE_OK;

	RECT destRect = rect;

	g_ui->TheBlitter()->ColorBlt(surface, &destRect, RGB(0,0,0), 0);

	destRect.top += 1;
	destRect.bottom -= 1;
	destRect.left += 1;
	destRect.right -= 1;

	sint32 width = destRect.right - destRect.left;

	double percentComplete = player->m_advances->FractionComplete();
	if(percentComplete < 0.0)
	{
		destRect.right = destRect.left;
	}
	else if (percentComplete < 1.0)
	{
		destRect.right = destRect.left + sint32(double(width) * percentComplete);
	}

	return g_ui->TheBlitter()->ColorBlt(surface, &destRect, RGB(255,0,0), 0);
}

AUI_ERRCODE ScienceManagementDialog::ColorBoxActionCallback(ctp2_Static *control,
	aui_Surface *surface, RECT &rect, Cookie cookie)
{

	RECT colorRect = rect;
	colorRect.left		+= 1;
	colorRect.top		+= 1;
	colorRect.right		-= 1;
	colorRect.bottom	-= 1;

	return(g_c3ui->TheBlitter()->ColorBlt16(surface, &colorRect,
		g_colorSet->GetPlayerColor(cookie.m_sin32Type), 0));
}

AUI_ERRCODE ScienceManagementDialog::ColorHeaderActionCallback(aui_Switch *control,
	aui_Surface *surface, RECT &rect, Cookie cookie)
{

	RECT colorRect = rect;
	colorRect.left		+= 1;
	colorRect.top		+= 1;
	colorRect.right		-= 1;
	colorRect.bottom	-= 1;

	sint32 index = cookie.m_sin32Type;

	Player *player = g_player[g_selected_item->GetVisiblePlayer()];

	if(!player || ((index != g_selected_item->GetVisiblePlayer()) &&
		!player->HasContactWith(index)))
		return(AUI_ERRCODE_OK);

	return(g_c3ui->TheBlitter()->ColorBlt16(surface, &colorRect,
		g_colorSet->GetPlayerColor(index), 0));
}

sint32 ScienceManagementDialog::CompareAdvance(ctp2_ListItem *item1,
											   ctp2_ListItem *item2,
											   sint32 column)
{

	const AdvanceRecord *advance1 = g_theAdvanceDB->Get(
		item1->GetUserDataSint32());
	const AdvanceRecord *advance2 = g_theAdvanceDB->Get(
		item2->GetUserDataSint32());


	const sint32 player = column > 0 && column <= k_CivilizationColumns
		? g_scienceManagementDialog->m_columnPlayers[column - 1] : -1;
	if (player < 1 || !g_player[player])
		return advance1->GetCost() - advance2->GetCost();

	const sint32 result = static_cast<sint32>(g_player[player]->HasAdvance(advance2->GetIndex())) -
	                      static_cast<sint32>(g_player[player]->HasAdvance(advance1->GetIndex()));
	if(!result) {

		return(advance1->GetCost() - advance2->GetCost());
	}

	return(result);
}




void ScienceManagementDialog::AdvanceListCallback(aui_Control *control,
	uint32 action, uint32 data, Cookie cookie)
{
	if (action != AUI_LISTBOX_ACTION_SELECT)
		return;

	ScienceManagementDialog *pMe = static_cast<ScienceManagementDialog*>(cookie.m_voidPtr);

	if (!(pMe && pMe->m_scienceDescription))
		return;

	ctp2_ListBox *  listbox = static_cast<ctp2_ListBox*>(control);
	ctp2_ListItem * item    = listbox ? (ctp2_ListItem *)listbox->GetSelectedItem() : NULL;
	if (!item) return;

	sint32          index   = item->GetUserDataSint32();

	MBCHAR givesText[k_MAX_GL_ENTRY];
	MBCHAR linkText[k_MAX_GL_ENTRY];
	givesText[0] = 0;






	bool isAdvance = false;

	bool anyAdvance = false;

	sint32 i;
	for(i = 0; i < g_theUnitDB->NumRecords(); i++)
	{
		const UnitRecord *rec = g_theUnitDB->Get(i);
		if(rec->GetEnableAdvanceIndex() == index)
		{

			if( !isAdvance )
			{
				sprintf(givesText, "%s\n", g_theStringDB->GetNameStr("ADVANCE_GIVES_UNITS"));
				isAdvance = true;
				anyAdvance = true;
			}

			sprintf(linkText, "  <L:DATABASE_UNITS,%s><e>\n", rec->GetIDText());
			strncat(givesText, linkText, k_MAX_GL_ENTRY - strlen(givesText));
		}
	}

	if(strlen(givesText) > k_MAX_GL_ENTRY - 100) {
		return;
	}

	isAdvance = false;

	for(i = 0; i < g_theBuildingDB->NumRecords(); i++) {
		const BuildingRecord *rec = buildingutil_Get(i, g_selected_item->GetVisiblePlayer());
		if(rec->GetEnableAdvanceIndex() == index)
		{

			if( !isAdvance )
			{
				sprintf(givesText + strlen(givesText), "%s\n",
					g_theStringDB->GetNameStr("ADVANCE_GIVES_BUILDINGS"));
				isAdvance = true;
				anyAdvance = true;
			}

			sprintf(linkText, "  <L:DATABASE_BUILDINGS,%s><e>\n", rec->GetIDText());
			strncat(givesText, linkText, k_MAX_GL_ENTRY - strlen(givesText));
		}
	}

	if(strlen(givesText) > k_MAX_GL_ENTRY - 100) {
		return;
	}

	isAdvance = false;

	for(i = 0; i < g_theWonderDB->NumRecords(); i++) {
		const WonderRecord *rec = wonderutil_Get(i, g_selected_item->GetVisiblePlayer());

		if(rec->GetEnableAdvanceIndex() == index)
		{

			if( !isAdvance )
			{
				sprintf(givesText + strlen(givesText), "%s\n",
					g_theStringDB->GetNameStr("ADVANCE_GIVES_WONDERS"));
				isAdvance = true;
				anyAdvance = true;
			}

			sprintf(linkText, "  <L:DATABASE_WONDERS,%s><e>\n", rec->GetIDText());
			strncat(givesText, linkText, k_MAX_GL_ENTRY - strlen(givesText));
		}
	}

	bool isTileImp = false;
	for(i = 0; i < g_theTerrainImprovementDB->NumRecords(); i++) {
		const TerrainImprovementRecord *rec = g_theTerrainImprovementDB->Get(i);

		if(terrainutil_AdvanceEnablesImprovement(index, i)) {
			if(!isTileImp) {
				sprintf(givesText + strlen(givesText), "%s\n",
						g_theStringDB->GetNameStr("ADVANCE_GIVES_TILE_IMPROVEMENTS"));
				isTileImp = true;
				anyAdvance = true;
			}

			sprintf(linkText, "  <L:DATABASE_TILE_IMPROVEMENTS,%s><e>\n", rec->GetIDText());
			strncat(givesText, linkText, k_MAX_GL_ENTRY - strlen(givesText));
		}
	}

	bool isGov = false;
	for(i = 0; i < g_theGovernmentDB->NumRecords(); i++) {
		const GovernmentRecord *rec = g_theGovernmentDB->Get(i);
		if(rec->GetEnableAdvanceIndex() == index) {
			if(!isGov) {
				sprintf(givesText + strlen(givesText), "%s\n", g_theStringDB->GetNameStr("ADVANCE_GIVES_GOVS"));
				isGov = true;
				anyAdvance = true;
			}

			sprintf(linkText, "  <L:DATABASE_GOVERNMENTS,%s><e>\n", rec->GetIDText());
			strncat(givesText, linkText, k_MAX_GL_ENTRY - strlen(givesText));
		}
	}

	if( !anyAdvance )
	{
		sprintf( givesText, "%s", g_theStringDB->GetNameStr( "ADVANCE_NO_SPECIFIC_ADVANCES" ) );
	}

	pMe->m_scienceDescription->SetHyperText(givesText);
	pMe->m_window->ShouldDraw(TRUE);

}
