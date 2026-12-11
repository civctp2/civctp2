#include "c3.h"
#include "installation.h"
#include "installationpool.h"

#include "player.h"
#include "World.h"

#include "network.h"
#include "net_info.h"
#include "SelItem.h"
#include "director.h"
#include "terrainutil.h"

extern Player **g_player;
extern World *g_theWorld;
extern SelectedItem *g_selected_item;
extern Director *g_director;

void
Installation::KillInstallation()
{
	Installation tmp(*this);
	tmp.RemoveAllReferences();
}

void
Installation::RemoveAllReferences()
{
	MapPoint pos;
	GetPos(pos);

	if(GetOwner() >= 0 && g_player[GetOwner()]) {
		g_player[GetOwner()]->RemoveInstallationReferences(*this);
	}
	g_theWorld->RemoveInstallation(*this, pos);

	// A border-granting installation (in practice a Fort,
	// TILEIMP_FORTIFICATIONS: IntBorderRadius 2 / SquaredBorderRadius 5)
	// claims its own small territory independently of any city. Nothing
	// that destroyed such an installation ever released that claim:
	// terrainutil_GetSomethingOwnsCell() counts the installation itself as
	// the claimant for every tile inside its own radius, ChangeOwner()
	// (which does remove borders) can therefore never be reached for it,
	// and this destruction path stopped at dropping the object from the
	// pool. The result was a border claim stranded in Cell::m_cellOwner
	// forever: capturing every nearby city or pillaging the fort itself
	// never changed the territory.
	//
	// Release the claim here, after the installation is out of the owner's
	// installation list (RemoveInstallationReferences above) and the world
	// (RemoveInstallation above). The order matters: while *this is still
	// listed, GetSomethingOwnsCell() counts it as the owner of its own
	// tiles and nothing is released. Note InstallationData::ChangeOwner()
	// has the same order problem (its RemoveBorders runs while the
	// installation is still in the old owner's list) and so still cannot
	// release a fort's claim; that path is not touched here.
	sint32 intRad = 0, sqRad = 0;
	if(GetOwner() >= 0 &&
	   GetDBRec()->GetIntBorderRadius(intRad) &&
	   GetDBRec()->GetSquaredBorderRadius(sqRad))
	{
		terrainutil_RemoveBorders(pos, GetOwner(), intRad, sqRad, Unit());

		// Freed tiles would otherwise stay PLAYER_UNASSIGNED indefinitely;
		// let every nearby claimant re-run its standard claim pass over them.
		terrainutil_RegenerateBordersAround(pos);
	}

	if(GetOwner() >= 0 && g_player[GetOwner()]) {

		double myVisionRange = terrainutil_GetVisionRange(GetType(), RetPos());
		// Diagnostic: every VisionRange in tileimp.txt tops out at 8, but a
		// playtest log caught Vision::DoFillCircleOp underflowing ~82 tiles
		// away from an installation killed here (TerrainImprovementData::
		// Complete -> KillInstallation -> RemoveAllReferences), which no
		// sane radius should reach. Confirm myVisionRange itself is the
		// culprit (vs. some earlier, unrelated ref-count imbalance this
		// FillCircle just happens to expose) before chasing this further.
		Assert(myVisionRange <= 20.0);
		if(myVisionRange > 0) {
			g_player[GetOwner()]->RemoveUnitVision(pos, myVisionRange);
			if(GetOwner() == g_selected_item->GetVisiblePlayer()) {
				g_director->AddCopyVision();
			}
		}
	}

	if(g_network.IsHost()) {
		g_network.Enqueue(new NetInfo(NET_INFO_CODE_KILL_INSTALLATION,
									  uint32(*this)));
	}
	g_theInstallationPool->Del(*this);
}

const InstallationData *Installation::GetData() const
{
	return g_theInstallationPool->GetInstallation(*this);
}

InstallationData *Installation::AccessData()
{
	return g_theInstallationPool->AccessInstallation(*this);
}

const TerrainImprovementRecord *Installation::GetDBRec() const
{
	return g_theTerrainImprovementDB->Get(GetData()->GetType());
}

void Installation::UseAirfield()
{
	AccessData()->UseAirfield();
}

sint32 Installation::AirfieldLastUsed() const
{
	return GetData()->AirfieldLastUsed();
}

void Installation::ChangeOwner(sint32 toOwner)
{
	AccessData()->ChangeOwner(toOwner);
}
