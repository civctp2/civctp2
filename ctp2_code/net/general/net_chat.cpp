//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : net_chat allow MP players to chat whith each other
// Id           : $Id$
//
//----------------------------------------------------------------------------
//
// Disclaimer
//
// THIS FILE IS NOT GENERATED OR SUPPORTED BY ACTIVISION.
//
// This material has been developed at apolyton.net by the Apolyton CtP2
// Source Code Project. Contact the authors at ctp2source@apolyton.net.
//
//----------------------------------------------------------------------------
//
// Compiler flags
//
// - None
//
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - None
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "net_chat.h"
#include "net_util.h"
#include "network.h"
#include "player.h"

extern Player **g_player;

NetChat::NetChat(uint32 destmask, MBCHAR const * str, size_t len)
{
	m_destmask = destmask;
	m_str = new MBCHAR[len+1];
	memcpy(m_str, str, len * sizeof(MBCHAR));
	m_str[len] = 0;
	m_len = static_cast<sint16>(len);
	m_from = (uint8)g_network.GetPlayerIndex();
}

NetChat::~NetChat()
{
	delete [] m_str;
}

void
NetChat::Packetize(uint8 *buf, uint16 &size)
{
	buf[0] = k_PACKET_CHAT_ID >> 8;
	buf[1] = k_PACKET_CHAT_ID & 0xff;

	size = 2;
	PUSHLONG(m_destmask);
	PUSHSHORT(m_len);
	PUSHBYTE(m_from);
	memcpy(&buf[size], m_str, m_len * sizeof(MBCHAR));
	size += m_len * sizeof(MBCHAR);
}

void
NetChat::Unpacketize(uint16 id, uint8 *buf, uint16 size)
{
	if (size < 9) return;
	Assert(MAKE_CIV3_ID(buf[0], buf[1]) == k_PACKET_CHAT_ID);

	sint32 pos = 2;
	PULLLONG(m_destmask);
	PULLSHORT(m_len);
	PULLBYTE(m_from);
	// ctp2-redux: the text length and the sender come from the packet
	NET_CHECK(m_len >= 0 && m_len <= k_MAX_CHAT_LEN);
	net_Need(pos, m_len * sizeof(MBCHAR), size);
	NET_CHECK(pos + static_cast<sint32>(m_len * sizeof(MBCHAR)) == size);
	net_PlayerIndex(m_from);
	if(g_network.IsHost()) {
		sint32 sender = g_network.IdToIndex(id);
		if (sender < 0 || sender >= k_MAX_PLAYERS) return;
		Assert(m_from == sender);
		m_from = (uint8)sender;
	}
	if(m_str)
		delete [] m_str;

	m_str = new MBCHAR[m_len + 1];
	memcpy(m_str, &buf[pos], m_len);
	m_str[m_len] = 0;
	pos += m_len * sizeof(MBCHAR);
	// ctp2-redux: no longer than the chat input allows (also when passed on)
	if(m_len > k_MAX_CHAT_LEN) {
		m_len = k_MAX_CHAT_LEN;
		m_str[m_len] = 0;
	}

	if(g_network.IsHost()) {
		for(sint32 p = 0; p < k_MAX_PLAYERS; p++) {
			if(!g_player[p]) continue;

			if(m_destmask & (1 << p) && p != g_network.GetPlayerIndex() &&
			   p != g_network.IdToIndex(id) &&
			   g_player[p]->IsNetwork()) {
				g_network.QueuePacket(g_network.IndexToId(p), this);
			}
		}
	}
	if(m_destmask & ((uint32)1 << (uint32)g_network.GetPlayerIndex())) {
		if(m_destmask == ((uint32)1 << (uint32)g_network.GetPlayerIndex())) {
			g_network.AddChatText(m_str, m_from, TRUE);
		} else {
			g_network.AddChatText(m_str, m_from, FALSE);
		}
	}
}
