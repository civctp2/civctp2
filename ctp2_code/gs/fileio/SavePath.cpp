#include "SavePath.h"
#include "Utf8.h"

#include <cerrno>
#include <cstring>

#ifdef _WIN32
#include <windows.h>
static constexpr wchar_t kSeparators[] = L"\\/";
#else
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
static constexpr char kSeparators[] = "/";
#endif

#ifdef _WIN32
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
#ifdef _WIN32
:	m_path(FromSystem(systemPath))
#else
:	m_path(systemPath)
#endif
{
}

SavePath SavePath::FromUtf8(const std::string &text)
{
	SavePath result;
#ifdef _WIN32
	Utf8::ToWide(text.data(), text.size(), result.m_path);
#else
	if (Utf8::Valid(text)) result.m_path = text;
#endif
	return result;
}

SavePath SavePath::Join(const Native &name) const
{
	if (m_path.empty() || name.empty()) return SavePath();
	SavePath result = *this;
	if (m_path.find_last_of(kSeparators) != m_path.size() - 1)
		result.m_path += kSeparators[0];
	result.m_path += name;
	return result;
}

namespace
{
	bool UnsafeByte(unsigned char c)
	{
		return c < 32 || strchr("\\*\"/:|?<>", c) != NULL;
	}

	bool ReservedDevice(const std::string &name)
	{
		std::string base = name.substr(0, name.find('.'));
		while (!base.empty() && base.back() == ' ') base.pop_back();
		for (char &c : base)
			if ('a' <= c && c <= 'z') c -= 'a' - 'A';
		if (base.compare(0, 3, "COM") == 0 || base.compare(0, 3, "LPT") == 0)
		{
			const std::string number = base.substr(3);
			return (number.size() == 1 && number[0] >= '1' && number[0] <= '9')
			    || number == "\xc2\xb9" || number == "\xc2\xb2" || number == "\xc2\xb3";
		}
		return base == "CON" || base == "AUX" || base == "PRN" || base == "NUL" ||
		       base == "CONIN$" || base == "CONOUT$";
	}
}

bool SavePath::ValidName(const std::string &name)
{
	if (name.empty() || name.size() > 255 || !Utf8::Valid(name) ||
	    name.back() == '.' || name.back() == ' ' || ReservedDevice(name))
		return false;
	for (unsigned char c : name)
		if (UnsafeByte(c)) return false;
	return true;
}

std::string SavePath::SuggestedName(const char *text)
{
	if (!text || !Utf8::Valid(text, strlen(text))) return std::string();
	if (!*text) return "%00";
	const char digits[] = "0123456789ABCDEF";
	bool device = ReservedDevice(text);
	std::string name;
	for (; *text; ++text)
	{
		const unsigned char c = *text;
		if (device || UnsafeByte(c) || c == '%' || (!text[1] && (c == '.' || c == ' ')))
		{
			name += '%';
			name += digits[c >> 4];
			name += digits[c & 15];
		}
		else
			name += *text;
		device = false;
	}
	if (name.size() > 255)
	{
		// A portable component cannot hold every valid UTF-8 player name.
		// FNV-1a is just a directory hint. PlayerFolder compares the full
		// name before using an abbreviated directory for automatic writes.
		uint64_t id = 14695981039346656037ULL;
		for (unsigned char byte : name)
			id = (id ^ byte) * 1099511628211ULL;
		name.resize(Utf8::Prefix(name.c_str(), 120));
		name += "%L"; // cannot occur in the escaped input
		for (int shift = 60; shift >= 0; shift -= 4)
			name += digits[(id >> shift) & 15];
	}
	return name;
}

SavePath SavePath::PlayerFolder(const char *leader, bool create) const
{
	const std::string name = SuggestedName(leader);
	const SavePath folder = Child(name.c_str());
	if (folder.Empty() || !(create ? folder.EnsureDirectory() : folder.IsDirectory()))
		return SavePath();
	if (name.find("%L") == std::string::npos) return folder;

	const SavePath marker = folder.Child("CTP2-Player.txt");
	if (marker.Empty()) return SavePath();
	const size_t bytes = std::strlen(leader);
	if (marker.Exists())
	{
		if (!marker.IsRegularFile()) return SavePath();
		FILE *file = marker.Open();
		if (!file) return SavePath();
		std::string owner(bytes, '\0');
		const bool match = std::fread(&owner[0], 1, bytes, file) == bytes &&
		                   std::fgetc(file) == EOF && !std::ferror(file) && owner == leader;
		std::fclose(file);
		return match ? folder : SavePath();
	}

	if (!create) return SavePath();
	for (const SavePath &child : folder.List(Kind::FILES))
		if (ReservedForGame(child.DisplayName())) return SavePath();
#ifdef _WIN32
	FILE *file = _wfopen(marker.ForIO().c_str(), L"wbx");
#else
	FILE *file = std::fopen(marker.m_path.c_str(), "wbx");
#endif
	if (!file) return SavePath();
	const bool written = std::fwrite(leader, 1, bytes, file) == bytes;
	if (std::fclose(file) == 0 && written) return folder;
	marker.Remove();
	return SavePath();
}

