//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Multiplayer city packet handling.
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
// CTP1_TRADE
// - Creates an executable with trade like in CTP1. Currently broken.
//
// _DEBUG
// - Generate debug version when set.
//
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - Activision patch reimplementation: propagate the defensive bonus.
// - Replaced some member names to match the new one in CityData.
//   - Aug 6th 2005 Martin Gühmann
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "NetText.h"
#include "StrDB.h"
#include "net_crc.h"

#include "network.h"
#include "net_city.h"
#include "net_unit.h"

#include "net_util.h"

#include "UnitData.h"
#include "citydata.h"

#include "UnitPool.h"
#include "player.h"
#include "AICause.h"
#include "Unit.h"
#include "BldQue.h"

#include "ResourceRecord.h"
#include "Resources.h"

#include "pointerlist.h"

#include "MainControlPanel.h"
#include "SelItem.h"

NetCity::NetCity(UnitData* unit, BOOL isInitial) :
	m_unitData(unit)
{
	m_unitId = unit->m_id;
	m_isInitialPacket = static_cast<uint8>(isInitial);
}

void NetCity::Packetize(uint8* buf, uint16& size)
{
	buf[0] = 'C';
	buf[1] = 'D';
	uint16 unitSize;

	putlong(&buf[2], m_unitData->m_id);
	NetUnit::PacketizeUnit(&buf[6], unitSize, m_unitData);

	size = 6 + unitSize;
	CityData* cityData = m_unitData->m_city_data;

	PUSHBYTE(m_isInitialPacket);

	PUSHLONG(cityData->GetSlaveBits());
	PUSHLONG(cityData->m_shieldstore);
	PUSHLONG(cityData->m_shieldstore_at_begin_turn);
	PUSHLONG(cityData->m_net_gold);
	PUSHLONG(cityData->m_science);
	PUSHLONG(cityData->m_luxury);
	PUSHLONG(cityData->m_city_attitude);
	PUSHLONG64((uint64)cityData->m_built_improvements);




#ifdef CTP1_TRADE
	uint8 numNonZeroResources = 0;

	sint32 resourceCountPosition = size++;

	sint32 i;

	for(i = 0; i < g_theResourceDB->NumRecords(); i++) {
		if(cityData->m_resources.GetResourceCount(i) > 0) {
			numNonZeroResources++;
			PUSHBYTE((uint8)i);
			PUSHSHORT((uint16)cityData->m_resources.GetResourceCount(i));
		}
	}
	buf[resourceCountPosition] = numNonZeroResources;
#endif

	sint32 i;
	PUSHLONG(cityData->m_population);
	for(i = 0; i < (sint32)POP_MAX; i++) {
		PUSHSHORT(cityData->m_numSpecialists[i]);
	}
	PUSHLONG(cityData->m_partialPopulation);
	PUSHLONG(cityData->m_sizeIndex);
	PUSHLONG(cityData->m_workerFullUtilizationIndex);
	PUSHLONG(cityData->m_workerPartialUtilizationIndex);

	PUSHDOUBLE(cityData->m_defensiveBonus);
	PUSHBYTE((uint8)cityData->m_founder);

	PacketizeResources(cityData->m_collectingResources, buf, size);
	PacketizeResources(cityData->m_sellingResources, buf, size);
	PacketizeResources(cityData->m_buyingResources, buf, size);

	sint32 r;
	for(r = 0; r < g_theResourceDB->NumRecords(); r++) {
		PUSHLONG(cityData->m_distanceToGood[r]);
	}

	// Optional tail, one count per set bit in player order.
	if (cityData->NeedsSlaveOrigins())
		for (uint16 count : cityData->GetSlaveOrigins())
			if (count)
				PUSHSHORT(count);
}

void NetCity::PacketizeResources(const Resources &resources, uint8 *buf, uint16 &size)
{
	sint32 resourceCount;
	resourceCount = resources.m_numGoods;
	sint32 r;
	PUSHLONG(resourceCount);
	for(r = 0; r < resourceCount; r++) {
		PUSHLONG(resources.m_supply[r]);
	}
	PUSHLONG(resources.m_totalResources);
}

