// Standalone C++11. Optionally supply Great_Library.txt files as arguments.
#include "../ctp2_code/ui/interface/GreatLibraryText.h"
#include <cassert>
#include <cstring>

int main(int argc, char **argv)
{
	GreatLibraryText library;
	size_t line = 0;
	const size_t capacity = 8192;
	std::string prefix(40, 'a');
	std::string data = "[one]雨 Łódź Привіт 風 서울[END]\n[two]\r\n[0] test[END]"
	                   "[three]\nHi[END][empty][END][three] Overwrite[END]";
	data += "[" + prefix + "1]A[END][" + prefix + "2]B[END]";
	assert(!library.Parse(data, capacity, line));
	assert(!strcmp(library.Lookup("one"), "雨 Łódź Привіт 風 서울"));
	assert(!strcmp(library.Lookup("two"), "[0] test"));
	assert(!strcmp(library.Lookup("three"), "Overwrite"));
	assert(!strcmp(library.Lookup("empty"), ""));
	assert(!library.Lookup("ONE") && !library.Lookup(NULL));
	assert(!library.Lookup(prefix.c_str()));
	assert(!strcmp(library.Lookup((prefix + "1").c_str()), "A"));
	assert(!strcmp(library.Lookup((prefix + "2").c_str()), "B"));

	assert(library.Parse("[one]A[END]\n\n[two]B", capacity, line) && line == 3);
	assert(!strcmp(library.Lookup("one"), "雨 Łódź Привіт 風 서울"));
	assert(library.Parse("[broken\n[]x[END]", capacity, line) && line == 1);
	assert(library.Parse("[]x[END]", capacity, line));
	assert(library.Parse("[" + std::string(1024, 'x') + "]x[END]", capacity, line));
	assert(library.Parse("[k]雨[END]", 3, line));
	assert(!library.Parse("[k]雨[END]", 4, line));
	assert(!library.Lookup("two") && !strcmp(library.Lookup("k"), "雨"));

	for (int i = 1; i < argc; ++i)
	{
		FILE *file = fopen(argv[i], "r");
		assert(file);
		const char *error = library.Load(file, capacity, line);
		fclose(file);
		if (error)
		{
			fprintf(stderr, "%s line %lu, %s\n", argv[i],
			        static_cast<unsigned long>(line), error);
			return 1;
		}
	}
	printf("Library tests passed, %d files\n", argc - 1);
}
