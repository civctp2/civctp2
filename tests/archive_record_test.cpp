// An existing binary record may have both internal and trailing padding.
#include "../ctp2_code/gs/fileio/ArchiveRecord.h"
#include <cassert>

struct Nested
{
	uint8_t code;
	uint32_t value;
};

struct Record
{
	int16_t turn;
	Nested offer;
	int32_t key;
	uint8_t flag;
};

static ArchiveRecord<Record> encode(const Record &r)
{
	ArchiveRecord<Record> data(r);
	data.Copy(r.turn, r.offer.code, r.offer.value, r.flag);
	data.Set(r.key, int32_t(-1));
	return data;
}

int main()
{
	Record first, second;
	std::memset(&first, 0x55, sizeof(first));
	std::memset(&second, 0xaa, sizeof(second));
	first.turn = second.turn = -6;
	first.offer.code = second.offer.code = 7;
	first.offer.value = second.offer.value = 0xff01234u;
	first.key = 100;
	second.key = 900;
	first.flag = second.flag = 8;
	auto a = encode(first);
	auto b = encode(second);
	static_assert(sizeof(a.bytes) == sizeof(first), "Record size changed");
	assert(!std::memcmp(a.bytes, b.bytes, sizeof(first)));
	Record result;
	std::memcpy(&result, a.bytes, sizeof(result));
	assert(result.turn == first.turn && result.offer.code == first.offer.code);
	assert(result.offer.value == first.offer.value && result.flag == first.flag);
	assert(result.key == -1 && first.key == 100 && second.key == 900);
	second.offer.value++;
	assert(std::memcmp(a.bytes, encode(second).bytes, sizeof(first)));
}
