//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : List box handling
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
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - Prevented crash (access to deleted memory).
// - #01 Optimized sorting of list entries.
//   (L. Hirth 7/2004)
// - Corrected ambiguous function reference.
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "ctp2_listitem.h"
#include "ctp2_listbox.h"
#include "DisplayText.h"

#include "aui.h"

#include "aui_ui.h"                 // g_ui
#include "aui_ldl.h"
#include "aui_uniqueid.h"
#include "aui_ranger.h"
#include "aui_window.h"
#include "aui_item.h"
#include "aui_switch.h"
#include "aui_blitter.h"

#include "c3_header.h"
#include "c3_ranger.h"
#include "c3_listitem.h"
#include "profileDB.h"

#include "ctp2_dropdown.h"

#include "pattern.h"
#include "primitives.h"
#include "colorset.h"               // g_colorSet

#include "ctp2_Menu.h"
#include "ctp2_MenuButton.h"
#include "aui_dragdropwindow.h"

#include "ldl_data.hpp"

uint32 ctp2_ListBox::m_ctp2_listboxClassId = aui_UniqueId();

ctp2_ListBox::ctp2_ListBox(
	AUI_ERRCODE *retval,
	uint32 id,
	const MBCHAR *ldlBlock,
	ControlActionCallback *ActionFunc,
	Cookie cookie )
	:
	aui_ImageBase( ldlBlock),
	aui_TextBase( ldlBlock, (MBCHAR *)NULL ),
	aui_ListBox(),
	PatternBase(ldlBlock, (MBCHAR *)NULL)
{
	*retval = aui_Region::InitCommonLdl( id, ldlBlock );
	Assert( AUI_SUCCESS(*retval) );
	if ( !AUI_SUCCESS(*retval) ) return;

	*retval = aui_SoundBase::InitCommonLdl( ldlBlock );
	Assert( AUI_SUCCESS(*retval) );
	if ( !AUI_SUCCESS(*retval) ) return;

	*retval = aui_Control::InitCommonLdl( ldlBlock, ActionFunc, cookie );
	Assert( AUI_SUCCESS(*retval) );
	if ( !AUI_SUCCESS(*retval) ) return;

	*retval = aui_ListBox::InitCommonLdl( ldlBlock );
	Assert( AUI_SUCCESS(*retval) );
	if ( !AUI_SUCCESS(*retval) ) return;

	*retval = InitCommonLdl( ldlBlock );
	Assert( AUI_SUCCESS(*retval) );
	if ( !AUI_SUCCESS(*retval) ) return;

	*retval = CreateRangersAndHeader( ldlBlock );
	Assert( AUI_SUCCESS(*retval) );
	if ( !AUI_SUCCESS(*retval) ) return;
}

ctp2_ListBox::ctp2_ListBox(
	AUI_ERRCODE *retval,
	uint32 id,
	sint32 x,
	sint32 y,
	sint32 width,
	sint32 height,
	const MBCHAR *pattern,
	sint32 bevelWidth,
	sint32 bevelType,
	ControlActionCallback *ActionFunc,
	Cookie cookie)
	:
	aui_ImageBase((sint32) 0),
	aui_TextBase((MBCHAR const *) NULL, (uint32) 0),
	aui_ListBox(),
	PatternBase(pattern)
{
	*retval = aui_Region::InitCommon( id, x, y, width, height );
	Assert( AUI_SUCCESS(*retval) );
	if ( !AUI_SUCCESS(*retval) ) return;

	*retval = aui_SoundBase::InitCommon( (const MBCHAR **)NULL );
	Assert( AUI_SUCCESS(*retval) );
	if ( !AUI_SUCCESS(*retval) ) return;

	*retval = aui_Control::InitCommon(ActionFunc, cookie);
	Assert( AUI_SUCCESS(*retval) );
	if ( !AUI_SUCCESS(*retval) ) return;

	*retval = aui_ListBox::InitCommon();
	Assert( AUI_SUCCESS(*retval) );
	if ( !AUI_SUCCESS(*retval) ) return;

	*retval = InitCommon(bevelWidth, bevelType);
	Assert( AUI_SUCCESS(*retval) );
	if ( !AUI_SUCCESS(*retval) ) return;

	*retval = CreateRangersAndHeader( NULL );
	Assert( AUI_SUCCESS(*retval) );
	if ( !AUI_SUCCESS(*retval) ) return;
}