void NetCity::UnpacketizeResources(Resources &resources, uint8 *buf, sint32 &pos, sint32 size)
{
	sint32 resourceCount;
	PULLLONG(resourceCount);
	// ctp2-redux: the count comes from the packet and sizes an allocation
	NET_CHECK(resourceCount >= 0 && resourceCount <= g_theResourceDB->NumRecords());

	Assert(resourceCount == resources.m_numGoods);
	if(resourceCount != resources.m_numGoods) {
		resources.m_numGoods = resourceCount;
		delete [] resources.m_supply;
		resources.m_supply = new sint32[resourceCount];
	}

	sint32 r;
	for(r = 0; r < resourceCount; r++) {
		PULLLONG(resources.m_supply[r]);
	}
	PULLLONG(resources.m_totalResources);
}

void NetCity::Unpacketize(uint16 id, uint8* buf, uint16 size)
{
	Assert(buf[0] == 'C' && buf[1] == 'D');
	net_Need(0, 6, size);   // ctp2-redux: read directly
	Unit uid(getlong(&buf[2]));
	sint32 pos;

	if(g_theUnitPool->IsValid(uid)) {
		DPRINTF(k_DBG_NET, ("Net: received city %lx\n", (uint32)uid));
		UnitData* unitData = g_theUnitPool->AccessUnit(uid);
		uint16 unitSize;
		PLAYER_INDEX oldOwner = unitData->m_owner;

		Assert(unitData->m_city_data != NULL);
		if(unitData->m_city_data == NULL) {
			g_network.RequestResync(RESYNC_INVALID_UNIT, "city.missing-data city=%08x", uid.m_id);
			return;
		}

		// The base packet cannot change the host's city owner.
		if (g_network.IsHost() &&
		    (size < 8 || oldOwner != static_cast<PLAYER_INDEX>(getshort(&buf[6]))))
		{
			const sint32 sender = g_network.IdToIndex(id);
			if (sender >= 0)
			{
				if (size < 8)
					g_network.Resync(sender, "city.short-header city=%08x bytes=%d need=8", uid.m_id, size);
				else
					g_network.Resync(sender, "city.owner city=%08x local=%d received=%d",
						uid.m_id, oldOwner, static_cast<PLAYER_INDEX>(getshort(&buf[6])));
			}
			return;
		}

		NetUnit::UnpacketizeUnit(&buf[6], size - 6, unitSize, unitData);

		if(oldOwner != unitData->m_owner) {
			g_player[NET_PLAYER(oldOwner)]->RemoveCityReferenceFromPlayer(uid, CAUSE_REMOVE_CITY_UNKNOWN, unitData->m_owner);
			g_player[NET_PLAYER(unitData->m_owner)]->AddCityReferenceToPlayer(uid, CAUSE_NEW_CITY_UNKNOWN);
		}
		unitData->m_city_data->m_owner = unitData->m_owner;

		pos = 6 + unitSize;
		CityData* cityData = unitData->m_city_data;

		double oldVision = cityData->GetVisionRadius();

		PULLBYTE(m_isInitialPacket);

		CitySyncCheck check;

#define CHECK_CITY(type, pull, x, ...) \
	{ \
		const type local = x; \
		pull(x); \
		if (cityData->GetOwner() == g_network.GetPlayerIndex() && !m_isInitialPacket) \
		{ \
			Assert(local == x); \
			if (local != x) \
				check.Record(__VA_ARGS__); \
		} \
	}
#define PLCHK(x, name) CHECK_CITY(sint32, PULLLONG, x, name " local=%d received=%d", local, x)
		uint32 slaveBits = cityData->GetSlaveBits();
		CHECK_CITY(uint32, PULLLONG, slaveBits, "slaveBits local=%08x received=%08x", local, slaveBits);
		sint32 shieldstore;
		PULLLONG(shieldstore);
		if(cityData->GetOwner() != g_network.GetPlayerIndex() || m_isInitialPacket) {
			cityData->m_shieldstore = shieldstore;
		}
		PLCHK(cityData->m_shieldstore_at_begin_turn, "shieldstore_at_begin_turn");
		PLCHK(cityData->m_net_gold, "net_gold");
		PLCHK(cityData->m_science, "science");
		PLCHK(cityData->m_luxury, "luxury");
		PULLLONGTYPE(cityData->m_city_attitude, CITY_ATTITUDE);

		CHECK_CITY(uint64, PULLLONG64, cityData->m_built_improvements,
			"built_improvements local=%016llx received=%016llx",
			static_cast<unsigned long long>(local), static_cast<unsigned long long>(cityData->m_built_improvements));

		sint32 i;
#ifdef CTP1_TRADE
		uint8 numNonZeroResources;
		PULLBYTE(numNonZeroResources);
		cityData->m_resources.Clear();
		for(i = 0; i < numNonZeroResources; i++) {
			uint8 resource;
			uint16 count;
			PULLBYTE(resource);
			PULLSHORT(count);
			cityData->m_resources.SetResourceCount(resource, count);
		}
#endif

		PLCHK(cityData->m_population, "population");
		for(i = 0; i < (sint32)POP_MAX; i++) {
			CHECK_CITY(sint16, PULLSHORT, cityData->m_numSpecialists[i],
				"specialists[%d] local=%d received=%d", i, local, cityData->m_numSpecialists[i]);
		}

		PLCHK(cityData->m_partialPopulation, "partialPopulation");
		PLCHK(cityData->m_sizeIndex, "sizeIndex");
		PLCHK(cityData->m_workerFullUtilizationIndex, "workerFullUtilizationIndex");
		PLCHK(cityData->m_workerPartialUtilizationIndex, "workerPartialUtilizationIndex");

#undef PLCHK
#undef CHECK_CITY
		PULLDOUBLE(cityData->m_defensiveBonus);
		PULLBYTE(cityData->m_founder);

		UnpacketizeResources(cityData->m_collectingResources, buf, pos, size);
		UnpacketizeResources(cityData->m_sellingResources, buf, pos, size);
		UnpacketizeResources(cityData->m_buyingResources, buf, pos, size);

		for(sint32 r = 0; r < g_theResourceDB->NumRecords(); r++)
		{
			PULLLONG(cityData->m_distanceToGood[r]);
		}

		cityData->RestoreSlaveBits(slaveBits);
		if (pos < size)
		{
			CityData::SlaveOrigins origins = {};
			for (sint32 player = 0; player < k_MAX_PLAYERS; ++player)
			{
				if (!(slaveBits & (uint32(1) << player)))
					continue;
				if (size - pos < 2)
				{
					check.Record("origins.short player=%d remaining=%d need=2", player, size - pos);
					break;
				}
				PULLSHORT(origins[player]);
			}
			if (pos != size)
				check.Record("origins.length parsed=%d bytes=%d", pos, size);
			else if (!cityData->RestoreSlaveOrigins(origins) && !check.Failed())
			{
				sint32 total = 0;
				uint32 mask = 0;
				for (sint32 player = 0; player < k_MAX_PLAYERS; ++player)
				{
					total += origins[player];
					if (origins[player])
						mask |= uint32(1) << player;
				}
				if (total > cityData->SlaveCount())
					check.Record("origins.total slaves=%d received=%d", cityData->SlaveCount(), total);
				else
					check.Record("origins.mask expected=%08x received=%08x", cityData->GetSlaveBits(), mask);
			}
		}

		cityData->UpdateSprite();

		if(check.Failed())
			g_network.RequestResync(RESYNC_CITY_STATS, "city.stats city=%08x %s", uid.m_id, check.Difference());
		else if (oldVision != cityData->GetVisionRadius())
		{
			unitData->RemoveOldUnitVision(oldVision);
			unitData->AddUnitVision();
		}
	}
}

