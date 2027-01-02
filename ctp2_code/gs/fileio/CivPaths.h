//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ header
// Description  : File paths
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
// _MSC_VER
// - Compiler version (for the Microsoft C++ compiler only)
//
// USE_SDL
// - Use SDL for sound and cdrom (originally, now disabled)
//
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - Added option to use multiple data directories.
// - FindFile can ignore files in scenario paths. (9-Apr-2007 Martin Gühmann)
//
//----------------------------------------------------------------------------

#ifdef HAVE_PRAGMA_ONCE
#pragma once
#endif

#ifndef __CIVPATHS_H__
#define __CIVPATHS_H__ 1

#include "c3files.h"
#include <string>
#include <vector>

class LanguageRecord;

class CivPaths {
private:
	MBCHAR m_hdPath[_MAX_PATH];
#if !defined(USE_SDL)
	MBCHAR m_cdPath[_MAX_PATH];
#endif
	MBCHAR m_defaultPath[_MAX_PATH];
	MBCHAR m_localizedPath[_MAX_PATH];
	MBCHAR m_dataPath[_MAX_PATH];
	MBCHAR m_scenariosPath[_MAX_PATH];
	MBCHAR m_savePath[_MAX_PATH];
	MBCHAR m_saveFolders[C3SAVEDIR_MAX][_MAX_PATH];
	MBCHAR m_assetPaths[C3DIR_MAX][_MAX_PATH];

	std::vector<std::string> m_extraDataPaths;
	std::string m_curScenarioPath;
	std::string m_curScenarioPackPath;

	MBCHAR m_desktopPath[_MAX_PATH];

public:

	CivPaths(AUI_ERRCODE &errcode);

	virtual ~CivPaths() = default;

	void CreateSaveFolders(const MBCHAR *path);

#if !defined(USE_SDL)
	void InitCDPath(void);
#endif

	MBCHAR *GetSavePath(C3SAVEDIR dir, MBCHAR *path);

	MBCHAR *FindFile(C3DIR dir, const MBCHAR *filename, MBCHAR *path,
	                 bool silent = false, bool check_prjfile = true, bool checkScenario = true, bool checkLocalizedPath = true,
	                 std::string *scenarioDefault = nullptr);

	MBCHAR *GetSpecificPath(C3DIR dir, MBCHAR *path, BOOL local);

	MBCHAR *GetScenarioRootPath(MBCHAR *path);

	void	SetCurScenarioPath(const MBCHAR *path);

	const MBCHAR *GetCurScenarioPath() const;

	void	ClearCurScenarioPath(void);

	void	SetCurScenarioPackPath(const MBCHAR *path);

	const MBCHAR *GetCurScenarioPackPath() const;

	void	ClearCurScenarioPackPath(void);

	bool        FindPath(C3DIR dir, int num, MBCHAR *path);

	MBCHAR *    GetDesktopPath(void);
	MBCHAR const * GetDataPath(void) const { return m_dataPath; }
	MBCHAR const * GetLocalizedPath(void) const { return m_localizedPath; }
	// ctp2-redux: the folder of the upscaled files, <data>/redux_hires/<scale>x,
	// with the base directory in front like every other data file
	MBCHAR *    GetHiResPath(MBCHAR * path, size_t size, sint32 scale) const;
	// Search active scenario, scenario pack, then base ctp2_data redux_hires/<scale>x/
	bool        FindHiResFile(const MBCHAR * relPath, sint32 scale, MBCHAR * outPath, size_t size) const;

	void        InsertExtraDataPath(MBCHAR const * path);

	void FindAndSetLocalizedPath();
	const LanguageRecord* FindLanguage();

	void SetLocalizedPath(const MBCHAR *path);

private:

	bool CompareLocals(const MBCHAR *locale1, const wchar_t* locale2) const;
	bool HasOwnMedia(const MBCHAR *languageDir) const;

	bool ReadPaths(FILE *input);
	bool AssetLocation(C3DIR dir, size_t slot, const MBCHAR *file, MBCHAR *path) const;
};

void CivPaths_InitCivPaths();

void CivPaths_CleanupCivPaths();

extern CivPaths *g_civPaths;

#endif
