Dual Maps Requirements: plane coordinate
=======================================

The CTP2 executable requirements below derive from :doc:`../../specs/ctp2-dual-maps.spec`
and :doc:`../../specs/ctp2-dual-maps.decision`. Governing basis: the Dual Maps feature (two persistent map planes);
no earlier requirement exists.

.. req:: Carry a plane in every map position
   :id: DM-ENG-REQ-001
   :status: open
   :tags: functional, map

   The system shall carry a plane index ``z`` (0 or 1) in every ``MapPoint`` and ``MapPointData``, defaulting to 0 whenever a position is built from two coordinates.

.. req:: Distinguish planes in position equality
   :id: DM-ENG-REQ-002
   :status: open
   :tags: functional, map

   When two positions have the same x and y but different planes, the system shall report them as not equal.

.. req:: Keep derived positions on the source plane
   :id: DM-ENG-REQ-003
   :status: open
   :tags: functional, map

   When the system derives a position from another position by neighbour lookup, orthogonal conversion, square or radius iteration, coordinate conversion, or addition or subtraction, the system shall return a position on the source position's plane.

.. req:: Keep the eight map directions
   :id: DM-ENG-REQ-004
   :status: open
   :tags: constraint, map

   The system shall keep ``_SMALL_MAPPOINTS`` defined and shall not add vertical directions to ``WORLD_DIRECTION``.

.. req:: Save and read the plane
   :id: DM-ENG-REQ-005
   :status: open
   :tags: functional, save

   When the system stores a position it shall write x, y and z; when it loads a position from a file whose version is below 68 it shall read x and y and set z to 0; when it loads from an in-memory archive or a file of version 68 or above it shall read x, y and z.

.. req:: Reject new saves in older engines
   :id: DM-ENG-REQ-006
   :status: open
   :tags: constraint, save

   The system shall write save files with the magic value ``CTP0068`` so that an engine without this change refuses them, and shall read every field of a ``CTP0068`` file with the same layout it wrote: no load gate may assume that a version above 66 carries the unused wide sprite-index format or omits the happiness array.

.. req:: Keep raw-copied save structures readable
   :id: DM-ENG-REQ-008
   :status: open
   :tags: constraint, save

   When the system loads a save file of a version below 68, it shall read every structure that embeds a ``MapPoint`` with the layout that version wrote and shall consume exactly the number of bytes the file holds.

.. req:: Leave single-plane play unchanged
   :id: DM-ENG-REQ-007
   :status: open
   :tags: constraint, regression

   While every position is on plane 0, the system shall produce the same logged army orders and positions as the build before this change when both start from the same ``CTP0066`` save.

Dual Maps Requirements: one cell grid per plane
-----------------------------------------------

Derived from the slice 2 section of :doc:`../../specs/ctp2-dual-maps.spec` and ADR-004 in
:doc:`../../specs/ctp2-dual-maps.decision`. Governing basis: scenario requirements DM-REQ-01 and DM-REQ-06.

.. req:: Keep one cell grid per plane
   :id: DM-ENG-REQ-009
   :status: open
   :tags: functional, map

   The system shall hold one cell grid and one tile-information array for each plane of the game, and when a position names a plane the system shall return that plane's cell.

.. req:: Address the working plane with two coordinates
   :id: DM-ENG-REQ-010
   :status: open
   :tags: constraint, map

   When cell access gives only x and y, the system shall address the working plane, which is plane 0 outside map generation.

.. req:: Take the plane count from the rules
   :id: DM-ENG-REQ-011
   :status: open
   :tags: functional, map

   When a new single-player world is created, the system shall create the number of planes set by ``MAP_PLANES`` in ``Const.txt``, 1 when the field is absent, never more than 2; a network game shall have one plane.

.. req:: Generate every plane
   :id: DM-ENG-REQ-012
   :status: open
   :tags: functional, map

   When a new world has more than one plane, the system shall generate plane 0 as before and then generate the terrain of each further plane, and shall keep the good values computed from plane 0.

.. req:: Save and load every plane
   :id: DM-ENG-REQ-013
   :status: open
   :tags: functional, save

   When the system stores a world it shall write the plane count and every plane's tile information and cells with save magic ``CTP0069``; when it loads a file of a version below 69 it shall read one plane, and when it loads version 69 or above it shall read the stored count of planes.

.. req:: Leave single-plane games unchanged
   :id: DM-ENG-REQ-014
   :status: open
   :tags: constraint, regression

   While a game has one plane, the system shall generate, load and save it as the format 68 build did, apart from the version number and the plane-count field.

Dual Maps Requirements: one vision per plane
--------------------------------------------

Derived from the slice 3 section of :doc:`../../specs/ctp2-dual-maps.spec` and ADR-005 in
:doc:`../../specs/ctp2-dual-maps.decision`. Governing basis: scenario requirements DM-REQ-03 and DM-REQ-06.