void NetCityName::Packetize(uint8* buf, uint16 &size)
{
	size = 0;
	PUSHID(k_PACKET_CITY_NAME_ID);
	PUSHLONG((uint32)m_cityData->m_home_city);
	const char *key = g_theStringDB->ReferenceKey(m_cityData->NameSource());
	PUSHSTRING(key);
	PUSHSTRING(m_cityData->GetName());
}

void NetCityName::Unpacketize(uint16 id, uint8* buf, uint16 size)
{
	uint16 pos = 0;
	uint16 packid;
	// Packet ID, city ID and two counted strings.
	if (size < 10) return;
	PULLID(packid);
	if (packid != k_PACKET_CITY_NAME_ID) return;
	Unit home_city;
	PULLLONGTYPE(home_city, Unit);
	StringId source;
	std::string name;
	if (!NetCRC::ReadStringKey(buf, size, pos, source) ||
	    !NetText::Read(buf, size, pos, k_MAX_NAME_LEN, name) || pos != size) return;
	if(g_theUnitPool->IsValid(home_city))
	{
		if(!home_city->GetCityData())
		{
			if(g_network.IsHost())
			{
				g_network.Resync(g_network.IdToIndex(id), "city-name.missing-data city=%08x", home_city.m_id);
			}
			else
			{
				g_network.RequestResync(RESYNC_INVALID_UNIT, "city-name.missing-data city=%08x", home_city.m_id);
			}
		}
		else
		{
			home_city.GetData()->GetCityData()->SetNameLocal(name.c_str(), source);
			if(g_network.IsHost())
			{
				g_network.Block(home_city.GetOwner());
				g_network.SendCityName(home_city.GetData()->GetCityData());
				g_network.Unblock(home_city.GetOwner());
			}

			if(home_city.GetOwner() == g_selected_item->GetVisiblePlayer())
			{
				MainControlPanel::UpdateCityList();
			}
		}
	}

	Assert(pos == size);
}

