//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ header
// Description  : Map point handling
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
// - #pragma once commented out
// - Import structure modified to allow mingw compilation.
// - bool added to == and != operators.
// - Added OrthogonalPoint to facilitate wrap computations.
// - Corrected wrap computation for city influence and borders.
//
//----------------------------------------------------------------------------

#if defined(HAVE_PRAGMA_ONCE)
#pragma once
#endif

#ifndef MAPPOINT_H
#define MAPPOINT_H 1

//----------------------------------------------------------------------------
// Compiler flags
//----------------------------------------------------------------------------

#define _SMALL_MAPPOINTS	// Use 2 dimensions (no space layer) when defined

//----------------------------------------------------------------------------
// Library imports
//----------------------------------------------------------------------------

//----------------------------------------------------------------------------
// Exported names
//----------------------------------------------------------------------------

class	MapPoint;						// x = diagonal,  y = latitude (RC)
struct	MapPointData;
class	OrthogonalPoint;				// x = longitude, y = latitude (XY)
class   RadiusIterator;
class   SquareIterator;
struct	TileUtility;

//----------------------------------------------------------------------------
// Project imports
//----------------------------------------------------------------------------

#include "civarchive.h"		// CivArchive
#include "directions.h"		// WORLD_DIRECTION

//----------------------------------------------------------------------------
// General declarations
//----------------------------------------------------------------------------

uint32 MapPoint_MapPoint_GetVersion(void);

// Most map planes a world can hold (ReMoM NUM_PLANES: Arcanus and Myrror), so
// a valid plane coordinate z is 0 .. k_MAX_MAP_PLANES - 1. Defined here, beside
// the coordinate, so structures sized per plane need not include World.h.
// Spec: specs/ctp2-dual-maps.spec.md slices 2 and 4, ADR-004, ADR-006.
#define k_MAX_MAP_PLANES 2

//----------------------------------------------------------------------------
// Class declarations
//----------------------------------------------------------------------------

struct MapPointData
{
	MapPointData(sint16 const a_X = 0, sint16 const a_Y = 0, sint16 const a_Z = 0)
	:	x(a_X),
		y(a_Y),
		z(a_Z)
	{ };

	// Coordinates
	sint16			x;
	sint16			y;

	// Plane index (GROUND_Z = 0, SPACE_Z = 1). Names the map plane the point
	// is on; it is not a spatial axis, so no direction changes it.
	// Spec: specs/ctp2-dual-maps.spec.md, DM-ENG-REQ-001.
	sint16			z;

	bool operator == (MapPointData const & point) const
	{
		return ((x == point.x) && (y == point.y) && (z == point.z));
	};

	bool operator != (MapPointData const & point) const
	{
		return (! operator ==(point));
	};
};

struct TileUtility
{
    double			m_utility;
    double			m_food;
    double			m_production;
    double			m_gold;
    double			m_can_be_irrigated;
    MapPointData	m_pos;
};

class MapPoint : public MapPointData
{
public:
	MapPoint()
	:	MapPointData()
	{ };

	explicit MapPoint(MapPointData const & a_Data)
	: MapPointData(a_Data)
	{ };

	MapPoint(const sint32 ix, const sint32 iy, const sint32 iz = 0) {
		x = (sint16)ix; y = (sint16)iy; z = (sint16)iz;
	}





    bool operator == (const MapPoint &test_me) const;
    bool operator != (const MapPoint &test_me) const;
    MapPoint & operator += (const MapPoint &rhs);
    MapPoint & operator -= (const MapPoint &rhs);
    MapPoint & operator += (const MapPointData &rhs);

    double EuclidianLength () const
    {
#ifdef _SMALL_MAPPOINTS
        double sum = x * x + y * y;
#else
        double sum = x * x + y * y + z * z;
#endif
        return sqrt(sum);
    }

#ifdef _SMALL_MAPPOINTS
    void Set(sint32 ix, sint32 iy) { x = (sint16)ix; y = (sint16)iy; }
#else
    void Set(sint32 ix, sint32 iy, sint32 iz) { x = ix; y = iy; z = iz; }
#endif

	bool HasUnexploredNeighbor(sint32 player) const;
	bool GetNeighborPosition
	(
		WORLD_DIRECTION const &	direction,
		MapPoint & 				pos
	) const;

	static WORLD_DIRECTION GetOppsositeDirection(WORLD_DIRECTION const & direction);

    WORLD_DIRECTION GetNeighborDirection(MapPoint const & neighbor) const;
    MapPointData    NormalizedSubtract(MapPoint const & dest) const;
	sint32 NormalizedDistance(const MapPoint &dest) const;
    void OldNormalizedSubtract(const MapPoint &dest, MapPoint &diff) const;
    bool IsNextTo(const MapPoint &neighbor) const;
	bool IsValid(void) const;

	void DelPointers() {}

    void Iso2Norm(const MapPointData &pos);
    void Norm2Iso(const MapPointData &pos);
    void Iso2Norm(const MapPoint &pos);
    void Norm2Iso(const MapPoint &pos);

	void Serialize(CivArchive &archive) ;

	static sint32 GetSquaredDistance(const MapPoint &uPos, const MapPoint &pos);

	void xy2rc(const MapPoint & xy_pos, const MapPoint & map_size);

	void rc2xy(const MapPoint & rc_pos, const MapPoint & map_size);

	bool operator < (const MapPoint & rval) const
		{return ((x< rval.x) && (y < rval.y)); }

};

class OrthogonalPoint
{
public:
	explicit OrthogonalPoint(MapPoint const & point);
    OrthogonalPoint(OrthogonalPoint const & copy);
    OrthogonalPoint & operator = (OrthogonalPoint const & copy);

	MapPoint			GetRC(void);
	bool				IsValid(void);
	void				Move
	(
		MapPointData const &	delta
	);
	void				Move
	(
		WORLD_DIRECTION const	direction,
		size_t const			count		= 1
	);

    sint16 const &      x;
    sint16 const &      y;
#if !defined(_SMALL_MAPPOINTS)
    sint16 const &      z;
#endif

private:

	void				Normalise(void);

	static MapPointData	Step(WORLD_DIRECTION const direction);

	MapPoint			m_point;	// point in XY coordinates
};

class SquareIterator
{
public:
	SquareIterator(MapPoint const & center, size_t size);

	void            Start();
	void            Next();
	bool            End() const;
	const MapPoint& Pos() const;

protected:
	MapPoint        m_center;
	MapPoint        m_cur;
	MapPoint        m_wrappedCur;
	sint16          m_startX;
	sint16          m_endX;
	sint16          m_row;
	sint16          m_intRadius;
	OrthogonalPoint m_testXY;

	virtual bool    IsIncluded();
};

class RadiusIterator : public SquareIterator
{
public:
	RadiusIterator(MapPoint const & center, size_t size);
	RadiusIterator(MapPoint const & center, size_t size, double squaredSize);

protected:
	double          m_squaredRadius;

	virtual bool    IsIncluded();
};

class CircleIterator : public RadiusIterator
{
public:
	CircleIterator(MapPoint const & center, size_t outerSize, size_t innerSize);
	CircleIterator(MapPoint const & center, size_t outerSize, double squaredOuterSize, size_t innerSize);

protected:
	double          m_innerSquaredRadius;

	virtual bool    IsIncluded();
};

#endif
