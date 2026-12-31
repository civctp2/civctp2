//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ header file
// Description  : declarations for the Diplomat class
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
// - None
//
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - Marked MS version specific code.
// - Standardised <list> import.
// - Added HotSeat and PBEM human-human diplomacy support. (17-Oct-2007 Martin Gühmann)
// - The player's default strategy is restored after save reloading. (13-Jun-2008 Martin Gühmann)
//
//----------------------------------------------------------------------------

#ifdef HAVE_PRAGMA_ONCE
#pragma once
#endif

#ifndef __DIPLOMAT_H__
#define __DIPLOMAT_H__

//----------------------------------------------------------------------------
// Library dependencies
//----------------------------------------------------------------------------

#include <list>
#include <string>
#include <vector>

//----------------------------------------------------------------------------
// Export overview
//----------------------------------------------------------------------------

class Diplomat;

//----------------------------------------------------------------------------
// Project dependencies
//----------------------------------------------------------------------------

#include "civarchive.h"             // CivArchive
#include "ctp2_inttypes.h"          // sintN, uintN
#include "dbtypes.h"                // StringId
#include "DiplomacyRecord.h"        // DiplomacyRecord
#include "diplomattypes.h"          // ai, AiState, Motivation, Threat, etc.
#include "Foreigner.h"              // Foreigner
#include "PersonalityRecord.h"      // PersonalityRecord
#include "player.h"                 // PLAYER_INDEX, k_MAX_PLAYERS
#include "SlicContext.h"            // SlicContext
#include "StrategyRecord.h"         // StrategyRecord
#include "Unit.h"                   // Unit

//----------------------------------------------------------------------------
// Class declarations
//----------------------------------------------------------------------------

class Diplomat
{
public:

	typedef std::list<Motivation> MotivationList;
	typedef std::vector<MotivationList::iterator> MotivationVector;
	typedef std::vector<AiState> AiStateVector;
	typedef std::vector<Foreigner> ForeignerVector;
	typedef std::list<Threat> ThreatList;
	typedef std::vector<DiplomacyRecord> DiplomacyRecordVector;
	typedef std::vector<Diplomat> DiplomatVector;
	typedef std::list<AiState> AiStateList;
	typedef std::list<std::pair<sint32, Unit> > NukeTargetList;
	typedef std::vector<bool> BoolVector;

	static AiState s_badAiState;
	static Threat s_badThreat;
	static Response s_badResponse;
	static NewProposal s_badNewProposal;

	// Counts of proposals by first type, for the benchmark log: considered
	// (a handler offered it), sent (chosen and made) and agreed.
	enum { STAT_CONSIDERED, STAT_SENT, STAT_AGREED, STAT_MAX };
	static sint32 s_proposalStats[PROPOSAL_MAX][STAT_MAX];

	// How AIs answered peace offers (PeaceTreaty_ProposalResponseEvent),
	// for the benchmark log.
	enum { PEACE_NO_PRIORITY, PEACE_LOW_REGARD, PEACE_HOT_ATTACK, PEACE_COLD_ATTACK,
	       PEACE_LOW_TRUST, PEACE_DESIRE_WAR, PEACE_INCURSION, PEACE_ACCEPT,
	       PEACE_ACCEPT_OUTMATCHED, PEACE_MAX };
	static sint32 s_peaceAnswers[PEACE_MAX];
	static Motivation s_badMotivation;
	static ai::Agreement s_badAgreement;

	static sint32 s_proposalTypeToElemIndex[PROPOSAL_MAX];

	static Diplomat & GetDiplomat(const size_t & playerId);
	static bool HasDiplomat(const size_t & playerId);

	static void ResizeAll(const size_t & newMaxPlayers);

	static void CleanupAll();

	static void InitializeAll();

	static void LoadAll(CivArchive & archive);

	static void SaveAll(CivArchive & archive);

	static void DebugStatusAll();

	static void AddDiplomacyArgToSlicContext(SlicContext & sc, const DiplomacyArg & dip_arg);

	static void ExecuteDelayedNegotiations(const sint32 receiverID);

	sint32 GetNextId();
	static sint32 GetNextIdValue() { return s_nextId; }

	void SetNextId(const sint32 & id);

	Diplomat();
	Diplomat(Diplomat const & a_Original);
	~Diplomat();

	Diplomat const & operator = (Diplomat const & a_Original);

	void Resize(const size_t & newMaxPlayers);