void NetCity2::Packetize(uint8* buf, uint16 &size)
{
	size = 0;
	PUSHID(k_PACKET_CITY2_ID);

	PUSHLONG((uint32)m_data->m_home_city);

	PUSHLONG(m_data->m_gold_lost_to_crime);
	PUSHLONG(m_data->m_gross_gold);
	PUSHLONG(m_data->m_goldFromTradeRoutes);
	PUSHLONG(m_data->m_gross_production);
	PUSHLONG(m_data->m_net_production);
	PUSHLONG(m_data->m_production_lost_to_crime);
	PUSHLONG64((uint64)m_data->m_builtWonders);
	PUSHDOUBLE(m_data->m_food_delta);
	PUSHDOUBLE(m_data->m_gross_food);
	PUSHDOUBLE(m_data->m_net_food);
	PUSHDOUBLE(m_data->m_food_lost_to_crime);
	PUSHDOUBLE(m_data->m_food_consumed_this_turn);
	PUSHLONG(m_data->m_total_pollution);

	uint8 flags =
		(uint8)m_data->m_contribute_materials |
		((uint8)m_data->m_contribute_military << 1) |
		((uint8)m_data->m_buildCapitalization << 4) |
		((uint8)m_data->m_walls_nullified << 5) |
		((uint8)m_data->m_isInjoined << 6) |
		((uint8)m_data->m_buildInfrastructure << 7);
	PUSHBYTE(flags);

#if 0
	DPRINTF(k_DBG_NET, ("city: %d, %d, %d, %d, %d, %d, %d, %d, %d\n",
						m_data->m_spied_upon,
						m_data->m_franchise_owner,
						m_data->m_franchiseTurnsRemaining,
						m_data->m_ignore_happiness,
						m_data->m_watchfulTurns,
						m_data->m_bioInfectionTurns,
						m_data->m_nanoInfectionTurns,
						m_data->m_convertedTo,
						m_data->m_convertedBy));
#endif

	PUSHBYTE((sint8)m_data->m_spied_upon);

	PUSHBYTE((sint8)m_data->m_franchise_owner);
	PUSHBYTE((sint8)m_data->m_franchiseTurnsRemaining);

#ifdef _DEBUG

#endif
	PUSHBYTE((sint8)m_data->m_watchfulTurns);
	PUSHBYTE((sint8)m_data->m_bioInfectionTurns);
	PUSHBYTE((sint8)m_data->m_nanoInfectionTurns);
	PUSHBYTE((sint8)m_data->m_convertedTo);
	PUSHBYTE((sint8)m_data->m_convertedBy);
	PUSHLONG(m_data->m_convertedGold);

	PUSHLONG(m_data->m_accumulated_food);





	PUSHLONG(m_data->m_goldFromTransitRoutes);
	sint8 govSetting = -1;
	if(m_data->m_useGovernor) {
		govSetting = (sint8)m_data->m_buildListSequenceIndex;
	}
	PUSHBYTE(govSetting);

	PUSHBYTE(m_isInitialPacket);
	if (g_network.IsHost())
		PUSHLONG(m_data->m_starvation_turns);
}

