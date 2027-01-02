#include "c3.h"
#include "ArchiveText.h"
#include "SlicConst.h"
#include "SlicEngine.h"
#include "diplomattypes.h"
#include "civarchive.h"

const char *slic_const_test_names[] = {
	"Continue",
	"GetInput",
	"Stop",
};

void slicconst_Initialize()
{
	sint32 i;
	for(i = 0; i < SLIC_CONST_MAX; i++) {
		g_slicEngine->AddConst(slic_const_test_names[i], i);
	}

	DiplomatTypes::InitializeSlicConsts();
}

void SlicConst::Serialize(CivArchive &archive)
{
	if (archive.IsStoring())
	{
		ArchiveText::StoreCounted<uint16>(archive, m_name, "script constant", ArchiveText::Included);
		archive << m_value;
	}
	else
	{
		m_name = ArchiveText::Copy(ArchiveText::LoadCounted<uint16>(archive, "script constant", ArchiveText::Included));
		archive >> m_value;
	}
}
