#include "../ctp2_code/gs/utility/SlicText.h"
#include <cassert>
#include <cstdio>

static bool Expand(char *word, char *category, char *out, size_t capacity)
{
	if (std::strcmp(word, "city")) return false;
	Utf8::Copy(out, capacity, !*category ? u8"Łódź雨" : u8"{city}Ж");
	return true;
}

static void Check(const char *format, const char *expected)
{
	const std::string full(expected);
	char guarded[96];
	for (size_t size = 0; size <= sizeof(guarded) - 2; ++size)
	{
		std::memset(guarded, 33, sizeof guarded);
		SlicText::Interpret<16>(format, guarded + 1, size, Expand);
		assert(guarded[0] == 33 && guarded[size+1] == 33);
		if (size)
		{
			assert(std::memchr(guarded + 1, 0, size));
			const std::string result(guarded + 1);
			assert(Utf8::Valid(result));
			assert(result == full.substr(0, Utf8::Prefix(expected, size - 1)));
		}
	}
}

int main()
{
	Check("", "");
	Check(u8"Ő漢ЖΩ🌳", u8"Ő漢ЖΩ🌳");
	Check(u8"Київ {city} 🍄 {city#gen}!", u8"Київ Łódź雨 🍄 {city}Ж!");
	Check("{city}{city}", u8"Łódź雨Łódź雨");
	Check(u8"{??x}Ω{city#", u8"{??x}Ω{city#");
	Check("{abcdefghijklmnop}", "{abcdefghijklmnop}");
	Check("{city#abcdefghijklmnop}", "{city#abcdefghijklmnop}");
	Check("{city#abcdefghijklmno}", u8"{city}Ж");
	Check("{city#}e", u8"Łódź雨e");
	std::puts("SLIC text passed");
}
