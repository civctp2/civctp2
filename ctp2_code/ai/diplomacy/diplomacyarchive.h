#ifndef CTP2_DIPLOMACY_ARCHIVE_H
#define CTP2_DIPLOMACY_ARCHIVE_H

#include "civarchive.h"
#include "ArchiveRecord.h"
#include "diplomattypes.h"
#include "StrDB.h"

// Keep the existing record layout for game data. Local StringDB indices
// never leave this process. Each record is followed by its string keys.
// NewProposal and Response can be embedded in a pending LAN negotiation.
namespace DiplomacyArchive
{
	template<class F>
	void Keys(ai::Agreement &a, F visit)
	{
		visit(a.explainStrId);
		visit(a.newsStrId);
	}

	template<class F>
	void Keys(Threat &t, F visit)
	{
		visit(t.explainStrId);
		visit(t.newsStrId);
	}

	template<class F>
	void Keys(AiState &s, F visit)
	{
		visit(s.spyStrId);
		visit(s.adviceStrId);
		visit(s.newsStrId);
	}

	template<class F>
	void Keys(NewProposal &p, F visit)
	{
		visit(p.explainStrId);
		visit(p.adviceStrId);
		visit(p.newsStrId);
	}

	template<class F>
	void Keys(Response &r, F visit)
	{
		visit(r.explainStrId);
		visit(r.adviceStrId);
		visit(r.newsStrId);
	}

	template<class F>
	void Keys(NegotiationEvent &n, F visit)
	{
		Keys(n.proposal, visit);
		Keys(n.response, visit);
		Keys(n.agreement, visit);
		Keys(n.threat, visit);
	}

	// Save nested records at their native offsets, without carrying stack
	// bytes between the enum, the aligned arguments and the trailing keys.
	template<class R>
	void Fields(R &out, const DiplomacyArg &a)
	{
		out.Copy(a.playerId, a.cityId, a.armyId, a.agreementId, a.advanceType,
		         a.unitType, a.pollution, a.gold, a.percent);
	}

	template<class R>
	void Fields(R &out, const ProposalData &p)
	{
		out.Copy(p.first_type, p.second_type, p.tone);
		Fields(out, p.first_arg);
		Fields(out, p.second_arg);
	}

	template<class R>
	void Fields(R &out, const ThreatData &t)
	{
		out.Copy(t.type);
		Fields(out, t.arg);
	}

	template<class R>
	void Fields(R &out, const ai::Agreement &a)
	{
		out.Copy(a.id, a.senderId, a.receiverId, a.start, a.end);
		Fields(out, a.proposal);
	}

	template<class R>
	void Fields(R &out, const Threat &t)
	{
		out.Copy(t.id, t.senderId, t.receiverId, t.start, t.end);
		Fields(out, t.detail);
	}

	template<class R>
	void Fields(R &out, const AiState &s)
	{
		out.Copy(s.priority, s.dbIndex);
	}

	template<class R>
	void Fields(R &out, const NewProposal &p)
	{
		out.Copy(p.id, p.priority, p.senderId, p.receiverId);
		Fields(out, p.detail);
	}

	template<class R>
	void Fields(R &out, const Response &r)
	{
		out.Copy(r.id, r.priority, r.senderId, r.receiverId, r.type);
		Fields(out, r.counter);
		Fields(out, r.threat);
	}

	template<class R>
	void Fields(R &out, const NegotiationEvent &n)
	{
		Fields(out, n.proposal);
		Fields(out, n.response);
		Fields(out, n.agreement);
		Fields(out, n.threat);
		out.Copy(n.round);
	}

	template<class T>
	void Store(CivArchive &archive, T value)
	{
		ArchiveRecord<T> record(value);
		Fields(record, value);
		Keys(value, [&](StringId &id) { record.Set(id, StringId(-1)); });
		archive.Store(record.bytes, sizeof(record.bytes));
		Keys(value, [&](StringId &id) { g_theStringDB->SerializeReference(archive, id); });
	}

	template<class T>
	void Load(CivArchive &archive, T &record)
	{
		archive.Load(reinterpret_cast<uint8 *>(&record), sizeof(record));
		Keys(record, [&](StringId &id) { g_theStringDB->SerializeReference(archive, id); });
	}
}

#endif
