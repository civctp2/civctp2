//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Multiplayer diplomacy handling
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
// Modifications from the original Activision code:
//
// - Corrected agreement index computation in NetAgreementMatrix::Unpacketize.
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "net_diplomacy.h"
#include "diplomacyarchive.h"
#include "net_crc.h"

#include "network.h"
#include "net_packet.h"
#include "net_info.h"
#include "net_util.h"
#include "player.h"             // g_player
#include "SelItem.h"            // g_selected_item
#include "Diplomat.h"
#include "diplomattypes.h"
#include "GameEventManager.h"
#include "AgreementMatrix.h"

namespace
{
	const uint8 END_MARKER = 0xff;
	const uint8 SNAPSHOT_VERSION = 2;

	// Use exactly the same fields as the save format. A null reference
	// occupies just a zero length. Packet lengths are in bytes.
	template<class T>
	void WriteKeys(T &record, uint8 *buf, uint16 &size)
	{
		DiplomacyArchive::Keys(record, [&](StringId id)
		{
			const char *key = g_theStringDB->ReferenceKey(id);
			PUSHSTRING(key);
		});
	}

	template<class T>
	bool ReadKeys(T &record, uint8 *buf, uint16 &pos, uint16 size)
	{
		bool valid = true;
		DiplomacyArchive::Keys(record, [&](StringId &id)
		{
			if (valid) valid = NetCRC::ReadStringKey(buf, size, pos, id);
		});
		return valid;
	}
}

void netdiplomacy_PacketizeArgument(DiplomacyArg &arg, uint8 *buf, uint16 &size)
{
	PUSHBYTE(static_cast<uint8>(arg.playerId));
	PUSHLONG(arg.cityId);
	PUSHLONG(arg.armyId);
	PUSHLONG(arg.agreementId);
	PUSHLONG(arg.advanceType);
	PUSHLONG(arg.unitType);
	PUSHLONG(arg.pollution);
	PUSHLONG(arg.gold);
	PUSHDOUBLE(arg.percent);
}

void netdiplomacy_UnpacketizeArgument(DiplomacyArg &arg, uint8 *buf, uint16 &pos, uint16 size)
{
	PULLBYTE(arg.playerId);
	PULLLONG(arg.cityId);
	PULLLONG(arg.armyId);
	PULLLONG(arg.agreementId);
	PULLLONG(arg.advanceType);
	PULLLONG(arg.unitType);
	PULLLONG(arg.pollution);
	PULLLONG(arg.gold);
	PULLDOUBLE(arg.percent);
}

void netdiplomacy_PacketizeProposalData(ProposalData &data, uint8 *buf, uint16 &size)
{
	PUSHBYTE(data.first_type);
	netdiplomacy_PacketizeArgument(data.first_arg, buf, size);
	PUSHBYTE(data.second_type);
	netdiplomacy_PacketizeArgument(data.second_arg, buf, size);
	PUSHBYTE(data.tone);
}

void netdiplomacy_UnpacketizeProposalData(ProposalData &data, uint8 *buf, uint16 &pos, uint16 size)
{
	PULLBYTETYPE(data.first_type, PROPOSAL_TYPE);
	netdiplomacy_UnpacketizeArgument(data.first_arg, buf, pos, size);
	PULLBYTETYPE(data.second_type, PROPOSAL_TYPE);
	netdiplomacy_UnpacketizeArgument(data.second_arg, buf, pos, size);
	PULLBYTETYPE(data.tone, DIPLOMATIC_TONE);
}

void NetDipProposal::Packetize(uint8 *buf, uint16 &size)
{
	size = 0;
	PUSHID(k_PACKET_DIP_PROPOSAL_ID);

	PUSHLONG(m_prop.id);
	PUSHSHORT(m_prop.priority);
	PUSHBYTE(static_cast<uint8>(m_prop.senderId));
	PUSHBYTE(static_cast<uint8>(m_prop.receiverId));
	netdiplomacy_PacketizeProposalData(m_prop.detail, buf, size);

}

