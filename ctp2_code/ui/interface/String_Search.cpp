#include "String_Search.h"
#include "../../gs/fileio/DisplayText.h"

String_Search::String_Search(const std::string &key)
	: m_valid(key.find('\0') == std::string::npos && DisplayText::Fold(key.c_str(), m_key))
{
}

bool String_Search::Search(const char *text) const
{
	std::string value;
	return m_valid && text && DisplayText::Fold(text, value) && value.find(m_key) != std::string::npos;
}
