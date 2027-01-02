// Game text is UTF-8. Offsets and capacities are in bytes, including
// the terminator for destination buffers. Decode one scalar at a time.
#ifndef CTP2_UTF8_H
#define CTP2_UTF8_H

#include <cstddef>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <string>

namespace Utf8
{
	// On malformed input consume just the offending byte. Strict callers
	// reject the whole string. Rendering can still make forward progress.
	inline bool Read(const char *&cursor, const char *end, uint32_t &value)
	{
		if (cursor >= end) return false;
		const unsigned char first = *cursor++;
		if (first < 0x80)
		{
			value = first;
			return true;
		}

		if (first < 0xc2 || first > 0xf4) return false;
		const int count = first < 0xe0 ? 1 : first < 0xf0 ? 2 : 3;
		if (end - cursor < count) return false;
		uint32_t code = first & (0x3f >> count);
		for (int i = 0; i < count; ++i)
		{
			const unsigned char part = cursor[i];
			if ((part & 0xc0) != 0x80) return false;
			code = (code << 6) | (part & 0x3f);
		}
		if ((count == 2 && code < 0x800) || (count == 3 && code < 0x10000) ||
		    (code >= 0xd800 && code <= 0xdfff) || code > 0x10ffff)
			return false;
		cursor += count;
		value = code;
		return true;
	}

	inline uint32_t Next(const char *&cursor, const char *end)
	{
		if (cursor >= end) return 0;
		uint32_t code;
		return Read(cursor, end, code) ? code : 0xfffd;
	}

	inline bool Continuation(char byte)
	{
		return (static_cast<unsigned char>(byte) & 0xc0) == 0x80;
	}

	inline uint32_t Previous(const char *&cursor, const char *begin)
	{
		if (cursor <= begin) return 0;
		const char *start = cursor - 1;
		while (start > begin && cursor - start < 4 && Continuation(*start))
			--start;

		uint32_t code;
		const char *next = start;
		if (Read(next, cursor, code) && next == cursor)
		{
			cursor = start;
			return code;
		}
		--cursor;
		return 0xfffd;
	}

	// Embedded NUL is never part of game text.
	inline bool Valid(const char *text, size_t length)
	{
		if (!text) return false;
		const char *end = text + length;
		uint32_t code;
		while (text < end)
			if (!Read(text, end, code) || code == 0) return false;
		return true;
	}

	inline bool Valid(const std::string &text)
	{
		return Valid(text.data(), text.size());
	}

	// For display only. Do not construct a file name or object key by clipping.
	inline size_t Prefix(const char *text, size_t limit)
	{
		const char *it = text;
		while (limit && *it)
		{
			++it;
			--limit;
		}
		if (it == text) return 0;
		const char *last = it - 1;
		while (last > text && Continuation(*last)) --last;
		uint32_t code;
		const char *check = last;
		if (!Read(check, it, code) || check != it) it = last;
		return it - text;
	}

	inline size_t Copy(char *dest, size_t capacity, const char *text)
	{
		if (!capacity) return 0;
		const size_t bytes = Prefix(text, capacity - 1);
		std::memmove(dest, text, bytes);
		dest[bytes] = 0;
		return bytes;
	}

	// Check an entire binary input stream and rewind it for the lexer.
	// Returns an ASCII diagnostic on failure. Lines start at one.
	const char *CheckResource(std::FILE *input, size_t &line);

	bool ToWide(const char *text, size_t length, std::wstring &result);
	bool FromWide(const wchar_t *text, size_t length, std::string &result);
}

#endif