void NetDipProposal::Unpacketize(uint16 id, uint8 *buf, uint16 size)
{
	uint16 packid;
	uint16 pos = 0;
	PULLID(packid);
	Assert(packid == k_PACKET_DIP_PROPOSAL_ID);

	PULLLONG(m_prop.id);
	PULLSHORT(m_prop.priority);
	PULLBYTE(m_prop.senderId);
	PULLBYTE(m_prop.receiverId);
	// ctp2-redux: both index the diplomats
	net_PlayerIndex(m_prop.senderId);
	net_PlayerIndex(m_prop.receiverId);
	netdiplomacy_UnpacketizeProposalData(m_prop.detail, buf, pos, size);

	bool execute;
	NewProposal curProp = Diplomat::GetDiplomat(m_prop.senderId).GetMyLastNewProposal(m_prop.receiverId);
	if(curProp == Diplomat::s_badNewProposal) {
		DPRINTF(k_DBG_NET, ("Adding new proposal (%d,%d), current is bad, new id: 0x%lx\n", m_prop.senderId, m_prop.receiverId, m_prop.id));
		execute = true;
	} else if(curProp.id != m_prop.id) {
		DPRINTF(k_DBG_NET, ("Replacing proposal (%d,%d), old = 0x%lx, new=0x%lx\n", m_prop.senderId, m_prop.receiverId,
							curProp.id, m_prop.id));
		execute = true;
	} else {
		DPRINTF(k_DBG_NET, ("Proposal ID's match (%d,%d), id = 0x%lx\n", m_prop.senderId, m_prop.receiverId, m_prop.id));
		execute = false;
	}


	Diplomat::GetDiplomat(m_prop.senderId).SetMyLastNewProposal(m_prop.receiverId, m_prop);
	if(execute) {
		Diplomat::GetDiplomat(m_prop.senderId).ExecuteNewProposal(m_prop.receiverId);
		g_gevManager->AddEvent(GEV_INSERT_Tail, GEV_NewProposalReady,
							   GEA_Player, m_prop.senderId,
							   GEA_Player, m_prop.receiverId,
							   GEA_End);
	}
}

void netdiplomacy_PacketizeThreatData(ThreatData &threat, uint8 *buf, uint16 &size)
{
	PUSHLONG(threat.type);
	netdiplomacy_PacketizeArgument(threat.arg, buf, size);
}

void netdiplomacy_UnpacketizeThreatData(ThreatData &threat, uint8 *buf, uint16 &pos, uint16 size)
{
	PULLLONGTYPE(threat.type, THREAT_TYPE);
	netdiplomacy_UnpacketizeArgument(threat.arg, buf, pos, size);
}

NetDipState::NetDipState(sint32 player, sint32 other)
:	m_player(static_cast<uint8>(player)),
	m_other(static_cast<uint8>(other)),
	m_receiverHasInitiative(Diplomat::GetDiplomat(player).GetReceiverHasInitiative(other)),
	m_nextId(Diplomat::GetNextIdValue()),
	m_proposal(Diplomat::GetDiplomat(player).GetMyLastNewProposal(other)),
	m_response(Diplomat::GetDiplomat(player).GetMyLastResponse(other))
{
	// Unsent AI candidates are private and do not represent a negotiation.
	if (m_proposal.id < 0)
	{
		m_proposal = Diplomat::s_badNewProposal;
		m_receiverHasInitiative = false;
		if (Diplomat::GetDiplomat(other).GetMyLastNewProposal(player).id < 0)
			m_response = Diplomat::s_badResponse;
	}
}

void NetDipState::Packetize(uint8 *buf, uint16 &size)
{
	size = 0;
	PUSHID(k_PACKET_DIP_STATE_ID);
	PUSHBYTE(SNAPSHOT_VERSION); // Snapshot format, separate from executable DP/DR messages.
	PUSHBYTE(m_player);
	PUSHBYTE(m_other);
	PUSHBYTE(m_receiverHasInitiative ? 1 : 0);
	PUSHLONG(m_nextId);
	PUSHLONG(m_proposal.id);
	PUSHSHORT(m_proposal.priority);
	PUSHLONG(m_proposal.senderId);
	PUSHLONG(m_proposal.receiverId);
	netdiplomacy_PacketizeProposalData(m_proposal.detail, buf, size);
	PUSHLONG(m_response.id);
	PUSHSHORT(m_response.priority);
	PUSHLONG(m_response.senderId);
	PUSHLONG(m_response.receiverId);
	PUSHLONG(m_response.type);
	netdiplomacy_PacketizeProposalData(m_response.counter, buf, size);
	netdiplomacy_PacketizeThreatData(m_response.threat, buf, size);
	WriteKeys(m_proposal, buf, size);
	WriteKeys(m_response, buf, size);
}

