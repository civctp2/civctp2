#include "c3.h"
#include "AchievementTracker.h"
#include "civarchive.h"
#include "player.h"
#include "network.h"
#include "net_info.h"
#include "gamefile.h"
#include "World.h"
#include "SlicEngine.h"
#include "SlicSegment.h"

extern Player **g_player;

AchievementTracker *g_theAchievementTracker = NULL;

// The achievements have not been saved since save version 55 (Serialize):
// take them from the map instead, so that a loaded game does not announce
// its next water city as the first one again (civctp2 #212). A new game has
// no cities yet.
AchievementTracker::AchievementTracker()
:
    m_achievements  (0)
{
	if (!g_theWorld)
		return;

	for (sint32 x = 0; x < g_theWorld->GetXWidth(); x++)
	{
		for (sint32 y = 0; y < g_theWorld->GetYHeight(); y++)
		{
			MapPoint pos(x, y);
			if (!g_theWorld->IsCity(pos))
				continue;

			if (g_theWorld->IsWater(pos))
				m_achievements |= (uint64)1 << ACHIEVE_UNDERSEA_CITY;
			if (g_theWorld->IsSpace(pos))
				m_achievements |= (uint64)1 << ACHIEVE_SPACE_CITY;
		}
	}
}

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
