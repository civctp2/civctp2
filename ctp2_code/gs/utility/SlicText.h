#ifndef CTP2_SLIC_TEXT_H
#define CTP2_SLIC_TEXT_H

#include "../fileio/Utf8.h"

namespace SlicText
{
	// Braces and '#' are ASCII and cannot occur inside a UTF-8 scalar.
	// Keep malformed or oversized expressions literal. Replacements are
	// text, never a second layer of commands.
	template<size_t Limit, class Expand>
	void Interpret(const char *input, char *out, size_t capacity, Expand expand)
	{
		if (!out || !capacity) return;
		size_t remaining = capacity - 1;
		while (input && *input && remaining)
		{
			const char *literal = input;
			const char *next = std::strchr(input, '{');
			if (!next)
			{
				Utf8::Copy(out, remaining + 1, input);
				return;
			}
			char replacement[Limit] = {};
			if (next == input)
			{
				++next;
				const char *end = std::strpbrk(next, "#}");
				if (end && end - next < static_cast<std::ptrdiff_t>(Limit))
				{
					const char *suffix = *end == '#' ? end + 1 : end;
					const char *close = std::strchr(suffix, '}');
					if (close && close - suffix < static_cast<std::ptrdiff_t>(Limit))
					{
						char expression[Limit], category[Limit];
						Utf8::Copy(expression, end - next + 1, next);
						Utf8::Copy(category, close - suffix + 1, suffix);
						if (expand(expression, category, replacement, Limit))
						{
							replacement[Limit - 1] = 0;
							literal = replacement;
							next = close + 1;
						}
					}
				}
			}
			const size_t length = literal == input ? next - literal : std::strlen(literal);
			const size_t count = Utf8::Prefix(literal, length < remaining ? length : remaining);
			std::memcpy(out, literal, count);
			out += count;
			if (count < length) break;
			remaining -= count;
			input = next;
		}
		*out = 0;
	}
}

#endif