void NetDipState::Unpacketize(uint16 id, uint8 *buf, uint16 size)
{
	// One entry is applied only inside the host's full snapshot.
	const uint16 argumentSize = 1 + 7 * 4 + 8;
	const uint16 proposalDataSize = 2 * (1 + argumentSize) + 1;
	const uint16 minimumSize = 10 + 14 + proposalDataSize + 18 + proposalDataSize + 4 + argumentSize + 6 * 2;
	if (size < minimumSize || !g_network.IsClient() || g_network.ReadyToStart() || !g_network.IsHostId(id)) return;
	uint16 packid, pos = 0;
	uint8 version, initiative;
	PULLID(packid);
	PULLBYTE(version);
	PULLBYTE(m_player);
	PULLBYTE(m_other);
	PULLBYTE(initiative);
	if (packid != k_PACKET_DIP_STATE_ID || version != SNAPSHOT_VERSION || initiative > 1 ||
	    m_player <= 0 || m_player >= k_MAX_PLAYERS || m_other <= 0 || m_other >= k_MAX_PLAYERS ||
	    m_player == m_other || !g_player[m_player] || !g_player[m_other]) return;
	PULLLONG(m_nextId);
	PULLLONG(m_proposal.id);
	PULLSHORT(m_proposal.priority);
	PULLLONG(m_proposal.senderId);
	PULLLONG(m_proposal.receiverId);
	netdiplomacy_UnpacketizeProposalData(m_proposal.detail, buf, pos, size);
	PULLLONG(m_response.id);
	PULLSHORT(m_response.priority);
	PULLLONG(m_response.senderId);
	PULLLONG(m_response.receiverId);
	PULLLONGTYPE(m_response.type, RESPONSE_TYPE);
	netdiplomacy_UnpacketizeProposalData(m_response.counter, buf, pos, size);
	netdiplomacy_UnpacketizeThreatData(m_response.threat, buf, pos, size);
	if (!ReadKeys(m_proposal, buf, pos, size) ||
	    !ReadKeys(m_response, buf, pos, size) || pos != size) return;
	if (m_nextId < 0 || m_proposal.detail.first_type >= PROPOSAL_MAX || m_proposal.detail.second_type >= PROPOSAL_MAX ||
	    m_response.type < RESPONSE_INVALID || m_response.type >= RESPONSE_MAX ||
	    m_response.counter.first_type >= PROPOSAL_MAX || m_response.counter.second_type >= PROPOSAL_MAX ||
	    m_response.threat.type < THREAT_NONE || m_response.threat.type >= THREAT_MAX) return;
	if (m_proposal.id < 0) m_proposal = Diplomat::s_badNewProposal;
	else if (m_proposal.senderId != m_player || m_proposal.receiverId != m_other ||
	         m_proposal.detail.first_type == PROPOSAL_NONE) return;
	if (m_response.type == RESPONSE_INVALID) m_response = Diplomat::s_badResponse;
	else if (!((m_response.senderId == m_player && m_response.receiverId == m_other) ||
	           (m_response.senderId == m_other && m_response.receiverId == m_player))) return;
	Diplomat &diplomat = Diplomat::GetDiplomat(m_player);
	diplomat.SetMyLastNewProposal(m_other, m_proposal);
	diplomat.SetMyLastResponse(m_other, m_response);
	diplomat.SetReceiverHasInitiative(m_other, initiative != 0);
	diplomat.SetNextId(m_nextId);
}

void NetDipResponse::Packetize(uint8 *buf, uint16 &size)
{
	size = 0;
	PUSHID(k_PACKET_DIP_RESPONSE_ID);

	PUSHLONG(m_resp.id);
	PUSHBYTE(m_executor);
	PUSHBYTE(m_otherGuy);
	PUSHSHORT(m_resp.priority);
	PUSHLONG(m_resp.senderId);
	PUSHLONG(m_resp.receiverId);
	PUSHLONG(m_resp.type);
	netdiplomacy_PacketizeProposalData(m_resp.counter, buf, size);
	netdiplomacy_PacketizeThreatData(m_resp.threat, buf, size);
}

