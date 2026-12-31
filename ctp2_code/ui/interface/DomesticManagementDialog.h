#ifdef HAVE_PRAGMA_ONCE
#pragma once
#endif
#ifndef ___BMH_DOMESTIC_MANAGEMENT_DIALOG_HEADER
#define ___BMH_DOMESTIC_MANAGEMENT_DIALOG_HEADER

#include <memory>

class aui_Control;
class ctp2_Button;
class ctp2_Window;
class CauseAndEffectTab;
class GovernmentTab;
union Cookie;

class DomesticManagementDialog {
public:

	static void Open();

	static void Close();

	DomesticManagementDialog();


	static void Cleanup();

	void Update(bool recalculateCities = true);
	static void NotifyResourceChange();

private:

	void Show();

	void Hide();

	static void CloseButtonActionCallback(aui_Control *control,
		uint32 action, uint32 data, Cookie cookie);

	ctp2_Window *m_window;

	ctp2_Button *m_closeButton;

	std::unique_ptr<CauseAndEffectTab>	m_causeAndEffectTab;
	std::unique_ptr<GovernmentTab>		m_governmentTab;
};

extern DomesticManagementDialog *g_domesticManagementDialog;

#endif
