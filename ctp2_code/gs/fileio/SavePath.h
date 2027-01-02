#ifndef CTP2_SAVE_PATH_H
#define CTP2_SAVE_PATH_H

#include <cstdio>
#include <cstdint>
#include <string>
#include <vector>

// Installation paths enter from legacy system APIs. Game text and command
// line arguments enter via FromUtf8 or Child. Retain the native spelling
// returned by directory enumeration until the selected item is opened.
class SavePath
{
public:
	SavePath() = default;
	SavePath(const char *systemPath);
	static SavePath FromUtf8(const std::string &text);
	// Only generated suggestions escape unsafe bytes. Never rewrite a user's
	// chosen component or try to reconstruct a native path from a label.
	static std::string SuggestedName(const char *text);
	static bool ValidName(const std::string &name);
	bool Empty() const { return m_path.empty(); }
	SavePath Child(const char *gameName) const;
	// Bind an abbreviated automatic slot folder to the complete leader.
	SavePath PlayerFolder(const char *leader, bool create) const;
	SavePath ChildWithNameOf(const SavePath &file) const;
	std::string DisplayName() const;
	std::string SystemPath() const;
	// Unambiguous text for logs and tools, never a lossy system-code-page fallback.
	std::string Utf8Path() const;

	enum class Slot { Quick, Auto, Previous, Replay };
	static std::string SlotName(Slot slot, int guest = -1);
	static bool ReservedForGame(const std::string &name);
	static bool MatchesSlot(const std::string &name, Slot slot);

	FILE *Open() const;
	FILE *OpenForWriting() const;
	FILE *OpenForAppending() const;
	FILE *OpenTemporary(SavePath &temporary) const;
	// Compare the item that was shown or confirmed with the item on disk.
	// This is an in-memory observation, never part of a game archive.
	struct Stamp
	{
		bool observed = false, present = false;
		uint64_t volume = 0, file = 0, bytes = 0, modified = 0;
	};
	bool Observe(Stamp &stamp) const { return Inspect(stamp, false); }
	SavePath Parent() const;
	bool SameDirectory(const SavePath &other) const;
	bool Matches(const Stamp &stamp) const;
	bool IsDirectory() const;
	bool Exists() const;
	bool IsRegularFile() const;
	bool EnsureDirectory() const;
	enum class Kind { FOLDERS, FILES };
	std::vector<SavePath> List(Kind kind) const;
	bool Remove() const;
	bool RemoveEmptyDirectory() const;
	bool operator==(const SavePath &other) const { return m_path == other.m_path; }
	bool Replace(const SavePath &destination) const;

private:
#ifdef _WIN32
	typedef std::wstring Native;
	Native ForIO() const;
#else
	typedef std::string Native;
#endif
	SavePath Join(const Native &name) const;
	bool Inspect(Stamp &stamp, bool directory) const;
	Native FileName() const;
	Native m_path;
};

#endif
