//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Intelligence window (diplomacy subwindow)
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
// - Update the state of the embargo and war buttons after confirmation.
// - Initialized local variables. (Sep 9th 2005 Martin Gühmann)
// - Moved cleanup of statics into the the cleanup method. (Sep 14th 2005 Martin Gühmann)
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "intelligencewindow.h"

#include "AgreementMatrix.h"
#include "aui.h"
#include "aui_blitter.h"
#include "aui_ldl.h"
#include "aui_stringtable.h"
#include "aui_tipwindow.h"
#include "c3ui.h"
#include "Civilisation.h"
#include "colorset.h"               // g_colorSet
#include "ctp2_button.h"
#include "ctp2_hypertextbox.h"
#include "ctp2_listitem.h"
#include "ctp2_listbox.h"
#include "ctp2_Static.h"
#include "ctp2_Window.h"
#include "DiplomacyDetails.h"
#include "DiplomacyProposalRecord.h"
#include "diplomacyutil.h"
#include "diplomacywindow.h"
#include "Diplomat.h"
#include "diplomattypes.h"
#include "dipwizard.h"
#include "Globals.h"
#include "mapanalysis.h"
#include "MessageBoxDialog.h"
#include "net_action.h"
#include "network.h"
#include "newturncount.h"           // NewTurnCount::GetCurrentRound
#include "pixelutils.h"
#include "player.h"
#include "SelItem.h"
#include "SlicObject.h"
#include "StrDB.h"
#include "stringutils.h"

extern C3UI                 *g_c3ui;

static IntelligenceWindow   *s_intelligenceWindow = NULL;
static const MBCHAR         *s_intelligenceBlock = "IntelligenceWindow";
static const MBCHAR         *s_intelligenceAdviceBlock = "IntelligenceAdvice";
ctp2_ListBox                *IntelligenceWindow::sm_list = NULL;

aui_StringTable             *IntelligenceWindow::sm_strengthImages = NULL;
aui_StringTable             *IntelligenceWindow::sm_embassyImages = NULL;

ctp2_Window                 *IntelligenceWindow::sm_showTreatyDetail = NULL;

#define k_INT_FLAG_COL      0
#define k_INT_NATION_COL    1
#define k_INT_REGARD_COL    2
#define k_INT_STRENGTH_COL  3
#define k_INT_EMBASSY_COL   4
#define k_INT_TREATIES_COL  5

#define k_WEAK_STRENGTH   -50
#define k_EQUAL_STRENGTH    0
#define k_STRONG_STRENGTH  50

IntelligenceWindow::IntelligenceWindow(AUI_ERRCODE *err)
{
	*err = AUI_ERRCODE_OK;

	m_window = (ctp2_Window *)aui_Ldl::BuildHierarchyFromRoot(s_intelligenceBlock);
	Assert(m_window);
	if(!m_window) {
		*err = AUI_ERRCODE_INVALIDPARAM;
		return;
	}

	m_adviceWindow = (ctp2_Window *)aui_Ldl::BuildHierarchyFromRoot(s_intelligenceAdviceBlock);
	Assert(m_adviceWindow);

	if(m_adviceWindow) {
		m_window->AddDockedWindow(m_adviceWindow);
		m_adviceWindow->SetDock(m_window);
	}

	sm_list = (ctp2_ListBox *)aui_Ldl::GetObject(s_intelligenceBlock, "List");

	aui_Ldl::SetActionFuncAndCookie(s_intelligenceBlock, "CloseButton", Close, nullptr);
	aui_Ldl::SetActionFuncAndCookie(s_intelligenceBlock, "NegotiationButton", Negotiations, nullptr);
	aui_Ldl::SetActionFuncAndCookie(s_intelligenceBlock, "ShowHistoryButton", Advice, nullptr);

	if(*err == AUI_ERRCODE_OK) {
		InitImageTables();
	}

}

IntelligenceWindow::~IntelligenceWindow()
{
	aui_Ldl::DeleteHierarchyFromRoot(s_intelligenceBlock);
	aui_Ldl::DeleteHierarchyFromRoot(s_intelligenceAdviceBlock);
}

AUI_ERRCODE IntelligenceWindow::Initialize()
{
	if(s_intelligenceWindow) {
		return AUI_ERRCODE_OK;
	}

	AUI_ERRCODE err = AUI_ERRCODE_OK;
	s_intelligenceWindow = new IntelligenceWindow(&err);
	Assert(err == AUI_ERRCODE_OK);

	return err;
}

