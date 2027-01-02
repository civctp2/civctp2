#ifndef CTP2_ARCHIVE_RECORD_H
#define CTP2_ARCHIVE_RECORD_H

#include <cassert>
#include <cstdint>
#include <cstring>
#include <type_traits>

// Some saved records still have a fixed native layout. Put only their
// scalar fields at the existing offsets. Padding and unused bytes stay zero.
// This does not convert an ABI-dependent format into a portable one.
template<class Record>
class ArchiveRecord
{
public:
	explicit ArchiveRecord(const Record &record)
	    : bytes{}, m_base(reinterpret_cast<uintptr_t>(&record)) {}

	template<class T>
	void Set(const T &member, const T &value)
	{
		static_assert(std::is_arithmetic<T>::value || std::is_enum<T>::value,
		              "Record fields must be scalar values");
		const uintptr_t offset = reinterpret_cast<uintptr_t>(&member) - m_base;
		assert(offset <= sizeof(Record) - sizeof(T));
		std::memcpy(bytes + offset, &value, sizeof(T));
	}

	void Copy() {}

	template<class T, class... Rest>
	void Copy(const T &first, const Rest &...rest)
	{
		Set(first, first);
		Copy(rest...);
	}

	uint8_t bytes[sizeof(Record)];

private:
	uintptr_t m_base;
};

#endif