.. req:: Keep one vision per plane
   :id: DM-ENG-REQ-015
   :status: open
   :tags: functional, vision

   The system shall keep, for each player, one grid of explored and visible state and one set of last-seen cells for each plane of the world, and when an operation names a position the system shall read and change only that position's plane.

.. req:: Cover every plane in whole-map vision operations
   :id: DM-ENG-REQ-016
   :status: open
   :tags: functional, vision

   When the system marks the whole map explored, unexplored or unseen, clears, merges or copies a vision, or lists last-seen cells, it shall do so for every plane.

.. req:: Save and load vision per plane
   :id: DM-ENG-REQ-017
   :status: open
   :tags: functional, save

   When the system stores a vision it shall write the plane count, each plane's grid and the last-seen cells of all planes with save magic ``CTP0070``; when it loads a file of a version below 70 it shall read one grid, and when the loaded vision has fewer planes than the world it shall add unexplored planes for the rest.

.. req:: Keep network and map-file vision on plane 0
   :id: DM-ENG-REQ-018
   :status: open
   :tags: constraint, vision

   The system shall send network vision and write scenario map-file vision for plane 0 only.

.. req:: Leave single-plane vision unchanged
   :id: DM-ENG-REQ-019
   :status: open
   :tags: constraint, regression

   While a game has one plane, the system shall update, save and load vision as the format 69 build did, apart from the version number and the plane-count field.

Dual Maps Requirements: lookups and continents per plane
--------------------------------------------------------

Derived from the slice 4 section of :doc:`../../specs/ctp2-dual-maps.spec` and ADR-006 in
:doc:`../../specs/ctp2-dual-maps.decision`. Governing basis: scenario requirements DM-REQ-04 and DM-REQ-06.

.. req:: File units and installations per plane
   :id: DM-ENG-REQ-020
   :status: open
   :tags: functional, map

   The system shall file each unit and installation in the unit or installation tree under the plane of its own position, and when it looks up, counts, removes or searches objects at or around a position it shall read only that position's plane.

.. req:: Keep the plane in search corners
   :id: DM-ENG-REQ-021
   :status: open
   :tags: functional, map

   When the system builds the corner of a tree search from another position, it shall keep that position's plane.

.. req:: Number continents of every plane in one space
   :id: DM-ENG-REQ-022
   :status: open
   :tags: functional, map

   When the system numbers continents it shall number every plane, plane 0 first and each further plane continuing the count, so that no continent number names cells on two planes and plane 0's numbers equal those of numbering plane 0 alone.

.. req:: Compute choke points and zones of control on every plane
   :id: DM-ENG-REQ-023
   :status: open
   :tags: functional, map

   When the system computes choke points or recalculates all zones of control, it shall do so for every plane from that plane's own cells.

.. req:: Number only generated planes during world creation
   :id: DM-ENG-REQ-024
   :status: open
   :tags: constraint, map

   While world creation picks starting positions, the system shall number continents and choke points of plane 0 only; after it generates the further planes it shall number every plane.

.. req:: Leave single-plane lookups and the save format unchanged
   :id: DM-ENG-REQ-025
   :status: open
   :tags: constraint, regression

   While a game has one plane, the system shall look up units and installations and number continents, choke points and zones of control as the format 70 build did, and it shall keep writing save format ``CTP0070``.

.. req:: Read spell stat buffs only from files that hold them
   :id: DM-ENG-REQ-026
   :status: open
   :tags: constraint, save

   When the system loads a unit record from a save file of a version from 0 to 67, it shall read the record without the four spell stat-buff fields and set them to 0; it shall read them from files of version 68 or later and from in-memory archives.

.. req:: Recognise a plane portal as a paired tower
   :id: DM-ENG-REQ-027
   :status: open
   :tags: functional, map

   When a terrain improvement that carries the plane-portal flag stands on a tile of one plane and on the tile with the same x and y on another plane, the system shall treat those two tiles as a paired tower, in the same way as a wormhole tile or the endgame processing tower.

.. req:: Let any army cross at a portal
   :id: DM-ENG-REQ-028
   :status: open
   :tags: functional, movement

   While an army stands on a plane portal whose paired tile is free of another owner's army and has room for it, the system shall allow the army to cross to the paired tile although its units lack the space-launch and space-land flags, and shall leave the army's movement points unchanged, so that it can cross straight back (a tower transfer keeps spending them all).

.. req:: Cross at a portal with the plane key
   :id: DM-ENG-REQ-029
   :status: open
   :tags: functional, ui

   When the player presses the plane key while the selected army stands on a plane portal, the system shall cross the army to the paired tile and show that plane; when no selected army stands on a portal, the plane key shall only switch the viewed plane, as before.

.. req:: Place start portals on every plane
   :id: DM-ENG-REQ-030
   :status: open
   :tags: functional, map

   When the system places the starting units of a player, it shall place every terrain improvement flagged as plane portal and placed at start on each plane at the x and y of that player's start position, owned by that player and finished, and the placement shall cost the player no materials.
