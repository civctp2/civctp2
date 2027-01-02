#include "Graphemes.h"
#include "Utf8.h"

#define UTF8PROC_STATIC
#include "../../libs/utf8proc/utf8proc.h"
#include <algorithm>

namespace
{
	// utf8proc tracks context across pairs (e.g. flags and ZWJ sequences).
	struct GraphemeBreaks
	{
		utf8proc_int32_t previous = -1;
		utf8proc_int32_t state = 0;

		bool Before(utf8proc_int32_t current)
		{
			const bool boundary = previous < 0 ||
				utf8proc_grapheme_break_stateful(previous, current, &state);
			previous = current;
			return boundary;
		}
	};

	bool LetterOrNumber(uint32_t code)
	{
		const auto category = utf8proc_category(code);
		return (category >= UTF8PROC_CATEGORY_LU && category <= UTF8PROC_CATEGORY_LO)
		    || (category >= UTF8PROC_CATEGORY_ND && category <= UTF8PROC_CATEGORY_NO);
	}
}

Utf8::Graphemes::Graphemes(const char *text)
{
	Build(text, false);
}

Utf8::Graphemes::Graphemes(const std::wstring &text)
{
	std::string bytes;
	FromWide(text.data(), text.size(), bytes);
	Build(bytes.c_str(), true);
}

void Utf8::Graphemes::Build(const char *text, bool wide)
{
	// Each scalar starts at most one grapheme. Reserve space for the
	// end offset too, without counting UTF-8 continuation bytes as stops.
	const char *end = text;
	size_t scalars = 0;
	for (; *end; ++end)
		if (!Continuation(*end)) ++scalars;
	m_stops.reserve(scalars + 1);

	const char *cursor = text;
	GraphemeBreaks breaks;
	size_t position = 0;
	while (cursor < end)
	{
		const auto current = static_cast<utf8proc_int32_t>(Next(cursor, end));
		if (breaks.Before(current))
			m_stops.push_back({position, LetterOrNumber(current)});
		position = wide ? position + ((sizeof(wchar_t) == 2 && current > 0xffff) ? 2 : 1)
		                : static_cast<size_t>(cursor - text);
	}
	m_stops.push_back({position, false});
}

size_t Utf8::Graphemes::Index(size_t offset) const
{
	auto it = std::upper_bound(m_stops.begin(), m_stops.end(), offset,
		[](size_t pos, const Stop &stop) { return pos < stop.offset; });
	return (it - m_stops.begin()) - 1;
}

size_t Utf8::Graphemes::Floor(size_t offset) const
{
	return m_stops[Index(offset)].offset;
}

size_t Utf8::Graphemes::Ceil(size_t offset) const
{
	size_t i = Index(offset);
	if (m_stops[i].offset < offset && i + 1 < m_stops.size()) ++i;
	return m_stops[i].offset;
}

bool Utf8::Graphemes::IsWord(size_t offset) const
{
	return m_stops[Index(offset)].word;
}

// In word mode, cross the separators and the next run of letters or numbers.
size_t Utf8::Graphemes::Left(size_t offset, bool word) const
{
	size_t i = Index(offset);
	if (word)
	{
		while (i && !m_stops[i - 1].word) --i;
		while (i && m_stops[i - 1].word) --i;
	}
	else if (i && m_stops[i].offset == offset)
		--i;
	return m_stops[i].offset;
}

size_t Utf8::Graphemes::Right(size_t offset, bool word) const
{
	size_t i = Index(offset);
	if (word)
	{
		while (i + 1 < m_stops.size() && !m_stops[i].word) ++i;
		while (m_stops[i].word) ++i;
	}
	else if (i + 1 < m_stops.size())
		++i;
	return m_stops[i].offset;
}

size_t Utf8::FitGraphemes(const char *begin, const char *end, size_t limit, Overflow mode)
{
	const size_t length = end - begin;
	if (limit >= length) return length;

	// Scan just the measured part, including the character at the cut.
	// It may be a combining mark belonging to the preceding character.
	GraphemeBreaks breaks;
	const char *cursor = begin;
	size_t cut = 0;
	while (cursor < end)
	{
		const size_t offset = cursor - begin;
		if (offset > limit && (cut != 0 || mode == Overflow::Truncate)) break;
		if (breaks.Before(Next(cursor, end))) cut = offset;
	}
	return cut == 0 && mode == Overflow::Wrap ? length : cut;
}

bool Utf8::DefaultIgnorable(uint32_t code)
{
	return code >= 0xad && utf8proc_get_property(code)->ignorable;
}

uint32_t Utf8::NextGlyph(const char *&cursor, const char *end)
{
	uint32_t code = Next(cursor, end);
	while (cursor < end && static_cast<unsigned char>(*cursor) >= 0xc2)
	{
		const char *next = cursor;
		utf8proc_int32_t pair[] = {static_cast<utf8proc_int32_t>(code),
		                            static_cast<utf8proc_int32_t>(Next(next, end))};
		// Hangul Jamo combine algorithmically, outside the pair table.
		const auto *second = utf8proc_get_property(pair[1]);
		if (!second->comb_issecond && second->boundclass != UTF8PROC_BOUNDCLASS_V &&
		    second->boundclass != UTF8PROC_BOUNDCLASS_T)
			break;
		if (utf8proc_normalize_utf32(pair, 2, UTF8PROC_STABLE | UTF8PROC_COMPOSE) != 1)
			break;
		code = pair[0];
		cursor = next;
	}
	return code;
}
