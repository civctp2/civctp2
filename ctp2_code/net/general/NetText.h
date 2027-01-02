#ifndef CTP2_NET_TEXT_H
#define CTP2_NET_TEXT_H

#include "../../gs/fileio/Utf8.h"
#include <cstddef>
#include <cstring>

namespace NetText
{
	// PUSHSTRING writes a little-endian uint16 byte count and no NUL.
	// Advance only on success, including for a valid empty field.
	inline bool Read(const unsigned char *packet, uint16_t size, uint16_t &pos,
	                 size_t capacity, std::string &text)
	{
		if (!packet || size - pos < 2) return false;
		const size_t bytes = packet[pos] + 256u * packet[pos + 1];
		const size_t start = pos + 2;
		if (bytes >= capacity || bytes > size - start) return false;
		const char *data = reinterpret_cast<const char *>(packet + start);
		if (!Utf8::Valid(data, bytes)) return false;
		text.assign(data, bytes);
		pos = static_cast<uint16_t>(start + bytes);
		return true;
	}

	// Other packets have a byte count in their fixed header.
	// The NUL belongs to the receiver's storage, never to the wire.
	inline bool ValidTail(const unsigned char *packet, size_t size, size_t offset,
	                      size_t bytes, size_t capacity)
	{
		return packet && offset <= size && bytes == size - offset && bytes < capacity &&
		       Utf8::Valid(reinterpret_cast<const char *>(packet + offset), bytes);
	}

	// /msg takes the first word of the player's name. Only ASCII syntax
	// folds case. Compare every non-ASCII byte exactly, regardless of locale.
	inline bool IsSpace(char c)
	{
		return c == ' ' || (c >= '\t' && c <= '\r');
	}

	inline char LowerAscii(char ch)
	{
		return ch >= 'A' && ch <= 'Z' ? static_cast<char>(ch - 'A' + 'a') : ch;
	}

	inline bool MatchesName(const char *token, size_t length, const char *name)
	{
		if (!token || !name || !length) return false;
		for (size_t i = 0; i < length; ++i)
		{
			if (!name[i] || IsSpace(name[i]) || LowerAscii(token[i]) != LowerAscii(name[i]))
				return false;
		}
		return !name[length] || IsSpace(name[length]);
	}
}

#endif
