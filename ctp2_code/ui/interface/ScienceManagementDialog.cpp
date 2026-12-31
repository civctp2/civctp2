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
// - Added a list of the advances still needed for the research goal, in
//   research order with estimated turns (#145).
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
#include "aui_control.h"
#include "aui_tipwindow.h"
#include "aui_uniqueid.h"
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
#include "AgreementMatrix.h"
#include "ctpai.h"
#include "screenutils.h"
#include "SelItem.h"
#include "UnitData.h"
#include "UnitDynArr.h"
#include "StrDB.h"
#include "TerrainImprovementRecord.h"
#include "terrainutil.h"
#include "UnitRecord.h"
#include "WonderRecord.h"
#include "wonderutil.h"
#include "buildingutil.h"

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
// title line, the body is word-wrapped to about 58 bytes per line.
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
	const MBCHAR *p = (body != NULL) ? body : "";
	bool truncated = false;
	while (*p != 0)
	{
		while (*p == ' ')
		{
			++p;
		}
		if (*p == 0)
		{
			break;
		}
		const MBCHAR *word = p;
		if (*p == '(')
		{
			// Keep a parenthesised phrase together so it is not split across lines.
			while (*p != 0 && *p != ')')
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
			while (*p != 0 && *p != ' ')
			{
				++p;
			}
		}
		size_t const wordLen = static_cast<size_t>(p - word);
		if (lineLen > 0 && lineLen + 1 + wordLen > 62)
		{
			if (pos + 2 >= outSize)
			{
				truncated = true;
				break;
			}
			out[pos++] = '\n';
			lineLen = 0;
		}
		size_t const needed = wordLen + (lineLen > 0 ? 1 : 0);
		if (pos + needed + 1 >= outSize)
		{
			truncated = true;
			break;
		}
		if (lineLen > 0)
		{
			out[pos++] = ' ';
			++lineLen;
		}
		memcpy(out + pos, word, wordLen);
		pos += wordLen;
		lineLen += wordLen;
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
	MBCHAR tip[512];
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

#include <algorithm>
#include <vector>

extern C3UI			*g_c3ui;
extern ProjectFile	*g_GreatLibPF;





ScienceManagementDialog *g_scienceManagementDialog = NULL;

#define	k_SCI_COL_ADVANCE 0

#define	k_SCI_GOAL_COL_ADVANCE 0
#define	k_SCI_GOAL_COL_TURNS   1

static const size_t k_SCI_GOAL_TEXT_LEN = 511;

namespace
{
	// Whether advance could be researched once the advances in known are
	// known. For an advance whose prerequisites the player already has the
	// player's own answer is used, so that government, culture, goods and
	// age restrictions are respected; for later steps only the prerequisites
	// can be checked, like in Advances::ResetCanResearch.
	bool GoalPathCanResearch(Player const * player, sint32 advance,
	                         std::vector<bool> const & known)
	{
		if(known[advance])
			return false;

		AdvanceRecord const * rec = g_theAdvanceDB->Get(advance);

		bool prerequisitesKnownNow = true;
		for(sint32 i = 0; i < rec->GetNumPrerequisites(); ++i)
		{
			sint32 const prereq = rec->GetPrerequisitesIndex(i);
			if(prereq == advance)
				return false; // Can only be given, not researched.

			if(!known[prereq])
				return false;

			if(!player->HasAdvance(prereq))
				prerequisitesKnownNow = false;
		}

		if(rec->GetNumEitherPrerequisites() > 0)
		{
			bool found = false;
			for(sint32 i = 0; i < rec->GetNumEitherPrerequisites(); ++i)
			{
				sint32 const prereq = rec->GetEitherPrerequisitesIndex(i);
				if(prereq == advance)
					return false;

				if(known[prereq])
				{
					found = true;
					if(!player->HasAdvance(prereq))
						prerequisitesKnownNow = false;
				}
			}

			if(!found)
				return false;
		}

		if(prerequisitesKnownNow)
			return player->m_advances->CanResearch(advance) != FALSE;

		return true;
	}

	// The advance the game would research next on the way to advance, the
	// same choice Player::RecursivelyStartResearching makes, or -1.
	sint32 GoalPathNextStep(Player const * player, sint32 advance,
	                        std::vector<bool> const & known, sint32 depth)
	{
		if(depth > g_theAdvanceDB->NumRecords())
			return -1;

		if(GoalPathCanResearch(player, advance, known))
			return advance;

		AdvanceRecord const * rec = g_theAdvanceDB->Get(advance);
		sint32 missing = -1;
		for(sint32 i = 0; i < rec->GetNumPrerequisites(); ++i)
		{
			sint32 const prereq = rec->GetPrerequisitesIndex(i);
			if(prereq == advance || known[prereq])
				continue;

			if(GoalPathCanResearch(player, prereq, known))
				return prereq;

			missing = prereq;
		}

		return (missing >= 0) ? GoalPathNextStep(player, missing, known, depth + 1) : -1;
	}

	// Collects the advances the player still needs for goal in the order
	// the game will research them: when an advance is discovered,
	// Player::AddAdvance continues with Player::StartResearchingAdvanceForGoal.
	// reachable tells how many of the entries in path are in that order;
	// the rest are needed but cannot be reached by the goal research, e.g.
	// because they can only be given.
	void GoalPathCollect(Player const * player, sint32 goal,
	                     std::vector<sint32> & path, size_t & reachable)
	{
		sint32 const        count = g_theAdvanceDB->NumRecords();
		std::vector<bool>   known(count, false);
		for(sint32 i = 0; i < count; ++i)
		{
			known[i] = player->HasAdvance(i) != FALSE;
		}

		path.clear();

		// The current research is finished first, but it is only listed
		// when it is on the way to the goal.
		sint32 const researching = player->m_advances->GetResearching();
		if(researching >= 0 && researching < count && !known[researching]
		&& sci_advancescreen_isGoal(researching)
		){
			path.push_back(researching);
			known[researching] = true;
		}

		while(!known[goal] && static_cast<sint32>(path.size()) < count)
		{
			sint32 const next = GoalPathNextStep(player, goal, known, 0);
			if(next < 0)
				break;

			path.push_back(next);
			known[next] = true;
		}

		reachable = path.size();

		for(sint32 i = 0; i < count; ++i)
		{
			if(!known[i] && sci_advancescreen_isGoal(i))
			{
				path.push_back(i);
			}
		}
	}
}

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
m_sciencePerTurnValue(static_cast<ctp2_Static*>(aui_Ldl::GetObject(
	"ScienceManagementDialog.CurrentResearch.PerTurn.Value"))),
m_sciencePerTurnLabel(static_cast<ctp2_Static*>(aui_Ldl::GetObject(
	"ScienceManagementDialog.CurrentResearch.PerTurn.Label"))),
m_researchPactPartners(static_cast<ctp2_Static*>(aui_Ldl::GetObject(
	"ScienceManagementDialog.CurrentResearch.ResearchPactPartners"))),
m_scienceDescription(static_cast<ctp2_HyperTextBox*>(aui_Ldl::GetObject(
	"ScienceManagementDialog.CurrentResearch.Description"))),
m_advanceList(static_cast<ctp2_ListBox*>(aui_Ldl::GetObject(
	"ScienceManagementDialog.AdvanceList"))),
m_scrollLeft(static_cast<ctp2_Button*>(aui_Ldl::GetObject(
	"ScienceManagementDialog.ScrollCivilizationsLeft"))),
m_scrollRight(static_cast<ctp2_Button*>(aui_Ldl::GetObject(
	"ScienceManagementDialog.ScrollCivilizationsRight"))),
m_goalButton(static_cast<ctp2_Button*>(aui_Ldl::GetObject(
	"ScienceManagementDialog.GoalButton"))),
m_goalList(static_cast<ctp2_ListBox*>(aui_Ldl::GetObject(
	"ScienceManagementDialog.GoalList"))),
m_showGoalPath(false)
{
	g_c3ui->AddWindow(m_window);

	Assert(m_closeButton);
	Assert(m_scienceLabel);
	Assert(m_scienceIconButton);
	Assert(m_scienceTurnButton);
	Assert(m_scienceTurnValue);
	Assert(m_scienceCurrentValue);
	Assert(m_scienceTotalValue);
	Assert(m_sciencePerTurnValue);
	Assert(m_sciencePerTurnLabel);
	Assert(m_researchPactPartners);
	Assert(m_scienceDescription);
	Assert(m_advanceList);
	if (m_scrollLeft && m_scrollRight)
	{
		m_scrollLeft->SetActionFuncAndCookie(ScrollCivilizationsCallback, this);
		m_scrollRight->SetActionFuncAndCookie(ScrollCivilizationsCallback, this);
		m_advanceList->SetHorizontalScrollButtons(m_scrollLeft, m_scrollRight);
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
	m_advanceList->RestoreSortPreference("SortAdvances", 0);

	// Both are optional, so that an old science.ldl still works.
	if(m_goalButton && m_goalList)
	{
		m_goalButton->SetActionFuncAndCookie(GoalButtonActionCallback, this);
		m_goalList->SetActionFuncAndCookie(AdvanceListCallback, this);
	}
	else if(m_goalButton)
	{
		m_goalButton->Hide();
	}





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

	// Showing the window shows all its children, including the list that
	// should stay hidden.
	ShowSelectedList();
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
	UpdateGoalList();
	ShowSelectedList();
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

	// Science actually gained per turn (same as Player::BeginTurnScience:
	// city science + Research Pacts).
	sint32 perTurnScience = 0;
	UnitDynamicArray *cities = player->GetAllCitiesList();
	for (sint32 i = 0; i < cities->Num(); i++)
	{
		perTurnScience += (*cities)[i].CD()->GetScience();
	}
	sint32 const pactScience = Science::ComputeScienceFromResearchPacts(player->GetOwner(), false);
	perTurnScience += pactScience;
	snprintf(buffer, sizeof(buffer), "%d (%d)", perTurnScience, pactScience);
	m_sciencePerTurnValue->SetText(buffer);

	MBCHAR tip[256];
	MBCHAR const *tipFmt = g_theStringDB->GetNameStr("str_ldl_SD_PER_TURN_TIP");
	if (!PactFormatMatches(tipFmt, "ddd"))
	{
		tipFmt = "Per turn: %d = %d from cities + %d from Research Pacts.";
	}
	snprintf(tip, sizeof(tip), tipFmt, perTurnScience,
	          perTurnScience - pactScience, pactScience);
	m_sciencePerTurnValue->SetStatusTextCopy(tip);
	m_sciencePerTurnLabel->SetStatusTextCopy(tip);
	SetRowTips(m_sciencePerTurnLabel, m_sciencePerTurnValue,
	           g_theStringDB->GetNameStr("str_ldl_SD_SCIENCE_PER_TURN"), tip);

	// Per-partner research pact breakdown (visible text line).
	{
		MBCHAR partners[512];
		partners[0] = 0;
		sint32 partnerCount = 0;
		PLAYER_INDEX const owner = player->GetOwner();
		for (PLAYER_INDEX f = 1; f < CtpAi::s_maxPlayers; f++)
		{
			if (f == owner || !g_player[f] || g_player[f]->IsDead())
			{
				continue;
			}
			if (!AgreementMatrix::s_agreements.HasAgreement(owner, f,
				PROPOSAL_TREATY_RESEARCH_PACT))
			{
				continue;
			}
			MBCHAR civName[128];
			g_player[f]->GetSingularCivName(civName);
			MBCHAR entry[192];
			snprintf(entry, sizeof(entry), "%s%s %d", partners[0] ? ", " : "", civName,
			          Science::ComputeScienceFromResearchPact(owner, f, false));
			if (partnerCount > 0 && strlen(partners) + strlen(entry) > 58)
			{
				if (strlen(partners) + 4 < sizeof(partners))
				{
					strcat(partners, " ...");
				}
				break;
			}
			if (strlen(partners) + strlen(entry) + 1 > sizeof(partners))
			{
				break;
			}
			strcat(partners, entry);
			partnerCount++;
		}
		MBCHAR line[512];
		if (partnerCount > 0)
		{
			MBCHAR const *prefix = g_theStringDB->GetNameStr("str_ldl_DD_RESEARCH_PACTS_LABEL");
			snprintf(line, sizeof(line), "%s %s", prefix ? prefix : "Research Pacts:", partners);
		}
		else
		{
			line[0] = 0;
		}
		m_researchPactPartners->SetText(line);
	}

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
	m_sciencePerTurnValue->SetText("");
	m_sciencePerTurnValue->SetStatusTextCopy("");
	m_sciencePerTurnLabel->SetStatusTextCopy("");
	SetRowTips(m_sciencePerTurnLabel, m_sciencePerTurnValue, NULL, "");
	m_researchPactPartners->SetText("");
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

	m_advanceList->Clear();
	m_advanceList->BuildListStart();

	for(sint32 advanceIndex = 0; advanceIndex <
		g_theAdvanceDB->NumRecords(); advanceIndex++) {

		ctp2_ListItem *item = CreateAdvanceItem(g_theAdvanceDB->Get(advanceIndex));
		if (item)
			m_advanceList->AddItem(item);

	}

	m_advanceList->BuildListEnd();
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
	// Scrolling replaces the civilizations shown in the comparison columns.
	ctp2_ListBox *list = dialog->m_advanceList;
	if (list->GetSortColumn() > 0)
		list->SortByColumn(list->GetSortColumn(), list->GetSortAscending());
	list->ShouldDraw(TRUE);
}

//----------------------------------------------------------------------------
//
// Name       : ScienceManagementDialog::UpdateGoalList
//
// Description: Lists the advances the player still needs for the research
//              goal, in the order the goal research will pick them, with
//              the estimated number of turns until each is discovered.
//
// Remark(s)  : The turns assume the current science output stays the same
//              and add the cost increase per discovered advance
//              (science handicap), like Advances::GetCost does. An advance
//              that is not on the goal path but currently researched is
//              finished first, so its cost is included as well.
//
//----------------------------------------------------------------------------
// Shortens text to fit a control. Header switches and freshly built list items
// may not have their font loaded yet; then the text is left as it is.
template <class T>
static void GoalListTruncate(T *control, MBCHAR *text)
{
	if (control && control->GetTextFont())
	{
		control->GetTextFont()->TruncateString(text, control->Width());
	}
}

void ScienceManagementDialog::UpdateGoalList()
{
	if(!m_goalList)
		return;

	Player *player = g_player[g_selected_item->GetVisiblePlayer()];

	m_goalList->BuildListStart();
	m_goalList->Clear();

	aui_Switch *header = m_goalList->GetHeaderSwitchByIndex(k_SCI_GOAL_COL_ADVANCE);

	MBCHAR text[k_SCI_GOAL_TEXT_LEN + 1];
	strncpy(text, g_theStringDB->GetNameStr("str_ldl_SD_GOAL_PATH_HEADER"), k_SCI_GOAL_TEXT_LEN);
	text[k_SCI_GOAL_TEXT_LEN] = 0;

	sint32 const goal = player ? player->m_researchGoal : -1;

	// The goal and progress, shown as the list's first row: the column
	// header keeps its text from the layout, as changing a header switch's
	// text at run time doesn't draw in place.
	MBCHAR goalText[k_SCI_GOAL_TEXT_LEN + 1] = "";

	std::vector<sint32> path;
	size_t              reachable = 0;
	if(goal >= 0 && goal < g_theAdvanceDB->NumRecords() && !player->HasAdvance(goal))
	{
		sci_advancescreen_initAndFillGoalArray(goal);
		sint32 have = 0;
		sint32 all  = 0;
		sci_advancescreen_getGoalAdvances(have, all);

		snprintf(goalText, sizeof(goalText), "%s (%d/%d)",
		         g_theAdvanceDB->Get(goal)->GetNameText(), have, all);

		GoalPathCollect(player, goal, path, reachable);
	}

	(void)header;
	if(goalText[0])
	{
		ctp2_ListItem *item = static_cast<ctp2_ListItem*>(
			aui_Ldl::BuildHierarchyFromRoot("ScienceGoalListItem"));
		if(item)
		{
			item->SetUserData(static_cast<sint32>(-1));
			ctp2_Static *column = GetListItemColumn(item, k_SCI_GOAL_COL_ADVANCE);
			ctp2_Static *label  = column ? static_cast<ctp2_Static*>(column->GetChildByIndex(0)) : NULL;
			if(label)
			{
				GoalListTruncate(label, goalText);
				label->SetText(goalText);
			}
			m_goalList->AddItem(item);
		}
	}

	if(path.empty())
	{
		ctp2_ListItem *item = static_cast<ctp2_ListItem*>(
			aui_Ldl::BuildHierarchyFromRoot("ScienceGoalListItem"));
		Assert(item);
		if(item)
		{
			item->SetUserData(static_cast<sint32>(-1));

			ctp2_Static *column = GetListItemColumn(item, k_SCI_GOAL_COL_ADVANCE);
			ctp2_Static *label  = column ? static_cast<ctp2_Static*>(column->GetChildByIndex(0)) : NULL;
			if(label)
			{
				strncpy(text, g_theStringDB->GetNameStr("str_ldl_SD_NO_RESEARCH_GOAL"), k_SCI_GOAL_TEXT_LEN);
				text[k_SCI_GOAL_TEXT_LEN] = 0;
				GoalListTruncate(label, text);
				label->SetText(text);
			}

			m_goalList->AddItem(item);
		}

		m_goalList->BuildListEnd();
		return;
	}

	Advances * advances      = player->m_advances;
	sint32     science       = advances->GetProjectedScience();
	sint32     handicap      = player->GetScienceHandicap();
	sint32     discoveries   = 0;
	sint64     scienceNeeded = -static_cast<sint64>(player->m_science->GetLevel());

	AdvanceType const researching = advances->GetResearching();
	if(researching >= 0 && researching < g_theAdvanceDB->NumRecords()
	&& !player->HasAdvance(researching)
	&& std::find(path.begin(), path.end(), researching) == path.end()
	){
		scienceNeeded += advances->GetCost(researching);
		++discoveries;
	}

	for(size_t i = 0; i < path.size(); ++i)
	{
		ctp2_ListItem *item = static_cast<ctp2_ListItem*>(
			aui_Ldl::BuildHierarchyFromRoot("ScienceGoalListItem"));
		Assert(item);
		if(!item)
			continue;

		item->SetUserData(path[i]);

		ctp2_Static *column = GetListItemColumn(item, k_SCI_GOAL_COL_ADVANCE);
		ctp2_Static *label  = column ? static_cast<ctp2_Static*>(column->GetChildByIndex(0)) : NULL;
		if(label)
		{
			strncpy(text, g_theAdvanceDB->Get(path[i])->GetNameText(), k_SCI_GOAL_TEXT_LEN);
			text[k_SCI_GOAL_TEXT_LEN] = 0;
			GoalListTruncate(label, text);
			label->SetText(text);
		}

		// Same count as the "Turns To Discovery" display, see UpdateScience.
		MBCHAR turns[32];
		if(i < reachable && science > 0)
		{
			scienceNeeded += advances->GetCost(path[i]) + handicap * discoveries;
			++discoveries;

			sint64 const needed = std::max<sint64>(scienceNeeded, 0);
			sprintf(turns, "%d", static_cast<sint32>(needed / science) + 1);
		}
		else
		{
			sprintf(turns, "-");
		}

		column = GetListItemColumn(item, k_SCI_GOAL_COL_TURNS);
		label  = column ? static_cast<ctp2_Static*>(column->GetChildByIndex(0)) : NULL;
		if(label)
		{
			label->SetText(turns);
		}

		m_goalList->AddItem(item);
	}

	m_goalList->BuildListEnd();
}

void ScienceManagementDialog::ShowSelectedList()
{
	if(!m_goalList)
		return;

	if(m_goalButton)
	{
		m_goalButton->SetText(g_theStringDB->GetNameStr(m_showGoalPath
			? "str_ldl_SD_SHOW_ALL_ADVANCES" : "str_ldl_SD_SHOW_GOAL_PATH"));
	}

	if(m_window->IsHidden())
		return; // Show() sorts it out.

	if(m_showGoalPath)
	{
		m_advanceList->Hide();
		m_goalList->Show();
	}
	else
	{
		m_goalList->Hide();
		m_advanceList->Show();
	}

	m_window->ShouldDraw(TRUE);
}

void ScienceManagementDialog::GoalButtonActionCallback(aui_Control *control,
	uint32 action, uint32 data, Cookie cookie)
{
	if(action != static_cast<uint32>(AUI_BUTTON_ACTION_EXECUTE))
		return;

	ScienceManagementDialog *dialog = static_cast<ScienceManagementDialog*>(cookie.m_voidPtr);
	dialog->m_showGoalPath = !dialog->m_showGoalPath;
	dialog->ShowSelectedList();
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
	if (index < 0) return; // "No research goal" line of the goal list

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
