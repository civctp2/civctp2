//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source file
// Description  : Civilisation 3 error dialogs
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
// - Generate debug version
//
// _BFR_
// - Force CD checking when set (build final release).
//
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - Added to the database error dialog the possibility to close the program.
//   This dialog is also used for slic errors and therefore also very useful.
//   (Aug 26th 2005 Martin Gühmann)
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "TextFormat.h"
#include "c3errors.h"
#include "autotest.h"   // ctp2-redux test mode: no dialogs, log instead

#include <cstdio>
#include <string>

#include "aui_ui.h"
#include "StrDB.h"      // g_theStringDB

extern aui_UI *g_ui;

#if defined(WIN32)
static std::wstring DisplayText(const std::string &text)
{
	// Diagnostics may themselves describe malformed input. Allow visible
	// replacement characters here, without repairing any game data.
	const int size = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, NULL, 0);
	if (!size) return L"Invalid error text";
	std::wstring wide(size, L'\0');
	MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, &wide[0], size);
	wide.pop_back();
	return wide;
}
#endif

static sint32 ShowErrorMessage(const std::string &title, const std::string &text, sint32 flags)
{
	if (autotest_Active())
	{
		autotest_Log("error dialog: %s: %s", title.c_str(), text.c_str());
		return IDYES;
	}
#ifdef WIN32
	return MessageBoxW(NULL, DisplayText(text).c_str(), DisplayText(title).c_str(), flags);
#else
	return MessageBox(NULL, text.c_str(), title.c_str(), flags);
#endif
}

static void ShowFatalDialog(const char *title, const std::string &message)
{
	DPRINTF(k_DBG_FIX, ("Fatal error: %s, %s\n", title, message.c_str()));
	ShowErrorMessage(title, message, MB_OK | MB_ICONEXCLAMATION);
	Report("Fatal error.  Aborting.\n");
	exit(-1);
}

void c3errors_FatalDialog(const char *module, const char *fmt, ...)
{
	va_list args;
	va_start(args, fmt);
	std::string message = TextFormat::VFormat(fmt, args);
	va_end(args);

	std::string title = std::string(module ? module : "CTP 2") + " Error";
	ShowFatalDialog(title.c_str(), message);
}

void c3errors_FatalDialogFromDB(const char *module, const char *err, ...)
{
	MBCHAR *dbTitle;
	if (!g_theStringDB->GetText(module, &dbTitle))
		c3errors_FatalDialog("string db", "%s missing from string db", module);

	MBCHAR *dbError;
	if (!g_theStringDB->GetText(err, &dbError))
		c3errors_FatalDialog("string db", "%s missing from string db", err);

	va_list args;
	va_start(args, err);
	std::string message = TextFormat::VFormat(dbError, args);
	va_end(args);

	ShowFatalDialog(dbTitle, message);
}

void c3errors_ErrorDialogFromDB(const char *module, const char *err, ...)
{
	MBCHAR *    dbTitle;
	if (!g_theStringDB->GetText(module, &dbTitle))
		c3errors_FatalDialog("string db", "%s missing from string db", module) ;

	MBCHAR *    dbError;
	if (!g_theStringDB->GetText(err, &dbError))
		c3errors_FatalDialog("string db", "%s missing from string db", err) ;

	va_list args;
	va_start(args, err);
	const std::string text = TextFormat::VFormat(dbError, args);
	va_end(args);
	ShowErrorMessage(dbTitle, text, MB_OK | MB_ICONEXCLAMATION);
}

void c3errors_Notify(const char *title, const char *text)
{
	ShowErrorMessage(title, text, MB_OK | MB_ICONEXCLAMATION);
}

void c3errors_ErrorDialog(const char *module, const char *fmt, ...)
{
	va_list args;
	va_start(args, fmt);
	const std::string text = TextFormat::VFormat(fmt, args);
	va_end(args);

	const std::string title = std::string(module ? module : "CTP 2") + " Error";
	DPRINTF(k_DBG_FIX, ("Error: %s, %s\n", title.c_str(), text.c_str()));
	const sint32 result = ShowErrorMessage(title, text + "\n\nContinue?", MB_YESNO | MB_ICONEXCLAMATION);

#ifndef _DEBUG
	extern bool g_autoAltTab;
	if(g_autoAltTab && g_ui) {
		g_ui->AltTabIn();
	}
#endif

	if (result == IDNO) {
		exit(1);
	}

	return;
}
