#ifdef HAVE_PRAGMA_ONCE
#pragma once
#endif
#ifndef __NET_WONDER_H__
#define __NET_WONDER_H__

#include "EventTracker.h"
#include "net_packet.h"

class NetWonderTracker : public Packetizer
{
public:
	NetWonderTracker() = default;
	explicit NetWonderTracker(const EventData &event) : m_builder(event) {}
	void Packetize(uint8 *buf, uint16 &size) override;
	void Unpacketize(uint16 id, uint8 *buf, uint16 size) override;

	static void AppendSnapshot(PointerList<Packetizer> &packets);

private:
	EventData m_builder { EVENT_TYPE_NONE, 0, 0, 0, {} };
};

#endif
