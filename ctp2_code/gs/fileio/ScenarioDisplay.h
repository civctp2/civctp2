#ifndef CTP2_SCENARIO_DISPLAY_H
#define CTP2_SCENARIO_DISPLAY_H

#include <cstdio>
#include <cstring>
#include "SavePath.h"
#include "Utf8.h"

// Only presentation data can come from the language folder. The catalogue
// reads the original pair and pack count directly from the shared files.
namespace ScenarioDisplay
{
	enum class Source { Absent, Invalid, Original, Localized };

	template<class Reader>
	Source Load(const SavePath &folder, const char *language, const char *name, Reader read)
	{
		bool invalid = false;
		for (Source source : {Source::Localized, Source::Original})
		{
			const bool local = source == Source::Localized;
			if (local && (!language || !*language)) continue;
			const SavePath path = (local ? folder.Child(language) : folder).Child(name);
			if (!path.IsRegularFile()) continue;

			FILE *file = path.Open();
			if (file)
			{
				const bool ok = read(file) && !ferror(file);
				fclose(file);
				if (ok) return source;
			}
			invalid = true;
		}
		return invalid ? Source::Invalid : Source::Absent;
	}

	template<size_t N>
	bool ReadLine(FILE *file, char (&line)[N])
	{
		size_t length = 0;
		int ch;
		while ((ch = fgetc(file)) != EOF && ch != '\n')
		{
			if (ch == '\r')
			{
				if (fgetc(file) != '\n') return false;
				break;
			}
			if (!ch || length + 1 >= N) return false;
			line[length++] = static_cast<char>(ch);
		}
		line[length] = '\0';
		return length && !ferror(file) && Utf8::Valid(line, length)
		    && (length < 3 || memcmp(line, "\xef\xbb\xbf", 3) != 0);
	}

	template<size_t N, size_t D>
	bool ReadCaption(FILE *file, char (&name)[N], char (&description)[D])
	{
		if (ReadLine(file, name) && ReadLine(file, description)) return true;
		name[0] = description[0] = '\0';
		return false;
	}
}

#endif
