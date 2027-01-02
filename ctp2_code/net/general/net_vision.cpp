//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Multiplayer vision packet handling.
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
// BATTLE_FLAGS
//
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - Initialized local variables. (Sep 9th 2005 Martin Gühmann)
// - Made government modified for units work here. (July 29th 2006 Martin Gühmann)
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "net_vision.h"
#include "network.h"
#include "World.h"

#include "gstypes.h"        // TERRAIN_TYPES
#include "net_util.h"
#include "NetText.h"
#include "Vision.h"
#include "player.h"         // g_player
#include "tiledmap.h"       // g_tiledMap
#include "radarmap.h"       // g_radarMap
#include "UnseenCell.h"
#include "TileInfo.h"
#include "Vision.h"
#include "TerrImprove.h"
#include "pointerlist.h"
#include "UnitActor.h"
#include "SpriteState.h"
#include "UnitRecord.h"
#include "ResourceRecord.h"
#include "TerrainRecord.h"          // g_theTerrainDB
#include "TerrainImprovementRecord.h"   // g_theTerrainImprovementDB

//----------------------------------------------------------------------------
//
// Name       : NetVision::NetVision
//
// Description: Constructor
//
// Parameters : sint32 owner:  First database to check
//              uint16 row:
//              uint8 numRows:
//
// Globals    : -
//
// Returns    : -
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
NetVision::NetVision(sint32 owner, uint16 row, uint8 numRows)
:
    m_owner     (static_cast<uint8>(owner)),
    m_row       (row),
    m_numRows   (numRows)
{ ; }

//----------------------------------------------------------------------------
//
// Name       : NetVision::Packetize
//
// Description: Generate an application data packet to transmit.
//
// Parameters : buf         : buffer to store the message
//
// Globals    : -
//
// Returns    : size        : number of bytes stored in buf
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
void NetVision::Packetize(uint8 *buf, uint16 &size)
{
	size = 0;
	PUSHID(k_PACKET_VISION_ID);
	PUSHBYTE(m_owner);
	PUSHSHORT(m_row);
	PUSHBYTE(m_numRows);

	uint8 *ptr = &buf[size];
	uint8 bitPos = 0;
	// Plane 0 only: network games have one plane (ADR-004, DM-ENG-REQ-018).
	Vision *vision = g_player[m_owner]->m_vision;
	sint32 w = vision->m_width;
	sint32 bottom = m_row + m_numRows;
	if(bottom > vision->m_height)
		bottom = vision->m_height;

	for (sint32 y = m_row; y < bottom; ++y)
	{
		bitPos = 0;
		ptr = &buf[size] + ((y - m_row) * ((w+7) / 8));
		*ptr = 0;
		for (sint32 x = 0; x < vision->m_width; ++x)
		{
			uint16 vis = vision->Grid(0)[x][y];
			if(vis & 0x8000) {
				*ptr |= 1 << bitPos;
			}
			bitPos++;
			if(bitPos >= 8) {
				bitPos = 0;
				ptr++;
				*ptr = 0;
			}
		}
	}
	if(bitPos != 0) {

		ptr++;
	}
	*ptr = 0;
	size = static_cast<uint16>(ptr - buf + 1);
}

