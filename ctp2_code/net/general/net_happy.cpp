//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Multiplayer happiness packet handler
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
//
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - Updated after changing Happy.h.
// - Added overflow checks.
//
//----------------------------------------------------------------------------

#include "c3.h"             // Pre-compiled header
#include "net_happy.h"      // Own declarations: consistency check
#include "net_city.h"
#include <iterator>

#include "network.h"
#include "net_util.h"
#include "Unit.h"
#include "UnitData.h"
#include "citydata.h"
#include "Happy.h"
#include "UnitPool.h"       // g_theUnitPool
#include "PlayHap.h"
#include "player.h"         // g_player

NetHappy::NetHappy(Unit city, Happy *data, BOOL isInitial)
{
	m_city = city;
	m_data = data;
	m_isInitialPacket = static_cast<uint8>(isInitial);
}

void
NetHappy::Packetize(uint8 *buf, uint16 &size)
{
	buf[0] = k_PACKET_HAPPY_ID >> 8;
	buf[1] = k_PACKET_HAPPY_ID & 0xff;

	size = 2;
	PUSHLONG((uint32)m_city);
	PUSHBYTE(m_isInitialPacket);
	PUSHDOUBLE(m_data->m_happiness);

	PUSHDOUBLE(m_data->m_last_captured);

	PUSHDOUBLE(m_data->m_base);
	PUSHDOUBLE(m_data->m_size);
	PUSHDOUBLE(m_data->m_pollution);
	PUSHDOUBLE(m_data->m_conquest_distress);
	PUSHDOUBLE(m_data->m_empire_dist);
	PUSHDOUBLE(m_data->m_enemy_action);
	PUSHDOUBLE(m_data->m_peace);

	PUSHDOUBLE(m_data->m_workday);
	PUSHDOUBLE(m_data->m_wages);
	PUSHDOUBLE(m_data->m_rations);

	PUSHDOUBLE(m_data->m_martial_law);

	PUSHDOUBLE(m_data->m_pop_ent);
	PUSHDOUBLE(m_data->m_improvement);
	PUSHDOUBLE(m_data->m_wonders);

	PUSHDOUBLE(m_data->m_dist_to_capitol);
	PUSHDOUBLE(m_data->m_too_many_cities);

	PUSHDOUBLE(m_data->m_crime);
	PUSHLONG(m_data->m_cost_to_capitol);
	PUSHDOUBLE(m_data->m_dist_to_capitol);
	PUSHLONG(m_data->m_fullHappinessTurns);
	PUSHDOUBLE(m_data->m_timed);
    Assert(m_data->m_timedChanges.size() <= 255);
    // Maybe incomplete, but this is the best we can do.
    uint8 const n = static_cast<uint8>
        (std::min<size_t>(255, m_data->m_timedChanges.size()));
	PUSHBYTE(n);
    std::list<HappyTimer>::iterator p = m_data->m_timedChanges.begin();
	for (uint8 i = 0; i < n; ++i)
    {
		PUSHLONG(p->m_turnsRemaining);
		PUSHDOUBLE(p->m_adjustment);
		PUSHBYTE(p->m_reason);

        ++p;
	}
}

