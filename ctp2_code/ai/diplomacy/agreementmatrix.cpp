//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Matrix of all diplomatic agreements between players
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
// _DEBUG
// - Generate debug version when set.
//
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - Input checks corrected, preventing a crash to desktop.
// - Made some sizes unsigned, to allow more than 28 players.
// - Standardised min/max usage.
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "AgreementMatrix.h"

#include <vector>

#include "civarchive.h"
#include "player.h"

#include "diplomacyutil.h"
#include "DiplomacyProposalRecord.h"
#include "newturncount.h"
#include "ctpai.h"
#include "MoveFlags.h"
#include "Diplomat.h"
#include "radarmap.h"
#include "SelItem.h"
#include "network.h"

ai::Agreement       AgreementMatrix::s_badAgreement;
AgreementMatrix     AgreementMatrix::s_agreements;

AgreementMatrix::AgreementMatrix()
:
	m_agreements    (),
	m_maxPlayers    (0)
{
}

void AgreementMatrix::Resize(const PLAYER_INDEX & newMaxPlayers)
{
	// Just make sure that we can rely on testing against m_maxPlayers to have
	// a valid index in g_player.
	Assert(newMaxPlayers <= k_MAX_PLAYERS);
	m_maxPlayers = std::min<sint16>(static_cast<sint16>(newMaxPlayers), k_MAX_PLAYERS);

	AgreementVector	old_agreements;
	m_agreements.swap(old_agreements);

	if (m_maxPlayers > 0)
	{
		m_agreements.resize(m_maxPlayers * m_maxPlayers * PROPOSAL_MAX, s_badAgreement);

		for (size_t index = 0; index < old_agreements.size(); ++index)
		{
			PLAYER_INDEX const	senderId	= old_agreements[index].senderId;
			PLAYER_INDEX const	receiverId	= old_agreements[index].receiverId;

			if (senderId >= 0 && senderId < m_maxPlayers &&
				receiverId >= 0 && receiverId < m_maxPlayers &&
				g_player[senderId] && !g_player[senderId]->IsDead() &&
				g_player[receiverId] && !g_player[receiverId]->IsDead())
			{

				SetAgreement(old_agreements[index], NULL);
			}
		}
	}
}

void AgreementMatrix::Load(CivArchive & archive)
{
	archive >> m_maxPlayers;

	uint16	count;
	archive >> count;
	m_agreements.resize(count);

	for (size_t i = 0; i < count; ++i)
	{
		archive.Load(reinterpret_cast<uint8 *>(&(m_agreements[i])),
					 sizeof(ai::Agreement)
					);
	}
}

void AgreementMatrix::Save(CivArchive & archive) const
{
	archive << m_maxPlayers;

	Assert(m_agreements.size() < 0x10000);	// Report when it is too large.
	archive << static_cast<uint16>(m_agreements.size());

	for (size_t i = 0; i < m_agreements.size(); ++i)
	{
		archive.Store((uint8 *) &(m_agreements[i]), sizeof(ai::Agreement));
	}
}

const ai::Agreement & AgreementMatrix::GetAgreement( const PLAYER_INDEX sender_player,
													 const PLAYER_INDEX receiver_player,
													 const PROPOSAL_TYPE type ) const
{
	size_t const index = AgreementIndex(sender_player, receiver_player, type);

#ifdef _DEBUG
	Assert(index < m_agreements.size());
	ai::Agreement agreement = m_agreements[ index ];
	if (agreement != AgreementMatrix::s_badAgreement)
	{
		if ((agreement.receiverId != receiver_player && agreement.receiverId != sender_player) ||
		    (agreement.senderId != sender_player && agreement.senderId != receiver_player))
		{

			return AgreementMatrix::s_badAgreement;
		}
	}
#endif // _DEBUG

	return m_agreements[ index ];
}

sint16 AgreementMatrix::GetAgreementDuration( const PLAYER_INDEX sender_player,
											  const PLAYER_INDEX receiver_player,
											  const PROPOSAL_TYPE type ) const
{
	const ai::Agreement & agreement = GetAgreement(sender_player, receiver_player, type);

	if (agreement.start == -1 || agreement.end != -1)
		return -1;

	return (NewTurnCount::GetCurrentRound() - agreement.start);
}

