#include "c3.h"
#include "String_Search.h"
#include "TextEncoding.h"

#include <algorithm>
#include <cctype>
#include <locale>
#include <stdexcept>
#ifdef TEST_STRING_SEARCH
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#endif

char *  String_Search::s_key            = NULL;
int     String_Search::s_key_length     = 0;
bool    String_Search::s_case_sensitive = false;
int     String_Search::s_skip_table[NUM_CHAR_VALUES];

namespace
{
	// Use the same unsigned index for a letter in the query and an article.
	unsigned char s_searchBytes[NUM_CHAR_VALUES];

	void PrepareSearchBytes(bool caseSensitive)
	{
		for (int i = 0; i < NUM_CHAR_VALUES; ++i)
			s_searchBytes[i] = static_cast<unsigned char>(caseSensitive ? i : std::tolower(i));

		const TextEncoding &encoding = TextEncoding::Language();
		if (caseSensitive || !encoding.CodePage()) return;

		// Lowercase Unicode letters once per query without changing the
		// process locale or assuming its byte encoding matches the game.
		try
		{
#ifdef WIN32
			const std::locale locale("");
#else
			const std::locale locale("C.UTF-8");
#endif
			for (int i = 128; i < NUM_CHAR_VALUES; ++i)
			{
				wchar_t letter = encoding.DecodeByte(static_cast<uint8>(i));
				char lower;
				if (encoding.Encode(std::tolower(letter, locale), lower))
					s_searchBytes[i] = static_cast<unsigned char>(lower);
			}
		}
		catch (const std::runtime_error &)
		{
			// Keep the original byte comparison if the locale is unavailable.
		}
	}

	unsigned char SearchByte(char ch)
	{
		return s_searchBytes[static_cast<unsigned char>(ch)];
	}
}

void String_Search::Set_Search_Key
(
	char * new_key
)
{
	if (!new_key)
		return;

	PrepareSearchBytes(s_case_sensitive);
	s_key           = new_key;
	s_key_length    = static_cast<int>(strlen(s_key));
	std::fill(s_skip_table, s_skip_table + NUM_CHAR_VALUES, s_key_length);

	for (int j = 0; j < s_key_length; j++)
	{
		const unsigned char keyChar = SearchByte(s_key[j]);
		s_skip_table[keyChar] = s_key_length - j - 1;
	}
}

bool String_Search::Search
(
	char const *    my_string,
	char *          new_key
)
{
	if (new_key)
		Set_Search_Key(new_key);

	if (!s_key)
		return false;

	const int length = static_cast<int>(strlen(my_string));
	if (s_key_length > length)
		return false;

	int i = s_key_length - 1;
	for (int j = s_key_length - 1; j >= 0; --i, --j)
	{
		unsigned char textChar = SearchByte(my_string[i]);
		while (textChar != SearchByte(s_key[j]))
		{
			i += std::max(s_key_length - j, s_skip_table[textChar]);
			if (i >= length)
				return false;

			j = s_key_length - 1;
			textChar = SearchByte(my_string[i]);
		}
	}

	return true;
}

void String_Search::Set_Case_Sensitive
(
	bool case_sensitive
)
{
	s_case_sensitive = case_sensitive;
}

#ifdef TEST_STRING_SEARCH
int main()
{
	char my_string[1024];
	char key[256];

	key[0] = 0;

	printf("Enter main string\n");
	gets(my_string);

	while (strcmp(key, "STOP"))
	{

		printf("Enter the search key. 'STOP' to end.\n");
		gets(key);

		String_Search::Set_Search_Key(key);

		if (String_Search::Search(my_string))
			printf("YES\n");
		else
			printf("NO\n");

	}
}
#endif
