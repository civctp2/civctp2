#ifdef HAVE_PRAGMA_ONCE
#pragma once
#endif

#ifndef __CIVSCENARIOS_H__
#define __CIVSCENARIOS_H__

#define k_SCENARIO_PACK_NAME_MAX		_MAX_PATH
#define k_SCENARIO_PACK_DESC_MAX		512
#define k_SCENARIO_NAME_MAX				_MAX_PATH
#define k_SCENARIO_DESC_MAX				512

#define k_SCENARIO_PACK_LIST_FILENAME	"packlist.txt"
#define k_SCENARIO_INFO_FILENAME		"scenario.txt"

#define k_SCENARIO_DEFAULT_SAVED_GAME_NAME	"savegame.c2g"

#include <string>

struct ScenarioText {
	MBCHAR name[k_SCENARIO_NAME_MAX];
	MBCHAR description[k_SCENARIO_DESC_MAX];

	bool LoadDisplay(const MBCHAR *directory, const MBCHAR *fileName);
};

struct Scenario {
	// Stable across translations and installation roots. Empty if not portable.
	const std::string &SaveKey() const { return m_key; }
	std::string m_key;
	MBCHAR		m_path[_MAX_PATH];
	MBCHAR		m_name[k_SCENARIO_NAME_MAX];
	MBCHAR		m_description[k_SCENARIO_DESC_MAX];
};

struct ScenarioPack {
	sint32      m_index;
	MBCHAR		m_path[_MAX_PATH];
	MBCHAR		m_name[k_SCENARIO_PACK_NAME_MAX];
	MBCHAR		m_description[k_SCENARIO_PACK_DESC_MAX];
	sint32		m_numScenarios;
	Scenario	*m_scenarios;
};

class SaveInfo;
class SavePath;

enum CIV_SCEN_ERR {
	CIV_SCEN_OK,
	CIV_SCEN_DIR_EXISTS,
	CIV_SCEN_CANT_CREATE_FILE,
	CIV_SCEN_UNKNOWN
};

class CivScenarios
{
public:
	static void Initialize(void);
	static void Cleanup(void);

	CivScenarios();
	~CivScenarios();

	void	LoadScenarioData(Scenario *scenario, MBCHAR *scenPath);
	void	LoadScenarioPackData(ScenarioPack *pack, const class SavePath &packPath);
	void	LoadData(void);

	void	ClearData(void);

	void	ReloadData(void);

	sint32			GetNumScenarioPacks(void) const { return m_numScenarioPacks; }
	ScenarioPack	*GetScenarioPack(sint32 which);
	ScenarioPack    *GetScenarioPackByPath(const MBCHAR *path);





	BOOL FindScenario(const MBCHAR *key, ScenarioPack **pack, Scenario **scen, bool allowTitle = false);

	BOOL FindScenarioFromSaveFile(const class SavePath &saveFile, ScenarioPack **pack, Scenario **scen);


	bool SelectScenario(ScenarioPack *pack, Scenario *scen);
	static bool FindSavedGame(const MBCHAR *directory, SavePath &path);
	BOOL ScenarioHasSavedGame(Scenario *scen);




	SaveInfo *LoadSaveInfo(Scenario *scen);

	CIV_SCEN_ERR MakeNewPack(MBCHAR *dirName, MBCHAR *packName, MBCHAR *packDesc);
	CIV_SCEN_ERR UpdatePacklist(ScenarioPack *pack);
	CIV_SCEN_ERR MakeNewScenario(ScenarioPack *pack, MBCHAR *scenName, MBCHAR *scenDesc);

private:
	sint32			m_numScenarioPacks;
	ScenarioPack	*m_scenarioPacks;
};

extern CivScenarios		*g_civScenarios;

#endif
