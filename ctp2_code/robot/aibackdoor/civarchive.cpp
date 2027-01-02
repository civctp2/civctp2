//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Civilization archive for storing and loading the information to/from savegames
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
// - Generate debug version when set.
//
// ARCHIVE_TYPE_CHECK
//
//
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - Added put and get methods for MBCHAR* (Aug 24th 2005 Martin Gühmann)
// - Removed DoubleUp method. (Sep 9th 2005 Martin Gühmann)
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "c3types.h"

#include "c3errors.h"
#include "TextFormat.h"
#include <new>

#include "civarchive.h"

#ifndef USE_COM_REPLACEMENT
STDMETHODIMP CivArchive::QueryInterface(REFIID riid, void **obj)
{
	return E_NOINTERFACE;
}

STDMETHODIMP_(ULONG) CivArchive::AddRef()
#else
uint32 CivArchive::AddRef()
#endif
{
	return ++m_refCount;
}

#ifndef USE_COM_REPLACEMENT
STDMETHODIMP_(ULONG) CivArchive::Release()
#else
uint32 CivArchive::Release()
#endif
{
	--m_refCount;
	if(m_refCount)
		return m_refCount;

	delete this;
	return 0;
}

#define k_ALLOC_SIZE		((size_t)8096)

CivArchive::CivArchive()
{
	Assert (0 < k_ALLOC_SIZE);
	m_refCount = 0;
	m_pbBaseMemory = new uint8[k_ALLOC_SIZE];
	m_ulAllocated = k_ALLOC_SIZE;
	m_pbInsert = m_pbBaseMemory;
	m_ulLength = 0;
	m_bIsStoring = true;
}

CivArchive::CivArchive(size_t ulSize)
{
	Assert(0<ulSize);
	m_refCount = 0;
	m_pbBaseMemory = new uint8[ulSize];
	m_ulAllocated = ulSize;
	m_pbInsert = m_pbBaseMemory;
	m_ulLength = ulSize;
	m_bIsStoring = false;
}

CivArchive::~CivArchive()
{
	delete [] m_pbBaseMemory;
	m_pbBaseMemory = NULL;
}

void CivArchive::SetSize(size_t ulSize)
{
	delete [] m_pbBaseMemory ;
	m_pbBaseMemory = NULL;

	Assert(0<ulSize);
	m_pbBaseMemory = new uint8[ulSize] ;
	m_ulAllocated = ulSize ;
	m_pbInsert = m_pbBaseMemory ;
	m_ulLength = ulSize ;
	m_bIsStoring = false ;
}

void CivArchive::DoubleExpand(size_t ulAmount)
{

	if (ulAmount > SIZE_MAX - m_ulLength) throw std::bad_alloc();
	const size_t required = m_ulLength + ulAmount;
	size_t ulSize = m_ulAllocated;
	while (ulSize < required)
	{
		ulSize = !ulSize || ulSize > SIZE_MAX / 2 ? required : 2 * ulSize;
	}

	uint8* pbData = new uint8[ulSize];
	memcpy(pbData, m_pbBaseMemory, m_ulLength);
	m_pbInsert = pbData + (m_pbInsert - m_pbBaseMemory);
	m_ulAllocated = ulSize;
	delete [] m_pbBaseMemory;
	m_pbBaseMemory = pbData;
}

void CivArchive::Store(uint8 *pbData, size_t ulLen)
{
#ifdef ARCHIVE_TYPE_CHECK
TypeCheck(TYPE_CHECK_ARRAY);
#endif // ARCHIVE_TYPE_CHECK

	Assert(m_bIsStoring);
	if (ulLen == 0) return; // Empty arrays may have a null data pointer.

	if (ulLen > m_ulAllocated - m_ulLength)
		DoubleExpand(ulLen);

	memcpy(m_pbInsert, pbData, ulLen);
	m_pbInsert += ulLen;
	m_ulLength += ulLen;
}

void CivArchive::Reject(const char *format, ...)
{
	if (!m_error.empty()) return;
	va_list args;
	va_start(args, format);
	m_error = TextFormat::VFormat(format, args);
	va_end(args);
	if (!m_gameFile)
		c3errors_FatalDialog("Archive", "%s", m_error.c_str());
}

