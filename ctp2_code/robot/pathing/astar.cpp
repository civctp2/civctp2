//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : A-star pathfinding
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
// - Prevent CtD (NULL-dereference)
// - Made the algorithm behave more like A-star (recompute an open node when a
//   new path is found that has a lower cost).
// - Made Win32 Optimized Test configuration compile. - Jul 19th 2005 Martin Gühmann
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "Astar.h"

#include "AVLHeap.h"
#include "Path.h"
#include "World.h"
#include "ctpaidebug.h"

#ifdef PRINT_COSTS
#include "gfx_options.h"
#include "tiledmap.h"
#endif

sint32 g_search_count;

AVLHeap g_astar_mem;

void Astar_Init()
{
	g_astar_mem.InitHeap();
	g_search_count = 1;
}

void Astar_Cleanup()
{
	g_astar_mem.CleanUp();
}

sint32 Astar_MaxSearchNodes()
{
	return 2 * g_theWorld->GetXWidth() * g_theWorld->GetYHeight();
}

#define k_MIN_MOVE_COST 10.0

float g_cost_factor = k_MIN_MOVE_COST;

#ifdef TRACK_ASTAR_NODES
float    g_nodes_opened   = 0;
float    g_nodes_inserted = 0;
int      g_paths_found    = 0;
long int g_paths_lengths  = 0;
long int g_closed_nodes   = 0;
#endif

float Astar::EstimateFutureCost(const MapPoint &pos, const MapPoint &dest)
{
	sint32 dist = pos.NormalizedDistance(dest);
	return static_cast<float>(dist * k_MIN_MOVE_COST);
}

void Astar::DecayOrtho(AstarPoint *parent, AstarPoint *point, float &new_entry_cost)
{
	BOOL is_ortho = FALSE;

	if (parent->m_pos.x == point->m_pos.x)
	{
		is_ortho = TRUE;
	}
	else if (parent->m_pos.x < point->m_pos.x)
	{
		is_ortho = ((parent->m_pos.y-1) == point->m_pos.y);
	}
	else
	{
		is_ortho = ((parent->m_pos.y+1) == point->m_pos.y);
	}

	if (is_ortho)
	{
		// Decay the freshly computed edge cost, not the node's old stored
		// m_entry_cost - reading the stale value here made every reopen of
		// an orthogonal neighbor shrink its cost by another 5% regardless
		// of the actual new edge cost, always looking like an improvement
		// and reopening the same tile until it hit k_ASTAR_MAX_REOPENS.
		new_entry_cost = new_entry_cost * 0.95f;
	}
}

bool Astar::InitPoint(AstarPoint *parent, AstarPoint *point,
    const MapPoint &pos, const float pc, const MapPoint &dest)
{
#if defined(DEBUG_ASTAR_ENDLESS_LOOP)
	AstarPoint *ancestor = parent;
	while(ancestor != NULL)
	{
		Assert(ancestor != point);
		ancestor = ancestor->m_parent;
	}
#endif

	AstarPoint *d = point;
	ASTAR_ENTRY_TYPE entry=ASTAR_CAN_ENTER;
	bool is_zoc = false;

	d->m_flags = 0;
	d->SetEntry(ASTAR_CAN_ENTER);
	d->SetZoc(false);
	d->SetExpanded(false);
	d->m_pos = pos;
	d->m_parent = parent;
	d->m_queue_idx = -1;

	d->m_past_cost = pc;
	if (parent == NULL)
	{
		d->m_entry_cost = 0.0;
		d->m_future_cost = EstimateFutureCost(d->m_pos, dest);
		d->m_total_cost = d->m_past_cost + d->m_entry_cost + d->m_future_cost;

#ifdef PRINT_COSTS
		PrintCosts(pos, 200, d->m_total_cost);
#endif

		return true;
	}
	else if (EntryCost(parent->m_pos, d->m_pos, d->m_entry_cost, is_zoc, entry))
	{
		Assert(pc == parent->m_past_cost + parent->m_entry_cost);
		Assert(entry != ASTAR_RETRY_DIRECTION);

#ifdef _DEBUG
		if(entry == ASTAR_RETRY_DIRECTION)
		{
			is_zoc = false;
			entry = ASTAR_CAN_ENTER;

			d->m_flags = 0;
			d->SetEntry(ASTAR_CAN_ENTER);
			d->SetZoc(false);
			d->SetExpanded(false);
			d->m_pos = pos;
			d->m_parent = parent;
			d->m_queue_idx = -1;

			d->m_past_cost = pc;
			d->m_entry_cost = 0.0;
			d->m_future_cost = EstimateFutureCost(d->m_pos, dest);
			d->m_total_cost = d->m_past_cost + d->m_entry_cost + d->m_future_cost;
			EntryCost(parent->m_pos, d->m_pos, d->m_entry_cost, is_zoc, entry);
		}
#endif

		d->SetEntry(entry);
		d->SetZoc(is_zoc);

		DecayOrtho(parent, point, d->m_entry_cost);
		d->m_future_cost = EstimateFutureCost(d->m_pos, dest);
		d->m_total_cost = d->m_past_cost + d->m_entry_cost + d->m_future_cost;

#ifdef PRINT_COSTS
		PrintCosts(pos, 100, d->m_total_cost);
#endif

		return true;
	}
	else
	{
		d->SetExpanded(true);
		d->SetEntry(entry);
		d->SetZoc(is_zoc);

		if (entry == ASTAR_RETRY_DIRECTION)
		{
			d->SetEntry(ASTAR_RETRY_DIRECTION);
		}
		else
		{
			d->SetEntry(ASTAR_BLOCKED);
		}

		d->m_future_cost = k_ASTAR_BIG;
		d->m_total_cost = d->m_past_cost + d->m_entry_cost + d->m_future_cost;

#ifdef PRINT_COSTS
		PrintCosts(pos, 0, d->m_total_cost);
#endif
		return false;
	}
}