ctp2_ListBox::~ctp2_ListBox()
{
	ListPos position = m_pane->ChildList()->GetHeadPosition();
	for ( size_t i = m_pane->ChildList()->L(); i; i-- )
	{
		aui_Item *item = (aui_Item *)m_pane->ChildList()->GetNext(position);
		delete item;
	}
	m_pane->ChildList()->DeleteAll();
}

AUI_ERRCODE ctp2_ListBox::InitCommonLdl( const MBCHAR *ldlBlock )
{
	ldl_datablock * block = aui_Ldl::FindDataBlock(ldlBlock);
	Assert( block != NULL );
	if ( !block ) return AUI_ERRCODE_LDLFINDDATABLOCKFAILED;

	sint32 bevelWidth   = block->GetInt( k_AUI_LDL_BEVELWIDTH );
	sint32 bevelType    = block->GetInt( k_AUI_LDL_BEVELTYPE );

	return InitCommon(bevelWidth, bevelType);
}

AUI_ERRCODE ctp2_ListBox::InitCommon(sint32 bevelWidth, sint32 bevelType)
{
	m_drawMask = k_AUI_REGION_DRAWFLAG_UPDATE
		| k_AUI_REGION_DRAWFLAG_MOUSELGRABINSIDE
		| k_AUI_REGION_DRAWFLAG_MOUSELDROPINSIDE
		| k_AUI_REGION_DRAWFLAG_MOUSELDOUBLECLICKINSIDE
		| k_AUI_REGION_DRAWFLAG_KEYBOARDFOCUSCHANGE;

	m_bevelWidth = bevelWidth;
	m_bevelType = bevelType;
	m_menuButton = NULL;

	m_borderOffset = { 0, 0, 0, 0 };

	return AUI_ERRCODE_OK;
}

