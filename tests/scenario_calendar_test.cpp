#include "../ctp2_code/gs/fileio/ScenarioCalendar.h"
#include <cassert>
#include <cstdio>

static bool Load(ScenarioCalendar &calendar, const std::string &text)
{
	// The runner gives each test an isolated working directory.
	const char *path = "calendar.txt";
	FILE *file = fopen(path, "w+b");
	assert(file);
	assert(fwrite(text.data(), 1, text.size(), file) == text.size());
	rewind(file);
	const bool ok = calendar.Load(file);
	fclose(file);
	return ok;
}

int main()
{
	ScenarioCalendar calendar;
	const std::string label = u8"Перший місяць, місто Łódź – 風";
	assert(label.size() > 31);
	assert(Load(calendar, std::string("1,") + label + u8"\r\n2,März\r\n2,L'été\n\n4,冬"));
	assert(label == calendar.Label(0));
	assert(std::string(calendar.Label(1)) == u8"März");
	assert(std::string(calendar.Label(2)) == u8"L'été");
	assert(std::string(calendar.Label(3)) == u8"冬");
	assert(std::string(calendar.Label(4)) == u8"冬");
	assert(std::string(calendar.Label(32767)) == u8"冬");
	assert(!*calendar.Label(-1));

	for (const char *bad : {"", "1,", "1,x\nrow", "x,date", "1,x\n2,\xf0\x90", "1,x\ry"})
	{
		assert(Load(calendar, "1,old\n"));
		assert(!Load(calendar, bad));
		assert(calendar.Empty() && !*calendar.Label(0));
	}
	assert(!Load(calendar, std::string("1,x\0y", 5)));
	assert(Load(calendar, "1,new"));
	calendar.Clear();
	assert(calendar.Empty());
}