	void Load(CivArchive & archive);

	void Save(CivArchive & archive) const;

	void Cleanup();

	void Initialize();

	void InitForeigner(const size_t & foreigner);

	void DebugStatus(const PLAYER_INDEX & foreignerId = -1) const;

	void LogDebugStatus(const PLAYER_INDEX & foreignerId = -1) const;

	void SetPlayerId(const PLAYER_INDEX &playerId);

	PLAYER_INDEX GetPlayerId() const;

	void SetPersonalityName(const char *personality_name);

	std::string GetPersonalityName() const;

	const PersonalityRecord *GetPersonality() const;

	bool GetReceiverHasInitiative(const PLAYER_INDEX & foreignerId) const;

	void SetReceiverHasInitiative(const PLAYER_INDEX & foreignerId, const bool & hasInitiative);

	void BeginTurn();

	void LogRegardEvent( const PLAYER_INDEX & foreignerId,
						 const sint32 & regardDelta,
						 const REGARD_EVENT_TYPE & type,
						 const StringId & explain,
						 const sint16 duration = -1);

	void ViolateWithdrawal(PLAYER_INDEX unitOwner, bool incursion = false, const char *cause = "notice");
	void LogViolationEvent(const PLAYER_INDEX foreignerId, const PROPOSAL_TYPE proposal_type, const char *cause = "auto");

	const ai::Regard GetPublicRegard( const PLAYER_INDEX & foreignerId,
									  const REGARD_EVENT_TYPE & type = REGARD_EVENT_ALL ) const;

	StringId ExplainRegard( const PLAYER_INDEX & foreignerId,
						  const REGARD_EVENT_TYPE & type = REGARD_EVENT_ALL ) const;

	const ai::Regard GetEffectiveRegard( const PLAYER_INDEX & foreignerId) const;

	static void ApplyGlobalTrustChange(const PLAYER_INDEX & foreignerId, const ai::Regard &trust_delta, const MBCHAR *reason = NULL);

	void ApplyTrustChange(const PLAYER_INDEX & foreignerId, const ai::Regard &trust_delta,  const MBCHAR *reason = NULL);

	const ai::Regard GetTrust(const PLAYER_INDEX & foreignerId) const;

	void SetTrust(const PLAYER_INDEX & foreignerId, const ai::Regard &trust);

	ai::Regard GetBaseRegard(const PLAYER_INDEX foreignerId) const;

	void RecomputeRegard();

	// Balance of power: finds the strongest player this player knows and,
	// if it runs away from the rest, makes this player like it less and
	// like the others who know it more (Foreigner effective regard).
	void UpdatePowerBalance();

	// The runaway leader this player fears (PLAYER_UNASSIGNED if none) and
	// how much, 0 to 1. Not saved: set again at the start of each turn.
	PLAYER_INDEX GetPowerLeader() const { return m_powerLeader; }
	double GetPowerThreat() const { return m_powerThreat; }

	// Whether foreignerId shares the fear of the runaway leader: it is not
	// the leader, and knows it.
	bool SharesPowerThreat(const PLAYER_INDEX foreignerId) const;

	// Whether this player and foreignerId are both at war with the same
	// third player (the enemy of my enemy), and not at war with each other.
	bool SharesEnemyWith(const PLAYER_INDEX foreignerId) const;

	// Whether some player this player has met shares an enemy with it.
	bool HasCoBelligerent() const;

	void UpdateRegard(const PLAYER_INDEX foreignerId);

	sint32 AddAgreement(const PLAYER_INDEX & foreignerId);

	void EnactStopPiracy(const PLAYER_INDEX victimId, const PLAYER_INDEX pirateId);

	bool CanAfford( const PLAYER_INDEX senderId,
					const PLAYER_INDEX receiverId,
					const ProposalData & proposal ) const;

	bool Execute_Agreement(const ai::Agreement & agreement);

	void DeclareWar(const PLAYER_INDEX foreginerId);

	void SetEmbargo(const PLAYER_INDEX foreignerId, const bool state);

	bool GetEmbargo(const PLAYER_INDEX foreignerId) const;

	void AddRejection(const PLAYER_INDEX & foreignerId);

	const Threat & GetThreatById(const sint32 & id) const;

	void RemoveThreatById(const sint32 & id);

	sint32 AddThreat(const PLAYER_INDEX & foreignerId);

	const ThreatList & GetThreatList() const;

	bool ExecuteThreat(const Threat & threat);

