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
#include "c3errors.h"
#include "autotest.h"   // ctp2-redux test mode: no dialogs, log instead

#include <cstdio>
#include <string>

#include "aui_ui.h"
#include "StrDB.h"      // g_theStringDB

extern aui_UI *g_ui;

static std::string FormatFatalMessage(const char *format, va_list args)
{
	va_list measure;
	va_copy(measure, args);
	int length = std::vsnprintf(nullptr, 0, format, measure);
	va_end(measure);
	if (length < 0)
		return format;

	std::string message(static_cast<size_t>(length) + 1, '\0');
	std::vsnprintf(&message[0], message.size(), format, args);
	message.resize(length);
	return message;
}

static void ShowFatalDialog(const char *title, const std::string &message)
{
	DPRINTF(k_DBG_FIX, ("Fatal error: %s, %s\n", title, message.c_str()));
	MessageBox(NULL, message.c_str(), title, MB_OK | MB_ICONEXCLAMATION);
	Report("Fatal error.  Aborting.\n");
	exit(-1);
}

void c3errors_FatalDialog(const char *module, const char *fmt, ...)
{
	va_list args;
	va_start(args, fmt);
	std::string message = FormatFatalMessage(fmt, args);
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
	std::string message = FormatFatalMessage(dbError, args);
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

	va_list		list;
	MBCHAR	    str[_MAX_PATH];
	va_start(list, err);
	vsprintf(str, dbError, list);
	va_end(list);

	if (autotest_Active())
		autotest_Log("error dialog: %s: %s", dbTitle, str);
	else
		MessageBox(NULL, str, dbTitle, MB_OK | MB_ICONEXCLAMATION) ;
}

void c3errors_ErrorDialog(const char* module, const char* fmt, ...)
{
	LPTSTR			szTitle;
	LPCTSTR			szTitleText = "%s Error";

	LPCTSTR  szTmp = (module) ? (LPCTSTR) module : (LPCTSTR) "CTP 2";

#if defined(WIN32)
	if ((szTitle = (LPTSTR)LocalAlloc(LMEM_FIXED, (lstrlen(szTmp) +
			lstrlen(szTitleText) + lstrlen(fmt) + 33000)*sizeof(TCHAR))) == NULL)
		return;

	wsprintf(szTitle, szTitleText, szTmp);
#else
	if ((szTitle = (LPTSTR)malloc((lstrlen(szTmp) + lstrlen(szTitleText) +
	                               lstrlen(fmt) + 33000
	                              )*sizeof(TCHAR)
	                             )
	   ) == NULL)
		return;

	sprintf(szTitle, szTitleText, szTmp);
#endif

	LPTSTR  szFmtTmp    = szTitle + (lstrlen(szTitle)+2)*sizeof(TCHAR);

	va_list list;
	va_start(list, fmt);
	vsprintf(szFmtTmp, fmt, list);
	char Tmp[2000];
	sprintf(Tmp, "%s\n\nContinue?", szFmtTmp);
	va_end(list);

	DPRINTF(k_DBG_FIX, ("Error: %s, %s\n", szTitle, szFmtTmp));

	// TODO: Make it work with LPTSTR szFmtTmp if it is worth the efforts at all.
//	MessageBox(NULL, szFmtTmp, szTitle, MB_OK | MB_ICONEXCLAMATION);
	// ctp2-redux: an unattended test must not stop at a dialog (it may
	// even run hidden); it logs the message and continues
	sint32 result = IDYES;
	if (autotest_Active())
		autotest_Log("error dialog: %s: %s", szTitle, szFmtTmp);
	else
		result = MessageBox(NULL, Tmp, szTitle, MB_YESNO | MB_ICONEXCLAMATION);

#if defined(WIN32)
	LocalFree(szTitle);
#else
	free(szTitle);
#endif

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
