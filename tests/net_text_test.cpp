#include "../ctp2_code/net/general/NetText.h"
#include "../ctp2_code/net/general/net_const.h"
#include <cassert>
#include <cstdio>
#include <string>

int main()
{
	const std::string mixed = u8"ЖŁ 漢 цвет <c:255,0,0> Δ";
	// Six fields in a diplomatic snapshot. The zero-length marker clears
	// a previous value. A field may be followed by non-text bytes.
	std::string packet = "header";
	std::string longest(509, 'a');
	longest += u8"Ł";
	const std::string fields[] = {"", "BUTTON_ACCEPT", longest, "", mixed, "GREEK_CITY_1"};
	for (const auto &field : fields)
	{
		packet += static_cast<char>(field.size() & 255);
		packet += static_cast<char>(field.size() >> 8);
		packet += field;
	}
	packet += '\xFF';
	const auto bytes = reinterpret_cast<const unsigned char *>(packet.data());
	const auto size = static_cast<uint16_t>(packet.size());
	std::string out("previous");
	uint16_t pos = 6;
	for (const auto &field : fields)
	{
		const auto start = pos;
		for (uint16_t limit = start; limit < start + 2 + field.size(); ++limit)
		{
			const std::string before = out;
			assert(!NetText::Read(bytes, limit, pos, 512, out));
			assert(pos == start && out == before);
		}
		assert(!NetText::Read(bytes, size, pos, field.size(), out));
		assert(NetText::Read(bytes, size, pos, 512, out));
		assert(out == field);
	}
	assert(pos + 1 == size && bytes[pos] == 255);
	assert(!NetText::Read(bytes, size, pos, 512, out));
	const unsigned char invalid[] = {2, 0, 'a', 0, 1, 0, 0xc5};
	pos = 0;
	assert(!NetText::Read(invalid, sizeof(invalid), pos, 512, out));
	pos = 4;
	assert(!NetText::Read(invalid, sizeof(invalid), pos, 512, out));

	for (size_t header : {8u, 9u})
	{
		auto valid = [header](const std::string &text, size_t len, size_t cap) {
			std::string packet(header, '\0');
			packet += text;
			return NetText::ValidTail(reinterpret_cast<const unsigned char *>(packet.data()),
			                          packet.size(), header, len, cap);
		};
		assert(valid(mixed, mixed.size(), mixed.size() + 1));
		assert(!valid(mixed, mixed.size(), mixed.size()));
		assert(!valid(mixed, mixed.size() - 1, 512));
		assert(!valid(mixed, mixed.size() + 1, 512));
		assert(!valid(mixed.substr(0, mixed.size() - 1), mixed.size() - 1, 512));
		assert(!valid(std::string("a\0b", 3), 3, 512));
		assert(valid("", 0, 512));
		assert(!NetText::ValidTail(reinterpret_cast<const unsigned char *>(""), 0, header, 0, 512));
		assert(!valid("", 65535, 512));
		std::string limit(k_MAX_CHAT_LEN - 2, 'a');
		limit += u8"Ł";
		assert(limit.size() == k_MAX_CHAT_LEN);
		assert(valid(limit, limit.size(), k_MAX_CHAT_LEN + 1));
		assert(!valid(limit + "b", limit.size() + 1, k_MAX_CHAT_LEN + 1));
	}
	const std::string key = u8"Łódź";
	assert(NetText::MatchesName(key.c_str(), key.size(), u8"Łódź Ж"));
	assert(NetText::MatchesName("Abc", 3, "aBC\tsecond"));
	assert(!NetText::MatchesName(key.c_str(), key.size(), u8"Łódź2"));
	assert(!NetText::MatchesName(key.c_str(), key.size(), u8"Łó"));
	assert(!NetText::MatchesName(key.c_str(), key.size(), u8"łódź"));
	std::puts("UTF-8 packet text passed");
}