void
NetHappy::Unpacketize(uint16 id, uint8 *buf, uint16 size)
{
	Assert(MAKE_CIV3_ID(buf[0], buf[1]) == k_PACKET_HAPPY_ID);

	sint32 pos = 2;
	uint32 unitid;

	PULLLONG(unitid);

	if(!g_theUnitPool->IsValid(unitid))
		return;

	Unit u(unitid);
	CityData *cd = u.AccessData()->GetCityData();
	Assert(cd);
	if(!cd)
		return;

	PULLBYTE(m_isInitialPacket);

    bool const  isCheck = !m_isInitialPacket && (cd->GetOwner() == g_network.GetPlayerIndex());
	CitySyncCheck check;

	m_data = cd->m_happy;
#define PDCHK(x, name) \
	{ \
		const double local = x; \
		PULLDOUBLE(x); \
		if (isCheck) \
		{ \
			Assert((local >= (x - 0.00000001)) && (local <= (x + 0.000000001))); \
			if ((local < (x - 0.000000001)) || (local > (x + 0.000000001))) \
				check.Record(name " local=%.15g received=%.15g", local, x); \
		} \
	}

	PDCHK(m_data->m_happiness, "happiness");

	PDCHK(m_data->m_last_captured, "last_captured");

	PDCHK(m_data->m_base, "base");
	PDCHK(m_data->m_size, "size");
	PDCHK(m_data->m_pollution, "pollution");
	PDCHK(m_data->m_conquest_distress, "conquest_distress");
	PDCHK(m_data->m_empire_dist, "empire_dist");
	PDCHK(m_data->m_enemy_action, "enemy_action");
	PDCHK(m_data->m_peace, "peace");

	PDCHK(m_data->m_workday, "workday");
	PDCHK(m_data->m_wages, "wages");
	PDCHK(m_data->m_rations, "rations");

	PDCHK(m_data->m_martial_law, "martial_law");

	PDCHK(m_data->m_pop_ent, "pop_ent");
	PDCHK(m_data->m_improvement, "improvement");
	PDCHK(m_data->m_wonders, "wonders");

	PDCHK(m_data->m_dist_to_capitol, "dist_to_capitol");
	PDCHK(m_data->m_too_many_cities, "too_many_cities");

	PDCHK(m_data->m_crime, "crime");
	sint32 oldCost = m_data->m_cost_to_capitol;
	PULLLONG(m_data->m_cost_to_capitol);
	if (isCheck)
    {
		Assert(oldCost == m_data->m_cost_to_capitol);
		if(oldCost != m_data->m_cost_to_capitol)
			check.Record("distanceCost local=%d received=%d", oldCost, m_data->m_cost_to_capitol);
	}

	PDCHK(m_data->m_dist_to_capitol, "dist_to_capitol.repeat");
#undef PDCHK
	sint32 oldFullHappiness = m_data->m_fullHappinessTurns;
	PULLLONG(m_data->m_fullHappinessTurns);
	if (isCheck)
    {
		Assert(oldFullHappiness == m_data->m_fullHappinessTurns);
		if(oldFullHappiness != m_data->m_fullHappinessTurns)
			check.Record("fullTurns local=%d received=%d", oldFullHappiness, m_data->m_fullHappinessTurns);
	}

	PULLDOUBLE(m_data->m_timed);

	uint8 n;
	PULLBYTE(n);

	if (isCheck)
    {
		Assert(n == m_data->m_timedChanges.size());
		if ((n == m_data->m_timedChanges.size()) ||
            ((n == 255) && (m_data->m_timedChanges.size() > 255))
           )
        {
            // No action: size OK, or impossible to repair.
        }
        else
        {
			check.Record("timers local=%zu received=%d", m_data->m_timedChanges.size(), n);
		}
	}
	else
    {
		m_data->m_timedChanges.clear();
	}

	if (!check.Failed())
    {
        std::list<HappyTimer>::iterator     p   = m_data->m_timedChanges.begin();
		const auto localIndex = [&]() { return static_cast<int>(std::distance(m_data->m_timedChanges.begin(), p)); };
		for (uint8 i = 0; i < n; i++)
        {
			HappyTimer ins;
			PULLLONG(ins.m_turnsRemaining);
			PULLDOUBLE(ins.m_adjustment);
			PULLBYTETYPE(ins.m_reason, HAPPY_REASON);

			if (isCheck)
            {
				Assert(p->m_turnsRemaining == ins.m_turnsRemaining);
				if (p->m_turnsRemaining != ins.m_turnsRemaining)
					check.Record("timer.turns local[%d]=%d received[%d]=%d",
						localIndex(), p->m_turnsRemaining, i, ins.m_turnsRemaining);

				Assert(p->m_adjustment == ins.m_adjustment);
				if (p->m_adjustment != ins.m_adjustment)
					check.Record("timer.adjustment local[%d]=%.17g received[%d]=%.17g",
						localIndex(), p->m_adjustment, i, ins.m_adjustment);

				Assert(p->m_reason == ins.m_reason);
				if (p->m_reason != ins.m_reason)
					check.Record("timer.reason local[%d]=%d received[%d]=%d",
						localIndex(), p->m_reason, i, ins.m_reason);
			}
            else
            {
				m_data->m_timedChanges.push_back(ins);
			}
		}
		Assert(pos == size);
	}

	if (check.Failed())
    {
		g_network.RequestResync(RESYNC_CITY_STATS, "happy.stats city=%08x %s", unitid, check.Difference());
	}
}