void AgreementMatrix::SetAgreement(const ai::Agreement &agreement, const char *cause)
{
	if (agreement == AgreementMatrix::s_badAgreement)
		return;

	size_t const firstAgreementIndex =
        AgreementIndex(agreement.senderId,
                       agreement.receiverId,
                       agreement.proposal.first_type
                      );

	Assert(firstAgreementIndex < m_agreements.size());
	LogWithdrawal(firstAgreementIndex, agreement, cause);
	m_agreements[firstAgreementIndex] = agreement;

#ifdef _DEBUG
	if (agreement != GetAgreement(agreement.senderId, agreement.receiverId, agreement.proposal.first_type))
	{
		Assert(0);
	}
#endif

	PROPOSAL_TYPE   reciprocalType    = agreement.proposal.first_type;
	sint32          reciprocalDBIndex;

	if (diplomacyutil_GetRecord(agreement.proposal.first_type)->GetReciprocalIndex(reciprocalDBIndex)) {
		reciprocalType = diplomacyutil_GetProposalType(reciprocalDBIndex);
	}

	size_t const    firstReciprocalIndex =
        AgreementIndex(agreement.receiverId,
                       agreement.senderId,
                       reciprocalType
                      );

	Assert(firstReciprocalIndex < m_agreements.size());
	LogWithdrawal(firstReciprocalIndex, agreement, cause);
	m_agreements[firstReciprocalIndex] = agreement;

#ifdef _DEBUG
	if (agreement != GetAgreement(agreement.receiverId, agreement.senderId, reciprocalType))
	{
		Assert(0);
	}
#endif

	if (agreement.proposal.second_type != PROPOSAL_NONE)
	{
		size_t const secondAgreementIndex =
            AgreementIndex(agreement.senderId,
                           agreement.receiverId,
                           agreement.proposal.second_type
                           );

		Assert(secondAgreementIndex < m_agreements.size());
		LogWithdrawal(secondAgreementIndex, agreement, cause);
		m_agreements[secondAgreementIndex] = agreement;

#ifdef _DEBUG
		if (agreement != GetAgreement(agreement.senderId, agreement.receiverId, agreement.proposal.second_type))
		{
			Assert(0);
		}
#endif

		if(diplomacyutil_GetRecord(agreement.proposal.second_type)->GetReciprocalIndex(reciprocalDBIndex)) {
			reciprocalType = diplomacyutil_GetProposalType(reciprocalDBIndex);
		}
		else
		{
			reciprocalType = agreement.proposal.second_type;
		}

		size_t const secondReciprocalIndex =
            AgreementIndex(agreement.receiverId,
                           agreement.senderId,
                           reciprocalType
                          );

		Assert(secondReciprocalIndex < m_agreements.size());
		LogWithdrawal(secondReciprocalIndex, agreement, cause);
		m_agreements[secondReciprocalIndex] = agreement;

#ifdef _DEBUG
		if (agreement != GetAgreement(agreement.receiverId, agreement.senderId, reciprocalType))
		{
			Assert(0);
		}
#endif

	}
	if(g_radarMap->IsDisplayRelations())
		g_radarMap->Update();
}




//----------------------------------------------------------------------------
//
// Name       : AgreementMatrix::HasAgreement
//
// Description: Test whether 2 players have the indicated agreement.
//
// Parameters : sender_player	: initiator of the agreement
//				receiver_player	: responder to the agreement
//				type			: type of the agreement
//
// Globals    : g_player		: all players in the game
//
// Returns    : -
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
bool AgreementMatrix::HasAgreement(const PLAYER_INDEX & sender_player,
								   const PLAYER_INDEX & receiver_player,
								   const PROPOSAL_TYPE type) const
{
	Assert(sender_player < m_maxPlayers);
	Assert(sender_player >= 0);

	if ((sender_player >= m_maxPlayers)  || (sender_player < 0))
	{
		return false;
	}

	Assert(receiver_player < m_maxPlayers);
	Assert(receiver_player >= 0);

	if ((receiver_player >= m_maxPlayers) || (receiver_player < 0))
	{
		return false;
	}

	Player *player_ptr = g_player[sender_player];
	Assert(player_ptr != NULL);

	if (player_ptr == NULL)
		return false;

	const ai::Agreement & agreement = GetAgreement(sender_player, receiver_player, type);

	if (agreement.start == -1)
		return false;

	// A finite end records a cancellation, not a scheduled expiration.
	// Another player can have a lower round after a handoff or save load.
	return agreement.end == -1;
}

bool AgreementMatrix::HasAgreement(const PLAYER_INDEX & sender_player,
								   const PROPOSAL_TYPE type) const
{
	for (PLAYER_INDEX foreignerId = 0; foreignerId < CtpAi::s_maxPlayers; foreignerId++)
	{
		if (HasAgreement(sender_player, foreignerId, type))
			return true;
	}
	return false;
}

void AgreementMatrix::CancelAgreement(const PLAYER_INDEX & sender_player,
									  const PLAYER_INDEX & receiver_player,
									  const PROPOSAL_TYPE type, const char *cause)
{
	ai::Agreement agreement =
		GetAgreement(sender_player, receiver_player, type);

	agreement.end = NewTurnCount::GetCurrentRound();

	SetAgreement(agreement, cause);

	agreement =
		GetAgreement(receiver_player, sender_player, type);

	agreement.end = NewTurnCount::GetCurrentRound();

	SetAgreement(agreement, cause);
}

