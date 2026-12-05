//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Multiplayer feat packet handler.
// Id           : $Id net_feat.cpp 442 2005-08-28 18:05:04Z Martin Gühmann $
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
// This file is not part of the original Activision code release.
// The tracker bitmaps and active records follow the recovered 1.11 layout.
//
//----------------------------------------------------------------------------

#include "c3.h"             // general settings
#include "net_feat.h"       // own declarations: consistency check

#include "BuildingRecord.h"
#include "FeatRecord.h"
#include "FeatTracker.h"    // g_featTracker
#include "net_packet.h"     // k_PACKET_FEAT_TRACKER_ID
#include "net_util.h"       // PULL..., PUSH...

//----------------------------------------------------------------------------
//
// Name       : NetFeatTracker::NetFeatTracker
//
// Description: Constructor
//
// Parameters : -
//
// Globals    : -
//
// Returns    : -
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
NetFeatTracker::NetFeatTracker()
:	Packetizer()
{
}

//----------------------------------------------------------------------------
//
// Name       : NetFeatTracker::~NetFeatTracker
//
// Description: Destructor
//
// Parameters : -
//
// Globals    : -
//
// Returns    : -
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
NetFeatTracker::~NetFeatTracker()
{
}

//----------------------------------------------------------------------------
//
// Name       : NetFeatTracker::Packetize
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
void NetFeatTracker::Packetize(uint8 * buf, uint16 & size)
{
	size = 0;
	PUSHID(k_PACKET_FEAT_TRACKER_ID);

	const bool *flags[] = {g_featTracker->m_achieved, g_featTracker->m_buildingFeat};
	const sint32 counts[] = {g_theFeatDB->NumRecords(), g_theBuildingDB->NumRecords()};
	for (sint32 group = 0; group < 2; ++group)
	{
		uint8 bits = 0;
		for (sint32 i = 0; i < counts[group]; ++i)
		{
			bits |= static_cast<uint8>(flags[group][i]) << (i % 8);
			if (i % 8 == 7 || i == counts[group] - 1)
			{
				PUSHBYTE(bits);
				bits = 0;
			}
		}
	}

	PUSHLONG(g_featTracker->m_activeList->GetCount());
	PointerList<Feat>::Walker walk(g_featTracker->m_activeList);
	while (walk.IsValid())
	{
		Feat *feat = walk.GetObj();
		PUSHLONG(feat->GetType());
		PUSHLONG(feat->GetPlayer());
		PUSHLONG(feat->GetRound());
		walk.Next();
	}
}
//----------------------------------------------------------------------------
//
// Name       : NetFeatTracker::Unpacketize
//
// Description: Retrieve the data from a received application data packet.
//
// Parameters : id          : TODO (sender identification?)
//              buf         : buffer with received message
//              size        : length of received message (in bytes)
//
// Globals    : -
//
// Returns    : -
//
// Remark(s)  : Bitmaps precede the active (type, player, round) records.
//
//----------------------------------------------------------------------------
void NetFeatTracker::Unpacketize(uint16 id, uint8 * buf, uint16 size)
{
	const sint32 counts[] = {g_theFeatDB->NumRecords(), g_theBuildingDB->NumRecords()};
	const sint32 bitmapBytes[] = {(counts[0] + 7) / 8, (counts[1] + 7) / 8};
	const sint32 records = 2 + bitmapBytes[0] + bitmapBytes[1];
	if (size < records + sizeof(uint32) ||
	    MAKE_CIV3_ID(buf[0], buf[1]) != k_PACKET_FEAT_TRACKER_ID)
	{
		return;
	}

	const uint32 activeCount = getlong(&buf[records]);
	const sint32 recordSize = 3 * sizeof(sint32);
	if (activeCount > static_cast<uint32>((size - records - sizeof(uint32)) / recordSize))
	{
		return;
	}
	for (uint32 i = 0; i < activeCount; ++i)
	{
		const sint32 type = getlong(&buf[records + sizeof(uint32) + i * recordSize]);
		if (type < 0 || type >= counts[0])
		{
			return;
		}
	}

	// Validate the complete active list before replacing any tracker state.
	bool *flags[] = {g_featTracker->m_achieved, g_featTracker->m_buildingFeat};
	sint32 pos = 2;
	for (sint32 group = 0; group < 2; ++group)
	{
		for (sint32 i = 0; i < counts[group]; ++i)
		{
			flags[group][i] = (buf[pos + i / 8] & (1 << (i % 8))) != 0;
		}
		pos += bitmapBytes[group];
	}
	pos += sizeof(uint32);

	for (sint32 effect = FEAT_EFFECT_NONE + 1; effect < FEAT_EFFECT_MAX; ++effect)
	{
		delete g_featTracker->m_effectList[effect];
		g_featTracker->m_effectList[effect] = NULL;
	}
	g_featTracker->m_activeList->DeleteAll();
	for (uint32 i = 0; i < activeCount; ++i)
	{
		sint32 type, player, round;
		PULLLONG(type);
		PULLLONG(player);
		PULLLONG(round);
		Feat *feat = new Feat(type, player, round);
		g_featTracker->m_activeList->AddTail(feat);
		g_featTracker->AddFeatToEffectLists(feat);
	}
}