SavePath SavePath::Child(const char *gameName) const
{
	if (!gameName || !ValidName(gameName)) return SavePath();
#ifdef _WIN32
	Native name;
	if (!Utf8::ToWide(gameName, strlen(gameName), name)) return SavePath();
	SavePath child = Join(name);
	if (child.Empty()) return child;
	// Win32 accepts case variants and DOS aliases as the same file.
	// An entered name must refer to exactly that directory entry.
	WIN32_FIND_DATAW found;
	HANDLE search = FindFirstFileW(child.ForIO().c_str(), &found);
	if (search == INVALID_HANDLE_VALUE)
	{
		const DWORD error = GetLastError();
		if (error != ERROR_FILE_NOT_FOUND && error != ERROR_PATH_NOT_FOUND) return SavePath();
	}
	else
	{
		FindClose(search);
		if (name != found.cFileName) return SavePath();
	}
	return child;
#else
	return Join(gameName);
#endif
}

SavePath::Native SavePath::FileName() const
{
	return m_path.substr(m_path.find_last_of(kSeparators) + 1);
}

SavePath SavePath::ChildWithNameOf(const SavePath &file) const
{
	return Child(file.DisplayName().c_str());
}

std::string SavePath::DisplayName() const
{
	// Listed files retain their native path even when a label cannot be decoded.
	const Native name = FileName();
#ifdef _WIN32
	std::string label;
	if (Utf8::FromWide(name.data(), name.size(), label)) return label;
#else
	if (Utf8::Valid(name)) return name;
#endif
	return std::string();
}

std::string SavePath::Utf8Path() const
{
#ifdef _WIN32
	std::string result;
	if (!Utf8::FromWide(m_path.data(), m_path.size(), result)) return std::string();
	return result;
#else
	return Utf8::Valid(m_path) ? m_path : std::string();
#endif
}

std::string SavePath::SlotName(Slot slot, int guest)
{
	if (slot == Slot::Quick) return "CTP2-Quick.sav";
	if (slot == Slot::Replay) return "CTP2-Replay.dat";
	std::string result = slot == Slot::Auto ? "CTP2-Auto" : "CTP2-Previous";
	if (guest >= 0) result += "-p" + std::to_string(guest);
	return result + ".sav";
}

namespace
{
	std::string SlotKey(std::string text)
	{
		for (char &c : text)
			if ('A' <= c && c <= 'Z') c += 'a' - 'A';
		return text;
	}
}

bool SavePath::MatchesSlot(const std::string &text, Slot slot)
{
	const std::string name = SlotKey(text);
	const std::string base = SlotKey(SlotName(slot));
	if (name == base) return true;
	if (slot != Slot::Auto && slot != Slot::Previous) return false;
	const size_t stem = base.size() - 4;
	if (name.size() <= base.size() + 2 || name.compare(0, stem, base, 0, stem) ||
	    name.compare(stem, 2, "-p") || name.compare(name.size() - 4, 4, ".sav"))
		return false;
	return name.find_first_not_of("0123456789", stem + 2) == name.size() - 4;
}

bool SavePath::ReservedForGame(const std::string &name)
{
	// Use the same ASCII slot grammar on both platforms. This folding is
	// only for the game's own reserved names, never for a user path.
	const std::string key = SlotKey(name);
	if (key.compare(0, 6, ".ctp2-") == 0 && key.size() >= 14 &&
	    key.compare(key.size() - 8, 8, ".writing") == 0) return true;
	if (key == "ctp2-player.txt") return true;
	return MatchesSlot(name, Slot::Quick) || MatchesSlot(name, Slot::Auto)
	    || MatchesSlot(name, Slot::Previous) || MatchesSlot(name, Slot::Replay);
}

