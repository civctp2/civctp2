#include "../ctp2_code/gs/fileio/AssetPath.h"
#include <cassert>
#include <string>

static FILE *Config(const std::string &text)
{
	// Tests run in a private temporary directory.
	FILE *out = fopen("civpaths.txt", "w+b");
	assert(out && fwrite(text.data(), 1, text.size(), out) == text.size());
	rewind(out);
	return out;
}

int main()
{
	using namespace AssetPath;
	char word[8];
	FILE *input = Config("  \tŁódź\r\na\\風\n\t.");
	assert(Read(input, word, '/') == Field::Value && !strcmp(word, "Łódź"));
	assert(Read(input, word, '/') == Field::Value && !strcmp(word, "a/風"));
	assert(Read(input, word, '/') == Field::Value && !strcmp(word, "."));
	assert(Read(input, word, '/') == Field::End && !*word);
	fclose(input);

	input = Config("Київ next");
	assert(Read(input, word, '/') == Field::Invalid && !*word);
	fclose(input);
	input = Config(std::string("abc\0def", 7));
	assert(Read(input, word, '/') == Field::Invalid && !*word);
	fclose(input);

	char path[9];
	assert(Join(path, '/', {"Δ", "A", "風"}) && !strcmp(path, "Δ/A/風"));
	assert(!Join(path, '/', {"Δ", "A", "風a"}) && !*path);
	assert(!Join(path, '/', {"Δ", "AA", "風"}) && !*path);
	assert(Join(path, '\\', {"..", "風", nullptr}) && !strcmp(path, "..\\風"));
	assert(!Join(path, '/', {nullptr}) && !*path);
	puts("Asset directories and exact UTF-8 path limits passed");
}
