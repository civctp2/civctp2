#include "c3.h"
#include "ArchiveText.h"
#include "SlicRecord.h"
#include "SlicEngine.h"
#include "MessagePool.h"
#include "civarchive.h"
#include "player.h"
#include "dynarr.h"
#include "SlicSegment.h"
#include "slicif.h"

extern MessagePool *g_theMessagePool;
extern Player **g_player;

SlicRecord::SlicRecord(sint32 owner, const MBCHAR *title, const MBCHAR *text,
					   SlicSegment *segment)
{
	m_owner = owner;

	if(title) {
		m_title = new char[strlen(title) + 1];
		strcpy(m_title, title);
	} else {
		m_title = NULL;
	}

	if(text) {
		m_text = new char[strlen(text) + 1];
		strcpy(m_text, text);
	} else {
		m_text = NULL;
	}
	m_segment = segment;
}

SlicRecord::SlicRecord(CivArchive &archive)
{
	Serialize(archive);
}

SlicRecord::~SlicRecord()
{
	if(m_title) {
		delete [] m_title;
		m_title = NULL;
	}

	if(m_text) {
		delete [] m_text;
		m_text = NULL;
	}
}

void SlicRecord::Serialize(CivArchive &archive)
{
	if (archive.IsStoring())
	{
		archive << m_owner;
		ArchiveText::Store(archive, m_title, k_MAX_TEXT_LEN, "tutorial title", ArchiveText::NegativeIfAbsent);
		ArchiveText::Store(archive, m_text, k_MAX_TEXT_LEN, "tutorial text", ArchiveText::NegativeIfAbsent);
		ArchiveText::Store(archive, m_segment->GetName(), k_MAX_SLIC_STRING, "tutorial script");
	}
	else
	{
		archive >> m_owner;
		m_title = ArchiveText::Load(archive, k_MAX_TEXT_LEN, "tutorial title", ArchiveText::NegativeIfAbsent);
		m_text = ArchiveText::Load(archive, k_MAX_TEXT_LEN, "tutorial text", ArchiveText::NegativeIfAbsent);
		char *segment = ArchiveText::Load(archive, k_MAX_SLIC_STRING, "tutorial script");
		m_segment = g_slicEngine->GetSegment(segment);
		delete [] segment;
	}
}

void SlicRecord::Reconstitute()
{
	sint32 i;
	for(i = g_player[m_owner]->m_messages->Num() - 1; i >= 0; i--) {
		if(g_player[m_owner]->m_messages->Access(i).GetClass() ==
		   k_HACK_RECONSTITUTED_CLASS) {
			g_player[m_owner]->m_messages->Access(i).Kill();
		}
	}

	Message msg = g_theMessagePool->Recreate(m_owner, m_text, m_title);
	Assert(g_theMessagePool->IsValid(msg));
	if(g_theMessagePool->IsValid(msg)) {
		msg.SetClass(k_HACK_RECONSTITUTED_CLASS);
		msg.Show();
	}
}
