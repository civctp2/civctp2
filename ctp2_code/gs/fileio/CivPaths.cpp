//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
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
// USE_SDL
// - Use SDL for sound and cdrom (originally, now disabled)
//
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - Added linux specific code.
// - Added option to use multiple data directories.
// - Memory leak/crash fix
// - FindFile can ignore files in scenario paths. (9-Apr-2007 Martin Gühmann)
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "c3files.h"
#include "CivPaths.h"
#include "profileDB.h"        // g_theProfileDB
#include "LanguageRecord.h"
#include "AssetPath.h"
#include <algorithm>
#if defined(__AUI_USE_SDL__)
#include "SDL_locale.h"
#endif

#ifdef WIN32
#include <shlobj.h>
#else
#define mkdir(a, b) mkdir(CI_FixName(a), b)
#endif

#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif

CivPaths *g_civPaths = NULL;

#include "prjfile.h"
extern ProjectFile *g_ImageMapPF;

#define FILE_CIVPATHS_TXT "civpaths.txt"

#if defined(__AUI_USE_DIRECTX__)
#include "muiload.h"
#endif

namespace
{
	// Both ports start in the directory containing the executable.
	// Keep relative resource names relative. Expanding each one into a legacy
	// byte buffer used to spend most of it on the installation directory.
	bool BuildPath(MBCHAR *out, std::initializer_list<const char *> parts)
	{
		MBCHAR result[_MAX_PATH];
		if (!AssetPath::Join(result, FILE_SEPC, parts))
		{
			out[0] = 0;
			return false;
		}
		const MBCHAR *path = result;
#if defined(LINUX)
		// The original assets mix upper and lower case. Retain the old
		// lookup for those assets, without canonicalizing the whole path.
		path = CI_FixName(result);
		const size_t used = strlen(path);
		if (used >= sizeof(result))
		{
			out[0] = 0;
			return false;
		}
#endif
		strcpy(out, path);
		return true;
	}
}

void CivPaths_InitCivPaths()
{
	AUI_ERRCODE err = AUI_ERRCODE_OK;

	// Now let's get the paths, so that we know were the language database is.
	delete g_civPaths;
	g_civPaths = new CivPaths(err);

	if(AUI_ERRCODE_OK != err)
	{
		CivPaths_CleanupCivPaths();

		if(AUI_ERRCODE_LOADFAILED == err)
		{
			c3errors_FatalDialog("CivPaths", "Unable to open '%s'.",
			                     FILE_CIVPATHS_TXT);
		}
		else
		{
			c3errors_FatalDialog("CivPaths", "Missing or too long directory name in %s.", FILE_CIVPATHS_TXT);
		}
	}

	// Load the profile DB after the civpaths, so that we can load it from
	// the base directory
	g_theProfileDB = new ProfileDB;
	if (!g_theProfileDB->Init(FALSE))
	{
		c3errors_FatalDialog("CivApp", "Unable to init the ProfileDB.");
	}

	// Get the Language DB up
	g_theLanguageDB = new CTPDatabase<LanguageRecord>;
	if (!g_theLanguageDB->Parse(C3DIR_GAMEDATA, "Language.txt"))
	{
		c3errors_FatalDialog("CivApp", "Unable to init the LanguageDB.");
	}

	// Get the language directory from the user profile, or if it is not
	// saved there, get it from the operating system. Or use the default entry
	// in the langauage database. If this does not exsist, just stay with the 
	// value from civpath.txt.
	g_civPaths->FindAndSetLocalizedPath();
}

void CivPaths_CleanupCivPaths()
{
	allocated::clear(g_civPaths);
	allocated::clear(g_theLanguageDB);
}

