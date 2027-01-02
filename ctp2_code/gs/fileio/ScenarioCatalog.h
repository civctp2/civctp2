#ifndef CTP2_SCENARIO_CATALOG_H
#define CTP2_SCENARIO_CATALOG_H

#include "SavePath.h"
#include <string>
#include <vector>

namespace ScenarioCatalog
{
	// Original Windows installations contain both SCEN0000 and scen0000
	// spellings. Only this reserved prefix is independent of case.
	inline int Slot(const std::string &name)
	{
		if (name.size() != 8) return -1;
		for (size_t i = 0; i < 4; ++i)
			if (name[i] != "scen"[i] && name[i] != "SCEN"[i]) return -1;
		int number = 0;
		for (size_t i = 4; i < 8; ++i)
		{
			if (name[i] < '0' || name[i] > '9') return -1;
			number = 10 * number + (name[i] - '0');
		}
		return number;
	}

	struct Entry
	{
		SavePath folder;
		std::string key;
	};

	inline std::vector<Entry> List(const SavePath &pack, int count,
	                               const char *infoFile, size_t keyCapacity)
	{
		const std::string name = pack.DisplayName();
		if (count <= 0 || count > 10000 || !SavePath::ValidName(name) ||
		    name.size() + 9 >= keyCapacity) return {};

		std::vector<SavePath> folders(count);
		std::vector<bool> ambiguous(count);
		for (const SavePath &folder : pack.List(SavePath::Kind::FOLDERS))
		{
			const int number = Slot(folder.DisplayName());
			if (number < 0 || number >= count || !folder.Child(infoFile).IsRegularFile())
				continue;
			if (!folders[number].Empty()) ambiguous[number] = true;
			folders[number] = folder;
		}

		std::vector<Entry> result;
		for (int i = 0; i < count; ++i)
		{
			if (ambiguous[i] || folders[i].Empty()) continue;
			// Keep the exact native directory for I/O and a portable key for
			// saves and network play. Never derive it from a translated title
			// or a legacy Windows short path.
			result.push_back(Entry{folders[i], name + "/scen" + folders[i].DisplayName().substr(4)});
		}
		return result;
	}
}

#endif
