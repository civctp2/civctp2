#include "c3.h"
#include "AchievementTracker.h"
#include "civarchive.h"
#include "player.h"
#include "network.h"
#include "net_info.h"
#include "gamefile.h"
#include "SlicEngine.h"
#include "SlicSegment.h"

extern Player **g_player;

AchievementTracker *g_theAchievementTracker = NULL;

void AchievementTracker::Serialize(CivArchive &archive)
{
	if(archive.IsStoring()) {

	} else {
		if(g_saveFileVersion < 55) {
			archive >> m_achievements;
		}
	}
}

// Modern saves retain message history instead of a separate achievement block.
// Recover the flags before founding another colony or sending a LAN snapshot.
void AchievementTracker::RestoreFromMessages()
{
	if (!g_slicEngine)
		return;

	const char *messages[][2] = {
		{"016SeaCityBuilder", "017SeaCityOthers"},
		// Space colonies require custom rules; retain their legacy achievement too.
		{"014SpaceCityBuilder", "015SpaceCityOthers"}
	};
	for (sint32 achievement = 0; achievement < 2; ++achievement)
	{
		for (sint32 message = 0; message < 2; ++message)
		{
			SlicSegment *segment = g_slicEngine->GetSegment(messages[achievement][message]);
			if (!segment)
				continue;
			for (sint32 player = 0; player < k_MAX_PLAYERS; ++player)
				if (segment->HasBeenShown(player))
				{
					m_achievements |= uint64(1) << achievement;
					break;
				}
		}
	}
}

BOOL AchievementTracker::HasAchieved(sint32 which)
{
	return (m_achievements & ((uint64)1 << (uint64)which)) != 0;
}

void AchievementTracker::AddAchievement(sint32 which)
{
	m_achievements |= (uint64)1 << (uint64)which;
	if(g_network.IsHost()) {
		g_network.Enqueue(new NetInfo(NET_INFO_CODE_ACHIEVEMENTS,
									  (uint32)(m_achievements & 0xffffffff),
									  (uint32)(m_achievements >> 32)));
	}
}