AUI_ERRCODE IntelligenceWindow::Cleanup()
{
	if(s_intelligenceWindow) {
		Hide();

        allocated::clear(s_intelligenceWindow);
	}

	if(sm_showTreatyDetail) {
		if(g_c3ui) {
			g_c3ui->RemoveWindow(sm_showTreatyDetail->Id());
		}

		aui_Ldl::DeleteHierarchyFromRoot("IntelTreatyDetail");
		sm_showTreatyDetail = NULL;
	}

    allocated::clear(sm_strengthImages);
    allocated::clear(sm_embassyImages);

	return AUI_ERRCODE_OK;
}

AUI_ERRCODE IntelligenceWindow::Display()
{
	if(!s_intelligenceWindow)
		Initialize();

	Assert(s_intelligenceWindow);
	if(!s_intelligenceWindow) {
		return AUI_ERRCODE_HACK;
	}

	AUI_ERRCODE err = AUI_ERRCODE_INVALIDPARAM;
	Assert(s_intelligenceWindow->m_window);
	if(s_intelligenceWindow->m_window) {
		err = g_c3ui->AddWindow(s_intelligenceWindow->m_window);
		Assert(err == AUI_ERRCODE_OK);
		if(err == AUI_ERRCODE_OK) {
			err = s_intelligenceWindow->m_window->Show();
		}

		if(s_intelligenceWindow->m_adviceWindow) {
			err = g_c3ui->AddWindow(s_intelligenceWindow->m_adviceWindow);
			if(err == AUI_ERRCODE_OK) {
				err = s_intelligenceWindow->m_adviceWindow->Show();
			}
		}

		Update(s_intelligenceWindow->sm_list);
	}

	return err;
}

AUI_ERRCODE IntelligenceWindow::Hide()
{
	if(!s_intelligenceWindow) {
		return AUI_ERRCODE_OK;
	}

	Assert(s_intelligenceWindow->m_window);
	if(!s_intelligenceWindow->m_window) {
		return AUI_ERRCODE_INVALIDPARAM;
	}

	if(s_intelligenceWindow->m_adviceWindow) {
		g_c3ui->RemoveWindow(s_intelligenceWindow->m_adviceWindow->Id());
	}

	return g_c3ui->RemoveWindow(s_intelligenceWindow->m_window->Id());
}

void IntelligenceWindow::SetRegardTip(MBCHAR *buf, const sint32 player, const sint32 foreigner)
{
	const MBCHAR *regard_str;
	const MBCHAR *trust_str;

	sint32 regard = Diplomat::GetDiplomat(player).GetPublicRegard(foreigner);
	if (regard <= HOTWAR_REGARD)
		regard_str = g_theStringDB->GetNameStr("TOOLTIP_DIPMAN_INTEL_REG_HOTWAR_BUTTON");
	else if (regard <= COLDWAR_REGARD)
		regard_str = g_theStringDB->GetNameStr("TOOLTIP_DIPMAN_INTEL_REG_COLDWAR_BUTTON");
	else if (regard >= ALLIED_REGARD)
		regard_str = g_theStringDB->GetNameStr("TOOLTIP_DIPMAN_INTEL_REG_ALLIED_BUTTON");
	else if (regard >= FRIEND_REGARD)
		regard_str = g_theStringDB->GetNameStr("TOOLTIP_DIPMAN_INTEL_REG_FRIEND_BUTTON");
	else
		regard_str = g_theStringDB->GetNameStr("TOOLTIP_DIPMAN_INTEL_REG_NEUTRAL_BUTTON");

	sint32 trust = Diplomat::GetDiplomat(player).GetTrust(foreigner);
	if (trust <= HOTWAR_REGARD)
		trust_str = g_theStringDB->GetNameStr("TOOLTIP_DIPMAN_INTEL_TRUST_HOTWAR_BUTTON");
	else if (trust <= COLDWAR_REGARD)
		trust_str = g_theStringDB->GetNameStr("TOOLTIP_DIPMAN_INTEL_TRUST_COLDWAR_BUTTON");
	else if (trust >= ALLIED_REGARD)
		trust_str = g_theStringDB->GetNameStr("TOOLTIP_DIPMAN_INTEL_TRUST_ALLIED_BUTTON");
	else if (trust >= FRIEND_REGARD)
		trust_str = g_theStringDB->GetNameStr("TOOLTIP_DIPMAN_INTEL_TRUST_FRIEND_BUTTON");
	else
		trust_str = g_theStringDB->GetNameStr("TOOLTIP_DIPMAN_INTEL_TRUST_NEUTRAL_BUTTON");

	sprintf(buf, "%s%s", regard_str, trust_str);
}