	bool HasThreat(const PLAYER_INDEX & foreignerId,
				   const THREAT_TYPE type,
				   Threat & threat) const;

	bool ComputeThreatResponse(const PLAYER_INDEX foreignerId, Response & threat_response) const;

	bool GetAgreementToBreak(const PLAYER_INDEX foreignerId, ai::Agreement & pact) const;

	void ConsiderResponse( const PLAYER_INDEX & senderId,
						   const Response & response );

	void ConsiderResponse( const PLAYER_INDEX senderId,
						   const RESPONSE_TYPE response_type,
						   const sint32 priority);

	void ConsiderCounterResponse( const PLAYER_INDEX senderId,
								  const PROPOSAL_TYPE counterProposalType,
								  const DiplomacyArg & argument,
								  const sint32 priority,
								  const DIPLOMATIC_TONE tone);

	const Response & GetMyLastResponse(const PLAYER_INDEX & foreignId) const;

	void SetMyLastResponse( const PLAYER_INDEX & foreignId,
							const Response & response );

	void ExecuteResponse( const PLAYER_INDEX sender,
						  const PLAYER_INDEX receiver );

	// Why this player turns down a human sender's proposal, for the response
	// window only. Not saved, and never read by the AI. Notes from a robot
	// sender are ignored; the first note for a proposal wins.
	void NoteRejectReason(const PLAYER_INDEX sender, const MBCHAR * reasonName);

	// The noted reason (if useNoted), else one from regard, else a generic one.
	StringId ExplainRejection(const PLAYER_INDEX sender, const bool useNoted = true) const;

	const Response & GetResponsePending(const PLAYER_INDEX foreignerId) const;

	const Response & GetResponse(const PLAYER_INDEX foreignerId) const;

	void ExecuteResponse(const Response & response, bool runAI = true);

	void ConsiderMotivation(const Motivation & motivation);

	size_t GetMotivationCount() const;

	void SortMotivations();

	const Motivation & GetCurrentMotivation() const;

	StringId GetDiplomacyAdvice(SlicContext & sc, const PLAYER_INDEX & foreignerId = -1) const;

	void ContinueDiplomacy( const PLAYER_INDEX & foreignerId );


	bool StartNegotiations(const PLAYER_INDEX hotseat_foreignerId = -1);

	bool InvalidNewProposal(const PLAYER_INDEX & foreignerId, const DiplomacyProposalRecord *rec) const;

	void ChooseNewProposal( const PLAYER_INDEX & foreignerId );

	void ConsiderNewProposal( const PLAYER_INDEX & foreignerId,
							  const NewProposal & newProposal );

	const NewProposal & GetMyLastNewProposal(const PLAYER_INDEX & foreignId) const;

	void SetMyLastNewProposal( const PLAYER_INDEX & foreignId,
							   const NewProposal & newProposal );

	void ExecuteNewProposal     (const NewProposal  & proposal);

	// Fires a one-sided gift proposal (no counter-request) straight to
	// receiver, bypassing this player's own per-turn motivation cycle -
	// for a system-triggered gift (e.g. CityData::Revolt's excess-city
	// handoff under WONDER_EGALITARIAN_ACT) that was never chosen via a
	// Motivation this round. Keeps m_outstandingProposals balanced the
	// same way ChooseNewProposal does for a normal round, since
	// ContinueDiplomacy always decrements it once the response is in.
	void ExecuteSimpleGiftProposal(const PLAYER_INDEX & receiver,
	                               const PROPOSAL_TYPE giftType,
	                               const DiplomacyArg & giftArg);
	void ExecuteNewProposal     (const PLAYER_INDEX & receiver);
	void ExecuteEventNewProposal(const PLAYER_INDEX & receiver);

	void SetMyLastNegotiatedProposal( const PLAYER_INDEX & foreignerId, const ProposalData & data, const RESPONSE_TYPE & response );

	RESPONSE_TYPE GetMyLastNegotiatedProposal( const PLAYER_INDEX & foreignerId, ProposalData & data ) const;

	bool GetNewProposalTimeout( const NewProposal & newProposal,
								const sint16 timeout_period = 20) const;

	const NegotiationEventList & GetNegotiationEvents( const PLAYER_INDEX & foreignerId ) const;

	sint32 GetNewProposalPriority(const PLAYER_INDEX foreignerId,
								  const PROPOSAL_TYPE proposalType ) const;

