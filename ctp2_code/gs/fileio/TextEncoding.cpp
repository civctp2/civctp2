// Localized resources are independent of the host system's ANSI code page.
#include "c3.h"
#include "TextEncoding.h"
#include "CivPaths.h"

#include <algorithm>
#include <climits>
#include <codecvt>
#include <cstring>
#include <locale>
#include <stdexcept>

#ifndef WIN32
#include <cerrno>
#include <cstdio>
#include <iconv.h>
#endif

namespace
{
	bool LoadCodePage(uint32 codePage, uint16 *characters)
	{
		// 0..3 select host defaults on Windows, not a particular language.
		if (codePage <= 3 || codePage > 65535) return false;

#ifdef WIN32
		CPINFO info;
		if (!GetCPInfo(codePage, &info) || info.MaxCharSize != 1) return false;
#else
		char name[16];
		snprintf(name, sizeof(name), "CP%u", codePage);
		iconv_t converter = iconv_open("UTF-16LE", name);
		if (converter == (iconv_t)-1) return false;
#endif

		uint16 i = 0;
		for (; i < 256; ++i)
		{
			// Preserve the original glyph for undefined bytes.
			char byte = static_cast<char>(i);
			uint16 character = i;
#ifdef WIN32
			WCHAR wide;
			if (MultiByteToWideChar(codePage, MB_ERR_INVALID_CHARS, &byte, 1, &wide, 1) == 1)
				character = static_cast<uint16>(wide);
			else if (GetLastError() != ERROR_NO_UNICODE_TRANSLATION)
				break;
#else
			char *input = &byte;
			size_t inputLeft = 1;
			uint8 bytes[2];
			char *output = reinterpret_cast<char *>(bytes);
			size_t outputLeft = sizeof(bytes);
			size_t result = iconv(converter, &input, &inputLeft, &output, &outputLeft);
			if (result == static_cast<size_t>(-1) && errno == EILSEQ)
			{
				if (iconv(converter, NULL, NULL, NULL, NULL) != 0) break;
			}
			else
			{
				// An incomplete lead byte (EINVAL) means a multibyte page.
				// Flush delayed output such as a CP1258 base letter.
				if (result != 0 || inputLeft != 0 ||
				    iconv(converter, NULL, NULL, &output, &outputLeft) != 0 || outputLeft != 0)
					break;
				character = static_cast<uint16>(bytes[0] | (bytes[1] << 8));
			}
#endif
			// Resource syntax relies on ASCII. Two bytes for the same
			// character would silently change a name on its way back.
			if ((i < 128 && character != i) ||
			    std::find(characters, characters + i, character) != characters + i)
				break;
			characters[i] = character;
		}
#ifndef WIN32
		iconv_close(converter);
#endif
		return i == 256;
	}
}

void TextEncoding::Initialize(uint32 codePage)
{
	if (LoadCodePage(codePage, m_charCodes))
	{
		m_codePage = codePage;
		return;
	}

	// Never retain a partial table or bytes from the previous language.
	m_codePage = 0;
	for (uint16 i = 0; i < 256; ++i)
		m_charCodes[i] = i;
}

const TextEncoding &TextEncoding::Language()
{
	static const TextEncoding legacy;
	return g_civPaths ? g_civPaths->GetLanguageEncoding() : legacy;
}

const TextEncoding &TextEncoding::Chat()
{
#ifdef WIN32
	static const TextEncoding chat(GetACP());
	return chat;
#else
	// SDL supplies Unicode input. The chat buffer still holds single-byte text.
	return Language();
#endif
}

std::wstring TextEncoding::Decode(const char *text, size_t count) const
{
	if (!text) return std::wstring();
	if (count == std::string::npos) count = strlen(text);
	const char *end = text + count;
	std::wstring result;
	result.reserve(count);
	while (text != end)
		result.push_back(static_cast<wchar_t>(Next(text, end)));
	return result;
}

std::string TextEncoding::ToUtf8(const char *text, size_t count) const
{
	std::wstring_convert<std::codecvt_utf8<wchar_t>> converter;
	return converter.to_bytes(Decode(text, count));
}

bool TextEncoding::DecodeUtf8(const std::string &text, std::wstring &decoded)
{
#ifdef WIN32
	// MSVC's codecvt accepts overlong sequences and isolated surrogates.
	if (text.size() > INT_MAX) return false;
	std::wstring result(text.size(), L'\0');
	if (!text.empty())
	{
		const int size = static_cast<int>(text.size());
		const int count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
		                                     text.data(), size, &result[0], size);
		if (!count) return false;
		result.resize(count);
	}
	decoded.swap(result);
	return true;
#else
	try
	{
		std::wstring_convert<std::codecvt_utf8<wchar_t>> converter;
		std::wstring result = converter.from_bytes(text);
		if (converter.converted() != text.size()) return false;
		decoded.swap(result);
		return true;
	}
	catch (const std::range_error &)
	{
		return false;
	}
#endif
}

bool TextEncoding::Encode(const wchar_t *text, size_t count, std::string &bytes) const
{
	std::string result(count, '\0');
	for (size_t i = 0; i < count; ++i)
		if (!Encode(text[i], result[i])) return false;
	bytes.swap(result);
	return true;
}
