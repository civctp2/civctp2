#include "../ctp2_code/ui/netshell/RoomProtocol.h"

#include <cassert>
#include <cstdio>

int main()
{
	using namespace RoomProtocol;
	// PR #541 uses the same Anet game ID but a different packet format.
	char room[10] = {0, 0, 0, 1, 23, 45, 67, 89, 11, 12};
	char old[sizeof(room)];
	std::memcpy(old, room, sizeof(room));
	assert(Check(room) == Match::Unknown);
	AdvertiseRoom(room);
	assert(Check(room) == Match::Compatible);
	assert(room[0] == 'A' && room[1] == 'E' && room[2] == 4);
	assert(std::memcmp(room + 3, old + 3, sizeof(room) - 3) == 0);
	room[2] = 3;
	assert(Check(room) == Match::Different);
	AdvertiseRoom(room);
	assert(Check(room) == Match::Compatible);

	std::uint8_t blob[16] = { 0x84, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12 };
	std::uint8_t saved[sizeof(blob)];
	std::memcpy(saved, blob, sizeof(saved));
	std::uint8_t length = 1;
	AdvertisePlayer(blob, length);
	assert(length == 1 && std::memcmp(blob, saved, sizeof(blob)) == 0);
	length = 13;
	assert(!CompatiblePlayer(blob + 1, length - 1));
	AdvertisePlayer(blob, length);
	assert(length == sizeof(blob) && std::memcmp(blob, saved, 13) == 0);
	assert(std::memcmp(blob + 13, room, 3) == 0);
	for (std::size_t n = 0; n < sizeof(blob) - 1; ++n)
		assert(!CompatiblePlayer(blob + 1, n));
	assert(CompatiblePlayer(blob + 1, length - 1));
	blob[15] = 3;
	assert(!CompatiblePlayer(blob + 1, length - 1));
	AdvertisePlayer(blob, length);
	assert(CompatiblePlayer(blob + 1, length - 1));
	std::puts("Room and player protocol tags passed");
}