void NetCity2::Unpacketize(uint16 id, uint8 *buf, uint16 size)
{
	sint32 pos = 0;
	uint16 packid;
	PULLID(packid);
	Assert(packid == k_PACKET_CITY2_ID);
	if(packid != k_PACKET_CITY2_ID)
		return;

	Unit home_city;
	PULLLONGTYPE(home_city, Unit);

	if(!g_theUnitPool->IsValid(home_city))
		return;
	m_data = home_city.AccessData()->GetCityData();

	if(!m_data) {
		if(g_network.IsClient()) {
			g_network.RequestResync(RESYNC_INVALID_UNIT, "city2.missing-data city=%08x", home_city.m_id);
			return;
		} else {
			g_network.Resync(g_network.IdToIndex(id), "city2.missing-data city=%08x", home_city.m_id);
			return;
		}
	}

	double oldgross = m_data->m_gross_food,
		oldproduced = m_data->m_net_food,
		oldconsumed = m_data->m_food_consumed_this_turn;
	double oldLostToCrime = m_data->m_food_lost_to_crime;
	sint32 oldaccum = m_data->m_accumulated_food;

	PULLLONG(m_data->m_gold_lost_to_crime);
	PULLLONG(m_data->m_gross_gold);
	PULLLONG(m_data->m_goldFromTradeRoutes);
	PULLLONG(m_data->m_gross_production);
	PULLLONG(m_data->m_net_production);
	PULLLONG(m_data->m_production_lost_to_crime);
	PULLLONG64(m_data->m_builtWonders);
	PULLDOUBLE(m_data->m_food_delta);
	PULLDOUBLE(m_data->m_gross_food);
	PULLDOUBLE(m_data->m_net_food);
	PULLDOUBLE(m_data->m_food_lost_to_crime);
	PULLDOUBLE(m_data->m_food_consumed_this_turn);
	PULLLONG(m_data->m_total_pollution);

	uint8 flags;
	PULLBYTE(flags);
	m_data->m_contribute_materials = flags & 0x01;
	m_data->m_contribute_military = (flags & 0x02) >> 1;
	m_data->m_buildCapitalization = (flags & 0x10) >> 4;
	m_data->m_walls_nullified = (flags & 0x20) >> 5;
	m_data->m_isInjoined = (flags & 0x40) >> 6;
	m_data->m_buildInfrastructure = (flags & 0x80) >> 7;

	PULLBYTETYPE(m_data->m_spied_upon, sint32);

	PULLBYTETYPE(m_data->m_franchise_owner, sint8);
	PULLBYTETYPE(m_data->m_franchiseTurnsRemaining, sint8);
	PULLBYTETYPE(m_data->m_watchfulTurns, sint8);
	PULLBYTETYPE(m_data->m_bioInfectionTurns, sint8);
	PULLBYTETYPE(m_data->m_nanoInfectionTurns, sint8);
	PULLBYTETYPE(m_data->m_convertedTo, sint8);
	PULLBYTETYPE(m_data->m_convertedBy, CONVERTED_BY);
	PULLLONG(m_data->m_convertedGold);

	PULLLONG(m_data->m_accumulated_food);

	PULLLONG(m_data->m_goldFromTransitRoutes);

	sint8 govSetting;
	PULLBYTE(govSetting);
	if(govSetting == -1) {
		m_data->m_useGovernor = FALSE;
		m_data->m_buildListSequenceIndex = 0;
	} else {
		m_data->m_useGovernor = TRUE;
		m_data->m_buildListSequenceIndex = govSetting;
	}

	uint8 isInitialPacket;
	PULLBYTE(isInitialPacket);

	// Older hosts end the packet after isInitialPacket.
	if (g_network.IsClient() && size - pos == sizeof(uint32))
		PULLLONG(m_data->m_starvation_turns);

#if 0
	DPRINTF(k_DBG_NET, ("city: %d, %d, %d, %d, %d, %d, %d, %d, %d\n",
						m_data->m_spied_upon,
						m_data->m_franchise_owner,
						m_data->m_franchiseTurnsRemaining,
						m_data->m_ignore_happiness,
						m_data->m_watchfulTurns,
						m_data->m_bioInfectionTurns,
						m_data->m_nanoInfectionTurns,
						m_data->m_convertedTo,
						m_data->m_convertedBy));
#endif

	if(m_data->m_owner == g_network.GetPlayerIndex() &&
		!isInitialPacket) {
		Assert(oldgross == m_data->m_gross_food);
		Assert(oldLostToCrime == m_data->m_food_lost_to_crime);
		Assert(oldproduced == m_data->m_net_food);
		Assert(oldconsumed == m_data->m_food_consumed_this_turn);
		Assert(oldaccum == m_data->m_accumulated_food);

		CitySyncCheck check;
		if (oldgross != m_data->m_gross_food)
			check.Record("food.gross local=%.17g received=%.17g", oldgross, m_data->m_gross_food);
		else if (oldLostToCrime != m_data->m_food_lost_to_crime)
			check.Record("food.crime local=%.17g received=%.17g", oldLostToCrime, m_data->m_food_lost_to_crime);
		else if (oldproduced != m_data->m_net_food)
			check.Record("food.net local=%.17g received=%.17g", oldproduced, m_data->m_net_food);
		else if (oldconsumed != m_data->m_food_consumed_this_turn)
			check.Record("food.consumed local=%.17g received=%.17g", oldconsumed, m_data->m_food_consumed_this_turn);
		else if (oldaccum != m_data->m_accumulated_food)
			check.Record("food.stored local=%d received=%d", oldaccum, m_data->m_accumulated_food);
		if (check.Failed())
			g_network.RequestResync(RESYNC_CITY_STATS, "city2.stats city=%08x %s", home_city.m_id, check.Difference());
	}

	Assert(pos == size);
}

