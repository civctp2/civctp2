//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Civilisation data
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
// - Generates debug information when set.
//
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - Fixed number of city styles removed.
// - Update city style when resetting civilisation.
// - Replaced old civilsation databse by new one. (Aug 21st 2005 Martin Gühmann)
// - Replaced CIV_INDEX by sint32. (2-Jan-2008 Martin Gühmann)
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "c3errors.h"
#include <string>
#include "Globals.h"
#include "CivilisationRecord.h"
#include "CivilisationData.h"
#include "Civilisation.h"
#include "profileDB.h"
#include "StrDB.h"
#include "network.h"
#include "civarchive.h"
#include "player.h"
#include "UnitDynArr.h"
#include "citydata.h"

extern	StringDB                *g_theStringDB ;

extern	ProfileDB               *g_theProfileDB;

#include "CivilisationPool.h"	// CIV_INDEX_INVALID
#include "CityStyleRecord.h"	// g_theCityStyleDB

//----------------------------------------------------------------------------
//
// Name       : CivilisationData::CivilisationData
//
// Description: Constructor
//
// Parameters : id      : unique civilisation id
//              owner   : player index
//              civ     : civilisation index
//              gender  : leader gender
//
// Globals    : -
//
// Returns    : -
//
// Remark(s)  : Notifies other (network) players of its existence.
//
//----------------------------------------------------------------------------
CivilisationData::CivilisationData(const ID &id, PLAYER_INDEX owner, sint32 civ, GENDER gender)
:	GameObj(id.m_id),
	m_owner(owner),
	m_civ(civ),
	m_gender(gender),
	m_cityStyle(CITY_STYLE_GENERIC)
{
	memset(m_cityname_count, 0, sizeof(m_cityname_count));
	memset(m_leader_name, 0, k_MAX_NAME_LEN);

	ENQUEUE();
}

//----------------------------------------------------------------------------
//
// Name       : CivilisationData::CivilisationData
//
// Description: Constructor
//
// Parameters : id     : unique civilisation id
//
// Globals    : -
//
// Returns    : -
//
// Remark(s)  : Incomplete default initialisation: other (network) players
//              are not notified yet.
//
//----------------------------------------------------------------------------
CivilisationData::CivilisationData(const ID &id)
:	GameObj(id.m_id),
	m_owner(-1),
	m_civ(CIV_INDEX_INVALID),
	m_gender(GENDER_RANDOM),
	m_cityStyle(CITY_STYLE_GENERIC)
{
	memset(m_cityname_count, 0, sizeof(m_cityname_count)) ;
	memset(m_leader_name, 0, k_MAX_NAME_LEN);
}









CivilisationData::CivilisationData(CivArchive &archive) : GameObj(0)
{
	Serialize(archive);
}












void CivilisationData::Serialize(CivArchive &archive)
{

	CHECKSERIALIZE

	uint8 hasChild;
	if (archive.IsStoring()) {
		GameObj::Serialize(archive);
		archive.StoreChunk((uint8 *)&m_owner, ((uint8 *)&m_leader_name)+sizeof(m_leader_name));

		hasChild = m_lesser != NULL;
		archive << hasChild;
		if(m_lesser) {
			((CivilisationData*)(m_lesser))->Serialize(archive);
		}
		hasChild = m_greater != NULL;
		archive << hasChild;
		if(m_greater) {
			((CivilisationData*)(m_greater))->Serialize(archive);
		}

	} else {
		GameObj::Serialize(archive);
		archive.LoadChunk((uint8 *)&m_owner, ((uint8 *)&m_leader_name)+sizeof(m_leader_name));
		if (m_civ < 0 || m_civ >= g_theCivilisationDB->NumRecords())
			archive.StopLoading("Unknown civilisation in the saved game.");
		if (!memchr(m_leader_name, 0, sizeof(m_leader_name)) ||
		    !Utf8::Valid(m_leader_name, strlen(m_leader_name)))
		{
			archive.Reject("Invalid UTF-8 leader name.");
			m_leader_name[0] = 0;
		}

		archive >> hasChild;
		if(hasChild) {
			m_lesser = new CivilisationData(archive);
		} else {
			m_lesser = NULL;
		}
		archive >> hasChild;
		if(hasChild) {
			m_greater = new CivilisationData(archive);
		} else {
			m_greater = NULL;
		}
	}
}

bool cityNameIsUsedByPlayer(const char *strName, sint32 player)
{


	if(player < 0 || player >= k_MAX_PLAYERS || !g_player[player]) {
		Assert(false);
		return false;
	}

	sint32 i;
	for(i = 0; i < g_player[player]->m_all_cities->Num(); i++) {
		if(stricmp(g_player[player]->m_all_cities->Access(i).CD()->GetName(), strName) == 0)
			return true;
	}
	return false;
}












sint32 CivilisationData::GetAnyCityName(void) const
{
	sint32	i,
			count = 0xFFFFFFF,
			name = k_CITY_NAME_UNDEFINED,
			numNames;

	numNames = g_theCivilisationDB->Get(m_civ)->GetNumCityName();
	for (i = 0; i < numNames; i++)
		{
		if (m_cityname_count[i] < count)
			{
			name = i;
			count = m_cityname_count[i];
			char strName[k_MAX_NAME_LEN];
			GetCityName(name, strName);
			if (count == 0 && !cityNameIsUsedByPlayer(strName, m_owner))
				break;

			}

		}

	return (name);
}













