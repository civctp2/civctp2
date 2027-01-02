//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Loads Scenarios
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
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - Fixed memory leak in LoadScenarioPackData, by Martin Gühmann.
//
//----------------------------------------------------------------------------

#include "c3.h"


#include "CivPaths.h"
#include "civscenarios.h"
#include "gamefile.h"
#include "civapp.h"
#include "profileDB.h"
#include "c3errors.h"
#include "ScenarioDisplay.h"
#include "SavePath.h"
#include "ScenarioCatalog.h"

extern CivApp *g_civApp;
extern CivPaths		*g_civPaths;

CivScenarios		*g_civScenarios = NULL;


void CivScenarios::Initialize(void)
{
	g_civScenarios = new CivScenarios();
}


void CivScenarios::Cleanup(void)
{
	if (g_civScenarios) {
		delete g_civScenarios;
		g_civScenarios = NULL;
	}
}


CivScenarios::CivScenarios()
{
	m_numScenarioPacks = 0;
	m_scenarioPacks = NULL;

	LoadData();
}


CivScenarios::~CivScenarios()
{
	if (m_scenarioPacks)
		ClearData();
}


bool ScenarioText::LoadDisplay(const MBCHAR *directory, const MBCHAR *fileName)
{
	name[0] = description[0] = 0;
	if (!directory || !*directory) return false;
	const auto source = ScenarioDisplay::Load(SavePath(directory), g_civPaths->GetLocalizedPath(),
		fileName, [this](FILE *file) { return ScenarioDisplay::ReadCaption(file, name, description); });
	return source == ScenarioDisplay::Source::Localized || source == ScenarioDisplay::Source::Original;
}

void CivScenarios::LoadScenarioData(Scenario *scenario, MBCHAR *scenPath)
{
	scenario->m_name[0] = scenario->m_description[0] = 0;
	FILE *file = SavePath(scenPath).Child(k_SCENARIO_INFO_FILENAME).Open();
	if (!file) return;
	ScenarioDisplay::ReadCaption(file, scenario->m_name, scenario->m_description);
	fclose(file);
}

void CivScenarios::LoadScenarioPackData(ScenarioPack *pack, const SavePath &packPath)
{
	pack->m_numScenarios = 0;
	pack->m_scenarios = NULL;
	pack->m_name[0] = '\0';
	pack->m_description[0] = '\0';

	FILE *listFile = packPath.Child(k_SCENARIO_PACK_LIST_FILENAME).Open();
	if (!listFile) return;

	const bool valid = ScenarioDisplay::ReadCaption(listFile, pack->m_name, pack->m_description);
	sint32 numScenarios = 0;
	if (!valid || fscanf(listFile, "%d", &numScenarios) != 1)
	{
		pack->m_name[0] = pack->m_description[0] = 0;
		numScenarios = 0;
	}
	fclose(listFile);

	const auto entries = ScenarioCatalog::List(packPath, numScenarios,
	                                          k_SCENARIO_INFO_FILENAME, k_SCENARIO_NAME_MAX);
	if (entries.empty()) return;
	pack->m_scenarios = new Scenario[entries.size()];
	for (const auto &entry : entries)
	{
		const std::string path = entry.folder.SystemPath();
		if (path.empty() || path.size() + 1 + strlen(k_SCENARIO_DEFAULT_SAVED_GAME_NAME) >= _MAX_PATH)
			continue;

		Scenario &scenario = pack->m_scenarios[pack->m_numScenarios++];
		scenario.m_key = entry.key;
		strcpy(scenario.m_path, path.c_str());
		LoadScenarioData(&scenario, scenario.m_path);
	}
}

void CivScenarios::LoadData(void)
{
	MBCHAR rootPath[_MAX_PATH];
	g_civPaths->GetScenarioRootPath(rootPath);
	std::vector<SavePath> packs;
	for (const SavePath &path : SavePath(rootPath).List(SavePath::Kind::FOLDERS))
	{
		if (!path.Child(k_SCENARIO_PACK_LIST_FILENAME).IsRegularFile()) continue;
		const std::string system = path.SystemPath();
		if (system.empty() || system.size() + 2 + strlen("scen0000") +
		    strlen(k_SCENARIO_DEFAULT_SAVED_GAME_NAME) >= _MAX_PATH) continue;
		packs.push_back(path);
	}
	if (packs.empty()) return;

	m_scenarioPacks = new ScenarioPack[packs.size()];
	for (const SavePath &path : packs)
	{
		ScenarioPack &pack = m_scenarioPacks[m_numScenarioPacks];
		pack.m_index = m_numScenarioPacks++;
		strcpy(pack.m_path, path.SystemPath().c_str());
		LoadScenarioPackData(&pack, path);
	}
}

void CivScenarios::ClearData(void)
{
	sint32		i;

	for (i=0; i<m_numScenarioPacks; i++) {
		delete[] m_scenarioPacks[i].m_scenarios;
	}

	delete[] m_scenarioPacks;

	m_numScenarioPacks = 0;
	m_scenarioPacks = NULL;
}


