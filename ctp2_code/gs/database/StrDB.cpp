//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : String database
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
// - Crash prevention.
// - Repaired memory leaks.
// - Reimplemented ** as vector of *, to make it less error prone.
// - Load default strings if they are missing in the database so that mods
//   also have a full set of strings. (Jan 30th 2006 Martin G�hmann)
// - If a nested import occurs, it is ignored instead of canceling the
//   string loading. (Jan 30th 2006 Martin G�hmann)
// - Added export method so that the string database in the system can be
//   written to one textfile. Only experiental. (Jan 30th 2006 Martin G�hmann)
// - Loading of default strings ignores now scenario paths. (9-Apr-2007 Martin G�hmann)
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "c3files.h"
#include "CivPaths.h"

#include "StrRec.h"
#include "StrDB.h"
#include "civarchive.h"
#include "c3errors.h"

#include "Token.h"
#include <memory>

extern sint32   g_abort_parse;

namespace
{

	StringId const          INDEX_INVALID   = -1;
	unsigned short const    STRDB_NUM_HEADS = 547; // hash table size

//----------------------------------------------------------------------------
//
// Name       : ComputeHashIndex
//
// Description: Compute a hash index from a string.
//
// Parameters : id          : the string
//
// Globals    : -
//
// Returns    : size_t      : index in the hash table
//
// Remark(s)  : Returned value will be in [0, tableSize>
//
//----------------------------------------------------------------------------
size_t ComputeHashIndex(MBCHAR const * id)
{
	// Match the portable algorithm on all platforms. The old x86 loop
	// rotated once more for the NUL, changing the order of every bucket.
	unsigned short hash = 0;
	for (; *id; ++id)
	{
		hash += static_cast<unsigned char>(*id);
		hash = static_cast<unsigned short>((hash << 1) | (hash >> 15));
	}
	return hash % STRDB_NUM_HEADS;
}

} // namespace


StringDB::StringDB()
:	m_all(),
	m_head(STRDB_NUM_HEADS, NULL)
{
}

StringDB::~StringDB()
{
	for
	(
		std::vector<StringRecord *>::iterator p	= m_all.begin();
		p != m_all.end();
		++p
	)
	{
		delete (*p);
	}
}

StringRecord const * StringDB::GetHead(MBCHAR const * id) const
{
	size_t h = ComputeHashIndex(id);
	return m_head[h];
}

StringRecord * & StringDB::GetHead(MBCHAR const * id)
{
	size_t h = ComputeHashIndex(id);
	return m_head[h];
}

//----------------------------------------------------------------------------
//
// Name       : StringDB::InsertStr
//
// Description: Add a new string mapping to the database
//
// Parameters : add_id      : (language independent) id
//              new_text    : (language dependent) real text
//
// Globals    : -
//
// Returns    : bool        : new string has been added
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
bool StringDB::InsertStr
(
	MBCHAR const *			add_id,
	MBCHAR const *			new_text
)
{
	StringRecord *  newRec;

	if (AddStrNode(GetHead(add_id), add_id, new_text, newRec))
	{
		// No action: the new string was added successfully.
	}
	else
	{
		// A string with the same id already exists:
		// Generate a new one with a key (add_id + '#' + number) and maintain
		// a special key (add_id + "#COUNT") to keep track of the (sequence)
		// number.

		MBCHAR * 	tempstr	= new MBCHAR[strlen(add_id) + 7];
		sprintf(tempstr, "%s#COUNT", add_id);

		MBCHAR *	countstr;
		if (GetStrNode(GetHead(tempstr), tempstr, &countstr))
		{
			// No action: the special key has been created already.
		}
		else
		{
			// Create a new special key, initialised with count 1.
			AddStrNode(GetHead(tempstr), tempstr, "1     ", newRec);
			GetStrNode(GetHead(tempstr), tempstr, &countstr);
		}

		// Create a new numbered key.
		int const	count	= atoi(countstr);
		sprintf(tempstr, "%s#%d", add_id, count);
		AddStrNode(GetHead(tempstr), tempstr, new_text, newRec);

		// Update the sequence counter.
		sprintf(countstr, "%d", count + 1);

		delete [] tempstr;
	}

	return true;
}

