// Standalone C++11. No game installation or compiler-specific packing needed.
#include "../ctp2_code/gs/utility/MapText.h"
#include <cassert>
#include <cstdio>

template<class T> void Put(std::string &bytes, T value)
{
	bytes.append(reinterpret_cast<const char *>(&value), sizeof(T));
}

static MapText::Reader Read(const std::string &bytes)
{
	return MapText::Reader(bytes.data(), bytes.size());
}

int main()
{
	const std::string leader = u8"Гвардія Łódź Δ é – Θήβα 雨";
	std::string records;
	Put<uint32_t>(records, 0);
	Put<uint16_t>(records, 0);
	Put<uint32_t>(records, 3);
	Put<uint16_t>(records, static_cast<uint16_t>(leader.size()));
	records += leader;
	std::vector<MapText::Civilisation> civs;
	assert(MapText::Civilisations(Read(records), 2, 4, 512, civs));
	assert(civs[0].leader.empty() && civs[1].record == 3 && civs[1].leader == leader);
	assert(!MapText::Civilisations(Read(records), 2, 3, 512, civs));
	assert(!MapText::Civilisations(Read(records), 2, 4, 32, civs));
	assert(!MapText::Civilisations(Read(records + "x"), 2, 4, 512, civs));

	std::string cities;
	Put<int32_t>(cities, 1);
	Put<int16_t>(cities, 5);
	Put<int16_t>(cities, 7);
	Put<int32_t>(cities, 2);
	Put<uint64_t>(cities, 11);
	Put<uint64_t>(cities, 23);
	Put<uint8_t>(cities, 1);
	Put<uint16_t>(cities, 12);
	cities += "GREEK_CITY_1";
	Put<uint32_t>(cities, 512);
	const std::string name = std::string(505, 'a') + u8"Ł😺";
	cities += name;
	cities += '\0';
	std::vector<MapText::City> out;
	assert(MapText::Cities(Read(cities), 2, 512, out) && out[0].name == name);
	assert(out[0].source == "GREEK_CITY_1");
	assert(out[0].owner == 1 && out[0].population == 2 && out[0].wonders == 23);
	for (size_t size = 0; size < cities.size(); ++size)
		assert(!MapText::Cities(MapText::Reader(cities.data(), size), 2, 512, out));
	cities.back() = 'a';
	assert(!MapText::Cities(Read(cities), 2, 512, out));
	cities.back() = '\0';
	cities[cities.size() - 3] = '\xff';
	assert(!MapText::Cities(Read(cities), 2, 512, out));

	std::string ids;
	Put<int32_t>(ids, 1);
	Put<uint16_t>(ids, 4);
	ids += "UNIT";
	std::vector<std::string> keys;
	assert(MapText::Identifiers(Read(ids), 512, keys));
	ids.back() = '\0';
	assert(!MapText::Identifiers(Read(ids), 512, keys));
	std::puts("Map names passed");
}
