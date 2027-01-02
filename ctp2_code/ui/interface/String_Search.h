#ifndef CTP2_STRING_SEARCH_H
#define CTP2_STRING_SEARCH_H

#include <string>

// Case-insensitive substring search for localized, human-readable text.
// Never use the folded form as a resource key, a path or a player's name.
class String_Search
{
public:
	explicit String_Search(const std::string &key);
	bool Search(const char *text) const;

private:
	std::string m_key;
	bool m_valid;
};

#endif