//----------------------------------------------------------------------------
//
// Name       : GetAgreementTargets
//
// Description: Lists the agreements between the two players that have an
//              agreed target value (pollution level, weapon reduction), with
//              the target and, for those the AI checks after a fixed number
//              of turns, the turns left. Used as tooltip of the treaty icons,
//              since these values were shown nowhere (GitHub #231).
//
// Parameters : buf      : text buffer to fill
//              bufSize  : size of buf
//              player   : the foreign player
//              visPl    : the visible player
//
// Returns    : true if there is at least one such agreement
//
//----------------------------------------------------------------------------
static bool GetAgreementTargets(MBCHAR *buf, size_t bufSize, sint32 player, sint32 visPl)
{
	buf[0] = 0;
	size_t len = 0;

	PLAYER_INDEX const players[2] = { visPl, player };
	for (sint32 s = 0; s < 2; s++)
	{
		PLAYER_INDEX const sender   = players[s];
		PLAYER_INDEX const receiver = players[1 - s];

		for (sint32 ag = 1; ag < PROPOSAL_MAX; ag++)
		{
			PROPOSAL_TYPE const type = static_cast<PROPOSAL_TYPE>(ag);
			if (!AgreementMatrix::s_agreements.HasAgreement(sender, receiver, type))
				continue;

			// An agreement is stored under several indices, take every
			// proposal of it once: from the sender's side under its own type.
			const ai::Agreement & agreement =
			    AgreementMatrix::s_agreements.GetAgreement(sender, receiver, type);
			if (agreement.senderId != sender || agreement.receiverId != receiver)
				continue;

			DiplomacyArg arg;
			if (agreement.proposal.first_type == type)
				arg = agreement.proposal.first_arg;
			else if (agreement.proposal.second_type == type)
				arg = agreement.proposal.second_arg;
			else
				continue;

			const DiplomacyProposalRecord *rec = diplomacyutil_GetRecord(type);
			if (!rec)
				continue;

			sint32 value;
			bool   isPercent = false;
			switch (rec->GetArg1())
			{
				case k_DiplomacyProposal_Arg1_OwnPollution_Bit:
				case k_DiplomacyProposal_Arg1_HisPollution_Bit:
					value = arg.pollution;
					break;
				case k_DiplomacyProposal_Arg1_Percent_Bit:
					value = static_cast<sint32>(arg.percent * 100.0);
					isPercent = true;
					break;
				default:
					continue;
			}

			// Name it as seen by the visible player.
			const DiplomacyProposalRecord *titleRec = rec;
			sint32 recipIndex;
			if (receiver == visPl && rec->GetReciprocalIndex(recipIndex))
			{
				titleRec = g_theDiplomacyProposalDB->Get(recipIndex);
			}

			// Turns after which the target is checked, as in
			// Diplomat::ExecutePersistantAgreements.
			sint32 checkTurns = -1;
			if (type == PROPOSAL_REQUEST_REDUCE_POLLUTION
			||  type == PROPOSAL_OFFER_REDUCE_POLLUTION)
			{
				checkTurns = 25;
			}
			else if (type == PROPOSAL_REQUEST_HONOR_POLLUTION_AGREEMENT
			||       type == PROPOSAL_OFFER_HONOR_POLLUTION_AGREEMENT)
			{
				checkTurns = 10;
			}

			const MBCHAR *title = g_theStringDB->GetNameStr(titleRec->GetTitle());

			MBCHAR entry[256];
			sint32 n = snprintf(entry, sizeof(entry), "%s%s: %d%s",
			                    (len > 0) ? "; " : "",
			                    title ? title : "",
			                    value, isPercent ? "%" : "");

			const MBCHAR *turnsLeftFormat =
			    g_theStringDB->GetNameStr("str_ldl_DipAgreementTurnsLeft");

			if (checkTurns >= 0 && turnsLeftFormat
			&&  n > 0 && static_cast<size_t>(n) + 1 < sizeof(entry))
			{
				sint32 turnsLeft = checkTurns -
				    (NewTurnCount::GetCurrentRound() - agreement.start);
				if (turnsLeft < 0)
					turnsLeft = 0;

				size_t const used = static_cast<size_t>(n);
				entry[used]     = ' ';
				entry[used + 1] = 0;
				snprintf(entry + used + 1, sizeof(entry) - used - 1,
				         turnsLeftFormat, turnsLeft);
			}

			size_t const entryLen = strlen(entry);
			if (len + entryLen + 1 > bufSize)
				return len > 0;

			strcpy(buf + len, entry);
			len += entryLen;
		}
	}

	return len > 0;
}

