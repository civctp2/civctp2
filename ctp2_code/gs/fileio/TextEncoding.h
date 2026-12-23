// Single-byte input for the legacy FreeType renderer.
#ifndef CTP2_TEXTENCODING_H
#define CTP2_TEXTENCODING_H

#include "ctp2_inttypes.h"

class TextEncoding
{
public:
	static uint32 CodePageFromName(const char *name);

	// Page zero preserves the original mapping from byte values to character codes.
	void Initialize(uint32 codePage);
	uint16 DecodeByte(uint8 byte) const { return m_charCodes[byte]; }

	// Only accept characters the current byte mapping can display again.
	bool Encode(uint32 codePoint, char &byte) const
	{
		if (codePoint < 128)
		{
			byte = static_cast<char>(codePoint);
			return true;
		}

		for (uint32 i = 128; i < 256; ++i)
		{
			if (m_charCodes[i] == codePoint)
			{
				byte = static_cast<char>(i);
				return true;
			}
		}
		return false;
	}

	// Keep byte offsets for wrapping and selection. Let the decoder advance
	// the cursor so a future UTF-8 character can span multiple bytes.
	uint32 Next(const char *&cursor, const char *end) const
	{
		if (cursor == end) return 0;
		return DecodeByte(static_cast<uint8>(*cursor++));
	}

private:
	uint16 m_charCodes[256];
};

#endif
