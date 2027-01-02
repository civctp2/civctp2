#ifndef CTP2_ASSET_PATH_H
#define CTP2_ASSET_PATH_H

#include <cstdio>
#include <cstring>
#include <initializer_list>

// civpaths.txt consists of whitespace-separated directory names. Components
// and generated paths must fit completely, even when one letter takes several
// bytes. A truncated path could point at a different file.
namespace AssetPath
{
	enum class Field { Value, End, Invalid };

	inline bool Space(int ch)
	{
		return ch == ' ' || (ch >= '\t' && ch <= '\r');
	}

	template<size_t N>
	Field Read(FILE *input, char (&path)[N], char separator)
	{
		path[0] = 0;
		int ch;
		do { ch = fgetc(input); } while (Space(ch));
		if (ch == EOF) return ferror(input) ? Field::Invalid : Field::End;

		size_t length = 0;
		while (ch != EOF && !Space(ch))
		{
			if (!ch || length + 1 >= N)
			{
				path[0] = 0;
				return Field::Invalid;
			}
			path[length++] = ch == '\\' ? separator : static_cast<char>(ch);
			ch = fgetc(input);
		}
		path[length] = 0;
		return ferror(input) ? Field::Invalid : Field::Value;
	}

	template<size_t N>
	bool Join(char (&path)[N], char separator, std::initializer_list<const char *> parts)
	{
		size_t used = 0;
		for (const char *part : parts)
		{
			if (!part) continue;  // Optional file name in a directory lookup.
			const size_t length = strlen(part);
			if (length + (used ? 1 : 0) >= N - used)
			{
				path[0] = 0;
				return false;
			}
			if (used) path[used++] = separator;
			memcpy(path + used, part, length);
			used += length;
		}
		path[used] = 0;
		return used != 0;
	}
}

#endif