StringId CivilisationData::GetCityName(const sint32 name, MBCHAR *s) const
{
	StringId	strId;

	Assert(name >= 0);
	Assert(name < g_theCivilisationDB->Get(m_civ)->GetNumCityName());
	strId = g_theCivilisationDB->Get(m_civ)->GetCityName(name);
	std::string result(g_theStringDB->GetNameStr(strId));
	if (m_cityname_count[name] > 0)
		result += std::to_string(m_cityname_count[name]);
	if (result.size() >= k_MAX_NAME_LEN)
		c3errors_FatalDialog("City", "City name %s exceeds %d UTF-8 bytes.",
		                     g_theStringDB->GetIdStr(strId), k_MAX_NAME_LEN - 1);
	memcpy(s, result.c_str(), result.size() + 1);
	return m_cityname_count[name] == 0 ? strId : STRING_INDEX_INVALID;
}













void CivilisationData::UseCityName(const sint32 name)
{
	Assert(name >=0);
	Assert(name < g_theCivilisationDB->Get(m_civ)->GetNumCityName());
	m_cityname_count[name]++;

#ifdef _DEBUG
	{
		MBCHAR s[k_MAX_NAME_LEN];
		GetCityName(name, s);
		DPRINTF(k_DBG_INFO, ("City Name %s used\n", s));
	}

#endif
}












void CivilisationData::ReleaseCityName(const sint32 name)
{
	Assert(name >= 0);
	Assert(name < g_theCivilisationDB->Get(m_civ)->GetNumCityName());

#ifdef _DEBUG
		{
		MBCHAR s[k_MAX_NAME_LEN];
		GetCityName(name, s);
		DPRINTF(k_DBG_INFO, ("City Name %s release\n", s));
		}

#endif

	if(m_cityname_count[name] > 0)
		m_cityname_count[name]--;
}

sint32 CivilisationData::GetUseCount(const sint32 name) const
{
	Assert(name >= 0);
	Assert(name < g_theCivilisationDB->Get(m_civ)->GetNumCityName());

	return (m_cityname_count[name]) ;
}

static const CivilisationRecord *LocalRecord(sint32 index)
{
	return g_theCivilisationDB && index >= 0 && index < g_theCivilisationDB->NumRecords()
	       ? g_theCivilisationDB->Get(index) : nullptr;
}

const MBCHAR *CivilisationData::GetLeaderName() const
{
	if (*m_leader_name) return m_leader_name;
	const CivilisationRecord *record = LocalRecord(m_civ);
	if (!record) return "";
	return g_theStringDB->GetNameStr(m_gender == GENDER_FEMALE
	                                ? record->GetLeaderNameFemale() : record->GetLeaderNameMale());
}

void CivilisationData::SetLeaderName(const MBCHAR *name)
{
	const size_t length = name ? strlen(name) : 0;
	if (length >= sizeof(m_leader_name) || (length && !Utf8::Valid(name, length)))
	{
		c3errors_ErrorDialog("Leader", "Expected a UTF-8 name of at most %d bytes.", k_MAX_NAME_LEN - 1);
		return;
	}
	if (length) memmove(m_leader_name, name, length);
	memset(m_leader_name + length, 0, sizeof(m_leader_name) - length);
}

const MBCHAR *CivilisationData::GetPluralCivName() const
{
	const CivilisationRecord *record = LocalRecord(m_civ);
	return record ? g_theStringDB->GetNameStr(record->GetPluralCivName()) : "";
}

const MBCHAR *CivilisationData::GetCountryName() const
{
	const CivilisationRecord *record = LocalRecord(m_civ);
	return record ? g_theStringDB->GetNameStr(record->GetCountryName()) : "";
}

const MBCHAR *CivilisationData::GetSingularCivName() const
{
	const CivilisationRecord *record = LocalRecord(m_civ);
	return record ? g_theStringDB->GetNameStr(record->GetSingularCivName()) : "";
}

sint32 CivilisationData::GetCapitalName(void) const
{
	sint32 capital = g_theCivilisationDB->Get(m_civ)->GetCapital();
	if(capital >= 0 && capital < g_theCivilisationDB->Get(m_civ)->GetNumCityName()){
		return capital;
	}
	else{
		return 0;
	}
}

void CivilisationData::ResetCiv(sint32 newCivIndex, GENDER gender)
{
	m_gender = gender;
	m_civ = newCivIndex;
	ResetStrings();
	m_cityStyle = g_theCivilisationDB->Get(newCivIndex)->GetCityStyleIndex();
}

void CivilisationData::ResetStrings()
{
	SetLeaderName(nullptr);
}

//----------------------------------------------------------------------------
//
// Name       : CivilisationData::GetCityStyle
//
// Description: Get the style of the cities of a civilisation.
//
// Parameters : -
//
// Globals    : g_theCivilisationDB: The civilisation database
//
// Returns    : -
//
// Remark(s)  : Order of checking:
//              1. The value of m_cityStyle for the civilisation.
//              2. The default style from the civilisation database.
//
//----------------------------------------------------------------------------
sint32 CivilisationData::GetCityStyle(void) const
{
	if ((m_cityStyle >= 0) && (m_cityStyle < g_theCityStyleDB->NumRecords()))
	{
		return m_cityStyle;
	}
	else if (g_theCivilisationDB &&
		     (m_civ >= 0) && (m_civ < g_theCivilisationDB->NumRecords())
			)
	{
		return g_theCivilisationDB->Get(m_civ)->GetCityStyleIndex();
	}
	else
	{
		return CITY_STYLE_DEFAULT;
	}
}
