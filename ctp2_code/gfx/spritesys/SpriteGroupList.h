//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ header
// Description  : Sprite Group List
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
//
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - Increased sprite limit from 200 to 255.
// - Marked Microsoft extensions.
// - Removed useless - and memory wasting - SpriteList dependency.
//
//----------------------------------------------------------------------------

#if defined(HAVE_PRAGMA_ONCE)
#pragma once
#endif

#ifndef SPRITEGROUPLIST_H__
#define SPRITEGROUPLIST_H__

//----------------------------------------------------------------------------
// Library dependencies
//----------------------------------------------------------------------------

// None

//----------------------------------------------------------------------------
// Export overview
//----------------------------------------------------------------------------

class	SpriteGroupList;

enum	SPRITELISTERR
{
		SPRITELISTERR_OK,
		SPRITELISTERR_NOTFOUND,
		SPRITELISTERR_BADTYPE,
		SPRITELISTERR_MAX
};

//----------------------------------------------------------------------------
// Project dependencies
//----------------------------------------------------------------------------

#include "ctp2_config.h"    // USE_FORMAT_67
#include "Action.h"			// GAME_ACTION
#include "c3types.h"		// uint8, uint32
#include "SpriteGroup.h"	// GROUPTYPE, LOADTYPE, SpriteGroup

//----------------------------------------------------------------------------
// Class declarations
//----------------------------------------------------------------------------

// Number of slots in each city, unit, effect and goods sprite cache.
#if USE_FORMAT_67
uint32 const    k_MAX_SPRITES   = 1024;
#else
// The format 66 writer stores each actor index in a byte.
uint32 const    k_MAX_SPRITES   = 255;
#endif

class SpriteGroupList
{
public:
	SpriteGroupList();
	virtual ~SpriteGroupList();

	SPRITELISTERR	LoadSprite(uint32 index, GROUPTYPE type, LOADTYPE loadType,GAME_ACTION action);

	SpriteGroup *   GetSprite(uint32 index, GROUPTYPE type, LOADTYPE loadType,GAME_ACTION action);
	bool            ReleaseSprite(uint32 index, LOADTYPE loadType);

	void            RefreshBasicLoads(GROUPTYPE groupType);

private:
	SpriteGroup *   m_spriteList[k_MAX_SPRITES];
};

//----------------------------------------------------------------------------
// Function declarations
//----------------------------------------------------------------------------

void spritegrouplist_Initialize(void);
void spritegrouplist_Cleanup(void);

// ctp2-redux: exports every frame of all sprite files to dir (for the
// upscaling script, ctp2 -spriteexport <dir>); returns the number of files
sint32 spriteexport_Run(MBCHAR const * dir);

#endif	// Multiple include guard