CivPaths::CivPaths(AUI_ERRCODE &errcode)
{
	std::fill(m_desktopPath, m_desktopPath + _MAX_PATH, 0);

	FILE *  fin = fopen(FILE_CIVPATHS_TXT, "r");
	if (!fin)
	{
		const char *ctphome = c3files_GetCTPHomeDir();
		if (ctphome)
		{
			char tempname[MAX_PATH] = { 0 };
			snprintf(tempname, MAX_PATH, "%s" FILE_SEP "%s",
				ctphome, FILE_CIVPATHS_TXT);
			fin = fopen(tempname, "r");
		}
	}
#ifdef LINUX
	if (!fin)
	{
		fin = fopen(PACKAGE_DATADIR FILE_SEP FILE_CIVPATHS_TXT, "r");
	}
	if (!fin)
	{
		fin = fopen(PACKAGE_SYSCONFDIR FILE_SEP FILE_CIVPATHS_TXT, "r");
	}
#endif
	Assert(fin);
	if (!fin)
	{
		errcode = AUI_ERRCODE_LOADFAILED;
		return;
	}

	const bool valid = ReadPaths(fin);
	fclose(fin);
	if (!valid)
	{
		errcode = AUI_ERRCODE_INVALIDPARAM;
		return;
	}

	MBCHAR saveRoot[_MAX_PATH];
	if (BuildPath(saveRoot, {m_hdPath, m_savePath}))
		CreateSaveFolders(saveRoot);

	errcode = AUI_ERRCODE_OK;
}

bool CivPaths::ReadPaths(FILE *input)
{
	using AssetPath::Field;
	auto required = [input](MBCHAR (&path)[_MAX_PATH]) {
		return AssetPath::Read(input, path, FILE_SEPC) == Field::Value;
	};

#if defined(USE_SDL)
	MBCHAR cdPath[_MAX_PATH];
#else
	auto &cdPath = m_cdPath;
#endif
	if (!required(m_hdPath) || !required(cdPath) ||
	    !required(m_defaultPath) || !required(m_localizedPath) ||
	    !required(m_dataPath) || !required(m_scenariosPath) || !required(m_savePath))
		return false;

	// The folder entries follow C3SAVEDIR order in the file.
	for (auto &path : m_saveFolders)
		if (!required(path)) return false;

	strcpy(m_assetPaths[C3DIR_BASE], ".");
	for (size_t dir = 1; dir < C3DIR_MAX; ++dir)
	{
		const auto field = AssetPath::Read(input, m_assetPaths[dir], FILE_SEPC);
		if (field == Field::Invalid) return false;
		// Older configurations omit the final music directory.
		if (field == Field::End)
		{
			if (dir != C3DIR_MUSIC) return false;
			strcpy(m_assetPaths[dir], "music");
		}
	}
	return true;
}

void CivPaths::CreateSaveFolders(const MBCHAR *path)
{
	c3files_CreateDirectory(path);
	for (const auto &subdirectory : m_saveFolders)
	{
		MBCHAR subfolder[_MAX_PATH];
		if (BuildPath(subfolder, {path, subdirectory}))
			c3files_CreateDirectory(subfolder);
	}
}

#if !defined(USE_SDL)
void CivPaths::InitCDPath(void)
{
	MBCHAR tempPath[_MAX_PATH] = {0};
	
	DriveIdType ctpcd = c3files_GetCtpCdId();
	if(ctpcd < 0)
		return;

	const int length = snprintf(tempPath, sizeof(tempPath), "%c:%s%s", ctpcd, FILE_SEP, m_cdPath);
	if (length < 0 || size_t(length) >= sizeof(tempPath)) m_cdPath[0] = 0;
	else strcpy(m_cdPath, tempPath);
}
#endif // USE_SDL

MBCHAR *CivPaths::GetSavePath(C3SAVEDIR dir, MBCHAR *path)
{
	if (dir < 0 || dir >= C3SAVEDIR_MAX) return NULL;
	MBCHAR root[_MAX_PATH];
	if (!BuildPath(root, {m_hdPath, m_savePath, m_saveFolders[dir]}) || !c3files_PathIsValid(root))
		return NULL;

	const size_t length = strlen(root);
	if (length + 1 >= _MAX_PATH) return NULL;
	memcpy(path, root, length);
	path[length] = FILE_SEPC;
	path[length + 1] = 0;
	return path;
}

MBCHAR *CivPaths::GetHiResPath(MBCHAR * path, size_t size, sint32 scale) const
{
	// the data path is relative to the base directory (civpaths.txt), not to
	// the working directory: started from x64 the base is ".."
	snprintf(path, size, "%s%s%s%sredux_hires%s%dx", m_hdPath, FILE_SEP, m_dataPath, FILE_SEP, FILE_SEP, scale);
	return path;
}

