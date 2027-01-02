#ifndef CTP2_SCENARIO_CALENDAR_H
#define CTP2_SCENARIO_CALENDAR_H

#include <cstdio>
#include <string>
#include <vector>
#include "Utf8.h"

// Display labels only. The game clock and the numeric year used by SLIC
// do not depend on these strings.
class ScenarioCalendar
{
public:
	void Clear() { m_labels.clear(); }
	bool Empty() const { return m_labels.empty(); }

	const char *Label(int round) const
	{
		if (round < 0 || Empty()) return "";
		const size_t index = static_cast<size_t>(round);
		return (index < m_labels.size() ? m_labels[index] : m_labels.back()).c_str();
	}

	bool Load(FILE *file)
	{
		Clear();
		if (!file) return false;
		std::vector<std::string> labels;
		std::string line;
		for (;;)
		{
			const int ch = fgetc(file);
			if (ch != '\n' && ch != EOF)
			{
				line += static_cast<char>(ch);
				continue;
			}
			if (!line.empty() && line.back() == '\r') line.pop_back();
			if (!line.empty())
			{
				// Original scenarios repeat a turn number. Their labels
				// are indexed by row, starting with round zero.
				const size_t comma = line.find_first_not_of("0123456789");
				if (comma == std::string::npos || !comma || line[comma] != ',' ||
				    comma + 1 == line.size() || line.find('\r') != std::string::npos ||
				    !Utf8::Valid(line)) return false;
				labels.push_back(line.substr(comma + 1));
			}
			if (ch == EOF) break;
			line.clear();
		}
		if (ferror(file) || labels.empty()) return false;
		m_labels.swap(labels);
		return true;
	}

private:
	std::vector<std::string> m_labels;
};

#endif
