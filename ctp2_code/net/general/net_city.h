#ifdef HAVE_PRAGMA_ONCE
#pragma once
#endif
#ifndef _NET_CITY_H_
#define _NET_CITY_H_

#include "net_packet.h"
#include <cstdio>

// Keep the first mismatch before later packet fields replace local values.
// A formatting failure must never affect the decision to request a resync.
class CitySyncCheck
{
public:
	CitySyncCheck() : m_failed(false) {}
	bool Failed() const { return m_failed; }
	const char *Difference() const { return m_difference; }

	template<typename... Args>
	void Record(const char *format, Args... args)
	{
		if (!m_failed)
		{
			m_failed = true;
			snprintf(m_difference, sizeof(m_difference), format, args...);
		}
	}

private:
	bool m_failed;
	char m_difference[144];
};

class UnitData;
class CityData;
class Resources;

class NetCity : public Packetizer
{
public:
	NetCity(UnitData*, BOOL isInitialPacket = FALSE);
	NetCity() {}

	void Packetize(uint8* buf, uint16& size);
	void Unpacketize(uint16 id, uint8* buf, uint16 size);
	void PacketizeResources(const Resources &resources, uint8 *buf, uint16 &size);
	void UnpacketizeResources(Resources &resources, uint8 *buf, sint32 &pos, sint32 size);

private:
	UnitData* m_unitData;
	uint8 m_isInitialPacket;
};

class NetCity2 : public Packetizer
{
public:
	NetCity2(CityData *cd, uint8 isInitialPacket = 0)
	{
		m_data = cd;
		m_isInitialPacket = isInitialPacket;
	}
	NetCity2() {}

	void Packetize(uint8* buf, uint16 &size);
	void Unpacketize(uint16 id, uint8 *buf, uint16 size);
private:
	CityData *m_data;
	uint8 m_isInitialPacket;
};

class NetCityName : public Packetizer
{
public:
	NetCityName(CityData* cd) { m_cityData = cd;}
	NetCityName() {}
	void Packetize(uint8* buf, uint16 &size);
	void Unpacketize(uint16 id, uint8* buf, uint16 size);
private:
	CityData *m_cityData;
};

class NetCityBuildQueue : public Packetizer
{
public:
	NetCityBuildQueue(CityData *cd) { m_cityData = cd;}
	NetCityBuildQueue() {}

	void Packetize(uint8 *buf, uint16 &size);
	void Unpacketize(uint16 id, uint8 *buf, uint16 size);
private:
	CityData *m_cityData;
};

class NetCityResources : public Packetizer
{
public:
	NetCityResources(CityData *cd) { m_cityData = cd; }
	NetCityResources() {}

	void Packetize(uint8 *buf, uint16 &size);
	void Unpacketize(uint16 id, uint8 *buf, uint16 size);
private:
	CityData *m_cityData;
};

#else
class NetCity;
#endif