#ifdef PRINT_COSTS
void Astar::PrintCosts(MapPoint pos, uint8 magnitude, float costs)
{
	if(g_graphicsOptions != NULL)
	{
		char buf[16];
		sprintf(buf, "%5.1f", costs);
		g_graphicsOptions->AddTextToCell(pos, buf, magnitude, -1);
	}
}

void Astar::ResetPrintedCosts()
{
	if(g_graphicsOptions != NULL)
	{
		g_graphicsOptions->ResetAllCellTexts();
	}
}
#endif

void Astar::RecalcEntryCost(AstarPoint *parent, AstarPoint *node, float &new_entry_cost,
    bool &new_is_zoc, ASTAR_ENTRY_TYPE &new_entry)
{

	Assert(parent);
	Assert(node);

	EntryCost(parent->m_pos, node->m_pos,
	    new_entry_cost, new_is_zoc, new_entry);

	Assert(new_entry_cost < 10000.0);

	DecayOrtho(parent, node, new_entry_cost);
}

#ifdef _DEBUG
sint32 finite_stack;
#endif // _DEUBG

#ifdef A_STAR_TRACK_CALLSTACK
#include "debugcallstack.h"

cDebugCallStackSet g_astarCallStackSet(5);
#endif

bool Astar::FindPath
(
    MapPoint const &    start,
    MapPoint const &    dest,
    Path &              a_path,
    float &             total_cost,
    const bool          isunit,
    const sint32        cutoff,
    sint32 &            nodes_opened
)
{
#ifdef A_STAR_TRACK_CALLSTACK
	g_astarCallStackSet.Add();
#endif

#ifdef PRINT_COSTS
	ResetPrintedCosts();
#endif

	m_priority_queue.Clear();
	g_search_count++;

	AstarPoint *    best        = NULL;

	if (start == dest)
	{
		return Cleanup(dest, a_path, total_cost, isunit, best);
	}

	// A long-distance search over uniform-cost terrain legitimately ties a
	// huge number of tiles, so any one of them can end up reopened many
	// times as the frontier of near-equal-cost candidates expands. The
	// number of tied candidates in an open 2D area grows roughly with the
	// square of the distance, not linearly with it, so scale the safety
	// cap the same way instead of using one flat number for every search.
	sint32 const    maxReopens  = k_ASTAR_MAX_REOPENS + MapPoint::GetSquaredDistance(start, dest);

	Cell *          c           = g_theWorld->GetCell(start);
	Assert(c);
	if (!c)
		return false;

	nodes_opened++;

#ifdef TRACK_ASTAR_NODES
	g_nodes_inserted++;
	g_nodes_opened++;
#endif

	c->m_point = g_astar_mem.GetNew();
	c->m_search_count = g_search_count;
	c->m_point->m_reopen_count = 0;

	if (!InitPoint(NULL, c->m_point, start, 0.0, dest))
	{
		return Cleanup(dest, a_path, total_cost, isunit, best);
	}

	best = c->m_point;

	sint32  count       = 0;
	sint32  loop_count  = 0;
	bool    searching   = true;

	do
	{
		loop_count++;
		Assert(loop_count < 1400000); // Ultra Gigantic problem

		float past_cost = best->m_past_cost + best->m_entry_cost;
		best->SetExpanded(true);

		sint32 max_dir = GetMaxDir(best->m_pos);

		for (sint32 i = 0; i <= max_dir; ++i)
		{
			if (i == NOWHERE) continue;
			static MapPoint next_pos;
			if (!best->m_pos.GetNeighborPosition(WORLD_DIRECTION(i), next_pos)) continue;

			if(m_maxSquaredDistance > -1 && MapPoint::GetSquaredDistance(start, next_pos) > m_maxSquaredDistance) continue;

			c = g_theWorld->GetCell(next_pos);

			if (c->m_point && (c->m_search_count == g_search_count))
			{
				// When c has already been examined, we have to compute the G
				// value from the path via best, and check whether it is lower
				// than the G value of the old path.

				float				bMove;		// entry cost from best
				bool				bZoc;		// zone of control from best
				ASTAR_ENTRY_TYPE	bType;		// entry type from best
				if (EntryCost(best->m_pos, next_pos, bMove, bZoc, bType))
				{
					float const		rawMove	= bMove;
					DecayOrtho(best, c->m_point, bMove);

					float const		oldG	=
						c->m_point->m_past_cost + c->m_point->m_entry_cost;
					float const		bestG	= past_cost + bMove;

					if (bestG < oldG && (c->m_point->m_parent == NULL || c->m_point != best->m_parent))
					{
						// Only log the final few reopens right before the
						// Assert below trips, showing the exact cost sequence
						// (raw vs decayed edge cost, oldG vs bestG) that pushed
						// it over the edge. Plenty of searches reopen a tile
						// more than a handful of times without ever being a
						// real problem, so logging from a low threshold
						// floods the log with routine, uninteresting reopens.
						if (c->m_point->m_reopen_count > maxReopens - 5)
						{
							AI_DPRINTF(k_DBG_ASTAR, GetOwner(), -1, GetArmyId(),
							    ("REOPEN_DIAG: tile (%d,%d) reopen #%d via parent (%d,%d): oldG=%.3f bestG=%.3f rawEdgeCost=%.3f decayedEdgeCost=%.3f pastCostAtParent=%.3f\n",
							     next_pos.x, next_pos.y, c->m_point->m_reopen_count + 1,
							     best->m_pos.x, best->m_pos.y, oldG, bestG, rawMove, bMove, past_cost));
						}

						// A tile that gets reopened far more than this search's
						// distance-scaled cap ever needs is the signature of a
						// cost-decreasing cycle (e.g. via DecayOrtho) rather
						// than normal progress. Trips the debugger right here,
						// on the offending tile, instead of at some arbitrary
						// later iteration count.
						if (c->m_point->m_reopen_count + 1 >= maxReopens)
						{
							// If you only want to track the army/city from that the path originated
							// then feed the ID reported here into CtpAiDebug::SetDebugArmy in
							// CtpAi::Initialize
							DPRINTF(k_DBG_FIX,
							    ("Astar::FindPath: reopen cap about to trip, player %d, army 0x%x\n",
							     GetOwner(), GetArmyId()));
						}
						Assert(++c->m_point->m_reopen_count < maxReopens);

						if (c->m_point->GetExpanded())
						{
							// The node has already been expanded: propagate the
							// change.
							// Inefficient implementation to test the function.
							// Simply reinsert it in the open node list, so its
							// parents and children will be reevaluated
							// automatically.
							// Have to think about efficiency later.

							InitPoint(best, c->m_point, next_pos, past_cost, dest);
							m_priority_queue.Insert(c->m_point);
#ifdef TRACK_ASTAR_NODES
							--g_closed_nodes;
#endif
						}
						else
						{
							sint32 const	iList	= c->m_point->GetPriorityQueueIndex();

							if (iList >= 0)
							{
								// Remove from old position in open node list.
								m_priority_queue.Remove(iList);
							}
							else
							{
								// Not in open node list? Maybe the old path
								// had a ZoC problem.
								++nodes_opened;
#ifdef TRACK_ASTAR_NODES
								++g_nodes_opened;
#endif
							}

							// Insert at the new - better - position.
							InitPoint(best, c->m_point, next_pos, past_cost, dest);
							m_priority_queue.Insert(c->m_point);
						}
					}
					else
					{
						// No action: the path via best is not better.
					}
				}
			}
			else
			{
				nodes_opened++;

#ifdef TRACK_ASTAR_NODES
				g_nodes_opened++;
#endif
				c->m_point = g_astar_mem.GetNew();
				c->m_search_count = g_search_count;
				c->m_point->m_reopen_count = 0;

				if (InitPoint(best, c->m_point, next_pos, past_cost, dest))
				{
#ifdef TRACK_ASTAR_NODES
					g_nodes_inserted++;
#endif
					if (c->m_point->GetEntry() == ASTAR_CAN_ENTER)
					{
						m_priority_queue.Insert(c->m_point);
					}
				}
			}
		}

		count++;

		if (m_priority_queue.Len() < 1)
		{
			break;
		}
		else
		{
			if (0 < m_priority_queue.Len())
			{
				best = m_priority_queue.Remove(1);
#ifdef TRACK_ASTAR_NODES
				g_closed_nodes++;
#endif
				Assert(best->m_queue_idx < 0);
			}
			else
			{
				best = NULL;
			}
		}

		if (best)
		{
			AI_DPRINTF(k_DBG_ASTAR, GetOwner(), -1, GetArmyId(),
			    ("\tCheckBest , StartPos (%d, %d), DestPos (%d, %d), BestPos (%d, %d)\n", start.x, start.y, dest.x, dest.y, best->m_pos.x, best->m_pos.y));
			if (best->m_pos == dest)
			{
				float               cost;
				ASTAR_ENTRY_TYPE    entry   = ASTAR_CAN_ENTER;
				bool                is_zoc  = false;

				if (EntryCost(best->m_parent->m_pos, best->m_pos,
				              cost, is_zoc, entry
				             )
				   )
				{
					searching = (entry != ASTAR_CAN_ENTER);

					// The destination can be popped off the queue (already
					// counted in nodes_opened) and still be rejected here:
					// EntryCost is a per-edge check (this specific parent-
					// to-dest step, including ZOC) stricter than the
					// PretestDest sweep done before the search even starts
					// (which only checks the destination tile in isolation,
					// and ZOC from every neighbor direction, not this one
					// specific edge). PATHFIND_DIAG's failure line only
					// reports nodes_opened/cutoff, not why the search kept
					// going past a dest it did reach - log that here.
					if (searching)
					{
						AI_DPRINTF(k_DBG_ASTAR, GetOwner(), -1, GetArmyId(),
						    ("PATHFIND_DIAG: dest (%d,%d) reached via parent (%d,%d) but rejected: entry=%s, is_zoc=%d, cost=%.3f\n",
						     dest.x, dest.y, best->m_parent->m_pos.x, best->m_parent->m_pos.y,
						     (entry == ASTAR_BLOCKED) ? "ASTAR_BLOCKED" : "ASTAR_RETRY_DIRECTION",
						     is_zoc, cost));
					}
				}
			}
			// keep searching
		}
		else
		{
			searching = false;
		}

	} while ((searching || (best && (k_ASTAR_BIG <= best->m_entry_cost ))) && (nodes_opened < cutoff));

	Assert(nodes_opened < cutoff);

	bool const r =  Cleanup(dest, a_path, total_cost, isunit, best);
	AI_DPRINTF(k_DBG_ASTAR, GetOwner(), -1, GetArmyId(),
	    ("\tFinalPathCosts: %f , StartPos (%d, %d), DestPos (%d, %d), BestPos (%d, %d)\n", total_cost, start.x, start.y, dest.x, dest.y, best->m_pos.x, best->m_pos.y));

#if defined(_DEBUG) || defined(USE_LOGGING)
	if (r)
	{
		// Print the actual sequence of tiles the search settled on, so a
		// suspiciously high total cost can be checked against the real
		// route instead of just start/dest/best. Walks a copy of a_path so
		// the caller's own Start()/Next() cursor on the original is left
		// untouched.
		char pathBuf[4096];
		sint32 pathBufLen = 0;
		MapPoint pathPos;
		Path pathCopy(&a_path);
		pathCopy.Start(pathPos);
		pathBufLen += sprintf(pathBuf + pathBufLen, "(%d,%d)", pathPos.x, pathPos.y);
		while (!pathCopy.IsEnd() && pathBufLen < sint32(sizeof(pathBuf)) - 32)
		{
			pathCopy.Next(pathPos);
			pathBufLen += sprintf(pathBuf + pathBufLen, "->(%d,%d)", pathPos.x, pathPos.y);
		}
		AI_DPRINTF(k_DBG_ASTAR, GetOwner(), -1, GetArmyId(),
		    ("\tFINAL_PATH (%d steps): %s\n", a_path.Num(), pathBuf));
	}
#endif

#ifdef TRACK_ASTAR_NODES
	g_paths_found++;
	g_paths_lengths += a_path.Num();
#endif

#ifdef PRINT_COSTS
	if(g_tiledMap != NULL)
	{
		g_tiledMap->Refresh();
	}
#endif

	return r;
}

bool Astar::Cleanup(const MapPoint &dest,
                    Path &a_path,
                    float &total_cost,
                    const bool isunit,
                    AstarPoint *best)
{
	if ((best == NULL) ||
	    (best->m_pos != dest))
	{
		total_cost = 0.0;

		a_path.Clear();
		g_astar_mem.MassDelete(isunit);
		return false;
	}
	else
	{
		total_cost = best->m_past_cost + best->m_entry_cost;
		a_path.FlattenAstarList(best);
		g_astar_mem.MassDelete(isunit);

		return true;
	}
}
