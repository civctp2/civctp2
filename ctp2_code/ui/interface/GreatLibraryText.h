#ifndef CTP2_GREAT_LIBRARY_TEXT_H
#define CTP2_GREAT_LIBRARY_TEXT_H

#include <algorithm>
#include <cstdio>
#include <string>
#include <unordered_map>

// c3files_OpenText validates UTF-8 before parsing. All delimiters are
// ASCII, so none of these slices can start or end inside a scalar.
class GreatLibraryText
{
	typedef std::unordered_map<std::string, std::string> Entries;
	Entries m_entries;

public:
	const char *Lookup(const char *key) const
	{
		if (!key) return NULL;
		Entries::const_iterator it = m_entries.find(key);
		return it == m_entries.end() ? NULL : it->second.c_str();
	}

	const char *Load(FILE *file, size_t capacity, size_t &line)
	{
		line = 1;
		std::string data;
		char block[8192];
		while (size_t size = fread(block, 1, sizeof(block), file))
			data.append(block, size);
		if (ferror(file)) return "cannot read file";
		return Parse(data, capacity, line);
	}

	const char *Parse(const std::string &data, size_t capacity, size_t &line)
	{
		const size_t none = std::string::npos;
		Entries entries;
		size_t pos = 0;
		while ((pos = data.find('[', pos)) != none)
		{
			const size_t close = data.find_first_of("]\r\n[", pos + 1);
			if (close == none || data[close] != ']' || close == pos + 1 ||
			    close - pos - 1 >= 1024)
				return Error(data, pos, line, "invalid section key");

			size_t start = close + 1;
			// A line break or a single space can separate key and value.
			// Inline values can also start immediately after the bracket.
			if (start < data.size())
			{
				if (data.compare(start, 2, "\r\n") == 0) start += 2;
				else if (data.find_first_of("\r\n \t", start) == start) ++start;
			}
			const size_t end = data.find("[END]", start);
			if (end == none)
				return Error(data, pos, line, "missing [END]");
			if (end - start >= capacity)
				return Error(data, pos, line, "entry exceeds display buffer");

			// Repeated keys intentionally select the last definition.
			entries[data.substr(pos + 1, close - pos - 1)] =
				data.substr(start, end - start);
			pos = end + 5;
		}
		m_entries.swap(entries);
		return NULL;
	}

private:
	static const char *Error(const std::string &data, size_t pos, size_t &line,
	                         const char *reason)
	{
		line = 1 + std::count(data.begin(), data.begin() + pos, '\n');
		return reason;
	}
};

#endif