void CivScenarios::ReloadData(void)
{
	if (m_scenarioPacks) {
		ClearData();
	}

	LoadData();
}

ScenarioPack *CivScenarios::GetScenarioPack(sint32 which)
{
	Assert(which >= 0 && which < m_numScenarioPacks);
	if (which < 0 || which >= m_numScenarioPacks) return NULL;

	return &m_scenarioPacks[which];
}

ScenarioPack *CivScenarios::GetScenarioPackByPath(const MBCHAR *path)
{
	sint32 p;
	for(p = 0; p < m_numScenarioPacks; p++) {
		if(!stricmp(path, m_scenarioPacks[p].m_path)) {
			return &m_scenarioPacks[p];
		}
	}
	return NULL;
}


BOOL CivScenarios::FindScenario(const MBCHAR *key, ScenarioPack **pack, Scenario **scen, bool allowTitle)
{
	*pack = NULL;
	*scen = NULL;
	if (!key || !*key) return FALSE;
	// Only the command line accepts a title. Saved and network identities
	// are matched exactly, never by locale-dependent collation.
	const bool title = allowTitle && !strchr(key, '/');
	for (sint32 i = 0; i < m_numScenarioPacks; ++i)
	{
		ScenarioPack &candidate = m_scenarioPacks[i];
		for (sint32 j = 0; j < candidate.m_numScenarios; ++j)
		{
			Scenario &entry = candidate.m_scenarios[j];
			if (title ? strcmp(key, entry.m_name) != 0 : entry.SaveKey() != key) continue;
			// A stale catalog must not silently select the base databases.
			if (*scen || entry.SaveKey().empty() || !*entry.m_name ||
			    !SavePath(entry.m_path).Child(k_SCENARIO_INFO_FILENAME).IsRegularFile() ||
			    !SavePath(candidate.m_path).Child(k_SCENARIO_PACK_LIST_FILENAME).IsRegularFile())
			{
				*pack = NULL;
				*scen = NULL;
				return FALSE;
			}
			*pack = &candidate;
			*scen = &entry;
		}
	}
	return *scen != NULL;
}

BOOL CivScenarios::FindScenarioFromSaveFile(const SavePath &file, ScenarioPack **pack, Scenario **scen)
{
	*pack = NULL;
	*scen = NULL;
	if (stricmp(file.DisplayName().c_str(), k_SCENARIO_DEFAULT_SAVED_GAME_NAME) != 0) return FALSE;
	SavePath::Stamp stamp;
	if (!file.Observe(stamp) || !stamp.present) return FALSE;
	for (sint32 i = 0; i < m_numScenarioPacks; ++i)
	{
		ScenarioPack &candidate = m_scenarioPacks[i];
		for (sint32 j = 0; j < candidate.m_numScenarios; ++j)
		{
			Scenario &entry = candidate.m_scenarios[j];
			SavePath candidateFile;
			if (!FindSavedGame(entry.m_path, candidateFile) || !candidateFile.Matches(stamp)) continue;
			return FindScenario(entry.SaveKey().c_str(), pack, scen);
		}
	}
	return FALSE;
}

bool CivScenarios::SelectScenario(ScenarioPack *pack, Scenario *scen)
{
	if (!pack || !scen) return false;
	const std::string key = scen->SaveKey();
	ScenarioPack *installed;
	Scenario *entry;
	if (!FindScenario(key.c_str(), &installed, &entry) || installed != pack || entry != scen)
	{
		c3errors_ErrorDialog("Scenario", "Invalid scenario directory or UTF-8 description.");
		return false;
	}
	SavePath templatePath;
	if (FindSavedGame(scen->m_path, templatePath))
	{
		// Check the template before replacing any live database with a mod.
		SaveInfo info;
		info.pathName = templatePath;
		const bool ok = GameFile::ValidateGameFile(&info) && info.isScenario;
		if (!ok)
		{
			c3errors_ErrorDialogFromDB("LOAD_ERROR", "LOAD_NOT_A_SAVEGAME_FILE");
			return false;
		}
	}
	g_civPaths->SetCurScenarioPath(scen->m_path);
	g_civPaths->SetCurScenarioPackPath(pack->m_path);
	g_theProfileDB->SetIsScenario(TRUE);
	strcpy(g_scenarioName, key.c_str());
	g_civApp->CleanupAppDB();
	return g_civApp->InitializeAppDB();
}