std::string SavePath::SystemPath() const
{
#ifdef _WIN32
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

#ifdef _WIN32
SavePath::Native SavePath::ForIO() const
{
	// An extended path must be absolute. Convert at the Win32 boundary,
	// keeping the visible and serialized path free of transport prefixes.
	if (Empty() || m_path.compare(0, 4, L"\\\\?\\") == 0) return m_path;
	const DWORD capacity = GetFullPathNameW(m_path.c_str(), 0, NULL, NULL);
	if (!capacity || capacity < MAX_PATH - 12) return m_path;
	Native full(capacity, L'\0');
	const DWORD length = GetFullPathNameW(m_path.c_str(), capacity, &full[0], NULL);
	if (!length || length >= capacity) return Native();
	full.resize(length);
	if (full.compare(0, 2, L"\\\\") == 0) return L"\\\\?\\UNC\\" + full.substr(2);
	return L"\\\\?\\" + full;
}
#endif

FILE *SavePath::Open() const
{
#ifdef _WIN32
	return _wfopen(ForIO().c_str(), L"rb");
#else
	return (std::fopen)(m_path.c_str(), "rb");
#endif
}

FILE *SavePath::OpenForWriting() const
{
#ifdef _WIN32
	return _wfopen(ForIO().c_str(), L"wb");
#else
	// Save files use the exact name checked by Exists. Avoid the game's
	// case-insensitive fopen fallback when a write fails.
	return (std::fopen)(m_path.c_str(), "wb");
#endif
}

FILE *SavePath::OpenForAppending() const
{
	if (Exists() && !IsRegularFile()) return NULL;
#ifdef _WIN32
	return _wfopen(ForIO().c_str(), L"ab");
#else
	return (std::fopen)(m_path.c_str(), "ab");
#endif
}

FILE *SavePath::OpenTemporary(SavePath &temporary) const
{
	if (Empty()) return NULL;
	// The destination may already be a 255-byte component. Use a short
	// exclusive sibling, and never truncate another writer's work file.
	Native folder = m_path.substr(0, m_path.size() - FileName().size());
	for (int attempt = 0; attempt < 32; ++attempt)
	{
#ifdef _WIN32
		temporary.m_path = folder + L".ctp2-" + std::to_wstring(attempt) + L".writing";
		if (temporary == *this) continue;
		FILE *file = _wfopen(temporary.ForIO().c_str(), L"wbx");
#else
		temporary.m_path = folder + ".ctp2-" + std::to_string(attempt) + ".writing";
		if (temporary == *this) continue;
		FILE *file = std::fopen(temporary.m_path.c_str(), "wbx");
#endif
		if (file) return file;
		if (errno != EEXIST) break;
	}
	temporary = SavePath();
	return NULL;
}

bool SavePath::IsRegularFile() const
{
#ifdef _WIN32
	const DWORD attributes = GetFileAttributesW(ForIO().c_str());
	return attributes != INVALID_FILE_ATTRIBUTES &&
	       !(attributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT));
#else
	struct stat entry;
	return lstat(m_path.c_str(), &entry) == 0 && S_ISREG(entry.st_mode);
#endif
}

bool SavePath::IsDirectory() const
{
	if (Empty()) return false;
#ifdef _WIN32
	const DWORD attr = GetFileAttributesW(ForIO().c_str());
	return attr != INVALID_FILE_ATTRIBUTES &&
	       (attr & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) == FILE_ATTRIBUTE_DIRECTORY;
#else
	struct stat info;
	return lstat(m_path.c_str(), &info) == 0 && S_ISDIR(info.st_mode);
#endif
}

SavePath SavePath::Parent() const
{
	const size_t last = m_path.find_last_not_of(kSeparators);
	if (last == Native::npos) return *this;
	const size_t separator = m_path.find_last_of(kSeparators, last);
	if (separator == Native::npos) return SavePath();

	// Keep the separator of the root, but drop redundant ones between names.
	size_t end = m_path.find_last_not_of(kSeparators, separator) + 1;
	if (end == 0) end = 1;
#ifdef _WIN32
	if (end == 2 && m_path[1] == ':') ++end;
#endif
	SavePath folder;
	folder.m_path = m_path.substr(0, end);
	return folder;
}

bool SavePath::SameDirectory(const SavePath &other) const
{
	Stamp left, right;
	return Inspect(left, true) && left.present && other.Inspect(right, true) && right.present
	    && left.volume == right.volume && left.file == right.file;
}

