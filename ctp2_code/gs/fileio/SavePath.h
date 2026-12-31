#ifndef CTP2_SAVE_PATH_H
#define CTP2_SAVE_PATH_H

#include <cstdio>
#include <string>
#include <vector>

// The installation directory and command line use the host encoding. New
// folder and file names come from the game. Existing names stay native from
// directory enumeration to opening or deleting the selected item.
class SavePath
{
public:
	SavePath() = default;
	SavePath(const char *systemPath);
	SavePath Child(const char *gameName) const;
	SavePath ChildWithNameOf(const SavePath &file) const;
	std::string DisplayName() const;
	std::string SystemPath() const;

	FILE *Open() const;
	FILE *OpenForWriting() const;
	bool Exists() const;
	bool EnsureDirectory() const;
	enum class Kind { FOLDERS, FILES };
	std::vector<SavePath> List(Kind kind) const;
	bool Remove() const;
	bool RemoveDirectoryContents() const;
	void Replace(const SavePath &previous) const;

private:
#ifdef WIN32
	typedef std::wstring Native;
#else
	typedef std::string Native;
#endif
	SavePath Join(const Native &name) const;
	Native FileName() const;
	Native m_path;
};

#endif