void CivArchive::CheckLoad() const
{
	if (!m_error.empty()) throw LoadError();
}

void CivArchive::StopLoading(const char *reason)
{
	Reject("%s", reason);
	CheckLoad();
}

const uint8 *CivArchive::ReadBytes(size_t count)
{
#ifdef ARCHIVE_TYPE_CHECK
	TypeCheck(TYPE_CHECK_ARRAY);
#endif
	Assert(!m_bIsStoring);
	const size_t offset = m_pbInsert - m_pbBaseMemory;
	if (offset > m_ulLength || count > m_ulLength - offset)
		StopLoading("Unexpected end of saved data.");
	const uint8 *bytes = m_pbInsert;
	m_pbInsert += count;
	return bytes;
}

void CivArchive::Load(uint8 *pbData, size_t ulLen)
{
	const uint8 *bytes = ReadBytes(ulLen);
	if (ulLen == 0) return;
	Assert(pbData);
	memcpy(pbData, bytes, ulLen);
}

#ifndef HUNT_SERIALIZE

void CivArchive::StoreChunk(uint8 *start, uint8 *end)
{
	Store(start, (end-start));
}

void CivArchive::LoadChunk(uint8 *start, uint8 *end)
{
	Load(start, (end-start));
}

#endif // HUNT_SERIALIZE

enum
{
	TYPE_CHECK_UNKNOWN,
	TYPE_CHECK_SINT8,
	TYPE_CHECK_UINT8,
	TYPE_CHECK_SINT16,
	TYPE_CHECK_UINT16,
	TYPE_CHECK_SINT32,
	TYPE_CHECK_UINT32,
	TYPE_CHECK_SINT64,
	TYPE_CHECK_UINT64,
	TYPE_CHECK_DOUBLE,
	TYPE_CHECK_ARRAY
};

void CivArchive::TypeCheck(const uint8 archive_type_check)
{
	if (m_bIsStoring)
	{
		if ((m_ulLength + 1) >= m_ulAllocated)
			DoubleExpand(1);

		*m_pbInsert = uint8(archive_type_check);
		m_pbInsert++;
		m_ulLength++;
	}
	else
	{
#if defined(_DEBUG) || defined(USE_LOGGING)
		uint8 val = *m_pbInsert;
#endif
		m_pbInsert++;

		Assert(archive_type_check == val);
	}
}

void CivArchive::PerformMagic(uint32 id)
{
	PutUINT32(k_ARCHIVE_MAGIC_VALUE_1);
	PutUINT32(k_ARCHIVE_MAGIC_VALUE_2);
	PutUINT32(id);
}

void CivArchive::TestMagic(uint32 id)
{
	if (GetUINT32() == k_ARCHIVE_MAGIC_VALUE_1)
		if (GetUINT32() == k_ARCHIVE_MAGIC_VALUE_2)
			if (GetUINT32() == id)
				return;

	StopLoading("The saved data does not match the expected record type.");
}

void CivArchive::PutDoubleString(const double &val)
{
	char buf[256];
	sprintf(buf, "%8.8le", val);

	if(buf[0] != '-')
	{
		memmove(&buf[12], &buf[13], 3);
	}
	else
	{
		memmove(&buf[13], &buf[14], 3);
	}

	Store((uint8*)buf, strlen(buf));
}

//----------------------------------------------------------------------------
//
// Name       : CivArchive::DumpStream
//
// Description: Dumps the byte stream to a file, so that the content can be
//              checked. Useful to check for byte compatibilty between 32 and
//              64 bit versions or just for diffrences between two copies
//              of the game where no differences are expected.
//
// Parameters : fileName         : The name of the file where the stream
//                                 should be written to. If it is a relative
//                                 it will be relative to the executable.
//
// Globals    : -
//
// Returns    : -
//
// Remark(s)  : -
//
//----------------------------------------------------------------------------
void CivArchive::DumpStream(const MBCHAR* fileName)
{
	FILE* fp = fopen(fileName, "wb");
	fwrite(GetStream(), StreamLen(), 1, fp);
	fclose(fp);
}

void CivArchive::ResetForLoad()
{
	m_pbInsert = m_pbBaseMemory;
	SetLoad();
}