	sint32 GetAcceptPriority(const PLAYER_INDEX foreignerId,
							 const PROPOSAL_TYPE proposalType ) const;

	sint32 GetRejectPriority(const PLAYER_INDEX foreignerId,
							 const PROPOSAL_TYPE proposalType ) const;

	sint32 GetSenderRegardResult(const PLAYER_INDEX foreignerId,
								 const PROPOSAL_TYPE proposalType ) const;

	sint32 GetReceiverRegardResult(const PLAYER_INDEX foreignerId,
					 			   const PROPOSAL_TYPE proposalType ) const;

	sint32 GetViolationRegardCost(const PLAYER_INDEX foreignerId,
					 			  const PROPOSAL_TYPE proposalType ) const;

	sint32 GetViolationTrustCost(const PLAYER_INDEX foreignerId,
					 			 const PROPOSAL_TYPE proposalType ) const;

	const NewProposal & GetNewProposalPending(const PLAYER_INDEX foreignerId) const;

	const NewProposal & GetNewProposalAdvice(const PLAYER_INDEX foreignerId) const;

	void InitStrategicState();

	void NextStrategicState();

	void ConsiderStrategicState( const AiState & state );

	void SetStrategy(const sint32 index);

	void ComputeCurrentStrategy();

	const StrategyRecord & GetCurrentStrategy() const;

	void InitDiplomaticState( const PLAYER_INDEX & foreignerId );

	void NextDiplomaticState( const PLAYER_INDEX & foreignerId );

	void ConsiderDiplomaticState( const PLAYER_INDEX & foreignerId, const AiState & state );

	const AiState & GetBestDiplomaticState() const;
	void ClearBestDiplomaticState();

	const AiState & GetCurrentDiplomaticState( const PLAYER_INDEX & foreignerId ) const;

	void ChangeDiplomacy(const PLAYER_INDEX & foreignerId, const sint32 index);

	void SetDiplomaticState(const PLAYER_INDEX & foreignerId, const AiState & newState );

	const DiplomacyRecord & GetCurrentDiplomacy(const PLAYER_INDEX & foreignerId) const;

	sint32 GetNextAdvance() const;

	sint32 GetDesiredAdvanceFrom( const PLAYER_INDEX & foreignerId, const sint32 min_cost, const sint32 max_cost ) const;

	sint32 GetStopResearchingAdvance( const PLAYER_INDEX & foreignerId) const;

	sint32 GetNextKeyAdvance() const;

	StringId GetScienceAdvice(SlicContext & sc, StringId & advance_advice);

	sint32 GetTradeFrom(const PLAYER_INDEX &foreignId) const;

	sint32 GetTributeFrom(const PLAYER_INDEX &foreignId) const;

	sint32 GetGoldSurplusPercent() const;

	bool CanBuySurplus(const PLAYER_INDEX &foreignId) const;

	sint32 GetAdvanceLevelPercent(const PLAYER_INDEX &foreignId) const;

	sint32 AtWarCount() const;

	sint32 EffectiveAtWarCount() const;

	bool TestPublicRegard(const PLAYER_INDEX & foreignerId, const ai::Regard & test_regard) const;

	bool TestEffectiveRegard(const PLAYER_INDEX & foreignerId, const ai::Regard & test_regard) const;

	bool TestAlliedRegard(const PLAYER_INDEX & foreignerId) const;

	bool GetBorderIncursionBy(const PLAYER_INDEX & foreignerId) const;

	void SetBorderIncursionBy(const PLAYER_INDEX & foreignerId);

	void SetBorderPulloutBy(const PLAYER_INDEX & foreignerId);

	sint32 GetLastBorderIncursionBy(const PLAYER_INDEX & foreignerId) const;

	sint8 GetFriendCount() const;

	sint8 GetEnemyCount() const;

	sint32 GetFriendPower() const;

	sint32 GetEnemyThreat() const;

	bool GetTradeRoutePiracyRisk(const Unit & source_city, const Unit & dest_city) const;

	bool GetTradeRoutePiracyRisk(const PLAYER_INDEX foreignerId) const;

	void AddNewNegotiationEvent(const PLAYER_INDEX foreignerId, const NegotiationEvent &negotiation_event);

	uint32 GetIncursionPermission() const;

	bool IncursionPermission(const PLAYER_INDEX foreignerId) const;

	void SetHotwarAttack(const PLAYER_INDEX foreignerId, const sint16 last_hot_war_attack);