AUI_ERRCODE ctp2_ListBox::CreateRangersAndHeader( const MBCHAR *ldlBlock )
{
	AUI_ERRCODE errcode = AUI_ERRCODE_OK;
	const MBCHAR		*patternFilename = NULL;

	if (m_pattern)
		patternFilename = m_pattern->GetFilename();

	static MBCHAR block[ k_AUI_LDL_MAXBLOCK + 1 ];

	if ( ldlBlock )
	{

		if ( m_header )
		{
			RemoveChild( m_header->Id() );
			delete m_header;
			m_header = NULL;
		}

		sprintf( block, "%s.%s", ldlBlock, k_AUI_LISTBOX_LDL_HEADER );

		if (aui_Ldl::FindDataBlock(block))
			m_header = new c3_Header(
				&errcode,
				aui_UniqueId(),
				block );
	}

	if ( !m_header )
		m_header = new c3_Header(
			&errcode,
			aui_UniqueId(),
			0, 0, 0, 0 );

	Assert( AUI_NEWOK(m_header,errcode) );
	if ( !AUI_NEWOK(m_header,errcode) ) return AUI_ERRCODE_MEMALLOCFAILED;

	AddChild( m_header );

	ListPos position = m_header->ChildList()->GetHeadPosition();
	for ( size_t i = m_header->ChildList()->L(); i; i-- )
		m_widthList->AddTail(
			m_header->ChildList()->GetNext( position )->Width() );

	if ( ldlBlock )
	{
		sprintf( block, "%s.%s", ldlBlock, k_AUI_LISTBOX_LDL_RANGERY );

		if (aui_Ldl::FindDataBlock(block))
			m_verticalRanger = new c3_Ranger(
				&errcode,
				aui_UniqueId(),
				block,
				ListBoxRangerActionCallback,
				this );
	}

	if ( !m_verticalRanger )
		m_verticalRanger = new c3_Ranger(
			&errcode,
			aui_UniqueId(),
			0, 0, 0, 0,
			AUI_RANGER_TYPE_SCROLLER,
			AUI_RANGER_ORIENTATION_VERTICAL,
			patternFilename,
			ListBoxRangerActionCallback,
			this );

	Assert( AUI_NEWOK(m_verticalRanger,errcode) );
	if ( !AUI_NEWOK(m_verticalRanger,errcode) )
		return AUI_ERRCODE_MEMALLOCFAILED;

	AddChild( m_verticalRanger );

	if ( ldlBlock )
	{
		sprintf( block, "%s.%s", ldlBlock, k_AUI_LISTBOX_LDL_RANGERX );

		if (aui_Ldl::FindDataBlock(block))
			m_horizontalRanger = new c3_Ranger(
				&errcode,
				aui_UniqueId(),
				block,
				ListBoxRangerActionCallback,
				this );
	}

	if ( !m_horizontalRanger )
		m_horizontalRanger = new c3_Ranger(
			&errcode,
			aui_UniqueId(),
			0, 0, 0, 0,
			AUI_RANGER_TYPE_SCROLLER,
			AUI_RANGER_ORIENTATION_HORIZONTAL,
			patternFilename,
			ListBoxRangerActionCallback,
			this );

	Assert( AUI_NEWOK(m_horizontalRanger,errcode) );
	if ( !AUI_NEWOK(m_horizontalRanger,errcode) )
		return AUI_ERRCODE_MEMALLOCFAILED;

	AddChild( m_horizontalRanger );

	sint32 maxRangerSize = m_verticalRanger->Width();
	if ( m_horizontalRanger->Height() > maxRangerSize )
		maxRangerSize = m_horizontalRanger->Height();

	if ( maxRangerSize )
		SetRangerSize( maxRangerSize );
	else
		RepositionRangers();

	CalculateDimensions();
	RepositionHeaderSwitches();

	return AUI_ERRCODE_OK;
}

void ctp2_ListBox::Clear(void)
{
	BuildListStart(); // Do not sort anything in the list while we are clearing it

	ListPos position = m_pane->ChildList()->GetHeadPosition();
	for ( size_t i = m_pane->ChildList()->L(); i; i-- )
	{
		aui_Item *item = (aui_Item *)m_pane->ChildList()->GetNext( position );

		RemoveItem(item->Id());
		delete item;
	}

	m_draw |= m_drawMask & k_AUI_REGION_DRAWFLAG_UPDATE;

	m_pane->ChildList()->DeleteAll();

	BuildListEnd(); // Now sort again and do whatever is necessary.
}

void ctp2_ListBox::RestoreSortPreference(const char * profileKey, sint32 defaultColumn)
{
	m_sortProfileKey = profileKey;
	m_sortColumn = defaultColumn;
	if (!g_theProfileDB)
		return;

	// The signed, one-based column stores the direction. Zero means no sort.
	const sint32 value = g_theProfileDB->GetValueByName(profileKey);
	// The header starts with a dummy switch before the real columns.
	const sint32 headerSize = static_cast<sint32>(m_header->ChildList()->L());
	if (value == 0 || value <= -headerSize || value >= headerSize)
		return;

	CalculateDimensions();
	const bool ascending = value > 0;
	GetHeaderSwitchByIndex(ascending ? value : -value)->SetState(ascending ? 1 : 2);
}

const MBCHAR *ctp2_ListBox::ColumnText(aui_Region *parent, sint32 column)
{
	if (!parent) return nullptr;
	auto *cell = static_cast<aui_Control *>(parent->GetChildByIndex(column));
	return cell ? cell->GetText() : nullptr;
}

void ctp2_ListBox::SetTextSortColumns(std::initializer_list<sint32> columns, SortText label)
{
	if (!label)
		label = [](ctp2_ListItem *row, sint32 column) -> DisplayText::Label {
			return ColumnText(row, column);
		};
	for (sint32 column : columns)
	{
		if (column < 0) continue;
		if (static_cast<size_t>(column) >= m_textColumns.size())
			m_textColumns.resize(static_cast<size_t>(column) + 1);
		m_textColumns[column] = label;
	}
}

