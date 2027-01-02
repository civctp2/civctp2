#ifndef CTP2_ROOM_PROTOCOL_H
#define CTP2_ROOM_PROTOCOL_H

#include <cstddef>
#include <cstdint>
#include <cstring>

// Same three-byte handshake as #541. Only incompatible changes to packets or
// simulation require a new version. Language, platform and build date do not.
namespace RoomProtocol
{
	// Version 4 carries UTF-8 names and translation keys.
	constexpr std::uint8_t Version = 4;
	constexpr std::uint8_t Tag[] = { 'A', 'E', Version };
	constexpr std::size_t PlayerFields = 3 * sizeof(std::int32_t); // Tribe, civ points, public works.

	enum class Match { Unknown, Different, Compatible };

	inline Match Check(const void *field)
	{
		if (std::memcmp(field, Tag, 2) != 0) return Match::Unknown;
		return std::memcmp(field, Tag, sizeof(Tag)) == 0 ? Match::Compatible : Match::Different;
	}

	template<std::size_t N>
	inline void AdvertiseRoom(char (&field)[N])
	{
		// Bytes 4..7 carry the saved game ID. Leave all other fields alone.
		static_assert(sizeof(Tag) <= 4 && N >= 8, "Unexpected Anet room layout");
		std::memcpy(field, Tag, sizeof(Tag));
	}

	template<std::size_t N>
	inline void AdvertisePlayer(std::uint8_t (&blob)[N], std::uint8_t &length)
	{
		// Byte zero holds the Anet group/ready flags. Append to the outgoing copy.
		constexpr std::size_t offset = 1 + PlayerFields;
		static_assert(offset + sizeof(Tag) <= N, "Protocol tag exceeds the Anet player blob");
		if (length < offset) return;
		std::memcpy(blob + offset, Tag, sizeof(Tag));
		length = static_cast<std::uint8_t>(offset + sizeof(Tag));
	}

	// Player::GetBlob skips the flags byte.
	inline bool CompatiblePlayer(const std::uint8_t *fields, std::size_t length)
	{
		return length >= PlayerFields + sizeof(Tag)
			&& Check(fields + PlayerFields) == Match::Compatible;
	}
}

#endif