void AgreementMatrix::BreakAgreements(const PLAYER_INDEX & sender_player, const PLAYER_INDEX & foreign_player)
{
	Diplomat & foreign_diplomat = Diplomat::GetDiplomat(foreign_player);

	if (HasAgreement(sender_player, foreign_player, PROPOSAL_TREATY_CEASEFIRE))
	{
		CancelAgreement(sender_player, foreign_player, PROPOSAL_TREATY_CEASEFIRE);
		foreign_diplomat.LogViolationEvent(sender_player, PROPOSAL_TREATY_CEASEFIRE);
	}

	if (HasAgreement(sender_player, foreign_player, PROPOSAL_TREATY_PEACE))
	{
		CancelAgreement(sender_player, foreign_player, PROPOSAL_TREATY_PEACE);
		foreign_diplomat.LogViolationEvent(sender_player, PROPOSAL_TREATY_PEACE);
	}

	if (HasAgreement(sender_player, foreign_player, PROPOSAL_TREATY_TRADE_PACT))
	{
		CancelAgreement(sender_player, foreign_player, PROPOSAL_TREATY_TRADE_PACT);
		foreign_diplomat.LogViolationEvent(sender_player, PROPOSAL_TREATY_TRADE_PACT);
	}

	if (HasAgreement(sender_player, foreign_player, PROPOSAL_TREATY_RESEARCH_PACT))
	{
		CancelAgreement(sender_player, foreign_player, PROPOSAL_TREATY_RESEARCH_PACT);
		foreign_diplomat.LogViolationEvent(sender_player, PROPOSAL_TREATY_RESEARCH_PACT);
	}

	if (HasAgreement(sender_player, foreign_player, PROPOSAL_TREATY_MILITARY_PACT))
	{
		CancelAgreement(sender_player, foreign_player, PROPOSAL_TREATY_MILITARY_PACT);
		foreign_diplomat.LogViolationEvent(sender_player, PROPOSAL_TREATY_MILITARY_PACT);
	}

	if (HasAgreement(sender_player, foreign_player, PROPOSAL_TREATY_ALLIANCE))
	{
		CancelAgreement(sender_player, foreign_player, PROPOSAL_TREATY_ALLIANCE);
		foreign_diplomat.LogViolationEvent(sender_player, PROPOSAL_TREATY_ALLIANCE);
	}
}

sint32 AgreementMatrix::TurnsSinceLastWar(const PLAYER_INDEX & player,
										  const PLAYER_INDEX & foreigner) const
{

	if (HasAgreement(player, foreigner, PROPOSAL_TREATY_DECLARE_WAR))
		return 0;

	const ai::Agreement & last_war =
		GetAgreement(player, foreigner, PROPOSAL_TREATY_DECLARE_WAR);

	if (last_war.start == -1)
		return -1;

	return (NewTurnCount::GetCurrentRound() - last_war.end);
}

sint32 AgreementMatrix::TurnsAtWar(const PLAYER_INDEX & player,
											const PLAYER_INDEX & foreigner) const
{

	if (HasAgreement(player, foreigner, PROPOSAL_TREATY_PEACE))
		return -1;

	if (HasAgreement(player, foreigner, PROPOSAL_TREATY_CEASEFIRE))
		return -1;

	const ai::Agreement & last_war =
		GetAgreement(player, foreigner, PROPOSAL_TREATY_DECLARE_WAR);

	if (!HasAgreement(player, foreigner, PROPOSAL_TREATY_DECLARE_WAR))
		return -1;

	if (last_war.start == -1)
		return -1;


	// HasAgreement already rejects cancelled wars.

	return (NewTurnCount::GetCurrentRound() - last_war.start);
}

void AgreementMatrix::LogWithdrawal(size_t index, const ai::Agreement &next, const char *cause) const
{
	// A treaty has mirrored slots. Only trace the request in the live matrix, never a rebuild.
	if (!cause || this != &s_agreements || index % PROPOSAL_MAX != PROPOSAL_REQUEST_WITHDRAW_TROOPS ||
	    !g_network.IsActive())
		return;

	const ai::Agreement &prev = m_agreements[index];
	const bool wasActive = prev.start != -1 && prev.end == -1;
	const bool active = next.start != -1 && next.end == -1;
	if (wasActive == active && (!active || prev.start == next.start))
		return;

	const sint32 border = static_cast<sint32>(index / PROPOSAL_MAX % m_maxPlayers);
	const sint32 owner = static_cast<sint32>(index / PROPOSAL_MAX / m_maxPlayers);
	if (g_network.IsHost() || g_network.GetPlayerIndex() == owner || g_network.GetPlayerIndex() == border)
		g_network.LogEvent("withdraw", owner, "%s border=%d since=%d via=%s", active ? "signed" : "ended",
		                  border, active ? next.start : prev.start, cause);
}

void AgreementMatrix::SetAgreementFast(size_t index, const ai::Agreement &agreement)
{
	Assert(index < m_agreements.size());
	if (index < m_agreements.size())
    {
		LogWithdrawal(index, agreement, "delta");
		m_agreements[index] = agreement;
	}
}

void AgreementMatrix::ClearAgreementsInvolving(const PLAYER_INDEX playerId)
{
	for (size_t i = 0; i < m_agreements.size(); i++)
	{
		if ((m_agreements[i].senderId == playerId) ||
			(m_agreements[i].receiverId == playerId))
		{
			LogWithdrawal(i, s_badAgreement, "eliminated");
			m_agreements[i] = s_badAgreement;
		}
	}
}

void AgreementMatrix::Cleanup()
{
	AgreementVector().swap(s_agreements.m_agreements);
}
