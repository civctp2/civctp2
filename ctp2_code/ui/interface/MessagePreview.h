#ifndef CTP2_MESSAGE_PREVIEW_H
#define CTP2_MESSAGE_PREVIEW_H

#include <cstring>
#include <string>

namespace MessagePreview
{
	inline std::string Format(const char *date, const char *body)
	{
		std::string text = date;
		text += ": ";
		// Strip markup from the message only. A date is plain text.
		for (const char *p = body; p && *p; ++p)
		{
			if (*p == '<')
			{
				const char *end = strchr(p + 1, '>');
				if (end)
				{
					p = end;
					continue;
				}
			}
			text += static_cast<unsigned char>(*p) < ' ' ? ' ' : *p;
		}
		return text;
	}

	// The font returns a byte offset at a character boundary. When
	// replacing a space, the next character already starts at that offset.
	inline size_t BreakLine(std::string &text, size_t offset)
	{
		if (offset > 0 && text[offset - 1] == ' ')
		{
			text[offset - 1] = '\n';
			return offset;
		}
		text.insert(offset, 1, '\n');
		return offset + 1;
	}
}

#endif
