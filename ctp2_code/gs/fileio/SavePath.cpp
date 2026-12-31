#include "c3.h"
#include "SavePath.h"

#include "TextEncoding.h"

#ifndef WIN32
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#ifdef WIN32
namespace
{
	std::wstring FromSystem(const char *path)
	{
		const int size = MultiByteToWideChar(CP_ACP, 0, path, -1, NULL, 0);
		if (!size) return std::wstring();
		std::wstring result(size, L'\0');
		MultiByteToWideChar(CP_ACP, 0, path, -1, &result[0], size);
		result.pop_back();
		return result;
	}

	std::string ToSystem(const std::wstring &path)
	{
		const int size = WideCharToMultiByte(CP_ACP, 0, path.c_str(), -1, NULL, 0, NULL, NULL);
		if (!size) return std::string();
		std::string result(size, '\0');
		WideCharToMultiByte(CP_ACP, 0, path.c_str(), -1, &result[0], size, NULL, NULL);
		result.pop_back();
		return result;
	}
}
#endif

SavePath::SavePath(const char *systemPath)
#ifdef WIN32
:	m_path(FromSystem(systemPath))
#else
:	m_path(systemPath)
#endif
{
}

SavePath SavePath::Join(const Native &name) const
{
	SavePath result = *this;
	if (!result.m_path.empty() && result.m_path.back() != '/' && result.m_path.back() != FILE_SEP[0])
		result.m_path += FILE_SEP[0];
	result.m_path += name;
	return result;
}

SavePath SavePath::Child(const char *gameName) const
{
	const TextEncoding &encoding = TextEncoding::Language();
#ifdef WIN32
	return Join(encoding.CodePage() ? encoding.Decode(gameName) : FromSystem(gameName));
#else
	return Join(encoding.CodePage() ? encoding.ToUtf8(gameName) : gameName);
#endif
}

SavePath::Native SavePath::FileName() const
{
#ifdef WIN32
	return m_path.substr(m_path.find_last_of(L"/\\") + 1);
#else
	return m_path.substr(m_path.find_last_of('/') + 1);
#endif
}

SavePath SavePath::ChildWithNameOf(const SavePath &file) const
{
	return Join(file.FileName());
}

std::string SavePath::DisplayName() const
{
	const TextEncoding &encoding = TextEncoding::Language();
#ifdef WIN32
	const Native name = FileName();
	if (!encoding.CodePage()) return ToSystem(name);
#else
	const Native bytes = FileName();
	std::wstring name;
	if (!encoding.CodePage() || !TextEncoding::DecodeUtf8(bytes, name)) return bytes;
#endif

	// A save from a different language may contain unrepresentable letters.
	// Only the label is lossy. Never derive the path of a listed save from it.
	std::string label(name.size(), '?');
	for (size_t i = 0; i < name.size(); ++i)
		encoding.Encode(name[i], label[i]);
	return label;
}

std::string SavePath::SystemPath() const
{
#ifdef WIN32
	std::string path = ToSystem(m_path);
	if (FromSystem(path.c_str()) == m_path) return path;

	// Legacy scenario asset lookup still accepts a system path.
	wchar_t shortPath[MAX_PATH];
	const DWORD length = GetShortPathNameW(m_path.c_str(), shortPath, MAX_PATH);
	if (!length || length >= MAX_PATH) return std::string();
	path = ToSystem(shortPath);
	return FromSystem(path.c_str()) == shortPath ? path : std::string();
#else
	return m_path;
#endif
}

FILE *SavePath::Open() const
{
#ifdef WIN32
	return _wfopen(m_path.c_str(), L"rb");
#else
	// If a listed save disappears, never load a differently cased neighbour.
	return (std::fopen)(m_path.c_str(), "rb");
#endif
}

FILE *SavePath::OpenForWriting() const
{
#ifdef WIN32
	return _wfopen(m_path.c_str(), L"wb");
#else
	// Save files use the exact name checked by Exists. Avoid the game's
	// case-insensitive fopen fallback when a write fails.
	return (std::fopen)(m_path.c_str(), "wb");
#endif
}

bool SavePath::Exists() const
{
#ifdef WIN32
	return GetFileAttributesW(m_path.c_str()) != INVALID_FILE_ATTRIBUTES;
#else
	struct stat entry;
	return stat(m_path.c_str(), &entry) == 0;
#endif
}

bool SavePath::EnsureDirectory() const
{
#ifdef WIN32
	const DWORD attributes = GetFileAttributesW(m_path.c_str());
	if (attributes != INVALID_FILE_ATTRIBUTES)
		return (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
	return CreateDirectoryW(m_path.c_str(), NULL) != FALSE;
#else
	struct stat entry;
	if (stat(m_path.c_str(), &entry) == 0)
		return S_ISDIR(entry.st_mode);
	return mkdir(m_path.c_str(), 0777) == 0;
#endif
}

std::vector<SavePath> SavePath::List(Kind kind) const
{
	const bool directories = kind == Kind::FOLDERS;
	std::vector<SavePath> entries;
#ifdef WIN32
	WIN32_FIND_DATAW data;
	HANDLE find = FindFirstFileW(Join(L"*").m_path.c_str(), &data);
	if (find == INVALID_HANDLE_VALUE) return entries;
	do
	{
		const Native name = data.cFileName;
		if (name == L"." || name == L"..") continue;
		if (((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) == directories)
			entries.push_back(Join(name));
	} while (FindNextFileW(find, &data));
	FindClose(find);
#else
	DIR *dir = opendir(m_path.c_str());
	if (!dir) return entries;
	while (dirent *entry = readdir(dir))
	{
		const Native name = entry->d_name;
		if (name == "." || name == "..") continue;
		SavePath path = Join(name);
		struct stat info;
		if (stat(path.m_path.c_str(), &info) == 0 && bool(S_ISDIR(info.st_mode)) == directories)
			entries.push_back(path);
	}
	closedir(dir);
#endif
	return entries;
}

bool SavePath::Remove() const
{
#ifdef WIN32
	return DeleteFileW(m_path.c_str()) != FALSE;
#else
	return unlink(m_path.c_str()) == 0;
#endif
}

bool SavePath::RemoveDirectoryContents() const
{
	// A campaign contains files only. Do not start deleting saves if a
	// nested directory would prevent removing the campaign afterwards.
	if (!List(Kind::FOLDERS).empty()) return false;
	for (const SavePath &file : List(Kind::FILES))
		if (!file.Remove()) return false;
#ifdef WIN32
	return RemoveDirectoryW(m_path.c_str()) != FALSE;
#else
	return rmdir(m_path.c_str()) == 0;
#endif
}

void SavePath::Replace(const SavePath &previous) const
{
#ifdef WIN32
	MoveFileExW(m_path.c_str(), previous.m_path.c_str(), MOVEFILE_REPLACE_EXISTING);
#else
	rename(m_path.c_str(), previous.m_path.c_str());
#endif
}