NetPlayerHappy::NetPlayerHappy(uint8 owner, PlayerHappiness *hap,
							   uint8 isInitialPacket)
{
	m_owner = owner;
	m_playerHappiness = hap;
	m_isInitialPacket = isInitialPacket;
}

void
NetPlayerHappy::Packetize(uint8 *buf, uint16 &size)
{
	buf[0] = k_PACKET_PLAYER_HAPPY_ID >> 8;
	buf[1] = k_PACKET_PLAYER_HAPPY_ID & 0xff;

	size = 2;

	PUSHBYTE(m_owner);
	PUSHBYTE(m_isInitialPacket);

    PUSHDOUBLE(m_playerHappiness->m_workday_per_person);
    PUSHLONG(m_playerHappiness->m_unitless_workday);

    PUSHDOUBLE(m_playerHappiness->m_rations_per_person);
    PUSHLONG(m_playerHappiness->m_unitless_rations);

    PUSHDOUBLE(m_playerHappiness->m_wages_per_person);
    PUSHLONG(m_playerHappiness->m_unitless_wages);

    PUSHDOUBLE(m_playerHappiness->m_raw_overseas_defeat);
    PUSHDOUBLE(m_playerHappiness->m_raw_home_defeat);

    PUSHDOUBLE(m_playerHappiness->m_overseas_defeat);
    PUSHDOUBLE(m_playerHappiness->m_home_defeat);

    PUSHDOUBLE(m_playerHappiness->m_dist_overseas);
    PUSHDOUBLE(m_playerHappiness->m_overseas);
    PUSHDOUBLE(m_playerHappiness->m_warDiscontent);
    PUSHLONG(m_playerHappiness->m_fullHappinessTurns);
}

void
NetPlayerHappy::Unpacketize(uint16 id, uint8 *buf, uint16 size)
{
	Assert(MAKE_CIV3_ID(buf[0], buf[1]) == k_PACKET_PLAYER_HAPPY_ID);

	sint32 pos = 2;
	PULLBYTE(m_owner);
	m_playerHappiness = g_player[NET_PLAYER(m_owner)]->m_global_happiness;
	PULLBYTE(m_isInitialPacket);

#define PDCHK2(x) {double tmp = x; PULLDOUBLE(x); if((m_owner == g_network.GetPlayerIndex()) && !m_isInitialPacket) { Assert(tmp == x); }}

    PDCHK2(m_playerHappiness->m_workday_per_person);
    PULLLONG(m_playerHappiness->m_unitless_workday);

    PDCHK2(m_playerHappiness->m_rations_per_person);
    PULLLONG(m_playerHappiness->m_unitless_rations);

    PDCHK2(m_playerHappiness->m_wages_per_person);
    PULLLONG(m_playerHappiness->m_unitless_wages);

    PDCHK2(m_playerHappiness->m_raw_overseas_defeat);
    PDCHK2(m_playerHappiness->m_raw_home_defeat);

    PDCHK2(m_playerHappiness->m_overseas_defeat);
    PDCHK2(m_playerHappiness->m_home_defeat);

    PDCHK2(m_playerHappiness->m_dist_overseas);
    PDCHK2(m_playerHappiness->m_overseas);

    // Packets from older hosts end with m_overseas.
    if (size - pos >= static_cast<sint32>(sizeof(double)))
    {
        PULLDOUBLE(m_playerHappiness->m_warDiscontent);

        // Hosts predating empire celebrations omit this final field.
        if (size - pos >= static_cast<sint32>(sizeof(sint32)))
        {
            sint32 turns;
            PULLLONG(turns);
            if (!g_network.IsHost() && turns >= 0 && turns != m_playerHappiness->GetFullHappinessTurns())
                g_player[m_owner]->SetFullHappinessTurns(turns);
        }
    }
}
