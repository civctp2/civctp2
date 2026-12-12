#ifdef HAVE_PRAGMA_ONCE
#pragma once
#endif
#ifndef __NET_DIPLOMACY_H__
#define __NET_DIPLOMACY_H__

#include "net_packet.h"
#include "diplomattypes.h"
#include "pointerlist.h"
#include <vector>

class NetDipProposal : public Packetizer
{
public:
	NetDipProposal(NewProposal &prop) { m_prop = prop; }
	NetDipProposal() {}

	void Packetize(uint8 *buf, uint16 &size);
	void Unpacketize(uint16 id, uint8* buf, uint16 size);

private:
	NewProposal m_prop;
};

// A full-world snapshot copies diplomacy state without executing a proposal.
class NetDipState : public Packetizer
{
public:
	NetDipState() {}
	NetDipState(sint32 player, sint32 other);
	void Packetize(uint8 *buf, uint16 &size);
	void Unpacketize(uint16 id, uint8 *buf, uint16 size);

private:
	uint8 m_player, m_other;
	bool m_receiverHasInitiative;
	sint32 m_nextId;
	NewProposal m_proposal;
	Response m_response;
};

class NetDipResponse : public Packetizer
{
  public:
	NetDipResponse(Response &resp, sint32 exec, sint32 other) {
		m_resp = resp;
		m_executor = (uint8)exec;
		m_otherGuy = (uint8)other;
	}
	NetDipResponse() {}
	void Packetize(uint8 *buf, uint16 &size);
	void Unpacketize(uint16 id, uint8 *buf, uint16 size);

  private:
	Response m_resp;
	uint8 m_executor, m_otherGuy;
};

class AgreementMatrix;

class NetAgreementMatrix : public Packetizer
{
public:
	NetAgreementMatrix() : m_maxPlayers(0), m_snapshot(0), m_part(0), m_last(false), m_delta(false) {}
	static void AppendPackets(PointerList<Packetizer> &packets, const AgreementMatrix *before = NULL);
	static void SendChanges(const AgreementMatrix &before);
	static void Reset();
	void Packetize(uint8 *buf, uint16 &size);
	void Unpacketize(uint16 id, uint8 *buf, uint16 size);

private:
	struct Entry
	{
		uint8 player, other, type;
		ai::Agreement agreement;
	};
	std::vector<Entry> m_entries;
	sint16 m_maxPlayers;
	uint32 m_snapshot;
	uint16 m_part;
	bool m_last;
	bool m_delta;
};

#endif