bool CivPaths::FindHiResFile(const MBCHAR * relPath, sint32 scale, MBCHAR * outPath, size_t size) const
{
	if (!relPath || !outPath || size == 0 || scale <= 1)
		return false;

	if (!m_curScenarioPath.empty())
	{
		snprintf(outPath, size, "%s%sredux_hires%s%dx%s%s", m_curScenarioPath.c_str(), FILE_SEP, FILE_SEP, scale, FILE_SEP, relPath);
		if (c3files_PathIsValid(outPath))
			return true;
	}

	if (!m_curScenarioPackPath.empty())
	{
		snprintf(outPath, size, "%s%sredux_hires%s%dx%s%s", m_curScenarioPackPath.c_str(), FILE_SEP, FILE_SEP, scale, FILE_SEP, relPath);
		if (c3files_PathIsValid(outPath))
			return true;
	}

	MBCHAR hiRes[_MAX_PATH];
	GetHiResPath(hiRes, sizeof(hiRes), scale);
	snprintf(outPath, size, "%s%s%s", hiRes, FILE_SEP, relPath);
	if (c3files_PathIsValid(outPath))
		return true;

	outPath[0] = '\0';
	return false;
}

// Each search root has two slots, localized first and default second.
// An empty result means that the caller can still try the next slot.
bool CivPaths::AssetLocation(C3DIR dir, size_t slot, const MBCHAR *file, MBCHAR *path) const
{
	path[0] = 0;
	if (dir < C3DIR_BASE || dir >= C3DIR_MAX) return false;

	const MBCHAR *language = slot % 2 ? m_defaultPath : m_localizedPath;
	const MBCHAR *assets = m_assetPaths[dir];
	if (slot < 4)
	{
		const MBCHAR *scenario = slot < 2 ? GetCurScenarioPath() : GetCurScenarioPackPath();
		if (scenario) BuildPath(path, {scenario, language, assets, file});
		return true;
	}

	const size_t index = (slot - 4) / 2;
	const size_t count = m_extraDataPaths.size();
	if (index < count)
		BuildPath(path, {m_hdPath, m_extraDataPaths[index].c_str(), language, assets, file});
	else if (index == count)
		BuildPath(path, {m_hdPath, m_dataPath, language, assets, file});
#if !defined(USE_SDL)
	else if (index == count + 1 && m_cdPath[0])
		BuildPath(path, {m_cdPath, m_dataPath, language, assets, file});
#endif
	else
		return false;

	return true;
}

MBCHAR *CivPaths::FindFile(C3DIR dir, const MBCHAR *filename, MBCHAR *path,
                           bool silent, bool check_prjfile, bool checkScenario, bool checkLocalizedPath,
                           std::string *scenarioDefault)
{
	if (scenarioDefault) scenarioDefault->clear();
	MBCHAR			fullPath[_MAX_PATH];

	Assert(path != NULL);

	Assert(dir < C3DIR_MAX);

	Assert(filename != NULL);

	if (!path || !filename || strlen(filename) >= _MAX_PATH) return NULL;
	if (dir == C3DIR_DIRECT)
	{
		memmove(path, filename, strlen(filename) + 1);
		return path;
	}
	if (dir == C3DIR_APPBASE)
	{
		const int size = snprintf(fullPath, sizeof(fullPath), "%s%s%s", m_hdPath, FILE_SEP, filename);
		if (size < 0 || size_t(size) >= sizeof(fullPath)) return NULL;
		memcpy(path, fullPath, size + 1);
		return path;
	}

	const size_t first = (checkScenario ? 0 : 4) + (checkLocalizedPath ? 0 : 1);
	for (size_t slot = first; AssetLocation(dir, slot, filename, fullPath); slot += checkLocalizedPath ? 1 : 2)
	{
		if (!fullPath[0] || !c3files_PathIsValid(fullPath)) continue;

		// Only string imports request the matching default table. It must
		// be a sibling in this very scenario or pack.
		if (scenarioDefault && slot < 4 && slot % 2 == 0)
		{
			MBCHAR sibling[_MAX_PATH];
			AssetLocation(dir, slot + 1, filename, sibling);
			if (sibling[0] && strcmp(fullPath, sibling) && c3files_PathIsValid(sibling))
				*scenarioDefault = sibling;
		}
		strcpy(path, fullPath);
		return path;
	}

	if (check_prjfile &&
	    ((dir == C3DIR_PATTERNS) ||
	     (dir == C3DIR_PICTURES)))
	{
		size_t len = strlen(filename);

		if (len > 3)
		{
			strcpy(fullPath, filename);
			fullPath[len-3] = 'r';
			fullPath[len-2] = 'i';
			fullPath[len-1] = 'm';

			if (g_ImageMapPF && g_ImageMapPF->exists(fullPath))
			{
				strcpy(path, filename);
				return path;
			}
		}
	}

	if (!silent)
		c3errors_ErrorDialog("Paths", "'%s' not found in asset tree.", filename);

	return NULL;
}

