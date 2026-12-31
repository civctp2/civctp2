// Cached gameplay fingerprints used only by the multiplayer setup screen.
#ifndef CTP2_LOBBY_DATA_H
#define CTP2_LOBBY_DATA_H

#include <vector>
#include <string>

namespace LobbyData
{
	struct Snapshot
	{
		std::vector<std::string> files;
		std::vector<uint8> checksums;
		uint32 summary;
	};

	// No file access while the active rules and scenario are unchanged.
	const Snapshot & Current();
}

#endif
