#ifndef CTP2_ARCHIVE_TEXT_H
#define CTP2_ARCHIVE_TEXT_H

#include <limits>
#include "civarchive.h"
#include "Utf8.h"

// A common save layout is a signed 32-bit byte count including the NUL,
// followed by the bytes. Some fields distinguish absence from empty text.
// This format is independent of counted string keys and army ordinals.
namespace ArchiveText
{
	enum Presence { Required, ZeroIfAbsent, NegativeIfAbsent };

	inline void Store(CivArchive &archive, const char *text, size_t capacity,
	                  const char *field, Presence presence = Required)
	{
		if (!text)
		{
			if (presence == Required)
				archive.Reject("Missing %s.", field);
			archive << static_cast<sint32>(presence == NegativeIfAbsent ? -1 : 0);
			return;
		}

		const size_t bytes = strlen(text);
		if (bytes >= capacity || !Utf8::Valid(text, bytes))
		{
			archive.Reject("Invalid UTF-8 or excessive length in %s.", field);
			return;
		}
		archive << static_cast<sint32>(bytes + 1);
		archive.Store(reinterpret_cast<uint8 *>(const_cast<char *>(text)), bytes + 1);
	}

	// Some SLIC fields count content bytes only, while constants include
	// the final zero. Use the existing wire widths and never narrow strlen
	// before verifying that all bytes fit.
	enum Terminator { Omitted, Included };

	template<typename Count>
	void StoreCounted(CivArchive &archive, const char *text, const char *field,
	                  Terminator end = Omitted)
	{
		const size_t size = text ? strlen(text) : 0;
		const size_t count = size + (end == Included);
		if (count > static_cast<size_t>((std::numeric_limits<Count>::max)()) ||
		    (size && !Utf8::Valid(text, size)))
		{
			archive.Reject("Invalid UTF-8 or excessive length in %s.", field);
			return;
		}
		archive << static_cast<Count>(count);
		if (count) archive.Store((uint8 *)(text ? text : ""), count);
	}

	inline std::string Read(CivArchive &archive, size_t count, const char *field, Terminator end)
	{
		if (!count && end == Omitted) return std::string();
		if (!count) archive.StopLoading("Missing terminator in saved text.");
		const char *data = reinterpret_cast<const char *>(archive.ReadBytes(count));
		const size_t size = count - (end == Included);
		if ((end == Included && data[size]) || !Utf8::Valid(data, size))
		{
			archive.Reject("Invalid UTF-8 or terminator in %s.", field);
			return std::string();
		}
		return std::string(data, size);
	}

	template<typename Count>
	std::string LoadCounted(CivArchive &archive, const char *field, Terminator end = Omitted)
	{
		Count count;
		archive >> count;
		return Read(archive, static_cast<size_t>(count), field, end);
	}

	inline char *Copy(const std::string &text)
	{
		char *result = new char[text.size() + 1];
		memcpy(result, text.c_str(), text.size() + 1);
		return result;
	}

	// Ownership follows the other heap strings in CityData and MessageData.
	inline char *Load(CivArchive &archive, size_t capacity, const char *field,
	                  Presence presence = Required)
	{
		sint32 count;
		archive >> count;
		if ((count == 0 && presence == ZeroIfAbsent) ||
		    (count == -1 && presence == NegativeIfAbsent))
			return NULL;

		if (count < 1 || static_cast<size_t>(count) > capacity)
		{
			archive.Reject("Invalid byte count %d for %s.", count, field);
			archive.CheckLoad();
			return NULL;
		}

		return Copy(Read(archive, count, field, Included));
	}
}

#endif