bool SavePath::Inspect(Stamp &stamp, bool directory) const
{
	stamp = Stamp();
	if (Empty()) return false;
#ifdef _WIN32
	HANDLE handle = CreateFileW(ForIO().c_str(), FILE_READ_ATTRIBUTES,
	                            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
	                            NULL, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT |
	                            (directory ? FILE_FLAG_BACKUP_SEMANTICS : 0), NULL);
	if (handle == INVALID_HANDLE_VALUE)
	{
		const DWORD error = GetLastError();
		if (error != ERROR_FILE_NOT_FOUND && error != ERROR_PATH_NOT_FOUND) return false;
	}
	else
	{
		BY_HANDLE_FILE_INFORMATION info = {};
		const BOOL ok = GetFileInformationByHandle(handle, &info);
		CloseHandle(handle);
		if (!ok || (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) ||
		    ((info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) != directory)
			return false;
		stamp.present = true;
		stamp.volume = info.dwVolumeSerialNumber;
		stamp.file = (uint64_t(info.nFileIndexHigh) << 32) | info.nFileIndexLow;
		stamp.bytes = (uint64_t(info.nFileSizeHigh) << 32) | info.nFileSizeLow;
		stamp.modified = (uint64_t(info.ftLastWriteTime.dwHighDateTime) << 32)
		               | info.ftLastWriteTime.dwLowDateTime;
	}
#else
	struct stat info;
	if (lstat(m_path.c_str(), &info) != 0)
	{
		if (errno != ENOENT) return false;
	}
	else
	{
		if (directory ? !S_ISDIR(info.st_mode) : !S_ISREG(info.st_mode)) return false;
		stamp.present = true;
		stamp.volume = info.st_dev;
		stamp.file = info.st_ino;
		stamp.bytes = info.st_size;
#ifdef __APPLE__
		const auto &time = info.st_mtimespec;
#else
		const auto &time = info.st_mtim;
#endif
		stamp.modified = uint64_t(time.tv_sec) * 1000000000 + time.tv_nsec;
	}
#endif
	stamp.observed = true;
	return true;
}

bool SavePath::Matches(const Stamp &stamp) const
{
	Stamp current;
	return stamp.observed && Observe(current) && stamp.present == current.present &&
	       stamp.volume == current.volume && stamp.file == current.file &&
	       stamp.bytes == current.bytes && stamp.modified == current.modified;
}

bool SavePath::Exists() const
{
#ifdef _WIN32
	return GetFileAttributesW(ForIO().c_str()) != INVALID_FILE_ATTRIBUTES;
#else
	struct stat entry;
	return lstat(m_path.c_str(), &entry) == 0;
#endif
}

bool SavePath::EnsureDirectory() const
{
	if (Empty()) return false;
#ifdef _WIN32
	const DWORD attributes = GetFileAttributesW(ForIO().c_str());
	if (attributes != INVALID_FILE_ATTRIBUTES)
		return (attributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT))
		       == FILE_ATTRIBUTE_DIRECTORY;
	return CreateDirectoryW(ForIO().c_str(), NULL) != FALSE;
#else
	struct stat entry;
	if (lstat(m_path.c_str(), &entry) == 0)
		return S_ISDIR(entry.st_mode);
	return mkdir(m_path.c_str(), 0777) == 0;
#endif
}

std::vector<SavePath> SavePath::List(Kind kind) const
{
	const bool directories = kind == Kind::FOLDERS;
	std::vector<SavePath> entries;
#ifdef _WIN32
	WIN32_FIND_DATAW data;
	HANDLE find = FindFirstFileW(Join(L"*").ForIO().c_str(), &data);
	if (find == INVALID_HANDLE_VALUE) return entries;
	do
	{
		const Native name = data.cFileName;
		if (name == L"." || name == L"..") continue;
		if (data.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) continue;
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
		if (lstat(path.m_path.c_str(), &info) == 0 &&
		    (directories ? S_ISDIR(info.st_mode) : S_ISREG(info.st_mode)))
			entries.push_back(path);
	}
	closedir(dir);
#endif
	return entries;
}

bool SavePath::Remove() const
{
	if (!IsRegularFile()) return false;
#ifdef _WIN32
	return DeleteFileW(ForIO().c_str()) != FALSE;
#else
	return unlink(m_path.c_str()) == 0;
#endif
}

bool SavePath::RemoveEmptyDirectory() const
{
#ifdef _WIN32
	return RemoveDirectoryW(ForIO().c_str()) != FALSE;
#else
	return rmdir(m_path.c_str()) == 0;
#endif
}

bool SavePath::Replace(const SavePath &destination) const
{
#ifdef _WIN32
	const Native from = ForIO(), to = destination.ForIO();
	Stamp source, target;
	for (DWORD delay = 5; ; delay *= 2)
	{
		if (MoveFileExW(from.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING)) return true;
		const DWORD error = GetLastError();
		if (delay > 20 || (error != ERROR_ACCESS_DENIED && error != ERROR_SHARING_VIOLATION))
			return false;

		// A short-lived reader can prevent renaming even after a successful close.
		// Never retry against a different file or overwrite an intervening edit.
		if (!source.observed && (!Observe(source) || !source.present || !destination.Observe(target)))
			return false;
		Sleep(delay);
		if (!Matches(source) || !destination.Matches(target)) return false;
	}
#else
	return (std::rename)(m_path.c_str(), destination.m_path.c_str()) == 0;
#endif
}
