#include "../ctp2_code/gs/fileio/ScenarioDisplay.h"
#include "../ctp2_code/gs/fileio/ScenarioCalendar.h"
#include "../ctp2_code/gs/fileio/ScenarioCatalog.h"
#include <cassert>
#include <string>

static void Write(const SavePath &path, const std::string &text)
{
	FILE *file = path.OpenForWriting();
	assert(file && fwrite(text.data(), 1, text.size(), file) == text.size());
	assert(fclose(file) == 0);
}

int main()
{
	using namespace ScenarioDisplay;
	const SavePath folder = SavePath::FromUtf8(u8"Пакет 風");
	const SavePath local = folder.Child(u8"українська");
	assert(folder.EnsureDirectory() && local.EnsureDirectory());
	assert(ScenarioCatalog::Slot("sCeN0042") == 42);
	for (const char *bad : {"SCEN123", "SCEN00000", "scen-123", "test0001", "scen009a"})
		assert(ScenarioCatalog::Slot(bad) == -1);

	const char *info = "scenario.txt";
	for (const char *part : {"Scen0001", "SCEN0000", "scen0003", "mod0000"})
	{
		const SavePath child = folder.Child(part);
		assert(child.EnsureDirectory());
		Write(child.Child(info), "Original\nDescription\n");
	}
	const auto found = ScenarioCatalog::List(folder, 3, info, 260);
	assert(found.size() == 2);
	assert(found[0].folder == folder.Child("SCEN0000"));
	assert(found[0].key == u8"Пакет 風/scen0000" && found[1].key == u8"Пакет 風/scen0001");
	assert(ScenarioCatalog::List(folder, 0, info, 260).empty());
	assert(ScenarioCatalog::List(folder, 10001, info, 260).empty());
	assert(ScenarioCatalog::List(folder, 3, info, found[0].key.size()).empty());
	const SavePath duplicate = folder.Child("scen0000");
	// Win32 rejects a spelling that aliases an existing directory.
	if (!duplicate.Empty() && !duplicate.Exists())
	{
		assert(duplicate.EnsureDirectory());
		Write(duplicate.Child(info), "Ambiguous\nDescription\n");
		const auto unique = ScenarioCatalog::List(folder, 3, info, 260);
		assert(unique.size() == 1 && unique[0].key == found[1].key);
	}
	const char *fileName = "packlist.txt";
	char name[40] = {}, description[64] = {};
	auto caption = [&](FILE *f) { return ReadCaption(f, name, description); };
	Write(folder.Child(fileName), "World\r\nDescription\r\n1\r\n");
	Write(local.Child(fileName), u8"Світ\r\nОпис\r\n9999\r\n");
	assert(Load(folder, u8"українська", fileName, caption) == Source::Localized);
	assert(std::string(name) == u8"Світ" && std::string(description) == u8"Опис");
	assert(Load(folder, "../bad", fileName, caption) == Source::Original);
	assert(Load(folder, nullptr, fileName, caption) == Source::Original);

	for (const char *bad : {"Partial\n", "Partial\n\xff", "A\rB\nC", "\xef\xbb\xbfX\nY",
	                        "A\n1234567890123456789012345678901234567890123456789012345678901234"})
	{
		Write(local.Child(fileName), bad);
		assert(Load(folder, u8"українська", fileName, caption) == Source::Original);
		assert(std::string(name) == "World" && std::string(description) == "Description");
	}
	const char *dates = "turnlength.txt";
	ScenarioCalendar calendar;
	auto read = [&](FILE *f) { return calendar.Load(f); };
	assert(Load(folder, "unknown", dates, read) == Source::Absent);
	Write(local.Child(dates), "1,January\n2,\xf0\x90");
	assert(Load(folder, u8"українська", dates, read) == Source::Invalid && calendar.Empty());
	Write(folder.Child(dates), "1,January\n2,February");
	assert(Load(folder, u8"українська", dates, read) == Source::Original);
	assert(std::string(calendar.Label(1)) == "February");
	Write(local.Child(dates), u8"1,Січень\n2,Лютий");
	assert(Load(folder, u8"українська", dates, read) == Source::Localized);
	assert(std::string(calendar.Label(1)) == u8"Лютий");
}
