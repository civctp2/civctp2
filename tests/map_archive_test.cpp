// Standalone SLIC map tests. Use the same binary reader as the game.
#include "../ctp2_code/gs/utility/MapArchive.h"
#include <cassert>
#include <fstream>
#include <iterator>

using std::string;

template<class T>
static string field(T value)
{
	return string(reinterpret_cast<const char *>(&value), sizeof(T));
}

static string chunk(const char (&id)[5], const string &data)
{
	return field(MapArchive::Tag(id)) + field<uint32_t>(uint32_t(data.size())) + data;
}

static string name(const string &text)
{
	return field<uint16_t>(uint16_t(text.size())) + text;
}

static bool decode(const string &data, MapArchive::Data &map)
{
	const MapArchive::Limits limits = {2, 4, 9, 512, 2};
	return map.Read(MapText::Reader(data.data(), data.size()), limits);
}

int main(int argc, char **argv)
{
	MapArchive::Data map;
	const string size = field<int16_t>(3) + field<int16_t>(2);
	const string player(1, '\1');
	const string terrain = chunk("TERR", size + string(6, '\7'));
	assert(terrain.substr(0, 4) == "RRET");
	const string vision = chunk("VISN", player + size + string(12, '\x80'));
	const string env = chunk("TENV", size + string(24, '\3'));
	const string one = field<int32_t>(1), zero = field<int32_t>(0);
	const string cell = field<int16_t>(2) + field<int16_t>(1);
	const string unit = one + cell + one + player + zero;
	const string head = terrain + vision + env + chunk("UTYP", one + name("UNIT_ONE"));
	const string start = head + chunk("UNIT", unit);
	const string spelling = u8"Київ é 風";
	const string city = cell + zero + string(16, 0) + player + name("CITY_KEY") +
	                    field<uint32_t>(uint32_t(spelling.size() + 1)) + spelling + '\0';
	const string cities = chunk("NCTY", one + city);
	const string imps = chunk("ITYP", one + name("TI_ONE")) +
	                    chunk("IMPS", one + cell + '\1' + zero);
	const string adv = chunk("ATYP", one + name("ADVANCE_ONE"));
	const string research = chunk("PADV", player + field<uint16_t>(1) + '\1');
	const string huts = chunk("HUTS", size + string(6, '\0'));
	const string records = zero + name("") + one + name(u8"Łódź Δ");
	const string civs = chunk("CIVS", records);
	const string tail = imps + adv + research + huts + civs;
	const string all = start + cities + tail;
	assert(decode(all, map));
	assert(map.terrain.size() == 6 && map.terrain[5] == 7 && map.environment[2] == 0x03030303u);
	assert(map.vision.size() == 1 && map.vision[0].values[5] == 0x8080u);
	assert(map.units[0].x == 2 && map.units[0].owner == 1);
	assert(map.improvementTypes[map.improvements[0].type] == "TI_ONE");
	assert(map.advances[0].values[0] == 1 && map.huts.size() == 6);
	assert(map.cities[0].name == spelling && map.cities[0].source == "CITY_KEY");
	assert(map.civilisations[1].leader == u8"Łódź Δ");
	assert(decode(start + tail, map) && map.cities.empty() && map.units.size() == 1);

	for (size_t i = 0; i < all.size(); ++i) assert(!decode(all.substr(0, i), map));
	assert(!decode(all + civs, map));
	assert(!decode(terrain + all, map));
	assert(!decode(terrain + vision + all.substr(terrain.size()), map));
	assert(!decode(chunk("TERR", size + string(6, '\11')) + all.substr(terrain.size()), map));
	assert(!decode(terrain + chunk("VISN", player + string(16, 0)) +
	               all.substr(terrain.size() + vision.size()), map));
	assert(!decode(head + tail, map));
	for (size_t i : {0u, 4u, 6u, 8u, 12u, 13u})
	{
		string bad = unit;
		bad[i] = '\xff';
		assert(!decode(head + chunk("UNIT", bad) + tail, map));
	}
	assert(!decode(start + cities + cities + tail, map));
	assert(!decode(start + chunk("NCTY", field<int32_t>(2) + city + city) + tail, map));
	assert(!decode(start + chunk("NCTY", one + string(1, '\3') + city.substr(1)) + tail, map));
	assert(!decode(start + imps + adv + research + research + huts + civs, map));
	assert(!decode(start + imps + adv + chunk("PADV", player + field<uint16_t>(0)) + huts + civs, map));
	assert(!decode(start + imps + adv + chunk("HUTS", size + string(5, 0)) + civs, map));

	// Optional real exports produced by tools/convert_map.py.
	for (int i = 1; i < argc; ++i)
	{
		std::ifstream stream(argv[i], std::ios::binary);
		string data((std::istreambuf_iterator<char>(stream)), std::istreambuf_iterator<char>());
		assert(data.size() > 8 && data.substr(0, 4) == "U8M2");
		assert(data.substr(4, 4) == field<uint32_t>(uint32_t(data.size() - 8)));
		const MapArchive::Limits limits = {32, 256, 256, 512, 10};
		assert(map.Read(MapText::Reader(data.data() + 8, data.size() - 8), limits));
	}
}
