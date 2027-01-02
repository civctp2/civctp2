// c++ -std=c++11 tests/utf8_test.cpp ctp2_code/gs/fileio/Utf8.cpp -o check-utf8
#include "../ctp2_code/gs/fileio/Utf8.h"
#include <cassert>
#include <cstdio>

// Optionally check one resource with the exact streaming reader used by
// the game. The Python boundary tests supply a binary file as argv[1].
int main(int argc, char **argv)
{
	if (argc == 2)
	{
#ifdef _MSC_VER
		std::FILE *input = nullptr;
		if (fopen_s(&input, argv[1], "rb")) return 2;
#else
		std::FILE *input = std::fopen(argv[1], "rb");
		if (!input) return 2;
#endif
		size_t line;
		const char *error = Utf8::CheckResource(input, line);
		if (!error) assert(std::ftell(input) == 0);
		std::fclose(input);
		std::printf("%lu %s\n", static_cast<unsigned long>(line), error ? error : "ok");
		return error ? 1 : 0;
	}
	const char span[] = {'A', '\xd0', '\x81', '\xe4'};
	assert(Utf8::Prefix(span, 2) == 1);
	assert(Utf8::Prefix(span, 3) == 3);
	assert(Utf8::Prefix(span, 4) == 3);

	const std::string text = "A\xc5\x81\xd0\x87\xe9\x9b\xa8\xf0\x9f\x98\xba" "e\xcc\x81";
	const uint32_t expected[] = { 'A', 0x141, 0x407, 0x96e8, 0x1f63a, 'e', 0x301 };
	const char *start = text.c_str(), *end = start + text.size(), *it = start;
	for (uint32_t c : expected) assert(Utf8::Next(it, end) == c);
	assert(it == end);
	for (int i = 6; i >= 0; --i) assert(Utf8::Previous(it, start) == expected[i]);
	assert(it == start);

	std::wstring wide;
	std::string bytes;
	assert(Utf8::ToWide(start, text.size(), wide));
	assert(wide.size() == (sizeof(wchar_t) == 2 ? 8 : 7));
	assert(Utf8::FromWide(wide.data(), wide.size(), bytes) && bytes == text);
	for (size_t n = 0; n <= text.size(); ++n)
	{
		char out[32];
		size_t len = Utf8::Copy(out, n + 1, start);
		assert(len <= n && text.substr(0, len) == out && Utf8::Valid(out));
		for (size_t j = len + 1; j <= n; ++j) assert(!Utf8::Valid(start, j));
	}
	const std::string bad[] = {
		"\x80", "\xbf", "\xc0\xaf", "\xc1\x81", "\xe0\x9f\xbf",
		"\xed\xa0\x80", "\xed\xbf\xbf", "\xf0\x8f\xbf\xbf",
		"\xf4\x90\x80\x80", "\xf5\x80\x80\x80", "\xff",
		"\xc2", "\xe2\x80", "\xf0\x90\x80", "\xe1\x80x", std::string("x\0y", 3)
	};
	for (const auto &invalid : bad)
	{
		assert(!Utf8::Valid(invalid));
		assert(!Utf8::ToWide(invalid.data(), invalid.size(), wide));
		assert(Utf8::FromWide(wide.data(), wide.size(), bytes) && bytes == text);
	}
	for (wchar_t invalid : {wchar_t(0), wchar_t(0xd800), wchar_t(0xdfff)})
		assert(!Utf8::FromWide(&invalid, 1, bytes) && bytes == text);

	unsigned count = 0;
	for (uint32_t code = 1; code <= 0x10ffff; ++code)
	{
		if (code >= 0xd800 && code <= 0xdfff) continue;
		wide.clear();
		if (sizeof(wchar_t) == 2 && code > 0xffff)
		{
			wide.push_back(static_cast<wchar_t>(0xd800 + ((code - 0x10000) >> 10)));
			wide.push_back(static_cast<wchar_t>(0xdc00 + (code & 1023)));
		}
		else wide.push_back(static_cast<wchar_t>(code));
		assert(Utf8::FromWide(wide.data(), wide.size(), bytes));
		it = bytes.data();
		end = it + bytes.size();
		assert(Utf8::Next(it, end) == code && it == end);
		assert(Utf8::Previous(it, bytes.data()) == code && it == bytes.data());
		std::wstring decoded;
		assert(Utf8::ToWide(it, bytes.size(), decoded) && decoded == wide);
		++count;
	}
	std::printf("%u nonzero scalars, wchar_t %u bytes, malformed inputs rejected\n",
	            count, static_cast<unsigned>(sizeof(wchar_t)));
}