void NetDipResponse::Unpacketize(uint16 id, uint8 *buf, uint16 size)
{
	uint16 packid;
	uint16 pos = 0;
	PULLID(packid);
	Assert(packid == k_PACKET_DIP_RESPONSE_ID);

	PULLLONG(m_resp.id);
	PULLBYTE(m_executor);
	PULLBYTE(m_otherGuy);
	PULLSHORT(m_resp.priority);
	PULLLONG(m_resp.senderId);
	PULLLONG(m_resp.receiverId);
	PULLLONGTYPE(m_resp.type, RESPONSE_TYPE);
	netdiplomacy_UnpacketizeProposalData(m_resp.counter, buf, pos, size);
	netdiplomacy_UnpacketizeThreatData(m_resp.threat, buf, pos, size);
	// ctp2-redux: they index the diplomats
	net_PlayerIndex(m_resp.senderId);
	net_PlayerIndex(m_resp.receiverId);
	net_PlayerIndex(m_executor);

	// Completed negotiations clear their last response. A repeated acceptance must not
	// execute the deal again (for example, transfer the same gold a second time).
	const NewProposal &proposal =
		Diplomat::GetDiplomat(m_resp.senderId).GetMyLastNewProposal(m_resp.receiverId);
	if (proposal == Diplomat::s_badNewProposal)
		return;

	// A counteroffer can be accepted by the original proposer.
	const sint32 partner = (m_executor == m_resp.receiverId) ? m_resp.senderId : m_resp.receiverId;
	Diplomat &executor = Diplomat::GetDiplomat(m_executor);
	const Response &curResp = executor.GetMyLastResponse(partner);
	bool execute;
	if(curResp == Diplomat::s_badResponse) {
		DPRINTF(k_DBG_NET, ("Adding new response (%d,%d), id: 0x%lx\n", m_resp.receiverId, m_resp.senderId, m_resp.id));
		execute = true;
	} else if(curResp.id != m_resp.id) {
		DPRINTF(k_DBG_NET, ("Replacing response (%d,%d), old id: 0x%lx, new id: 0x%lx\n",
							m_resp.receiverId, m_resp.senderId, curResp.id, m_resp.id));
		execute = true;
	} else {
		DPRINTF(k_DBG_NET, ("Response IDs match (%d,%d), ID: 0x%lx\n", m_resp.receiverId, m_resp.senderId,
							m_resp.id));
		execute = false;
	}

	executor.SetMyLastResponse(partner, m_resp);
	if(execute) {
		// Clients outside the negotiation also need its effects, such as gold transfers.
		g_network.Block(m_executor);
		g_gevManager->Pause();
		executor.ExecuteResponse(m_resp);
		g_gevManager->Resume();
		g_network.Unblock(m_executor);











	}

}

namespace
{
	// A developed game can have more agreements than one send buffer can hold.
	// Budget each part in bytes, including the header, end marker and
	// trailer. Splitting a snapshot never reorders or applies its entries.
	const size_t k_AGREEMENT_PACKET_BYTES = 8192;
	const size_t k_AGREEMENT_OVERHEAD = 2 + 1 + 2 + 1 + 9;
	const size_t k_AGREEMENT_FIXED_BYTES = 90;
	const size_t k_AGREEMENT_MIN_BYTES = k_AGREEMENT_FIXED_BYTES + 2 * 2;
	const size_t k_AGREEMENTS_PER_PACKET =
		(k_AGREEMENT_PACKET_BYTES - k_AGREEMENT_OVERHEAD) / k_AGREEMENT_MIN_BYTES;
	const uint16 k_AGREEMENT_TRAILER = 0x414d;

	struct AgreementSnapshot
	{
		AgreementSnapshot() : active(false), delta(false), source(0), snapshot(0), nextPart(0) {}
		bool active;
		bool delta;
		std::vector<size_t> changed;
		uint16 source;
		uint32 snapshot;
		uint16 nextPart;
		AgreementMatrix matrix;
	};
	AgreementSnapshot s_agreementSnapshot;

	bool SameAgreement(const ai::Agreement &a, const ai::Agreement &b)
	{
		// Agreement/ProposalData equality deliberately ignores several state fields.
		return a.id == b.id && a.senderId == b.senderId && a.receiverId == b.receiverId &&
			a.start == b.start && a.end == b.end && a.explainStrId == b.explainStrId && a.newsStrId == b.newsStrId &&
			a.proposal.first_type == b.proposal.first_type && a.proposal.second_type == b.proposal.second_type &&
			a.proposal.first_arg == b.proposal.first_arg && a.proposal.second_arg == b.proposal.second_arg &&
			a.proposal.tone == b.proposal.tone;
	}
}

void NetAgreementMatrix::Reset()
{
	s_agreementSnapshot = AgreementSnapshot();
}