void IntelligenceWindow::Update(ctp2_ListBox *theList)
{
	PLAYER_INDEX    visPl   = g_selected_item->GetVisiblePlayer();
	Assert(g_player[visPl]);
	if(!g_player[visPl]) return;

	theList->Clear();
	theList->SetAbsorbancy(FALSE);
	sm_list = theList;

	for (sint32 p = 1; p < k_MAX_PLAYERS; p++)
	{
		if (p == visPl) continue;
		if (!g_player[visPl]->HasContactWith(p)) continue;

		ctp2_ListItem * item =
				(ctp2_ListItem *)aui_Ldl::BuildHierarchyFromRoot("IntelligenceListItem");
		Assert(item);
		if (!item) break;

		if (ctp2_Static * flag = (ctp2_Static *) item->GetChildByIndex(k_INT_FLAG_COL))
		{
			flag->SetDrawCallbackAndCookie(DrawPlayerFlag, p, false);
			flag->SetActionFuncAndCookie(SelectItem, item);
		}

		if (ctp2_Static * nation = (ctp2_Static *)item->GetChildByIndex(k_INT_NATION_COL))
		{
			MBCHAR buf[k_MAX_NAME_LEN];
			g_player[p]->GetCivilisation()->GetCountryName(buf);
			nation->SetText(buf);
			nation->SetActionFuncAndCookie(SelectItem, item);
		}

		if (ctp2_Static * regard = (ctp2_Static *)item->GetChildByIndex(k_INT_REGARD_COL))
		{
			regard->SetDrawCallbackAndCookie(DrawPlayerRegard, p, true);
			MBCHAR buf[k_MAX_NAME_LEN];
			SetRegardTip(buf, p, visPl);
			((aui_TipWindow *)regard->GetTipWindow())->SetTipText(buf);
			regard->SetActionFuncAndCookie(SelectItem, item);
		}

		if (ctp2_Static * strength = (ctp2_Static *)item->GetChildByIndex(k_INT_STRENGTH_COL))
		{
			strength->SetDrawCallbackAndCookie(DrawPlayerStrength, p, true);
			MBCHAR buf[k_MAX_NAME_LEN];
			DIPLOMATIC_STRENGTH relativeStrength = g_player[p]->GetRelativeStrength(visPl);

			if (relativeStrength < DIPLOMATIC_STRENGTH_WEAK)
			{
				strcpy(buf, g_theStringDB->GetNameStr("TOOLTIP_DIPMAN_INTEL_STR_VWEK_BUTTON"));
			}
			else if(relativeStrength < DIPLOMATIC_STRENGTH_AVERAGE)
			{
				strcpy(buf, g_theStringDB->GetNameStr("TOOLTIP_DIPMAN_INTEL_STR_WEAK_BUTTON"));
			}
			else if(relativeStrength < DIPLOMATIC_STRENGTH_STRONG)
			{
				strcpy(buf, g_theStringDB->GetNameStr("TOOLTIP_DIPMAN_INTEL_STR_AVG_BUTTON"));
			}
			else
			{
				strcpy(buf, g_theStringDB->GetNameStr("TOOLTIP_DIPMAN_INTEL_STR_STRN_BUTTON"));
			}

			((aui_TipWindow *)strength->GetTipWindow())->SetTipText(buf);
			strength->SetActionFuncAndCookie(SelectItem, item);
		}

		if (ctp2_Static * embassy = (ctp2_Static *)item->GetChildByIndex(k_INT_EMBASSY_COL))
		{
			embassy->SetDrawCallbackAndCookie(DrawEmbassy, p, true);
			embassy->SetActionFuncAndCookie(SelectItem, item);
		}

		if (ctp2_Static * treaty = (ctp2_Static *)item->GetChildByIndex(k_INT_TREATIES_COL))
		{
			treaty->SetDrawCallbackAndCookie(DrawTreaties, p, true);
			MBCHAR buf[1024];
			if (GetAgreementTargets(buf, sizeof(buf), p, visPl) && treaty->GetTipWindow())
			{
				((aui_TipWindow *)treaty->GetTipWindow())->SetTipText(buf);
			}
			treaty->SetActionFuncAndCookie(SelectItem, item);
		}

		item->SetUserData(p);
		theList->AddItem(item);
	}
}

