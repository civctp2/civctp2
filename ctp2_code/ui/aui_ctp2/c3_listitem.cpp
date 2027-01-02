#include "c3.h"
#include "aui.h"
#include "aui_item.h"
#include "aui_uniqueid.h"
#include "aui_ldl.h"
#include "aui_bitmapfont.h"

#include "pattern.h"
#include "patternbase.h"

#include "c3_listitem.h"
#include "c3_static.h"

c3_ListItem::c3_ListItem(AUI_ERRCODE *retval, MBCHAR const * ldlBlock)
:
	aui_ImageBase(ldlBlock),
	aui_TextBase(ldlBlock, (MBCHAR *)NULL),
	aui_Item( retval, aui_UniqueId(), ldlBlock),
	PatternBase(ldlBlock, (MBCHAR *)NULL)
{
	Assert( AUI_SUCCESS(*retval) );
}


c3_ListItem::~c3_ListItem()
{
	ListPos position = m_childList->GetHeadPosition();

	for ( size_t i = m_childList->L(); i; i-- )
		delete m_childList->GetNext( position );
}

sint32 c3_ListItem::Compare(c3_ListItem *item2, uint32 column)
{

	return 0;
}

SingleListItem::SingleListItem(AUI_ERRCODE *retval, MBCHAR const *name, sint32 value, MBCHAR const * ldlBlock)
	:
	aui_ImageBase(ldlBlock),
	aui_TextBase(ldlBlock, (MBCHAR *)NULL),
	c3_ListItem( retval, ldlBlock)
{
	Assert( AUI_SUCCESS(*retval) );
	if ( !AUI_SUCCESS(*retval) ) return;

	*retval = InitCommonLdl(name, value, ldlBlock);
	Assert( AUI_SUCCESS(*retval) );
}

AUI_ERRCODE SingleListItem::InitCommonLdl(MBCHAR const *name, sint32 value, MBCHAR const * ldlBlock)
{
	m_name = name;
	m_value = value;

	MBCHAR			block[ k_AUI_LDL_MAXBLOCK + 1 ];
	sprintf(block, "%s.%s", ldlBlock, "Name");
    AUI_ERRCODE     retval = AUI_ERRCODE_OK;
	AddChild(new c3_Static(&retval, aui_UniqueId(), block));

	Update();

	return retval;
}

void SingleListItem::Update(void)
{
	c3_Static * subItem = (c3_Static *)GetChildByIndex(0);

	subItem->SetFittedText(m_name.c_str());
}

sint32 SingleListItem::Compare(c3_ListItem *item2, uint32 column)
{
	if (column != 0) return 0;
	return m_name.compare(static_cast<SingleListItem *>(item2)->GetName());
}
