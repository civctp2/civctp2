#include "DisplayText.h"

#define UTF8PROC_STATIC
#include "../../libs/utf8proc/utf8proc.h"
#include <cstdlib>
#include <memory>

bool DisplayText::Fold(const char *text, std::string &key)
{
	if (!text) return false;
	const auto options = static_cast<utf8proc_option_t>(
		UTF8PROC_NULLTERM | UTF8PROC_STABLE | UTF8PROC_CASEFOLD | UTF8PROC_COMPOSE);
	utf8proc_uint8_t *bytes = nullptr;
	const auto count = utf8proc_map(reinterpret_cast<const utf8proc_uint8_t *>(text),
	                                 0, &bytes, options);
	if (count < 0) return false;
	std::unique_ptr<void, decltype(&std::free)> owner(bytes, &std::free);
	key.assign(reinterpret_cast<const char *>(bytes), static_cast<size_t>(count));
	return true;
}

std::string DisplayText::SortKey(const char *text)
{
	std::string key;
	if (text && !Fold(text, key))
	{
		// Keep malformed input after valid labels, even in a mixed list.
		key.assign(1, '\xff');
		key.append(text);
	}
	return key;
}

int DisplayText::Compare(const char *left, const char *right)
{
	return SortKey(left).compare(SortKey(right));
}