//----------------------------------------------------------------------------
//
// Name       : StringDB::AddStrNode
//
// Description: Add a new node to the string tree.
//
// Parameters : ptr         : top of tree
//              add_id      : key (string)
//              new_text    : stored value (string)
//
// Globals    : -
//
// Returns    : bool        : a new node has been added
//              newPtr      : the new node, when added
//
// Remark(s)  : When the key already exists, the new node will not be added.
//
//----------------------------------------------------------------------------
bool StringDB::AddStrNode
(
	StringRecord * &		ptr,
	MBCHAR const *			add_id,
	MBCHAR const *			new_text,
	StringRecord * &		newPtr
)
{
	if (ptr)
	{
		// At a branch: traverse the tree to find the right place to add.
		int const	r	= strcmp(add_id, ptr->m_id);
		if (r < 0)
		{
			return AddStrNode(ptr->m_lesser, add_id, new_text, newPtr);
		}
		else if (0 < r)
		{
			return AddStrNode(ptr->m_greater, add_id, new_text, newPtr);
		}
		else
		{
			// Key exists: do not add
			return false;
		}
	}
	else
	{
		// At a leaf: add here.
		ptr				= new StringRecord();
		ptr->m_id		= new char[strlen(add_id) + 1];
		strcpy(ptr->m_id, add_id);
		ptr->m_text		= new char[strlen(new_text) + 1];
		strcpy(ptr->m_text, new_text);
		AssignIndex(ptr);
		newPtr			= ptr;
		return true;
	}
}






bool StringDB::GetText(MBCHAR const * get_id, MBCHAR ** new_text) const
{
	StringRecord const * tmp = GetHead(get_id);
	return GetStrNode(tmp, get_id, new_text);
}

//----------------------------------------------------------------------------
//
// Name       : StringDB::GetIdStr
//
// Description: Get the language independent id key of an index.
//
// Parameters : index	: index of the string
//
// Globals    : -
//
// Returns    : -
//
// Remark(s)  : Returns NULL for invalid indices.
//
//----------------------------------------------------------------------------
MBCHAR * StringDB::GetIdStr(StringId const & index) const
{
	Assert(0 <= index);
	Assert(static_cast<size_t>(index) < m_all.size());
	return (index < 0) || (index >= static_cast<sint32>(m_all.size())) ? NULL : m_all[index]->m_id;
}






bool StringDB::GetStrNode
(
    StringRecord const *	ptr,
    MBCHAR const *			add_id,
    MBCHAR **				new_text
) const
{
	if (ptr)
	{
		int const r	= strcmp(add_id, ptr->m_id);
		if (r < 0)
		{
			return GetStrNode(ptr->m_lesser, add_id, new_text);
		}
		else if (0 < r)
		{
			return GetStrNode(ptr->m_greater, add_id, new_text);
		}
		else
		{
			*new_text = ptr->m_text;
			return true;
		}
	}

	return false;
}

//----------------------------------------------------------------------------
//
// Name       : StringDB::Btree2Array
//
// Description: (Re)sort the string indices from the table.
//
// Parameters : -
//
// Globals    : -
//
// Returns    : -
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
void StringDB::Btree2Array(void)
{
	m_all.clear();

	for
	(
		std::vector<StringRecord *>::iterator p	= m_head.begin();
		p != m_head.end();
		++p
	)
	{
		if (*p) AssignIndex(*p);
	}
}

