// Localized resources are independent of the host system's ANSI code page.
#include "c3.h"
#include "TextEncoding.h"

#include <cstring>

#ifndef WIN32
#include <iconv.h>
#endif

namespace
{
	struct Encoding
	{
		const char *name;
		uint32      codePage;
	};

	const Encoding s_encodings[] =
	{
		{ "windows-1250", 1250 },
		{ "windows-1251", 1251 },
		{ "windows-1252", 1252 },
		{ "windows-1253", 1253 }
	};
}

uint32 TextEncoding::CodePageFromName(const char *name)
{
	if (!name) return 0;

	for (const Encoding &encoding : s_encodings)
		if (stricmp(encoding.name, name) == 0)
			return encoding.codePage;
	return 0;
}

void TextEncoding::Initialize(uint32 codePage)
{
	// Page zero and undefined bytes retain their original values.
	for (uint16 i = 0; i < 256; ++i)
		m_charCodes[i] = i;

	if (!codePage) return;

#ifdef WIN32
	// Chat can also use single-byte system code pages outside s_encodings.
	CPINFO info;
	if (!GetCPInfo(codePage, &info) || info.MaxCharSize != 1) return;

	for (uint16 i = 128; i < 256; ++i)
	{
		char byte = static_cast<char>(i);
		WCHAR character;
		if (MultiByteToWideChar(codePage, MB_ERR_INVALID_CHARS,
			&byte, 1, &character, 1) == 1)
			m_charCodes[i] = static_cast<uint16>(character);
	}
#else
	const char *name = NULL;
	for (const Encoding &encoding : s_encodings)
		if (encoding.codePage == codePage)
			name = encoding.name;
	if (!name) return;

	// Each supported byte maps to one UTF-16 code unit for FreeType.
	iconv_t converter = iconv_open("UTF-16LE", name);
	if (converter == (iconv_t)-1) return;

	for (uint16 i = 128; i < 256; ++i)
	{
		char byte = static_cast<char>(i);
		char *input = &byte;
		size_t inputLeft = 1;
		uint8 bytes[2];
		char *output = reinterpret_cast<char *>(bytes);
		size_t outputLeft = sizeof(bytes);
		if (iconv(converter, &input, &inputLeft, &output, &outputLeft) == 0
			&& inputLeft == 0 && outputLeft == 0)
			m_charCodes[i] = static_cast<uint16>(bytes[0] | (bytes[1] << 8));
	}
	iconv_close(converter);
#endif
}
