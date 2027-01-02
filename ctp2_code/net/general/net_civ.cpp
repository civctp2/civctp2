//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Multiplayer civ packet handling.
// Id           : $Id net_civ.cpp 442 2005-08-28 18:05:04Z Martin GÃ¼hmann $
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
// - Replaced old civilisation database by new one. (Aug 20th 2005 Martin Gühmann)
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "ctpai.h"
#include "net_civ.h"
#include "NetText.h"
#include "network.h"
#include "net_util.h"

#include "CivilisationPool.h"
#include "CivilisationRecord.h"

#include "player.h"

#include "c3_utilitydialogbox.h"

extern Player **g_player;
extern c3_UtilityPlayerListPopup *g_networkPlayersScreen;

NetCivilization::NetCivilization(CivilisationData *data)
{
	m_data = data;
}

void NetCivilization::Packetize(uint8 *buf, uint16 &size)
{
	size = 0;
	PUSHID(k_PACKET_CIVILIZATION_ID);

	PUSHLONG(m_data->m_id);
	PUSHBYTE((uint8)m_data->m_owner);
	PUSHBYTE((uint8)m_data->m_gender);
	PUSHSHORT((uint16)m_data->m_civ);
	PUSHSTRING(m_data->m_leader_name);
	uint16 numCityNames = (uint16)g_theCivilisationDB->Get(m_data->m_civ)->GetNumCityName();
	PUSHSHORT(numCityNames);
	sint32 i;
	for(i = 0; i < numCityNames; i++) {
		PUSHBYTE(m_data->m_cityname_count[i]);
	}
}

void NetCivilization::Unpacketize(uint16 id, uint8 *buf, uint16 size)
{
	// Instance ID, owner, gender, record, optional player name and city counters.
	if (size < 14 || !g_player || !g_theCivilisationDB || !g_theCivilisationPool) return;
	uint16 pos = 0;
	uint16 packid;
	PULLID(packid);
	if (packid != k_PACKET_CIVILIZATION_ID) return;
	Civilisation cid;
	PULLLONGTYPE(cid, Civilisation);
	uint8 owner, gender;
	PULLBYTE(owner);
	PULLBYTE(gender);
	uint16 civ;
	PULLSHORT(civ);
	std::string leader;
	if (owner >= k_MAX_PLAYERS || !g_player[owner] || civ >= g_theCivilisationDB->NumRecords() ||
	    !NetText::Read(buf, size, pos, k_MAX_NAME_LEN, leader) || size - pos < 2) return;
	uint16 count;
	PULLSHORT(count);
	if (count > k_MAX_CityName || count != size - pos ||
	    count != g_theCivilisationDB->Get(civ)->GetNumCityName()) return;

	g_network.CheckReceivedObject((uint32)cid);
	m_data = g_theCivilisationPool->IsValid(cid)
	         ? g_theCivilisationPool->AccessData(cid) : new CivilisationData(cid);
	m_data->m_id = (uint32)cid;
	m_data->m_owner = owner;
	m_data->m_gender = static_cast<GENDER>(gender);
	m_data->m_civ = civ;
	m_data->SetLeaderName(leader.c_str());
	memcpy(m_data->m_cityname_count, buf + pos, count);

	Player *player = g_player[NET_PLAYER(m_data->m_owner)];
	const bool needsCivilisation = !g_theCivilisationPool->IsValid(*player->m_civilisation);
	if(!g_theCivilisationPool->IsValid(cid)) {
		g_theCivilisationPool->HackSetKey(((uint32)cid + k_ID_KEY_MASK) + 1);
		g_theCivilisationPool->Insert(m_data);
		*player->m_civilisation = cid;
	}
	else if (needsCivilisation)
	{
		*player->m_civilisation = cid;
	}

	// A new runtime player also needs diplomat, governor and map-analysis slots.
	// Initial loading/resync rebuilds these separately; do not reset live negotiations there.
	if (needsCivilisation && g_network.ReadyToStart())
		CtpAi::AddPlayer(m_data->m_owner);
}

void NetSetLeaderName::Packetize(uint8 *buf, uint16 &size)
{
	size = 0;
	PUSHID(k_PACKET_SET_LEADER_NAME_ID);

	PUSHBYTE(m_player);
	PUSHSTRING(g_player[m_player]->m_civilisation->GetData()->LeaderOverride());
}

void NetSetLeaderName::Unpacketize(uint16 id, uint8 *buf, uint16 size)
{
	if (size < 5) return;
	sint32 pos = 0;
	uint16 packid;
	PULLID(packid);
	if (packid != k_PACKET_SET_LEADER_NAME_ID) return;

	PULLBYTE(m_player);
	uint16 length;
	PULLSHORT(length);
	if (m_player >= k_MAX_PLAYERS || !NetText::ValidTail(buf, size, pos, length, k_MAX_NAME_LEN)) return;
	const std::string name(reinterpret_cast<const char *>(buf + pos), length);
	if(g_player[m_player]) {
		g_player[m_player]->m_civilisation->AccessData()->SetLeaderName(name.c_str());

		if(g_networkPlayersScreen) {
			g_networkPlayersScreen->UpdateData();
		}
	}
}