bool CivScenarios::FindSavedGame(const MBCHAR *directory, SavePath &path)
{
	if (!directory || !*directory) return false;

	const SavePath folder(directory);
	path = folder.Child(k_SCENARIO_DEFAULT_SAVED_GAME_NAME);
	if (path.IsRegularFile()) return true;

#ifndef WIN32
	// A scenario from Windows may spell savegame.c2g differently.
	// Keep the actual filename for both the header and the game. If two
	// files match, directory order must not decide which game to start.
	bool found = false;
	for (const SavePath &file : folder.List(SavePath::Kind::FILES))
	{
		if (strcasecmp(file.DisplayName().c_str(), k_SCENARIO_DEFAULT_SAVED_GAME_NAME) != 0) continue;
		if (found) return false;
		path = file;
		found = true;
	}
	return found;
#else
	return false;
#endif
}

BOOL CivScenarios::ScenarioHasSavedGame(Scenario *scen)
{
	SavePath path;
	return scen && FindSavedGame(scen->m_path, path);
}

SaveInfo *CivScenarios::LoadSaveInfo(Scenario *scen)
{
	SavePath path;
	if (!scen || !FindSavedGame(scen->m_path, path)) return NULL;

	SaveInfo *info = new SaveInfo;
	info->pathName = path;
	if (GameFile::FetchExtendedSaveInfo(path, info)) return info;

	delete info;
	return NULL;
}

CIV_SCEN_ERR CivScenarios::MakeNewPack(MBCHAR *dirName, MBCHAR *packName, MBCHAR *packDesc)
{
	MBCHAR				path[_MAX_PATH],
					rootPath[_MAX_PATH];
#ifdef WIN32
	struct _stat		tmpstat;
#else
	struct stat		tmpstat;
#endif

	g_civPaths->GetScenarioRootPath(rootPath);

	sprintf(path, "%s%s%s", rootPath, FILE_SEP, dirName);

	int rc;
#ifdef WIN32
	rc = _stat(path, &tmpstat);
#else
	rc = stat(path, &tmpstat);
#endif
	if (rc == 0) {
		return CIV_SCEN_DIR_EXISTS;
	}

	c3files_CreateDirectory(path);

	strcat(path, FILE_SEP "packlist.txt");
	FILE *packlist = fopen(path, "w");
	Assert(packlist);
	if(!packlist)
		return CIV_SCEN_CANT_CREATE_FILE;

	fprintf(packlist, "%s\n", packName);
	fprintf(packlist, "%s\n", packDesc);
	fprintf(packlist, "0\n");

	fclose(packlist);

	ReloadData();

	return CIV_SCEN_OK;
}

CIV_SCEN_ERR CivScenarios::UpdatePacklist(ScenarioPack *pack)
{
	MBCHAR path[_MAX_PATH];
	sprintf(path, "%s%spacklist.txt", pack->m_path, FILE_SEP);

	FILE *packList = fopen(path, "w");

	Assert(packList);
	if(!packList) {
		return CIV_SCEN_CANT_CREATE_FILE;
	}

	fprintf(packList, "%s\n", pack->m_name);
	fprintf(packList, "%s\n", pack->m_description);
	fprintf(packList, "%d\n", pack->m_numScenarios);

	fclose(packList);

	return CIV_SCEN_OK;
}

CIV_SCEN_ERR CivScenarios::MakeNewScenario(ScenarioPack *pack, MBCHAR *scenName, MBCHAR *scenDesc)
{
#ifdef WIN32
	struct _stat		tmpstat;
#else
	struct stat		tmpstat;
#endif

	MBCHAR scenPath[_MAX_PATH];
	sprintf(scenPath, "%s%sscen%04d", pack->m_path, FILE_SEP, pack->m_numScenarios);

	int rc;
#ifdef WIN32
	rc = _stat(scenPath, &tmpstat);
#else
	rc = stat(scenPath, &tmpstat);
#endif
	if (rc == 0) {
		return CIV_SCEN_DIR_EXISTS;
	}

	c3files_CreateDirectory(scenPath);

	MBCHAR descPath[_MAX_PATH];
	sprintf(descPath, "%s%sscenario.txt", scenPath, FILE_SEP);
	FILE *scenFile = fopen(descPath, "w");
	Assert(scenFile);
	if(!scenFile)
		return CIV_SCEN_CANT_CREATE_FILE;

	fprintf(scenFile, "%s\n", scenName);
	fprintf(scenFile, "%s\n", scenDesc);
	fclose(scenFile);

	MBCHAR dataPath[_MAX_PATH];
	sprintf(dataPath, "%s%sdefault", scenPath, FILE_SEP);
	c3files_CreateDirectory(dataPath);

	strcat(dataPath, FILE_SEP "gamedata");
	c3files_CreateDirectory(dataPath);

	MBCHAR filePath[_MAX_PATH];
	sprintf(filePath, "%s%sscenario.slc", dataPath, FILE_SEP);

	FILE *script = fopen(filePath, "w");
	Assert(script);
	if(!script)
		return CIV_SCEN_CANT_CREATE_FILE;

	fprintf(script, "// Scenario script for %s\n", scenName);
	fclose(script);

	pack->m_numScenarios++;
	UpdatePacklist(pack);

	ReloadData();

	return CIV_SCEN_OK;
}