//----------------------------------------------------------------------------
//
// Name       : StringDB::AssignIndex
//
// Description: Assign indices to a - sorted - record tree.
//
// Parameters : ptr		: top of the tree
//
// Globals    : -
//
// Returns    : -
//
// Remark(s)  : Appends the - flattened - tree node references at the end of
//              m_all.
//
//----------------------------------------------------------------------------
void StringDB::AssignIndex(StringRecord * & ptr)

{
	if (ptr->m_lesser)
	{
		AssignIndex(ptr->m_lesser);
	}

	ptr->m_index = static_cast<StringId>(m_all.size());
	m_all.push_back(ptr);

	if (ptr->m_greater)
	{
		AssignIndex(ptr->m_greater);
	}
}






// A StringId indexes this translation's hash buckets. Even adding one
// unrelated key can move the index. Only the key can cross a save boundary.
// Zero length represents the no-string sentinel (including OnClose).
const char *StringDB::ReferenceKey(StringId index) const
{
	if (index == INDEX_INVALID) return "";
	const char *key = GetIdStr(index);
	if (!key || !*key || strlen(key) >= k_MAX_NAME_LEN)
	{
		c3errors_FatalDialog("Strings", "Invalid string reference %d.", index);
		return "";
	}
	return key;
}

bool StringDB::ResolveReference(const char *data, size_t length, StringId &index) const
{
	index = INDEX_INVALID;
	if (!length) return true;
	if (length >= k_MAX_NAME_LEN || memchr(data, 0, length)) return false;
	char key[k_MAX_NAME_LEN];
	memcpy(key, data, length);
	key[length] = 0;
	return GetStringID(key, index);
}

void StringDB::SerializeReference(CivArchive &archive, StringId &index) const
{
	if (archive.IsStoring())
	{
		const char *key = ReferenceKey(index);
		const uint16 length = static_cast<uint16>(strlen(key));
		archive.PutUINT16(length);
		if (length) archive.Store((uint8 *)key, length);
		return;
	}

	const uint16 length = archive.GetUINT16();
	char key[k_MAX_NAME_LEN];
	if (length >= sizeof(key))
	{
		archive.Reject("Invalid string key length %u.", unsigned(length));
		archive.CheckLoad();
		return;
	}
	if (length) archive.Load((uint8 *)key, length);
	key[length] = 0;
	if (!ResolveReference(key, length, index))
		archive.Reject("This language or mod lacks the saved string key '%s'.", key);
}

bool StringDB::GetStringID(MBCHAR const * str_id, StringId & index) const
{
	return GetIndexNode(GetHead(str_id), str_id, index);
}






bool StringDB::GetIndexNode
(
	StringRecord const *	ptr,
	MBCHAR const *			str_id,
	StringId &				index
) const
{

	sint32 r;

	if (ptr == NULL) {
		index = INDEX_INVALID; // fill index to prevent crash
		return false;
	} else {

		r = strcmp(str_id, ptr->m_id);
		if (r < 0) {
			return GetIndexNode(ptr->m_lesser, str_id, index);
		} else if (0 < r) {
			return GetIndexNode(ptr->m_greater, str_id, index);
		} else {
			index = ptr->m_index;
			return true;
		}
	}
}

//----------------------------------------------------------------------------
//
// Name       : StringDB::GetNameStr
//
// Description: Get the language dependent text of an index.
//
// Parameters : index	: index of the string
//
// Globals    : -
//
// Returns    : -
//
// Remark(s)  : Returns "BADSTRING" for invalid indices.
//
//----------------------------------------------------------------------------
MBCHAR const * StringDB::GetNameStr(StringId const & n) const
{
	Assert(n >= 0);
	return (n < 0) || (n >= static_cast<sint32>(m_all.size())) ? "BADSTRING" : m_all[n]->m_text;
}







MBCHAR const * StringDB::GetNameStr(MBCHAR const * s) const
{
	char	*tmp ;

	Assert(s != NULL);
	if(s == NULL) return NULL;

	if(GetText(s, &tmp)) {
		return (tmp) ;
	} else {
		return NULL;
	}

}