AUI_ERRCODE ctp2_ListBox::SortByColumn(
	sint32 column,
	BOOL ascending )
{
	if ( column == -1 ) return AUI_ERRCODE_OK;

	// A repeated sort during a list refresh must not undo manual scrolling.
	bool follow = false;
	if (m_followSelectionOnSort && (column != m_sortColumn || ascending != m_sortAscending)
	    && m_verticalRanger && m_itemsPerHeight > 0 && GetSelectedList()->L() == 1) {
		sint32 top, bottom;
		GetDisplayRange(top, bottom);
		sint32 const selected = GetSelectedItemIndex();
		follow = top <= selected && selected <= bottom;
	}

	Assert( 0 <= column && column < m_numColumns );
	if ( 0 > column || column >= m_numColumns ) return AUI_ERRCODE_INVALIDPARAM;

	if (m_sortProfileKey && g_theProfileDB && (m_sortColumn != column || m_sortAscending != ascending))
	{
		const sint32 value = ascending ? column + 1 : -(column + 1);
		if (value != g_theProfileDB->GetValueByName(m_sortProfileKey))
		{
			g_theProfileDB->SetValueByName(m_sortProfileKey, value);
			g_theProfileDB->Save();
		}
	}
	m_sortColumn = static_cast<sint32>(column);
	m_sortAscending = ascending;

	if (m_numRows <= 1) return AUI_ERRCODE_OK;

	if (static_cast<size_t>(column) < m_textColumns.size() && m_textColumns[column])
	{
		DisplayText::SortRows(m_numRows, ascending != FALSE,
			[this, column](sint32 i) {
				return m_textColumns[column](static_cast<ctp2_ListItem *>(GetItemByIndex(i)), column);
			},
			[this](sint32 a, sint32 b) { SwitchItems(a, b); });
	}
	else
		SortByComparison();

	RepositionItems();
	if (follow)
		EnsureItemVisible(GetSelectedItemIndex());

	return AUI_ERRCODE_OK;
}

void ctp2_ListBox::SortByComparison()
{
	sint32 cycles = 0;
	BOOL changed;
	do
	{
		changed = FALSE;

		for ( sint32 i = 0; i < m_numRows-1-cycles; i++ )
		{
			ListPos positionA = m_pane->ChildList()->FindIndex( i );
			ListPos positionB = positionA;

			c3_ListItem *itemA = (c3_ListItem *)m_pane->ChildList()->GetNext( positionB );
			c3_ListItem *itemB = (c3_ListItem *)m_pane->ChildList()->GetAt( positionB );

			if ( m_sortAscending ?
				itemA->Compare(itemB, m_sortColumn) > 0 :
				itemA->Compare(itemB, m_sortColumn) < 0 )
			{
				SwitchItems( i, i + 1 );
				changed = TRUE;
			}
		}
	++cycles;
	} while ( changed );
}

AUI_ERRCODE ctp2_ListBox::Draw(aui_Surface *surf, sint32 x, sint32 y)
{
	aui_Region::Draw(surf, x, y);

	if (IsHidden()) return AUI_ERRCODE_OK;

	if ( !surf ) surf = m_window->TheSurface();

	sint32 headerHeight = m_header->IsHidden() ? 0 : m_header->Height();

	RECT rect = { m_borderOffset.left, -headerHeight + m_borderOffset.top,
				  m_width - m_borderOffset.right, m_height - m_borderOffset.bottom };
	OffsetRect( &rect, m_x + x, m_y + y );
	ToWindow( &rect );

	sint32 minVertical = m_verticalRanger->GetValueY();
	sint32 maxVertical = minVertical + m_itemsPerHeight;

	if ( maxVertical > static_cast<sint32>(m_numRows) ) maxVertical = static_cast<sint32>(m_numRows);

	RECT selectRect = rect;
	InflateRect( &selectRect, -1, 0 );

	ListPos position = m_visualSelectedList->GetHeadPosition();

		for ( size_t i = m_visualSelectedList->L(); i; i-- )
		{
			sint32 itemIndex = m_visualSelectedList->GetNext( position );
			if ( minVertical <= itemIndex && itemIndex < maxVertical )
			{
				selectRect.top = rect.top + headerHeight
					+ ( itemIndex - minVertical ) * m_maxItemHeight;
				selectRect.bottom = selectRect.top + m_maxItemHeight;

				g_ui->TheBlitter()->ColorBlt(surf, &selectRect,
											 RGB(255,179,69), 0);
				GetItemByIndex(itemIndex)->Draw(surf);
			}
		}

	return AUI_ERRCODE_OK;
}

