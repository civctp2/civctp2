//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ header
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

#ifdef HAVE_PRAGMA_ONCE
#pragma once
#endif
#ifndef ___BMH_SCIENCE_MANAGEMENT_DIALOG_HEADER
#define ___BMH_SCIENCE_MANAGEMENT_DIALOG_HEADER

class AdvanceRecord;
class aui_Control;
class aui_Surface;
class aui_Switch;
class ctp2_Button;
#include <vector>

class ctp2_HyperTextBox;
class ctp2_ListBox;
class ctp2_ListItem;
class ctp2_Static;
class ctp2_Window;
union Cookie;

class ScienceManagementDialog {
public:

	static void Open();

	static void Close();

	static void Cleanup();

	ScienceManagementDialog();

	~ScienceManagementDialog();

	void Update();
	static void RefreshForecast();

private:

	void Show();

	void Hide();

	void UpdateScience();
	void UpdateResearchTurns(sint32 turns);

	void ClearScience();

	void UpdateAdvanceList();

	// Fills m_goalList with the advances still needed for the research goal.
	void UpdateGoalList();

	// Shows either m_advanceList or m_goalList, as m_showGoalPath says.
	void ShowSelectedList();

	static void GoalButtonActionCallback(aui_Control *control,
		uint32 action, uint32 data, Cookie cookie);

	ctp2_ListItem *CreateAdvanceItem(const AdvanceRecord *advance);

	void RefreshCivilizationColumns();

	void UpdateAdvanceItem(ctp2_ListItem *item,
		const AdvanceRecord *advance);

	ctp2_Static *GetListItemColumn(ctp2_ListItem *item, sint32 column);

	static void ScrollCivilizationsCallback(aui_Control *control,
		uint32 action, uint32 data, Cookie cookie);

	static void CloseButtonActionCallback(aui_Control *control,
		uint32 action, uint32 data, Cookie cookie);

	static void HyperlinkActionCallback(aui_Control *control,
		uint32 action, uint32 data, Cookie cookie);

	static void EditResearchButtonActionCallback(aui_Control *control,
		uint32 action, uint32 data, Cookie cookie);

	static AUI_ERRCODE DrawScienceBar(ctp2_Static *control,
									  aui_Surface *surface,
									  RECT &rect,
									  Cookie cookie );

	static void AdvanceListCallback(aui_Control *control,
		uint32 action, uint32 data, Cookie cookie);

	static AUI_ERRCODE ColorBoxActionCallback(ctp2_Static *control,
		aui_Surface *surface, RECT &rect, Cookie cookie);

	static AUI_ERRCODE ColorHeaderActionCallback(aui_Switch *control,
		aui_Surface *surface, RECT &rect, Cookie cookie);

	static sint32 CompareAdvance(ctp2_ListItem *item1, ctp2_ListItem *item2,
		sint32 column);

	ctp2_Window		*m_window;

	ctp2_Button		*m_closeButton;

	ctp2_Button		*m_changeButton;

	ctp2_Static *m_scienceLabel;
	ctp2_Button *m_scienceIconButton;
	ctp2_Button *m_scienceTurnButton;
	ctp2_Static *m_scienceProgress;
	ctp2_Static *m_scienceTurnValue;
	ctp2_Static *m_scienceCurrentValue;
	ctp2_Static *m_scienceTotalValue;
	ctp2_Static *m_sciencePerTurnValue;
	ctp2_Static *m_sciencePerTurnLabel;
	ctp2_Static *m_researchPactPartners;

	ctp2_HyperTextBox	*m_scienceDescription;

	ctp2_ListBox		*m_advanceList;
	ctp2_Button *m_scrollLeft;
	ctp2_Button *m_scrollRight;

	static constexpr sint32 k_CivilizationColumns = 8;
	std::vector<sint32> m_foreignCivilizations;
	sint32 m_columnPlayers[k_CivilizationColumns] = {};
	sint32 m_civilizationOffset = 0;
	sint32 m_comparisonViewer = -1;

	ctp2_Button			*m_goalButton;
	ctp2_ListBox		*m_goalList;
	bool				m_showGoalPath;
};

extern ScienceManagementDialog *g_scienceManagementDialog;

#endif // ___BMH_SCIENCE_MANAGEMENT_DIALOG_HEADER
