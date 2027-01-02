#ifndef CTP2_MAP_TEXT_H
#define CTP2_MAP_TEXT_H

#include "../fileio/Utf8.h"
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

// Shared reader and text records for the SLIC U8M2 map format.
namespace MapText
{
	class Reader
	{
	public:
		Reader(const void *p, size_t size) : m_next(static_cast<const char *>(p)), m_left(size) {}

		template<typename T> bool Get(T &v)
		{
			if (sizeof(T) > m_left) return false;
			std::memcpy(&v, m_next, sizeof(T));
			m_next += sizeof(T);
			m_left -= sizeof(T);
			return true;
		}

		bool Name(size_t length, size_t capacity, std::string &name)
		{
			if (length >= capacity || length > m_left || !Utf8::Valid(m_next, length)) return false;
			name.assign(m_next, length);
			m_next += length;
			m_left -= length;
			return true;
		}

		template<typename T> bool Values(size_t count, std::vector<T> &values)
		{
			if (count > m_left / sizeof(T)) return false;
			const size_t length = count * sizeof(T);
			values.resize(count);
			if (length) std::memcpy(values.data(), m_next, length);
			m_next += length;
			m_left -= length;
			return true;
		}

		bool NextIs(uint32_t tag) const
		{
			return m_left >= sizeof(tag) && !std::memcmp(m_next, &tag, sizeof(tag));
		}

		bool Block(uint32_t expected, Reader &block)
		{
			uint32_t tag, length;
			if (!Get(tag) || tag != expected || !Get(length) || !length || length > m_left)
				return false;
			block = Reader(m_next, length);
			m_next += length;
			m_left -= length;
			return true;
		}

		bool Done() const { return m_left == 0; }

	private:
		const char *m_next;
		size_t m_left;
	};

	struct Civilisation
	{
		uint32_t record;
		std::string leader;
	};

	inline bool Civilisations(Reader input, size_t players, size_t records, size_t capacity,
	                          std::vector<Civilisation> &result)
	{
		result.clear();
		for (size_t i = 0; i < players; ++i)
		{
			Civilisation civ;
			uint16_t bytes;
			if (!input.Get(civ.record) || civ.record >= records || !input.Get(bytes) ||
			    !input.Name(bytes, capacity, civ.leader)) return false;
			result.push_back(civ);
		}
		return input.Done();
	}

	struct City
	{
		int16_t x, y;
		int32_t population;
		uint64_t improvements, wonders;
		uint8_t owner;
		std::string name, source;
		int32_t localSource = -1;
	};

	inline bool Cities(Reader input, size_t players, size_t capacity, std::vector<City> &result)
	{
		result.clear();
		int32_t count;
		if (!input.Get(count) || count < 0) return false;
		for (int32_t i = 0; i < count; ++i)
		{
			City city;
			uint16_t keyBytes;
			uint32_t bytes;
			char zero;
			if (!input.Get(city.x) || !input.Get(city.y) || !input.Get(city.population) ||
			    !input.Get(city.improvements) || !input.Get(city.wonders) ||
			    !input.Get(city.owner) || city.owner >= players ||
			    !input.Get(keyBytes) || !input.Name(keyBytes, capacity, city.source) ||
			    !input.Get(bytes) || !bytes || !input.Name(bytes - 1, capacity, city.name) ||
			    !input.Get(zero) || zero) return false;
			result.push_back(city);
		}
		return input.Done();
	}

	inline bool Identifiers(Reader input, size_t capacity, std::vector<std::string> &keys)
	{
		keys.clear();
		int32_t count;
		if (!input.Get(count) || count < 0) return false;
		for (int32_t i = 0; i < count; ++i)
		{
			std::string key;
			uint16_t length;
			if (!input.Get(length) || !length || !input.Name(length, capacity, key)) return false;
			keys.push_back(key);
		}
		return input.Done();
	}
}

#endif