void NetCityBuildQueue::Packetize(uint8 *buf, uint16 &size)
{
	size = 0;
	PUSHID(k_PACKET_CITY_BQ_ID);

	PUSHLONG((uint32)m_cityData->m_home_city);
	PUSHLONG(m_cityData->m_build_queue.m_list->GetCount());

	PointerList<BuildNode>::Walker walk(m_cityData->m_build_queue.m_list);
	while(walk.IsValid()) {
		BuildNode *bn = walk.GetObj();
		PUSHLONG(bn->m_cost);
		PUSHLONG(bn->m_type);
		PUSHLONG(bn->m_category);
		PUSHBYTE(bn->m_flags);

		walk.Next();
	}
}

void NetCityBuildQueue::Unpacketize(uint16 id, uint8 *buf, uint16 size)
{
	sint32 pos = 0;
	uint16 packid;
	PULLID(packid);
	Assert(packid == k_PACKET_CITY_BQ_ID);
	if(packid != k_PACKET_CITY_BQ_ID)
		return;

	Unit city;
	PULLLONGTYPE(city, Unit);
	Assert(g_theUnitPool->IsValid(city));
	if(!g_theUnitPool->IsValid(city))
		return;
	m_cityData = city.AccessData()->GetCityData();

	m_cityData->m_build_queue.Clear(TRUE);
	sint32 len;
	PULLLONG(len);

	BuildNode *bn = NULL;
	for(sint32 i = 0; i < len; i++) {
		bn = new BuildNode;
		PULLLONG(bn->m_cost);
		PULLLONG(bn->m_type);
		PULLLONG(bn->m_category);
		PULLBYTE(bn->m_flags);
		m_cityData->m_build_queue.m_list->AddTail(bn);
	}

	if(g_network.IsHost()) {
		g_network.Block(m_cityData->m_owner);

		g_network.Enqueue(m_cityData);
		g_network.Unblock(m_cityData->m_owner);
	}
}

void NetCityResources::Packetize(uint8 *buf, uint16 &size)
{
	size = 0;
	PUSHID(k_PACKET_RESOURCES_ID);
	PUSHLONG((uint32)m_cityData->m_home_city);
#ifdef CTP1_TRADE
	PUSHLONG(m_cityData->m_resources.m_numGoods);
	PUSHLONG(m_cityData->m_resources.m_totalResources);
	sint32 i;
	for(i = 0; i < m_cityData->m_resources.m_numGoods; i++) {
		PUSHLONG(m_cityData->m_resources.m_supply[i]);
	}
#endif
}

void NetCityResources::Unpacketize(uint16 id, uint8 *buf, uint16 size)
{
	uint16 pos = 0;
	uint16 packid;
	PULLID(packid);
	Assert(packid == k_PACKET_RESOURCES_ID);

	Unit city;
	PULLLONGTYPE(city, Unit);
	Assert(g_theUnitPool->IsValid(city));
	if(!g_theUnitPool->IsValid(city))
		return;

	m_cityData = city.AccessData()->GetCityData();

#ifdef CTP1_TRADE
	PULLLONG(m_cityData->m_resources.m_numGoods);
	PULLLONG(m_cityData->m_resources.m_totalResources);

	Assert(m_cityData->m_resources.m_numGoods == g_theResourceDB->NumRecords());
	sint32 i;
	for(i = 0; i < m_cityData->m_resources.m_numGoods; i++) {
		PULLLONG(m_cityData->m_resources.m_supply[i]);
	}
#endif
	Assert(pos == size);
}