void NetAgreementMatrix::AppendPackets(PointerList<Packetizer> &packets, const AgreementMatrix *before)
{
	static uint32 nextSnapshot = 0;
	const sint16 maxPlayers = AgreementMatrix::s_agreements.GetMaxPlayers();
	Assert(maxPlayers >= 0 && maxPlayers <= k_MAX_PLAYERS);
	if (maxPlayers < 0 || maxPlayers > k_MAX_PLAYERS) return;

	const uint32 snapshot = ++nextSnapshot;
	size_t bytes = k_AGREEMENT_OVERHEAD;
	uint16 part = 0;
	NetAgreementMatrix *packet = new NetAgreementMatrix;
	packet->m_maxPlayers = maxPlayers;
	packet->m_snapshot = snapshot;
	packet->m_delta = before != NULL;
	for (uint8 p1 = 0; p1 < maxPlayers; ++p1)
	{
		if (!g_player[p1]) continue;
		for (uint8 p2 = 0; p2 < maxPlayers; ++p2)
		{
			if (!g_player[p2] || p1 == p2) continue;
			for (uint8 prop = PROPOSAL_NONE + 1; prop < PROPOSAL_MAX; ++prop)
			{
				const ai::Agreement &agreement = AgreementMatrix::s_agreements.GetAgreement(p1, p2, static_cast<PROPOSAL_TYPE>(prop));
				if (before)
				{
					const ai::Agreement &old = p1 < before->GetMaxPlayers() && p2 < before->GetMaxPlayers()
						? before->GetAgreement(p1, p2, static_cast<PROPOSAL_TYPE>(prop)) : AgreementMatrix::s_badAgreement;
					if (SameAgreement(agreement, old)) continue;
				}
				else if (agreement == AgreementMatrix::s_badAgreement) continue;
				Entry item = { p1, p2, prop, agreement };
				size_t entryBytes = k_AGREEMENT_FIXED_BYTES;
				DiplomacyArchive::Keys(item.agreement, [&](StringId key)
				{
					entryBytes += 2 + strlen(g_theStringDB->ReferenceKey(key));
				});
				if (bytes + entryBytes > k_AGREEMENT_PACKET_BYTES)
				{
					packets.AddTail(packet);
					bytes = k_AGREEMENT_OVERHEAD;
					packet = new NetAgreementMatrix;
					packet->m_maxPlayers = maxPlayers;
					packet->m_snapshot = snapshot;
					packet->m_part = ++part;
					packet->m_delta = before != NULL;
				}
				bytes += entryBytes;
				packet->m_entries.push_back(item);
			}
		}
	}
	if (before && part == 0 && packet->m_entries.empty())
	{
		delete packet;
		return;
	}
	packet->m_last = true;
	packets.AddTail(packet); // An empty matrix is also a complete snapshot.
}

void NetAgreementMatrix::SendChanges(const AgreementMatrix &before)
{
	PointerList<Packetizer> packets;
	AppendPackets(packets, &before); // Capture every changed entry before sending.
	while (!packets.IsEmpty())
		g_network.QueuePacketToAll(packets.RemoveHead());
}

void NetAgreementMatrix::Packetize(uint8 *buf, uint16 &size)
{
	size = 0;
	PUSHID(k_PACKET_DIP_AGREEMENT_MATRIX_ID);
	PUSHBYTE(SNAPSHOT_VERSION);
	PUSHSHORT(m_maxPlayers);
	Assert(m_entries.size() <= k_AGREEMENTS_PER_PACKET);
	for (size_t i = 0; i < m_entries.size(); ++i)
	{
		Entry &entry = m_entries[i];
		ai::Agreement &ag = entry.agreement;
		PUSHBYTE(entry.player);
		PUSHBYTE(entry.other);
		PUSHBYTE(entry.type);
		PUSHLONG(ag.id);
		PUSHBYTE(static_cast<uint8>(ag.senderId));
		PUSHBYTE(static_cast<uint8>(ag.receiverId));
		PUSHSHORT(ag.start);
		PUSHSHORT(ag.end);
		netdiplomacy_PacketizeProposalData(ag.proposal, buf, size);
		WriteKeys(ag, buf, size);
	}
	PUSHBYTE(END_MARKER);
	PUSHSHORT(k_AGREEMENT_TRAILER);
	PUSHLONG(m_snapshot);
	PUSHSHORT(m_part);
	PUSHBYTE((m_last ? 1 : 0) | (m_delta ? 2 : 0));
}