//----------------------------------------------------------------------------
//
// Name       : CivPaths::FindPath
//
// Description: Get the next possible lookup path
//
// Parameters : dir		type of path to lookup (not really used)
//              num     "index" of path to lookup
//
// Returns    : bool    there may be more paths to lookup
//              path    filled with a found path (set to "" when not found)
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
bool CivPaths::FindPath(C3DIR dir, int num, MBCHAR * path)
{
	return path && num >= 0 && AssetLocation(dir, num, NULL, path);
}

MBCHAR *CivPaths::GetSpecificPath(C3DIR dir, MBCHAR *path, BOOL local)
{
	const size_t slot = 4 + 2 * m_extraDataPaths.size() + (local ? 0 : 1);
	return path && AssetLocation(dir, slot, NULL, path) && path[0] ? path : NULL;
}

MBCHAR *CivPaths::GetScenarioRootPath(MBCHAR *path)
{
	return BuildPath(path, {m_scenariosPath}) ? path : NULL;
}

void CivPaths::SetCurScenarioPath(const MBCHAR *path)
{
	m_curScenarioPath = path;
}

const MBCHAR *CivPaths::GetCurScenarioPath() const
{
	return m_curScenarioPath.empty() ? NULL : m_curScenarioPath.c_str();
}

void CivPaths::ClearCurScenarioPath()
{
	m_curScenarioPath.clear();
}

void CivPaths::SetCurScenarioPackPath(const MBCHAR *path)
{
	m_curScenarioPackPath = path;
}

const MBCHAR *CivPaths::GetCurScenarioPackPath() const
{
	return m_curScenarioPackPath.empty() ? NULL : m_curScenarioPackPath.c_str();
}

void CivPaths::ClearCurScenarioPackPath()
{
	m_curScenarioPackPath.clear();
}

MBCHAR *CivPaths::GetDesktopPath(void)
{
#ifdef WIN32
	MBCHAR		    tempStr[_MAX_PATH] = { 0 };
	ITEMIDLIST *    idList;
	HRESULT		    hr = SHGetSpecialFolderLocation(NULL, CSIDL_DESKTOP, &idList);

	Assert(hr == S_OK);
	if (    (hr != S_OK)
	    ||  !SHGetPathFromIDList(idList, tempStr)
	   )
	{
		MBCHAR * s = _fullpath(tempStr, FILE_SEP, _MAX_PATH);
		Assert(s);
		if (!s) return NULL;
	}

	strcpy(m_desktopPath, tempStr);
	return m_desktopPath;
#else
	return NULL;
#endif
}

// Recently inserted paths take precedence over earlier ones and the base game.
void CivPaths::InsertExtraDataPath(MBCHAR const *path)
{
	m_extraDataPaths.insert(m_extraDataPaths.begin(), path);
}

void CivPaths::FindAndSetLocalizedPath()
{
	Assert(g_theProfileDB);

	// If we have a value in userprofile-utf8.txt
	const MBCHAR* LanguageDir = g_theProfileDB ? g_theProfileDB->GetLanguageDirectory() : "";
	if(LanguageDir[0] != '\0')
	{
		SetLocalizedPath(LanguageDir);
		return;
	}

	const LanguageRecord* lanRec = FindLanguage();

	if(lanRec != NULL)
		SetLocalizedPath(lanRec->GetDirectory());
}