void IntelligenceWindow::Close(aui_Control *control, uint32 action, uint32 data, Cookie cookie)
{
	if(action != AUI_BUTTON_ACTION_EXECUTE) return;

	Hide();
}

void IntelligenceWindow::Negotiations(aui_Control *control, uint32 action, uint32 data, Cookie cookie)
{
	if(action != AUI_BUTTON_ACTION_EXECUTE) return;

	Hide();
	DiplomacyWindow::Display();
}

void IntelligenceWindow::Advice(aui_Control *control, uint32 action, uint32 data, Cookie cookie)
{
	if(action != AUI_BUTTON_ACTION_EXECUTE) return;

	if(!s_intelligenceWindow) return;

	if(s_intelligenceWindow->m_adviceWindow) {
		if(g_c3ui->GetWindow(s_intelligenceWindow->m_adviceWindow->Id())) {
			g_c3ui->RemoveWindow(s_intelligenceWindow->m_adviceWindow->Id());
		} else {
			g_c3ui->AddWindow(s_intelligenceWindow->m_adviceWindow);
		}
	}

	IntelligenceWindow::UpdateAdviceText();
}

AUI_ERRCODE IntelligenceWindow::DrawPlayerColor(ctp2_Static *control,
												 aui_Surface *surface,
												 RECT &rect,
												 Cookie cookie)
{
	Assert(g_colorSet);
	if(!g_colorSet)
		return AUI_ERRCODE_INVALIDPARAM;

	sint32 player = cookie.m_sin32Type;
	RECT drawRect = rect;
	drawRect.top += 2;
	drawRect.bottom -= 2;
	drawRect.left += 2;

	return g_c3ui->TheBlitter()->ColorBlt16(surface, &drawRect, g_colorSet->GetPlayerColor(player), 0);
}

AUI_ERRCODE IntelligenceWindow::DrawPlayerFlag(ctp2_Static *control,
												 aui_Surface *surface,
												 RECT &rect,
												 Cookie cookie)
{
	Assert(g_colorSet);
	if(!g_colorSet)
		return AUI_ERRCODE_INVALIDPARAM;

	sint32 player = cookie.m_sin32Type;

	rect.left += 2;
	rect.top += 2;
	rect.right -= 2;
	rect.bottom -= 2;
	g_c3ui->TheBlitter()->ColorBlt16(surface, &rect, 0, 0);

	rect.left += 2;
	rect.top += 8;
	rect.right -= 2;
	rect.bottom -= 8;

	return g_c3ui->TheBlitter()->ColorBlt16(surface, &rect, g_colorSet->GetPlayerColor(player), 0);
}

sint32 IntelligenceWindow::GetRegardThreshold(sint32 ofPlayer, sint32 forPlayer)
{

	ai::Regard airegard = Diplomat::GetDiplomat(ofPlayer).GetPublicRegard(forPlayer);

	if(airegard <= HOTWAR_REGARD) return HOTWAR_REGARD;
	else if(airegard <= COLDWAR_REGARD) return COLDWAR_REGARD;
	else if(airegard >= ALLIED_REGARD) return ALLIED_REGARD;
	else if(airegard >= FRIEND_REGARD) return FRIEND_REGARD;
	return NEUTRAL_REGARD;
}

