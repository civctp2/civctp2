#ifndef CTP2_LOBBY_TEXT_H
#define CTP2_LOBBY_TEXT_H

#include "../../gs/fileio/Graphemes.h"
#include <string>

namespace LobbyText
{
	// An automatic title is a label, separate from the player's name.
	// Keep the translation around %s and leave room for a duplicate number.
	inline std::string Room(const std::string &format, const char *player,
	                        size_t bytes, unsigned number = 1)
	{
		std::string suffix;
		if (number > 1) suffix = " " + std::to_string(number);
		if (suffix.size() > bytes) return std::string();
		bytes -= suffix.size();

		const size_t pos = format.find("%s");
		const std::string name(player);
		if (pos == std::string::npos || format.size() - 2 > bytes)
			return name.substr(0, Utf8::Graphemes(player).Floor(bytes)) + suffix;

		size_t cut = Utf8::Graphemes(player).Floor(bytes - (format.size() - 2));
		if (cut < name.size())
			while (cut && name[cut - 1] == ' ') --cut;
		return format.substr(0, pos) + name.substr(0, cut) + format.substr(pos + 2) + suffix;
	}

	inline std::string Line(const char *sender, const char *channel, const char *message)
	{
		return std::string("<") + sender + channel + ":> " + message + "\n";
	}
}

#endif
