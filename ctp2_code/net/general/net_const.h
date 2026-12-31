#ifdef HAVE_PRAGMA_ONCE
#pragma once
#endif
#ifndef __NET_CONST_H__
#define __NET_CONST_H__

// Maximum message payload in the game's text encoding, excluding the terminator.
#define k_DEFAULT_CHAT_LEN 1024
// Safety ceiling, below the 8192-byte packet buffer; independent of peer preferences.
#define k_MAX_CHAT_LEN 4096

enum RESYNC_REASON {
	RESYNC_INVALID_UNIT,
	RESYNC_INVALID_POP,
	RESYNC_INVALID_INSTALLATION,
	RESYNC_INVALID_ARMY_ORDER,
	RESYNC_INVALID_ARMY_OTHER,
	RESYNC_CITY_STATS,
	RESYNC_ARMY_POS,
	RESYNC_BAD_BUILD_NODE,
	RESYNC_BAD_PLAYER,
	RESYNC_BAD_TRADE_ROUTE,
	RESYNC_PROBABLE_CHEATER,
};

#endif