AUI_ERRCODE IntelligenceWindow::DrawPlayerRegard(ctp2_Static *control,
												 aui_Surface *surface,
												 RECT &rect,
												 Cookie cookie)
{
	const MBCHAR *imageName = NULL;
	const char **toneIcons = DiplomacyWindow::GetToneIcons();
	sint32 p = cookie.m_sin32Type;

	switch(GetRegardThreshold(p, g_selected_item->GetVisiblePlayer())) {
		case HOTWAR_REGARD: imageName = toneIcons[DIPLOMATIC_TONE_ANGRY]; break;
		case COLDWAR_REGARD: imageName = toneIcons[DIPLOMATIC_TONE_INDIGNANT]; break;
		case NEUTRAL_REGARD: imageName = toneIcons[DIPLOMATIC_TONE_MEEK]; break;
		case FRIEND_REGARD: imageName = toneIcons[DIPLOMATIC_TONE_EQUAL]; break;
		case ALLIED_REGARD: imageName = toneIcons[DIPLOMATIC_TONE_KIND]; break;
		default:
			Assert(FALSE);
			break;
	}

	if(imageName)
	{
		aui_Image * image = g_c3ui->LoadImage(imageName);

		if(image) {

			rect.left += ((rect.right - rect.left) / 2) - (image->TheSurface()->LogicalWidth() / 2);
			rect.top += ((rect.bottom - rect.top) / 2) - (image->TheSurface()->LogicalHeight() / 2);

			RECT srcRect = {
				0, 0,
				image->TheSurface()->LogicalWidth(),
				image->TheSurface()->LogicalHeight()
			};

			image->SetChromakey(255,0,255);

			g_c3ui->TheBlitter()->Blt(
				surface,
				rect.left,
				rect.top,
				image->TheSurface(),
				&srcRect,
				k_AUI_BLITTER_FLAG_CHROMAKEY
				);
			g_c3ui->UnloadImage(image);
		}
	}
	return AUI_ERRCODE_OK;
}

AUI_ERRCODE IntelligenceWindow::DrawPlayerStrength(ctp2_Static *control,
												   aui_Surface *surface,
												   RECT &rect,
												   Cookie cookie)
{
	sint32 p = cookie.m_sin32Type;

	if(!g_player[p]) return AUI_ERRCODE_OK;
	if(!g_player[g_selected_item->GetVisiblePlayer()]) return AUI_ERRCODE_OK;

	DIPLOMATIC_STRENGTH relativeStrength = g_player[p]->GetRelativeStrength(g_selected_item->GetVisiblePlayer());

	if(!sm_strengthImages) {
		InitImageTables();
	}

	const MBCHAR * imageName = NULL;
	if (relativeStrength < DIPLOMATIC_STRENGTH_WEAK)            imageName = sm_strengthImages->GetString(0);
	else if(relativeStrength < DIPLOMATIC_STRENGTH_AVERAGE)     imageName = sm_strengthImages->GetString(1);
	else if(relativeStrength < DIPLOMATIC_STRENGTH_STRONG)      imageName = sm_strengthImages->GetString(2);
	else if(relativeStrength < DIPLOMATIC_STRENGTH_VERY_STRONG) imageName = sm_strengthImages->GetString(3);
	else if(sm_strengthImages->GetNumStrings() == 5)            imageName = sm_strengthImages->GetString(4);
	else                                                        imageName = sm_strengthImages->GetString(3);

	if (imageName)
	{
		aui_Image * image = g_c3ui->LoadImage(imageName);

		if(image) {

			rect.left += ((rect.right - rect.left) / 2) - (image->TheSurface()->LogicalWidth() / 2);
			rect.top += ((rect.bottom - rect.top) / 2) - (image->TheSurface()->LogicalHeight() / 2);

			RECT srcRect = {
				0, 0,
				image->TheSurface()->LogicalWidth(),
				image->TheSurface()->LogicalHeight()
			};

			image->SetChromakey(255,0,255);

			g_c3ui->TheBlitter()->Blt(
				surface,
				rect.left,
				rect.top,
				image->TheSurface(),
				&srcRect,
				k_AUI_BLITTER_FLAG_CHROMAKEY
				);
			g_c3ui->UnloadImage(image);
		}
	}

	return AUI_ERRCODE_OK;
}

