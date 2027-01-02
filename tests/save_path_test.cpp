// Compile as C++11 with gs/fileio/SavePath.cpp and gs/fileio/Utf8.cpp.
// Run in a private scratch directory. The test only creates its own tree.
#include "../ctp2_code/gs/fileio/SavePath.h"
#include <cassert>
#include <cstdio>

int main()
{
	SavePath root = SavePath::FromUtf8("ctp2-path-test");
	if (root.Exists() || !root.EnsureDirectory()) return 2;
	for (const char *name : {"", "..", ".", "../other", "a\\b", "END.", "END ",
	                         "nul.txt", "CoM1", u8"LPT².log", "x:y", "\xff"})
		assert(root.Child(name).Empty());
	for (const char *name : {"CTP2-Auto.sav", "ctp2-previous-P12.sav",
	                         "CTP2-QUICK.SAV", "CTP2-Replay.dat", ".ctp2-0.writing"})
		assert(SavePath::ReservedForGame(name));
	assert(!SavePath::ReservedForGame("CTP2-Auto-Paris.sav"));
	assert(SavePath::SuggestedName("NUL") != SavePath::SuggestedName("%4EUL"));

	// Same very long prefix, different owners. The suffix selects a folder,
	// but even a valid folder with someone else's marker must be rejected.
	const std::string left = std::string(500, 'x') + u8"Ł";
	const std::string right = std::string(500, 'x') + u8"Ж";
	const SavePath first = root.PlayerFolder(left.c_str(), true);
	const SavePath second = root.PlayerFolder(right.c_str(), true);
	assert(!first.Empty() && !second.Empty() && !(first == second));
	assert(root.PlayerFolder(left.c_str(), false) == first);
	const SavePath marker = first.Child("CTP2-Player.txt");
	assert(SavePath::ReservedForGame(marker.DisplayName()));
	assert(second.Child("CTP2-Player.txt").Replace(marker));
	assert(root.PlayerFolder(left.c_str(), true).Empty());
	assert(root.PlayerFolder(left.c_str(), false).Empty());
	assert(second.PlayerFolder("../bad", false).Empty());
	assert(marker.Remove() && first.RemoveEmptyDirectory() && second.RemoveEmptyDirectory());

	const std::string folderName = std::string(200, 'a') + u8" Київ 上海 Łódź";
	const std::string name = std::string(249, 'z') + u8"Ł😺";
	assert(name.size() == 255);
	const SavePath folder = root.Child(folderName.c_str());
	assert(folder.EnsureDirectory());
	assert(root.List(SavePath::Kind::FOLDERS).at(0) == folder);
	const SavePath target = folder.Child(name.c_str());
	assert(!target.Empty() && !target.Exists());
	assert(target.Parent().SameDirectory(folder));
	assert(!root.SameDirectory(folder));
	assert(target.Parent().Parent().SameDirectory(SavePath::FromUtf8("./ctp2-path-test/")));
	assert(!SavePath().SameDirectory(folder));
	assert(SavePath::FromUtf8("file").Parent().Empty());
	assert(SavePath::FromUtf8("ctp2-path-test//sub/").Parent() == root);
	assert(SavePath::FromUtf8("/file").Parent().Utf8Path() == "/");
#ifdef _WIN32
	assert(SavePath::FromUtf8("C:\\file").Parent().Utf8Path() == "C:\\");
	assert(SavePath::FromUtf8("\\\\server\\share\\file").Parent().Utf8Path() == "\\\\server\\share");
#endif
	const SavePath nested = root.Child("another");
	assert(nested.EnsureDirectory());
	const SavePath otherFolder = nested.Child(folderName.c_str());
	assert(otherFolder.EnsureDirectory() && !otherFolder.SameDirectory(folder));
	assert(otherFolder.RemoveEmptyDirectory() && nested.RemoveEmptyDirectory());
	SavePath::Stamp missing, firstWrite;
	assert(target.Observe(missing) && !missing.present && target.Matches(missing));
	assert(!folder.Observe(firstWrite));
	SavePath temp, other;
	FILE *a = target.OpenTemporary(temp);
	FILE *b = target.OpenTemporary(other);
	assert(a && b && !(temp == other));
	assert(std::fputc('A', a) == 'A' && std::fclose(a) == 0);
	assert(std::fputc('B', b) == 'B' && std::fclose(b) == 0);
	assert(temp.Replace(target));
	assert(!target.Matches(missing) && target.Observe(firstWrite) && firstWrite.present);
	assert(target.Matches(firstWrite) && firstWrite.bytes == 1);
	assert(!folder.RemoveEmptyDirectory());
	assert(target.IsRegularFile() && other.IsRegularFile());
	FILE *read = target.Open();
#ifdef _WIN32
	// A reader without delete sharing outlives the retry window. Both the
	// original and the completed temporary file must remain available.
	assert(read && !other.Replace(target));
	assert(target.Matches(firstWrite) && other.IsRegularFile());
#endif
	assert(read && std::fgetc(read) == 'A' && std::fclose(read) == 0);
	assert(other.Replace(target));
	assert(!target.Matches(firstWrite));
	read = target.Open();
	assert(read && std::fgetc(read) == 'B' && std::fclose(read) == 0);
	assert(folder.List(SavePath::Kind::FILES).at(0).DisplayName() == name);
	std::string alias = name;
	alias[0] = 'Z';
	const SavePath alternate = folder.Child(alias.c_str());
	assert(alternate.Empty() || !alternate.Exists());
	assert(target.Remove() && folder.RemoveEmptyDirectory() && root.RemoveEmptyDirectory());
	std::puts("Save paths passed: Unicode, 255 bytes, aliases, reserved slots and exclusive work files");
}