void NetAgreementMatrix::Unpacketize(uint16 id, uint8 *buf, uint16 size)
{
	uint16 packid, pos = 0;
	sint16 maxPlayers;
	if (size < k_AGREEMENT_OVERHEAD || size > k_AGREEMENT_PACKET_BYTES) { Reset(); return; }
	uint8 version;
	PULLID(packid);
	PULLBYTE(version);
	if (version != SNAPSHOT_VERSION) { Reset(); return; }
	PULLSHORT(maxPlayers);
	if (packid != k_PACKET_DIP_AGREEMENT_MATRIX_ID || maxPlayers < 0 || maxPlayers > k_MAX_PLAYERS)
	{ Reset(); return; }

	std::vector<Entry> entries;
	for (;;)
	{
		if (pos >= size) { Reset(); return; }
		Entry entry;
		PULLBYTE(entry.player);
		if (entry.player == END_MARKER) break;
		if (size - pos < k_AGREEMENT_MIN_BYTES - 1) { Reset(); return; }
		PULLBYTE(entry.other);
		PULLBYTE(entry.type);
		if (entry.player >= maxPlayers || entry.other >= maxPlayers ||
			entry.type <= PROPOSAL_NONE || entry.type >= PROPOSAL_MAX)
		{ Reset(); return; }
		ai::Agreement &ag = entry.agreement;
		PULLLONG(ag.id);
		PULLBYTE(ag.senderId);
		PULLBYTE(ag.receiverId);
		PULLSHORT(ag.start);
		PULLSHORT(ag.end);
		netdiplomacy_UnpacketizeProposalData(ag.proposal, buf, pos, size);
		if (!ReadKeys(ag, buf, pos, size)) { Reset(); return; }
		if (ag.senderId == 0xff && ag.receiverId == 0xff)
			ag = AgreementMatrix::s_badAgreement; // A delta can explicitly delete a slot.
		entries.push_back(entry);
	}

	uint32 snapshot = 0;
	uint16 part = 0;
	uint8 last = 1;
	{
		if (size - pos != 9 || entries.size() > k_AGREEMENTS_PER_PACKET) { Reset(); return; }
		uint16 trailer;
		PULLSHORT(trailer);
		PULLLONG(snapshot);
		PULLSHORT(part);
		PULLBYTE(last);
		if (trailer != k_AGREEMENT_TRAILER || last > 3 ||
			part > k_MAX_PLAYERS * (k_MAX_PLAYERS - 1) * (PROPOSAL_MAX - 1))
		{ Reset(); return; }
	}

	const bool delta = (last & 2) != 0;
	AgreementSnapshot &pending = s_agreementSnapshot;
	if (part == 0)
	{
		Reset();
		pending.active = true;
		pending.delta = delta;
		pending.source = id;
		pending.snapshot = snapshot;
		// A full resync must remove agreements absent from the host, including an empty list.
		// Ordinary updates touch only their changed slots, preserving unrelated local deals.
		pending.matrix.Resize(maxPlayers);
	}
	if (!pending.active || pending.delta != delta || pending.source != id || pending.snapshot != snapshot ||
		pending.nextPart != part || pending.matrix.GetMaxPlayers() != maxPlayers)
	{ Reset(); return; }

	for (size_t i = 0; i < entries.size(); ++i)
	{
		const Entry &entry = entries[i];
		const size_t index = pending.matrix.AgreementIndex(entry.player, entry.other, static_cast<PROPOSAL_TYPE>(entry.type));
		pending.matrix.SetAgreementFast(index, entry.agreement);
		if (delta) pending.changed.push_back(index);
	}
	++pending.nextPart;
	if (last & 1)
	{
		if (delta)
		{
			AgreementMatrix &live = AgreementMatrix::s_agreements;
			if (live.GetMaxPlayers() < maxPlayers) live.Resize(maxPlayers);
			for (size_t i = 0; i < pending.changed.size(); ++i)
			{
				const size_t index = pending.changed[i];
				const sint32 p1 = static_cast<sint32>(index / PROPOSAL_MAX % maxPlayers);
				const sint32 p2 = static_cast<sint32>(index / PROPOSAL_MAX / maxPlayers);
				const PROPOSAL_TYPE type = static_cast<PROPOSAL_TYPE>(index % PROPOSAL_MAX);
				live.SetAgreementFast(live.AgreementIndex(p1, p2, type), pending.matrix.GetAgreement(p1, p2, type));
			}
		}
		else
			AgreementMatrix::s_agreements = pending.matrix;
		for (sint32 player = 0; player < k_MAX_PLAYERS; ++player)
			if (Diplomat::HasDiplomat(player)) Diplomat::GetDiplomat(player).ClearEffectiveRegardCache();
		Reset();
	}
}