AUI_ERRCODE IntelligenceWindow::DrawEmbassy(ctp2_Static *control,
											aui_Surface *surface,
											RECT &rect,
											Cookie cookie)
{
	sint32 p = cookie.m_sin32Type;

	if(!sm_embassyImages)
	{
		InitImageTables();
	}

	const MBCHAR *imageName = NULL;

#if defined(_DEBUG) || defined(USE_LOGGING)
	if(sm_embassyImages->GetNumStrings() > 1 && Diplomat::GetDiplomat(g_selected_item->GetVisiblePlayer()).DesireWarWith(p))
	{
		imageName = sm_embassyImages->GetString(1);
	}
	else
#endif
	if (g_player[g_selected_item->GetVisiblePlayer()]->HasEmbassyWith(p))
	{
		imageName = sm_embassyImages->GetString(0);
	}
	else
	{
	}

	if(imageName != NULL)
	{
		aui_Image *image = g_c3ui->LoadImage(imageName);

		if(image)
		{
			rect.left += ((rect.right - rect.left) / 2) - (image->TheSurface()->LogicalWidth() / 2);
			rect.top += ((rect.bottom - rect.top) / 2) - (image->TheSurface()->LogicalHeight() / 2);

			RECT srcRect = {
				0, 0,
				image->TheSurface()->LogicalWidth(),
				image->TheSurface()->LogicalHeight()
			};

			image->SetChromakey(255,0,255);

			g_c3ui->TheBlitter()->Blt(
				surface,
				rect.left,
				rect.top,
				image->TheSurface(),
				&srcRect,
				k_AUI_BLITTER_FLAG_CHROMAKEY
				);
			g_c3ui->UnloadImage(image);
		}
	}

	return AUI_ERRCODE_OK;
}

AUI_ERRCODE IntelligenceWindow::DrawTreaties(ctp2_Static *control, aui_Surface *surface, RECT &rect, Cookie cookie)
{
	//// Similar to DiplomacyDetails::DrawTreaties
	sint32 p    = cookie.m_sin32Type;
	sint32 visP = g_selected_item->GetVisiblePlayer();
	sint32 slot;

	for (sint32 ag = 1; ag < PROPOSAL_MAX; ++ag)
	{
		const DiplomacyProposalRecord *rec =
		    g_theDiplomacyProposalDB->Get(diplomacyutil_GetDBIndex((PROPOSAL_TYPE)ag));

		if (!rec->GetImageSlot(slot))
			continue;

		if (rec->GetHasEmbargo())
		{
			if (!Diplomat::GetDiplomat(p).GetEmbargo(visP))
				continue;
		}
		else if(!AgreementMatrix::s_agreements.HasAgreement(visP, p, (PROPOSAL_TYPE)ag))
			continue;

		aui_Image *image = g_c3ui->LoadImage((char *)rec->GetImage());
		Assert(image);
		if(!image)
			continue;

		RECT srcRect = {
		    0, 0,
		    image->TheSurface()->LogicalWidth(),
		    image->TheSurface()->LogicalHeight()
		    };

		image->SetChromakey(255,0,255);

		sint32 x = image->TheSurface()->LogicalWidth() * slot;

		g_c3ui->TheBlitter()->Blt(surface, rect.left + x,
		    rect.top + (((rect.bottom - rect.top) - image->TheSurface()->LogicalHeight()) / 2),
		    image->TheSurface(),
		    &srcRect,
		    k_AUI_BLITTER_FLAG_CHROMAKEY);

		g_c3ui->UnloadImage(image);
	}

	return AUI_ERRCODE_OK;
}

void IntelligenceWindow::InitImageTables()
{
	AUI_ERRCODE err;
	if(!sm_strengthImages) {
		sm_strengthImages = new aui_StringTable(&err, "StrengthImages");
	}

	if(!sm_embassyImages) {
		sm_embassyImages = new aui_StringTable(&err, "EmbassyImages");
	}
}

void IntelligenceWindow::SelectItem(aui_Control *control, uint32 action, uint32 data, Cookie cookie)
{
	if(action != k_CTP2_STATIC_ACTION_LMOUSE) return;

	if(!sm_list) return;

	ctp2_ListItem *item = (ctp2_ListItem *)cookie.m_voidPtr;

	if(sm_list->GetSelectedItem() == item) {
		sm_list->DeselectItem(item);
		DiplomacyWindow::EnableButtons(FALSE);
	} else {
		sm_list->SelectItem(item);
		DiplomacyWindow::EnableButtons( TRUE, item->GetUserDataSint32() );
	}

}

void intelligence_DeclareWarCallback(bool response, Cookie cookie)
{
	if(response) {
		if(g_network.IsClient()) {
			g_network.SendAction(new NetAction(NET_ACTION_DECLARE_WAR, cookie.m_sin32Type));
		}
		Diplomat::GetDiplomat(g_selected_item->GetVisiblePlayer()).DeclareWar(cookie.m_sin32Type);
		DiplomacyWindow::EnableButtons(TRUE, cookie.m_sin32Type);
	}
}