bool StringDB::ReadTable(Token &table, Entries entries)
{
	while (!g_abort_parse && table.GetType() != TOKEN_EOF)
	{
		if (table.GetType() != TOKEN_STRING)
		{
			c3errors_ErrorDialog(table.ErrStr(), "Missing string id");
			g_abort_parse = TRUE;
			return false;
		}

		char id[k_MAX_TOKEN_LEN];
		table.GetString(id);
		if (table.Next() != TOKEN_QUOTED_STRING)
		{
			c3errors_ErrorDialog(table.ErrStr(), table.GetType() == TOKEN_MISSING_QUOTE
			                     ? "Could not find end quote for id %s" : "Could not find text for id %s", id);
			g_abort_parse = TRUE;
			return false;
		}

		// Store the current value before advancing. Both insertion paths copy it.
		if (entries == Entries::MissingOnly)
		{
			StringRecord *record;
			AddStrNode(GetHead(id), id, table.GetString(), record);
		}
		else if (!InsertStr(id, table.GetString()))
		{
			c3errors_ErrorDialog(table.ErrStr(), "Could not insert string into string db");
			g_abort_parse = TRUE;
			return false;
		}
		table.Next();
	}
	return !g_abort_parse;
}

bool StringDB::Parse(MBCHAR *filename)
{
	// Keep numbered duplicates and explicit empty entries in the selected
	// language. Extra tables only supply keys the previous passes did not set.
	Token::StringTables files;
	std::unique_ptr<Token> table(new Token(filename, C3DIR_GAMEDATA, 0, nullptr,
	                                       Token::Lookup::Normal, &files));
	if (!ReadTable(*table, Entries::KeepAll)) return false;

	for (const std::string &path : files.defaults)
	{
		if (!table->LoadDefaults()) break;
		table.reset(new Token(path.c_str(), C3DIR_DIRECT, 0, nullptr, Token::Lookup::FallbackImport));
		if (!ReadTable(*table, Entries::MissingOnly)) return false;
	}

	if (table->LoadDefaults())
	{
		// Even an initial import is consumed by the constructor.
		table.reset(new Token("Strings.txt", C3DIR_GAMEDATA, 0, nullptr, Token::Lookup::BaseOnly, &files));
		if (!ReadTable(*table, Entries::MissingOnly)) return false;
	}

	InsertStr("UNIT_MYSTERY", "???");
	// Use export here so that the strings are in order of loading.
	// Nice way to find duplicates in the string database.
//	Export("AllStrings.txt");
	Btree2Array();		// re-index all entries

#ifdef _PLAYTEST
	// Saved message buttons refer to numeric string IDs. Append the optional
	// console strings after indexing so help text cannot renumber them.
	MBCHAR path[_MAX_PATH];
	if (g_civPaths->FindFile(C3DIR_GAMEDATA, "console_str.txt", path, true))
	{
		Token console(path, C3DIR_DIRECT);
		if (!ReadTable(console, Entries::MissingOnly)) return false;
	}
#endif
	return !g_abort_parse;
}

void StringDB::Export(MBCHAR * file)
{
	char buff[_MAX_PATH];
	MBCHAR *path = new MBCHAR[_MAX_PATH];
	g_civPaths->GetSpecificPath(C3DIR_GAMEDATA, path, TRUE);
	sprintf(buff, "%s%s%s", path, FILE_SEP, file);

	FILE* fout = fopen(buff, "w");

	DPRINTF(k_DBG_GAMESTATE, ("%s\n", buff));
	for (size_t i = 0; i < m_all.size(); ++i)
    {
		c3files_fprintf(fout, "%s\t\"%s\"\t%d\n",
                        m_all[i]->m_id,
                        m_all[i]->m_text,
                        m_all[i]->m_index
                       );
	}

	c3files_fclose(fout);
	delete[] path;
}