AUI_ERRCODE ctp2_ListBox::DrawThis( aui_Surface *surface, sint32 x, sint32 y )
{
	if (IsHidden()) return AUI_ERRCODE_OK;

	if ( !surface ) surface = m_window->TheSurface();

	sint32 headerHeight = m_header->IsHidden() ? 0 : m_header->Height();

	RECT rect = { 0, -headerHeight, m_width, m_height };
	OffsetRect( &rect, m_x + x, m_y + y );
	ToWindow( &rect );

	if (m_bevelWidth > 0) {
		RECT bevelRect = rect;
		if (!m_verticalRanger->IsHidden())
			bevelRect.right += m_rangerSize;
		if (!m_horizontalRanger->IsHidden())
			bevelRect.bottom += m_rangerSize;
		InflateRect(&bevelRect, m_bevelWidth, m_bevelWidth);

		if ( m_pattern ) {
			if ( m_srcWidthPix || m_srcHeightPix ) {
				RECT srcRect = { m_srcX, m_srcY, m_srcX + m_srcWidthPix, m_srcY + m_srcHeightPix };
				m_pattern->Draw( surface, &bevelRect, &srcRect );
			}
			else {
				m_pattern->Draw( surface, &bevelRect );
			}
		}

		if(GetNumberOfLayers() > 0)	{

			RECT layerRectangle = { 0, 0, m_width, m_height };
			OffsetRect(&layerRectangle, m_x + x, m_y + y);
			ToWindow(&layerRectangle);
			DrawLayers(surface, &layerRectangle);
		} else
			DrawThisStateImage(0, surface, &bevelRect);

		if ( m_bevelType == 2 ) {
			primitives_FrameThickRect16( surface, &bevelRect, g_colorSet->GetColor( COLOR_UI_BOX ), m_bevelWidth );
		}
		else {
			primitives_BevelRect16( surface, &bevelRect, m_bevelWidth, m_bevelType, 16, 16 );
		}

		if ( surface == m_window->TheSurface() )
			m_window->AddDirtyRect( &bevelRect );
	} else {
		if ( m_pattern ) {
			if ( m_srcWidthPix || m_srcHeightPix ) {
				RECT srcRect = { m_srcX, m_srcY, m_srcX + m_srcWidthPix, m_srcY + m_srcHeightPix };
				m_pattern->Draw( surface, &rect, &srcRect );
			}
			else {
				m_pattern->Draw( surface, &rect );
			}
		}

		if(GetNumberOfLayers() > 0)	{

			RECT layerRectangle = { 0, 0, m_width, m_height };
			OffsetRect(&layerRectangle, m_x + x, m_y + y);
			ToWindow(&layerRectangle);
			DrawLayers(surface, &layerRectangle);
		} else
			DrawThisStateImage(0, surface, &rect);

		if(m_window->GetFocusControl() == this) {
			primitives_FrameThickRect16(surface, &rect, g_colorSet->GetColor(COLOR_UI_BOX), 3);
		}
		m_window->AddDirtyRect(&rect);
	}

	return AUI_ERRCODE_OK;
}