void intelligence_DeclarEmbargoCallback(bool response, Cookie cookie)
{
	if(response) {
		Diplomat::GetDiplomat(g_selected_item->GetVisiblePlayer()).SetEmbargo(cookie.m_sin32Type, 1);
		DiplomacyWindow::EnableButtons(TRUE, cookie.m_sin32Type);
	}
}

void IntelligenceWindow::DeclareWarOnSelected()
{
	if(!sm_list) return;

	ctp2_ListItem *item = (ctp2_ListItem *)sm_list->GetSelectedItem();

	if(!item) return;

	sint32 visP = g_selected_item->GetVisiblePlayer();

	if(!g_player[visP]) return;

	sint32 player = item->GetUserDataSint32();

	MBCHAR buf[k_MAX_NAME_LEN];
	SlicContext so;
	so.AddPlayer(player);
	stringutils_Interpret(g_theStringDB->GetNameStr("str_ldl_IW_CONFIRM_WAR"), so, buf, k_MAX_NAME_LEN);

	MessageBoxDialog::Query(buf, "QueryDeclareWar", intelligence_DeclareWarCallback, player);
}

void IntelligenceWindow::DeclareEmbargoOnSelected()
{
	if(!sm_list) return;

	ctp2_ListItem *item = (ctp2_ListItem *)sm_list->GetSelectedItem();

	if(!item) return;

	sint32 visP = g_selected_item->GetVisiblePlayer();

	if(!g_player[visP]) return;

	sint32 player = item->GetUserDataSint32();

	MBCHAR buf[k_MAX_NAME_LEN];
	SlicContext so;
	so.AddPlayer(player);
	stringutils_Interpret(g_theStringDB->GetNameStr("str_ldl_IW_CONFIRM_EMBARGO"), so, buf, k_MAX_NAME_LEN);

	MessageBoxDialog::Query(buf, "QueryDeclareEmbargo", intelligence_DeclarEmbargoCallback, player);
}

void IntelligenceWindow::SendMessageToSelected()
{
	if(!sm_list) return;

	ctp2_ListItem *item = (ctp2_ListItem *)sm_list->GetSelectedItem();

	if(!item) return;

	sint32 visP = g_selected_item->GetVisiblePlayer();

	if(!g_player[visP]) return;

	sint32 player = item->GetUserDataSint32();

	if(DipWizard::CanInitiateRightNow()) {
		DipWizard::Display();
		DipWizard::SetNation(player);
	} else {
		Assert(g_network.IsActive());
		MessageBoxDialog::Information("str_code_CantInitiateDiplomacyNow", "WhyNoDiplomacy", NULL, nullptr, "str_ldl_MB_OK", false);
	}
}

void IntelligenceWindow::DisplayDetailsOfSelected()
{
	if(!sm_list) return;

	ctp2_ListItem *item = (ctp2_ListItem *)sm_list->GetSelectedItem();

	if(!item) return;

	sint32 visP = g_selected_item->GetVisiblePlayer();

	if(!g_player[visP]) return;

	sint32 player = item->GetUserDataSint32();

	DiplomacyDetails::SetNation(player);
	DiplomacyDetails::Display();
}

void IntelligenceWindow::UpdateAdviceText()
{
	if(!sm_list) return;

	ctp2_HyperTextBox *advice =
		(ctp2_HyperTextBox *)aui_Ldl::GetObject(s_intelligenceAdviceBlock, "Advice");

	Assert(advice);
	if (advice == NULL)
		return;

	sint32 visP = g_selected_item->GetVisiblePlayer();
	if(!g_player[visP]) return;

	ctp2_ListItem *item = (ctp2_ListItem *)sm_list->GetSelectedItem();

	SlicContext sc;
	StringId adviceId;

	if(!item) {
		adviceId = Diplomat::GetDiplomat(visP).GetDiplomacyAdvice(sc);
	}
	else {
		PLAYER_INDEX player = item->GetUserDataSint32();

		adviceId = Diplomat::GetDiplomat(visP). Diplomat::GetDiplomacyAdvice(sc, player);
	}

	if (adviceId < 0)
	{
		advice->SetHyperText("");
		return;
	}

	MBCHAR	strbuf[k_MAX_NAME_LEN];
	stringutils_Interpret(g_theStringDB->GetNameStr(adviceId), sc, strbuf, k_MAX_NAME_LEN);
	advice->SetHyperText(strbuf);
}