//----------------------------------------------------------------------------
//
// Name       : NetVision::Unpacketize
//
// Description: Retrieve the data from a received application data packet.
//
// Parameters : id          : Sender identification?
//              buf         : Buffer with received message
//              size        : Length of received message (in bytes)
//
// Globals    : -
//
// Returns    : -
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
void NetVision::Unpacketize(uint16 id, uint8 *buf, uint16 size)
{
	sint32 pos = 0;
	uint16 packid;
	PULLID(packid);
	Assert(packid == k_PACKET_VISION_ID);

	PULLBYTE(m_owner);
	PULLSHORT(m_row);
	PULLBYTE(m_numRows);

	uint8 *         ptr     = &buf[pos];
	uint8           bitPos  = 0;
	// Plane 0 only: network games have one plane (ADR-004, DM-ENG-REQ-018).
	Vision *        vision  = g_player[NET_PLAYER(m_owner)]->m_vision;
	sint32          w       = vision->m_width;
	sint32 const    bottom  =
	    std::min<sint32>(m_row + m_numRows, vision->m_height);
	// ctp2-redux: the rows come from the packet and are read directly
	NET_CHECK(m_row >= 0);
	net_Need(pos, std::max<sint32>(0, bottom - m_row) * ((w + 7) / 8), size);

	for (sint32 y = m_row; y < bottom; ++y)
	{
		bitPos = 0;
		ptr = &buf[pos] + ((y - m_row) * ((w+7) / 8));
		for (sint32 x = 0; x < vision->m_width; ++x)
		{
			if(*ptr & (1 << bitPos)) {
				vision->Grid(0)[x][y] |= 0x8000;
			} else {
				vision->Grid(0)[x][y] &= 0x7fff;
			}
			bitPos++;
			if(bitPos >= 8) {
				bitPos = 0;
				ptr++;
			}
		}
	}
	if(bitPos != 0) {

		ptr++;
	}
	Assert(size == ptr - buf + 1);

}

//----------------------------------------------------------------------------
//
// Name       : NetUnseenCell::NetUnseenCell
//
// Description: Constructor
//
// Parameters : UnseenCell *ucell: The unseen cell from/to the network
//              uint8 owner:
//
// Globals    : -
//
// Returns    : -
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
NetUnseenCell::NetUnseenCell(UnseenCell *ucell, uint8 owner, bool refresh)
:
    m_ucell (ucell),
    m_owner (owner),
    m_refresh (refresh)
{ ; }

#define k_BIO 1
#define k_NANO 2
#define k_CONVERTED 4
#define k_FRANCHISED 8
#define k_INJOINED 0x10
#define k_HAPPINESS 0x20
#define k_HUT 0x40

//----------------------------------------------------------------------------
//
// Name       : NetUnseenCell::Packetize
//
// Description: Generate an application data packet to transmit.
//
// Parameters : buf         : buffer to store the message
//
// Globals    : -
//
// Returns    : size        : number of bytes stored in buf
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
void NetUnseenCell::Packetize(uint8 *buf, uint16 &size)
{
	PUSHID(m_refresh ? k_PACKET_UPDATE_UNSEEN_ID : k_PACKET_UNSEEN_CELL_ID);
	PUSHBYTE(m_owner);

	PUSHLONG(m_ucell->m_env);
	PUSHBYTE(uint8(m_ucell->m_terrain_type));

	PUSHSHORT((uint16)m_ucell->m_point.x);
	PUSHSHORT((uint16)m_ucell->m_point.y);
	PUSHSHORT(m_ucell->m_move_cost);


	PUSHSHORT((uint16)m_ucell->m_flags);













	uint8 const citySize = (m_ucell->m_actor || (m_refresh && m_ucell->m_cityName))
                           ? static_cast<uint8>(m_ucell->m_citySize)
                           : 0;
	PUSHBYTE(citySize);

	if(citySize > 0) {
		PUSHBYTE(m_ucell->m_bioInfectedOwner);
		PUSHBYTE(m_ucell->m_nanoInfectedOwner);
		PUSHBYTE(m_ucell->m_convertedOwner);
		PUSHBYTE(m_ucell->m_franchiseOwner);
		PUSHBYTE(m_ucell->m_injoinedOwner);
		PUSHBYTE(m_ucell->m_happinessAttackOwner);










		PUSHSHORT((uint16)m_ucell->m_cityOwner);
		PUSHSHORT((uint16)m_ucell->m_citySpriteIndex);

		PUSHSTRING(m_ucell->m_cityName);


		PUSHSHORT(m_ucell->m_actor ? static_cast<uint16>(m_ucell->m_actor->GetUnitDBIndex()) : 0xffff);
	}

#ifdef BATTLE_FLAGS
	PUSHSHORT(m_ucell->m_battleFlags);
#endif
	uint8 c = (uint8)m_ucell->m_improvements->GetCount();
	PUSHBYTE(c);
	PointerList<UnseenImprovementInfo>::Walker impWalk(m_ucell->m_improvements);
	for(; impWalk.IsValid(); impWalk.Next()) {
		PUSHBYTE((uint8)impWalk.GetObj()->m_type);
		PUSHBYTE((uint8)impWalk.GetObj()->m_percentComplete);
	}

	c = (uint8)m_ucell->m_installations->GetCount();
	PUSHBYTE(c);
	PointerList<UnseenInstallationInfo>::Walker instWalk(m_ucell->m_installations);
	for(; instWalk.IsValid(); instWalk.Next()) {
		PUSHBYTE((uint8)instWalk.GetObj()->m_type);
		PUSHLONG(instWalk.GetObj()->m_visibility);
	}

	PUSHBYTE(m_ucell->m_tileInfo->m_riverPiece);
	PUSHBYTE(m_ucell->m_tileInfo->m_megaInfo);
	PUSHSHORT(m_ucell->m_tileInfo->m_terrainType);
	PUSHSHORT(m_ucell->m_tileInfo->m_tileNum);
	for(c = 0; c < k_NUM_TRANSITIONS; c++) {
		PUSHBYTE(m_ucell->m_tileInfo->m_transitions[c]);
	}
	// Old resync readers stop after the transitions.
	PUSHBYTE(m_ucell->m_cell_owner);
	PUSHLONG(m_ucell->m_visibleCityOwner);
	PUSHLONG(m_ucell->m_slaveBits);
	PUSHSHORT(m_ucell->m_citySize);
}