// ctp2-redux: a language of the installed game has its own speech or videos
// (sound, videos); the language folders of the source tree only bring the
// texts. Without this the Windows language picked German texts in an English
// installation on a German Windows.
bool CivPaths::HasOwnMedia(const MBCHAR *languageDir) const
{
	const C3DIR mediaDirs[] = { C3DIR_SOUNDS, C3DIR_VIDEOS };
	for(size_t i = 0; i < sizeof(mediaDirs) / sizeof(mediaDirs[0]); ++i)
	{
		MBCHAR path[_MAX_PATH];
		snprintf(path, sizeof(path), "%s%s%s%s%s%s%s", m_hdPath, FILE_SEP, m_dataPath, FILE_SEP,
		         languageDir, FILE_SEP, m_assetPaths[mediaDirs[i]]);
		if(c3files_PathIsValid(path))
			return true;
	}

	return false;
}

const LanguageRecord* CivPaths::FindLanguage()
{
#if defined(__AUI_USE_SDL__)
	SDL_Locale* locales = SDL_GetPreferredLocales();

	if(locales != NULL)
	{
		// Get the language that matches the IsoCode
		for(size_t j = 0; locales[j].language != NULL; j++)
		{
			for(sint32 i = 0; i < g_theLanguageDB->NumRecords(); i++)
			{
				const LanguageRecord* lanRec = g_theLanguageDB->Get(i);

				if(lanRec->GetDisabled())
					continue;

				if(lanRec->GetHidden())
					continue;

				if(!HasOwnMedia(lanRec->GetDirectory()))
					continue;

				if(strcmp(lanRec->GetIsoCode(), locales[j].language) == 0)
				{
					SDL_free(locales);
					return lanRec;
				}
			}
		}
	}

	SDL_free(locales);

#elif defined(__AUI_USE_DIRECTX__)
	ULONG size = 0;

	GetUILanguageFallbackList(NULL, 0, &size);

	wchar_t* buffer = new wchar_t[size];
	GetUILanguageFallbackList(buffer, size, NULL);

	// Get the language that matches the IsoCode
	while(buffer[0] != L'\0')
	{
		for(sint32 i = 0; i < g_theLanguageDB->NumRecords(); i++)
		{
			const LanguageRecord* lanRec = g_theLanguageDB->Get(i);

			if(lanRec->GetDisabled())
				continue;

			if(lanRec->GetHidden())
				continue;

			if(!HasOwnMedia(lanRec->GetDirectory()))
				continue;

			if(CompareLocals(lanRec->GetIsoCode(), buffer))
			{
				return lanRec;
			}
		}

		while(true)
		{
			buffer++;
			if(buffer[0] == L'\0')
			{
				buffer++;
				break;
			}
		}
	}
#else
#error No locale detection defined for non DX / non SDL builds
#endif

	// Get default Language from database
	for(sint32 i = 0; i < g_theLanguageDB->NumRecords(); i++)
	{
		const LanguageRecord* lanRec = g_theLanguageDB->Get(i);

		if(lanRec->GetDisabled())
			continue;

		if(lanRec->GetHidden())
			continue;

		if(lanRec->GetDefault())
		{
			return lanRec;
		}
	}

	return NULL;
}

void CivPaths::SetLocalizedPath(const MBCHAR *path)
{
	if (!path || strlen(path) >= sizeof(m_localizedPath)) return;
	memmove(m_localizedPath, path, strlen(path) + 1);
#ifdef LINUX
	std::replace(m_localizedPath, m_localizedPath + strlen(m_localizedPath), '\\', FILE_SEPC);
#endif
	if (g_theProfileDB && path != g_theProfileDB->GetLanguageDirectory())
		g_theProfileDB->SetLanguageDirectory(m_localizedPath);
}

bool CivPaths::CompareLocals(const MBCHAR *locale1, const wchar_t* locale2) const
{
	for(size_t i = 0; locale1[i] != '\0'; ++i)
	{
		if(locale1[i] != static_cast<MBCHAR>(locale2[i]))
		{
			return false;
		}
	}

	return true;
}