void ctp2_ListBox::PostChildrenCallback(aui_MouseEvent *mouseData)
{
	aui_ListBox::PostChildrenCallback(mouseData);
	if (!m_menu)
		return;

	// Use this event, including drags and moves outside the popup. A window
	// change can update the mouse state without dispatching MouseMoveAway.
	const sint32 x = mouseData->position.x - m_x - m_pane->X();
	const sint32 y = mouseData->position.y - m_y - m_pane->Y();
	aui_Region *seen = GetWhichSeesMouse();
	sint32 index = -1;
	if (x >= 0 && x < WidthForItems() && y >= 0 && y < HeightForItems()
	    && m_maxItemHeight > 0 && !IsHidden() && !IsDisabled()
	    && (!seen || seen == this || IsItem(seen)))
	{
		index = m_verticalRanger->GetValueY() + y / m_maxItemHeight;
		if (index >= m_numRows)
			index = -1;
	}
	m_menu->SetHoverIndex(index);
}

void ctp2_ListBox::MouseLDragAway( aui_MouseEvent *mouseData )
{
	if (IsDisabled()) return;

	aui_ListBox::MouseLDragAway(mouseData);

	if ( GetMouseOwnership() == this )
	{
		if(m_menuButton) {
			if(mouseData->position.y < Y()) {
				SetWhichSeesMouse(NULL);
				m_menuButton->MouseLGrabInside(mouseData);
			}
		}
	}
}

AUI_ERRCODE ctp2_ListBox::DoneInstantiatingThis(const MBCHAR *ldlBlock)
{
	ldl_datablock * block = aui_Ldl::FindDataBlock((MBCHAR *) ldlBlock);
	Assert( block != NULL );
	if ( !block ) return AUI_ERRCODE_LDLFINDDATABLOCKFAILED;

	m_borderOffset.left   = block->GetAttributeType(k_AUI_LDL_BORDER_LEFT) == ATTRIBUTE_TYPE_INT ?
			block->GetInt(k_AUI_LDL_BORDER_LEFT) : block->GetInt(k_AUI_LDL_BORDER_WIDTH);
	m_borderOffset.right  = block->GetAttributeType(k_AUI_LDL_BORDER_RIGHT) == ATTRIBUTE_TYPE_INT ?
			block->GetInt(k_AUI_LDL_BORDER_RIGHT) : block->GetInt(k_AUI_LDL_BORDER_WIDTH);
	m_borderOffset.top    = block->GetAttributeType(k_AUI_LDL_BORDER_TOP) == ATTRIBUTE_TYPE_INT ?
			block->GetInt(k_AUI_LDL_BORDER_TOP) : block->GetInt(k_AUI_LDL_BORDER_HEIGHT);
	m_borderOffset.bottom = block->GetAttributeType(k_AUI_LDL_BORDER_BOTTOM) == ATTRIBUTE_TYPE_INT ?
			block->GetInt(k_AUI_LDL_BORDER_BOTTOM) : block->GetInt(k_AUI_LDL_BORDER_HEIGHT);

	Resize(Width() + m_borderOffset.left + m_borderOffset.right,
			Height() + m_borderOffset.top + m_borderOffset.bottom);
	Offset(-m_borderOffset.left, -m_borderOffset.top);
	m_headerOffset.x = m_borderOffset.left;
	m_pane->Offset(m_borderOffset.left, m_borderOffset.top);
	m_pane->Resize(Width() - m_borderOffset.left - m_borderOffset.right,
			Height() - m_borderOffset.top - m_borderOffset.bottom);
	return AUI_ERRCODE_OK;
}

void ctp2_ListBox::GetDisplayRange(sint32 &top, sint32 &bottom)
{
	top = m_verticalRanger->GetValueY();
	bottom = top + m_itemsPerHeight - 1;
	if(bottom > m_numRows)
		bottom = static_cast<sint32>(m_numRows);
}

void ctp2_ListBox::EnsureItemVisible(sint32 index)
{
	if(index < 0 || index > m_numRows)

		return;

	sint32 top, bottom;
	GetDisplayRange(top, bottom);
	if(top <= index && index <= bottom)

		return;

	if(index < top) {
		m_verticalRanger->SetValue(0, index);
	} else if(index > bottom) {
		sint32 newTop = index - m_itemsPerHeight + 1;
		m_verticalRanger->SetValue(0, newTop);
	}
}
