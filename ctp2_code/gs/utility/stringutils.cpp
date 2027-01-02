//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : String utilities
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
// _JAPANESE
// - Add provisions for handling SJIS characters.
//
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - fixed for japanese by t.s. 2003.12
// - Made the interpretation text size a parameter to support the German
//   version.
// - Removed unneeded inlcude files. (Aug 20th 2005 Martin Gühmann)
//
//----------------------------------------------------------------------------

#include "c3.h"

#include "StrDB.h"
#include "SlicContext.h"
#include "stringutils.h"
#include "sliccmd.h"
#include "sc.tab.h"

#include "SlicText.h"

//----------------------------------------------------------------------------
//
// Name       : stringutils_Interpret
//
// Description: Fill the variable and language dependent parts of a string.
//
// Parameters : msg             : original string
//              slicObj         : context to look up values of variables
//              sInterpreted    : (space reserved for) interpreted string
//              a_Capacity      : size available for interpreted string
//
// Globals    : -
//
// Returns    : -
//
// Remark(s)  : When the original string does not contain any variables, it
//              will be copied literally.
//              Capacities include the NUL. Short display fields end at
//              a complete scalar. A single substitution is still bounded
//              by the SLIC command interface.
//
//----------------------------------------------------------------------------
void stringutils_Interpret
(
	MBCHAR const *  msg,
	SlicContext &   slicObj,
	MBCHAR *        sInterpreted,
	size_t const    a_Capacity
)
{
	bool filledBuiltins = false;
	SlicText::Interpret<k_MAX_INTERP_LEN>(msg, sInterpreted, a_Capacity,
		[&](char *expression, char *category, char *value, int capacity) {
			if (!filledBuiltins)
			{
				slicObj.FillBuiltins();
				filledBuiltins = true;
			}
			const sint32 result = sliccmd_parse(SLICCMD_REPLACE, expression, value,
			                                   capacity, 1, category);
			Assert(result == 0);
			return result == 0;
		});
}

std::string stringutils_Interpret(MBCHAR const *msg, SlicContext &slicObj)
{
	MBCHAR result[k_MAX_INTERP_LEN];
	stringutils_Interpret(msg, slicObj, result);
	return result;
}

void stringutils_SetStaticStringId(StringId & stringId, const char * stringName)
{
	if (stringId < 0)
		{
			BOOL found =
				g_theStringDB->GetStringID(stringName, stringId);
			Assert(found);
		}
}