	sint32 GetLastHotwarAttack(const PLAYER_INDEX foreignerId) const;

	void SetColdwarAttack(const PLAYER_INDEX foreignerId, const sint16 last_cold_war_attack);

	sint32 GetLastColdwarAttack(const PLAYER_INDEX foreignerId) const;

	PLAYER_INDEX ComputeNuclearLaunchTarget();

	PLAYER_INDEX GetNuclearLaunchTarget() const;

	void TargetNuclearAttack(const PLAYER_INDEX foreignerId, const bool launch_now);

	bool HasWarOrDesiresPreemptivelyWith(const PLAYER_INDEX foreignerId) const;
	bool DesireWarWith(const PLAYER_INDEX foreignerId) const;

	bool ComputeDesireWarWith(const PLAYER_INDEX foreignerId) const;

	void ComputeIncursionPermission();

	bool IsBestHotwarEnemy(const PLAYER_INDEX foreignerId) const;
	sint32 GetWeakestEnemy() const;

	bool CanFormAlliance(const PLAYER_INDEX foreignerId);

	bool CanExtortCityFrom(const PLAYER_INDEX foreginerId, const sint32 max_value, Unit & city) const;

	void ThrowParty(const PLAYER_INDEX foreignerId);

	bool ReadyToParty() const;

	bool ShouldEscortSettlers() const;

	bool FearNukesFrom(const PLAYER_INDEX foreignerId) const;

	bool FearNanoAttackFrom(const PLAYER_INDEX foreignerId) const;

	bool HasLaunchedNukes() const;

	bool HasLaunchedNanoAttack() const;

	void SetHasLaunchedNukes(const bool val);

	void HasLaunchedNanoAttack(const bool val);

	void SendGreeting(const PLAYER_INDEX & foreignerId);

	void ClearInitiatives();

	bool FirstTurnOfWar() const;

	void ClearEffectiveRegardCache();

	void SetDefaultStrategy();

	bool HasUnitsInOurTerritory(sint32 foreignerId) const;

private:
	bool HasPendingNegotiation(const PLAYER_INDEX foreignerId) const;


	static sint32 s_nextId;
	static Diplomat::DiplomatVector s_theDiplomats;

	void UpdateAttributes();

	void MergeStrategy(const sint32 index);

	void Execute_Proposal( const PLAYER_INDEX & sender,
						   const PLAYER_INDEX & receiver,
						   const PROPOSAL_TYPE & type,
						   const DiplomacyArg & argument );

	void ComputeTradeRoutePiracyRisk();

	bool LaunchNuclearAttackOnCity(const Unit & city);

	void ComputeNukeTargets(NukeTargetList & city_list, const PLAYER_INDEX targetId) const;

	void DisbandNuclearWeapons(const double percent);

	void DisbandBioWeapons(const double percent);

	void DisbandNanoWeapons(const double percent);

	void ExecutePersistantAgreements();

	PLAYER_INDEX m_playerId;
	std::string m_personalityName;
	const PersonalityRecord *m_personality;

	MotivationList m_motivations;

	MotivationVector m_lastMotivation;

	AiStateVector m_diplomaticStates;

	AiStateList m_bestStrategicStates;

	AiState m_bestDiplomaticState;

	StrategyRecord m_strategy;

	DiplomacyRecordVector m_diplomacy;

	ForeignerVector m_foreigners;

	ThreatList m_threats;

	sint8 m_friendCount;
	sint8 m_enemyCount;
	sint32 m_friendPower;
	sint32 m_enemyThreat;
	PLAYER_INDEX m_powerLeader;
	double m_powerThreat;

	uint32 m_incursionPermission;

	sint8 m_outstandingProposals;

	sint16 m_diplomcyVictoryCompleteTurn;

	PLAYER_INDEX m_nuclearAttackTarget;

	sint16 m_lastParty;

	bool m_launchedNukes;
	bool m_launchedNanoAttack;

	bool ComputeEffectiveRegard(const PLAYER_INDEX & foreignerId, const ai::Regard & test_regard) const;

	struct cEffectiveRegardEntry
	{
	public:
		cEffectiveRegardEntry() {m_round=-666;}
		int m_round;
		uint32 m_bits;

		int RegardToIndex(int regard) {return (regard>>6);}
	};

	mutable cEffectiveRegardEntry m_effectiveRegardCache[k_MAX_PLAYERS];
};

#endif // __DIPLOMAT_H__