//----------------------------------------------------------------------------
//
// Name       : NetUnseenCell::Unpacketize
//
// Description: Retrieve the data from a received application data packet.
//
// Parameters : id          : Sender identification?
//              buf         : Buffer with received message
//              size        : Length of received message (in bytes)
//
// Globals    : -
//
// Returns    : -
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
void NetUnseenCell::Unpacketize(uint16 id, uint8 *buf, uint16 size)
{
	uint16 pos = 0;
	uint16 packid;
	PULLID(packid);
	m_refresh = packid == k_PACKET_UPDATE_UNSEEN_ID;
	Assert(m_refresh || packid == k_PACKET_UNSEEN_CELL_ID);
	PULLBYTE(m_owner);
	if (!g_network.IsClient() || m_owner >= k_MAX_PLAYERS || !g_player[m_owner] || !g_player[m_owner]->m_vision)
		return;

	m_ucell = new UnseenCell;
	// ctp2-redux: the numbers in the cell are checked; a broken cell is
	// deleted before the packet is thrown away
	try {

	PULLLONG(m_ucell->m_env);
	PULLBYTETYPE(m_ucell->m_terrain_type, TERRAIN_TYPES);
	NET_INDEX(m_ucell->m_terrain_type, g_theTerrainDB->NumRecords());

	PULLSHORT(m_ucell->m_point.x);
	PULLSHORT(m_ucell->m_point.y);
	NET_POS(m_ucell->m_point);
	PULLSHORT(m_ucell->m_move_cost);




	PULLSHORT(m_ucell->m_flags);













	uint8 citySize;
	PULLBYTE(citySize);

	if(citySize > 0) {
		PULLBYTE(m_ucell->m_bioInfectedOwner);
		PULLBYTE(m_ucell->m_nanoInfectedOwner);
		PULLBYTE(m_ucell->m_convertedOwner);
		PULLBYTE(m_ucell->m_franchiseOwner);
		PULLBYTE(m_ucell->m_injoinedOwner);
		PULLBYTE(m_ucell->m_happinessAttackOwner);









		PULLSHORT(m_ucell->m_cityOwner);
		NET_PLAYER(m_ucell->m_cityOwner);
		PULLSHORT(m_ucell->m_citySpriteIndex);

		std::string name;
		if (!NetText::Read(buf, size, pos, k_MAX_NAME_LEN, name) || size - pos < 2)
		{
			delete m_ucell;
			return;
		}
		if (!name.empty())
		{
			m_ucell->m_cityName = new MBCHAR[name.size() + 1];
			memcpy(m_ucell->m_cityName, name.c_str(), name.size() + 1);
		}

		uint16 dbIndex;
		PULLSHORT(dbIndex);
		NET_INDEX(dbIndex, g_theUnitDB->NumRecords());

		SpriteState *ss = new SpriteState(0);
		Unit unitID;
		double visionRange = g_theUnitDB->Get(dbIndex, g_player[NET_PLAYER(m_owner)]->GetGovernmentType())->GetVisionRange();
		m_ucell->m_actor = new UnitActor(ss, unitID, dbIndex, m_ucell->m_point,
		                                m_ucell->m_cityOwner, visionRange, m_ucell->m_citySpriteIndex, citySize);
		m_ucell->m_actor->SetUnitVisibility(1u << m_owner);
		m_ucell->m_actor->ChangeImage(ss, dbIndex, unitID);
	}
	m_ucell->m_citySize = citySize;

#ifdef BATTLE_FLAGS
	PULLSHORT(m_ucell->m_battleFlags);
#endif
	uint8 c, i;
	PULLBYTE(c);
	for(i = 0; i < c; i++) {
		uint8 type;
		uint8 percent;
		PULLBYTE(type);
		PULLBYTE(percent);
		NET_INDEX(type, g_theTerrainImprovementDB->NumRecords());
		m_ucell->m_improvements->AddTail(
			new UnseenImprovementInfo((TERRAIN_IMPROVEMENT)type,
									  (sint32)percent));
	}

	PULLBYTE(c);
	for(i = 0; i < c; i++) {
		uint8 type;
		uint32 vis;
		PULLBYTE(type);
		PULLLONG(vis);
		NET_INDEX(type, g_theTerrainImprovementDB->NumRecords());
		m_ucell->m_installations->AddTail(new UnseenInstallationInfo((sint32)type, vis));
	}

	m_ucell->m_tileInfo = new TileInfo;

	PULLBYTE(m_ucell->m_tileInfo->m_riverPiece);
	PULLBYTE(m_ucell->m_tileInfo->m_megaInfo);
	uint16 terrain;
	PULLSHORT(terrain);
	m_ucell->m_tileInfo->m_terrainType = static_cast<uint8>(terrain);
	PULLSHORT(m_ucell->m_tileInfo->m_tileNum);
	for(c = 0; c < k_NUM_TRANSITIONS; c++) {
		PULLBYTE(m_ucell->m_tileInfo->m_transitions[c]);
	}
	} catch(NetPacketError const &) {
		delete m_ucell;
		m_ucell = NULL;
		throw;
	}

	if (size - pos == 11)
	{
		PULLBYTE(m_ucell->m_cell_owner);
		PULLLONG(m_ucell->m_visibleCityOwner);
		PULLLONG(m_ucell->m_slaveBits);
		PULLSHORT(m_ucell->m_citySize);
	}
	else if (m_refresh || pos != size)
	{
		delete m_ucell;
		return;
	}

	// Restore the actor from remembered knowledge, not the hidden world cell.
	sint32 good;
	if (m_ucell->GetGood(good))
		m_ucell->m_tileInfo->SetGoodActor(g_theResourceDB->Get(good)->GetSpriteID(), m_ucell->m_point);

	if (m_refresh)
		g_player[NET_PLAYER(m_owner)]->m_vision->UpdateUnseen(m_ucell->m_point, m_ucell);
	else
		g_player[NET_PLAYER(m_owner)]->m_vision->AddUnseen(m_ucell);
}
