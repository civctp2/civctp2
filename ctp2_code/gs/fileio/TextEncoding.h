// Single-byte input for the legacy FreeType renderer.
#ifndef CTP2_TEXTENCODING_H
#define CTP2_TEXTENCODING_H

#include "ctp2_inttypes.h"
#include <string>

class TextEncoding
{
public:
	// Local game strings and player names belong to the language pack.
	// Chat uses the system code page on Windows and the language pack on Linux.
	static const TextEncoding &Language();
	static const TextEncoding &Chat();

	explicit TextEncoding(uint32 codePage = 0) { Initialize(codePage); }
	uint32 CodePage() const { return m_codePage; }
	std::wstring Decode(const char *text, size_t count = std::string::npos) const;
	bool Encode(const wchar_t *text, size_t count, std::string &bytes) const;

	std::string ToUtf8(const char *text, size_t count = std::string::npos) const;
	static bool DecodeUtf8(const std::string &text, std::wstring &decoded);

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

	uint32 Previous(const char *&cursor, const char *begin) const
	{
		if (cursor == begin) return 0;
		return DecodeByte(static_cast<uint8>(*--cursor));
	}

private:
	uint32 m_codePage;
	uint16 m_charCodes[256];
};

#endif
