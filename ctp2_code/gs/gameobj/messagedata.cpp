//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Message data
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
// _BAD_BUTTON
//
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - None
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "ArchiveText.h"
#include "MessageData.h"

#include "c3errors.h"

#include "Civilisation.h"
#include "Globals.h"
#include "player.h"
#include "Unit.h"
#include "message.h"
#include "TurnCnt.h"
#include "UnitDynArr.h"
#include "TurnCnt.h"
#include "network.h"
#include "net_action.h"
#include "StrDB.h"
#include "SlicObject.h"
#include "SlicEngine.h"
#include "SlicSegment.h"
#include "UnitData.h"
#include "Unit.h"
#include "SlicButton.h"
#include "SlicEyePoint.h"
#include "AdvanceRecord.h"
#include "pointerlist.h"
#include "WonderRecord.h"
#include "TerrainRecord.h"
#include "filenamedb.h"
#include "DiplomaticRequestPool.h"
#include "controlpanelwindow.h"

#include "aui.h"
#include "messagewin.h"
#include "messagemodal.h"

extern FilenameDB            *g_theMessageIconFileDB;
extern DiplomaticRequestPool *g_theDiplomaticRequestPool;
extern TurnCount             *g_turn;
extern Player               **g_player;
extern StringDB              *g_theStringDB;
extern MessageModal          *g_modalMessage;

// Saved games carry their own SLIC scripts. Recognize the original ruin
// reports there too, without turning a scenario choice into a notification.
bool MessageData::IsRuinNotification() const
{
	const char *name = m_slicSegment ? m_slicSegment->GetName() : nullptr;
	return name && (strcmp(name, "79DiscoveredRemnantsOfAncientCivilisation") == 0
	             || strcmp(name, "80RuinBecomesCity") == 0
	             || strcmp(name, "81NomadsHaveJoinedYourCivilisation") == 0
	             || strcmp(name, "82MercenariesHaveJoinedYourCivilisation") == 0
	             || strcmp(name, "83DiscoveredAncientTreasure") == 0
	             || strcmp(name, "84BesetByVandals") == 0
	             || strcmp(name, "93BesetByNothing") == 0)
	    && GetNumButtons() <= 1;
}

const SlicSegment *MessageData::GetEndTurnWarningSegment() const
{
	const SlicSegment *segment = m_slicSegment;
	if (!segment)
	{
		// Saved message buttons retain their original SLIC context.
		SlicButton *button = m_buttonList->GetHead();
		if (button && button->GetContext())
			segment = button->GetContext()->GetSegment();
	}

	const char *name = segment ? segment->GetName() : nullptr;
	if (name && (strcmp(name, "16IAOutOfFuel") == 0
	          || strcmp(name, "23IACityWillStarve") == 0
	          || strcmp(name, "21IACannotAffordMaintenance") == 0
	          || strcmp(name, "22IACannotAffordSupport") == 0))
		return segment;

	return nullptr;
}

MessageData::MessageData(CivArchive &archive)
:
    GameObj                 (0),
    m_owner                 (PLAYER_INDEX_INVALID),
    m_sender                (PLAYER_INDEX_INVALID),
    m_isRead                (false),
    m_msgType               (0),
    m_msgSelectedType       (1),
    m_timestamp             (0),
    m_advance               (-1),
    m_advanceSet            (false),
    m_expiration            (0x10000000),
    m_isHelpBox             (false),
    m_isAlertBox            (false),
    m_isInstant             (false),
    m_class                 (-1),
    m_closeDisabled         (false),
    m_isDiplomaticResponse  (false),
    m_useDirector           (false),
    m_text                  (NULL),
    m_cityList              (new UnitDynamicArray),
    m_request               (DiplomaticRequest()),
    m_tradeOffer            (),
    m_buttonList            (new PointerList<SlicButton>),
    m_eyePoints             (new PointerList<SlicEyePoint>),
    m_window                (NULL),
    m_slicSegment           (NULL),
    m_title                 (NULL)
{
	std::fill(m_caption, m_caption + k_MAX_MSG_LEN, (MBCHAR) 0);

	Serialize(archive);
}

MessageData::MessageData(const ID id)
:
    GameObj                 (id.m_id),
    m_owner                 (PLAYER_INDEX_INVALID),
    m_sender                (PLAYER_INDEX_INVALID),
    m_isRead                (false),
    m_msgType               (0),
    m_msgSelectedType       (1),
    m_timestamp             (0),
    m_advance               (-1),
    m_advanceSet            (false),
    m_expiration            (0x10000000),
    m_isHelpBox             (false),
    m_isAlertBox            (false),
    m_isInstant             (false),
    m_class                 (-1),
    m_closeDisabled         (false),
    m_isDiplomaticResponse  (false),
    m_useDirector           (false),
    m_text                  (NULL),
    m_cityList              (new UnitDynamicArray),
    m_request               (DiplomaticRequest()),
    m_tradeOffer            (),
    m_buttonList            (new PointerList<SlicButton>),
    m_eyePoints             (new PointerList<SlicEyePoint>),
    m_window                (NULL),
    m_slicSegment           (NULL),
    m_title                 (NULL)
{
	std::fill(m_caption, m_caption + k_MAX_MSG_LEN, (MBCHAR) 0);

	if (g_turn)
	{
		m_timestamp = g_turn->GetYear();
	}
}

MessageData::MessageData(const ID id, const PLAYER_INDEX owner, const PLAYER_INDEX sender, const MESSAGE_TYPE type, MBCHAR *s)
:
    GameObj                 (id.m_id),
    m_owner                 (owner),
    m_sender                (sender),
    m_isRead                (false),
    m_msgType               (type),
    m_msgSelectedType       (type),
    m_timestamp             (0),
    m_advance               (-1),
    m_advanceSet            (false),
    m_expiration            (0x10000000),
    m_isHelpBox             (false),
    m_isAlertBox            (false),
    m_isInstant             (false),
    m_class                 (-1),
    m_closeDisabled         (false),
    m_isDiplomaticResponse  (false),
    m_useDirector           (false),
    m_text                  (NULL),
    m_cityList              (new UnitDynamicArray),
    m_request               (DiplomaticRequest()),
    m_tradeOffer            (),
    m_buttonList            (new PointerList<SlicButton>),
    m_eyePoints             (new PointerList<SlicEyePoint>),
    m_window                (NULL),
    m_slicSegment           (NULL),
    m_title                 (NULL)
{
	std::fill(m_caption, m_caption + k_MAX_MSG_LEN, (MBCHAR) 0);

	m_text = new char[strlen(s) + 1];
	strcpy(m_text, s);

	if (g_turn)
	{
		m_timestamp = g_turn->GetYear();
	}
}

/// @todo Replace with standard copy constructor
MessageData::MessageData(const ID id, MessageData *copy, uint32 excludedCity)
:
    GameObj                 (id.m_id),
    m_owner                 (copy->m_owner),
    m_sender                (copy->m_sender),
    m_isRead                (copy->m_isRead),
    m_msgType               (copy->m_msgType),
    m_msgSelectedType       (copy->m_msgSelectedType),
    m_timestamp             (copy->m_timestamp),
    m_advance               (copy->m_advance),
    m_advanceSet            (copy->m_advanceSet),
    m_expiration            (copy->m_expiration),
    m_isHelpBox             (copy->m_isHelpBox),
    m_isAlertBox            (copy->m_isAlertBox),
    m_isInstant             (copy->m_isInstant),
    m_class                 (copy->m_class),
    m_closeDisabled         (copy->m_closeDisabled),
    m_isDiplomaticResponse  (copy->m_isDiplomaticResponse),
    m_useDirector           (copy->m_useDirector),
    m_text                  (NULL),
    m_cityList              (new UnitDynamicArray),
    m_request               (copy->m_request),
    m_tradeOffer            (copy->m_tradeOffer),
    m_buttonList            (new PointerList<SlicButton>),
    m_eyePoints             (new PointerList<SlicEyePoint>),
    m_window                (NULL),
    m_slicSegment           (copy->m_slicSegment),
    m_title                 (NULL)
{
	std::fill(m_caption, m_caption + k_MAX_MSG_LEN, (MBCHAR) 0);
	strcpy(m_caption, copy->m_caption);

	Assert(copy);

	for(sint32 i = 0; i < copy->m_cityList->Num(); i++)
	{
		m_cityList->Insert(copy->m_cityList->Access(i));
	}

	PointerList<SlicButton>::Walker bwalk(copy->m_buttonList);
	for ( ; bwalk.IsValid(); bwalk.Next())
	{
		m_buttonList->AddTail(new SlicButton(bwalk.GetObj()));
		m_buttonList->GetTail()->SetMessage(Message(m_id));
	}

	PointerList<SlicEyePoint>::Walker ewalk(copy->m_eyePoints);
	for ( ; ewalk.IsValid(); ewalk.Next())
	{
		if (excludedCity && ewalk.GetObj()->IsCity(excludedCity))
			continue;

		m_eyePoints->AddTail(new SlicEyePoint(ewalk.GetObj()));
		m_eyePoints->GetTail()->SetMessage(Message(m_id));
	}

	if(copy->m_text)
	{
		m_text = new char[strlen(copy->m_text) + 1];
		strcpy(m_text, copy->m_text);
	}

	if(copy->m_title)
	{
		m_title = new MBCHAR[strlen(copy->m_title) + 1];
		strcpy(m_title, copy->m_title);
	}
}

#ifdef _BAD_BUTTON
extern PointerList<SlicButton> s_deletedButtons;
#endif

MessageData::~MessageData()
{
	delete m_cityList;

	if (m_buttonList)
	{
#ifdef _BAD_BUTTON
		SlicButton *butt;
		while(butt = m_buttonList->RemoveHead())
		{
			memset(butt, 0xbe, sizeof(SlicButton));
			s_deletedButtons.AddTail(butt);
		}
#else
		m_buttonList->DeleteAll();
#endif
		delete m_buttonList;
	}

	if (m_eyePoints)
	{
		m_eyePoints->DeleteAll();
		delete m_eyePoints;
	}

	if (m_window)
	{
		KillMessageWindow();
	}

	if (m_advanceSet)
	{
		g_player[m_owner]->StartResearching(m_advance);
	}

	delete [] m_text;
	delete [] m_title;
}

void MessageData::SetMsgText(MBCHAR const * s)
{
	delete [] m_text;
	m_text = new char[strlen(s) + 1];
	strcpy(m_text, s);
}

void MessageData::Serialize(CivArchive &archive)
{
	sint32		hasChild;
	sint32 count, i;
	if (archive.IsStoring())
	{
		GameObj::Serialize(archive);

		archive.StoreChunk((uint8 *)&m_owner, ((uint8 *)&m_caption)+sizeof(m_caption));

		ArchiveText::Store(archive, m_text, k_MAX_TEXT_LEN, "message", ArchiveText::ZeroIfAbsent);
		ArchiveText::Store(archive, m_title, k_MAX_TEXT_LEN, "title", ArchiveText::ZeroIfAbsent);

		count = m_buttonList->GetCount();
		archive << count;
		PointerList<SlicButton>::Walker bwalk(m_buttonList);
		for(i = 0; i < count && bwalk.IsValid(); i++, bwalk.Next()) {
			bwalk.GetObj()->Serialize(archive);
		}

		count = m_eyePoints->GetCount();
		archive << count;
		PointerList<SlicEyePoint>::Walker ewalk(m_eyePoints);
		for(i = 0; i < count && ewalk.IsValid(); i++, ewalk.Next()) {
			ewalk.GetObj()->Serialize(archive);
		}

		hasChild = m_lesser != NULL;
		archive << hasChild;
		if (m_lesser)
			((MessageData *)(m_lesser))->Serialize(archive) ;

		hasChild = m_greater != NULL;
		archive << hasChild;
		if (m_greater)
			((MessageData *)(m_greater))->Serialize(archive) ;

		}
	else
	{
		GameObj::Serialize(archive);

		archive.LoadChunk((uint8 *)&m_owner, ((uint8 *)&m_caption)+sizeof(m_caption));

		if (!memchr(m_caption, 0, sizeof(m_caption)) || !Utf8::Valid(m_caption, strlen(m_caption)))
		{
			archive.Reject("Invalid UTF-8 message caption.");
			m_caption[0] = 0;
		}

		m_text = ArchiveText::Load(archive, k_MAX_TEXT_LEN, "message", ArchiveText::ZeroIfAbsent);
		m_title = ArchiveText::Load(archive, k_MAX_TEXT_LEN, "title", ArchiveText::ZeroIfAbsent);

		archive >> count;
		for(i = 0; i < count; i++) {
			SlicButton *button = new SlicButton(archive);
			m_buttonList->AddTail(button);
			// The saved button context retains the originating messagebox.
			// Recover its identity without changing the save format.
			if (!m_slicSegment && button->GetContext())
				m_slicSegment = button->GetContext()->GetSegment();
		}

		archive >> count;
		for(i = 0; i < count; i++) {
			m_eyePoints->AddTail(new SlicEyePoint(archive));
		}

		archive >> hasChild;
		if(hasChild) {
			m_lesser = new MessageData(archive);
		} else {
			m_lesser = NULL;
		}

		archive >> hasChild;
		if(hasChild) {
			m_greater = new MessageData(archive);
		} else {
			m_greater = NULL;
		}

	}

	m_cityList->Serialize(archive) ;
	m_request.Serialize(archive) ;
	m_tradeOffer.Serialize(archive);

}

void MessageData::Dump(const sint32 i)
{
	DPRINTF(k_DBG_INFO, ("%d -- %d %d %d %s\n", i, m_owner, m_sender, m_msgType, m_text)) ;
}

MESSAGE_RESPONSE_TYPE MessageData::Reject(void)
{
	return (MESSAGE_RESPONSE_TYPE_REJECT) ;
}

MESSAGE_RESPONSE_TYPE MessageData::Accept(void)
{
	return (MESSAGE_RESPONSE_TYPE_ACCEPT) ;
}

void MessageData::AddButton(SlicButton *button)
{
	button->SetMessage(Message(m_id));
	m_buttonList->AddTail(button);
}

sint32 MessageData::GetNumButtons() const
{
	PointerList<SlicButton>::Walker walk(m_buttonList);
	sint32 count = 0;
	while(walk.IsValid()) {
		if(!walk.GetObj()->IsCloseEvent())
			count++;
		walk.Next();
	}
	return count;
}

SlicButton *MessageData::GetButton(sint32 index)
{
	if(index >= m_buttonList->GetCount())
		return NULL;

	PointerList<SlicButton>::Walker walk(m_buttonList);
	sint32 count = 0;
	while(walk.IsValid()) {
		if(!walk.GetObj()->IsCloseEvent()) {
			if(count == index)
				return walk.GetObj();
			count++;
		}
		walk.Next();
	}

	return NULL;
}

SlicButton *MessageData::GetCloseEvent()
{
	PointerList<SlicButton>::Walker walk(m_buttonList);
	while(walk.IsValid()) {
		if(walk.GetObj()->IsCloseEvent()) {
			return walk.GetObj();
		}
		walk.Next();
	}
	return NULL;
}

void MessageData::AddEyePoint(SlicEyePoint *eyePoint)
{
	m_eyePoints->AddTail(eyePoint);
}

SlicEyePoint *MessageData::GetEyePoint(sint32 index)
{
	if(index >= m_eyePoints->GetCount() || index < 0)
		return NULL;

	PointerList<SlicEyePoint>::Walker walk(m_eyePoints);
	sint32 count = 0;
	while(walk.IsValid() && count < index) {
		walk.Next();
		count++;
	}
	Assert(walk.IsValid());
	if(!walk.IsValid())
		return NULL;
	return walk.GetObj();
}

BOOL MessageData::GetEyePointMapPosition( sint32 index, MapPoint &point )
{
	SlicEyePoint *ep = GetEyePoint(index);
	if(!ep) {
		point.Set(1,1);
		return FALSE;
	} else {
		ep->GetPoint(point);
		return TRUE;
	}
}

const MBCHAR *MessageData::GetEyePointName( sint32 index )
{
	SlicEyePoint *ep = GetEyePoint(index);
	if(!ep)
		return NULL;

	if(!ep->GetName())
	{
		static MBCHAR empty = 0;
		return &empty;
	}

	return ep->GetName();
}

bool MessageData::EyePointCallback(sint32 index)
{
	SlicEyePoint *ep = GetEyePoint(index);
	if (!ep || !ep->CanExecute(m_owner))
		return false;

	ep->Callback();
	return true;
}

void MessageData::EyeDropdownCallback(sint32 index)
{
	EyePointCallback(index);
}

void MessageData::KillMessageWindow( void )
{
	if(m_window)
	{
		messagewin_PrepareDestroyWindow( m_window );
	}
	else if(g_modalMessage && g_modalMessage->GetMessage()->m_id == m_id)
	{
		messagemodal_PrepareDestroyWindow();
	}

	m_window = NULL;
}

void MessageData::IgnoreMessage( void )
{
	if (m_window)
	{
		messagewin_PrepareDestroyWindow( m_window );
	}

	m_window = NULL;
}

sint32 MessageData::GetNumEyePoints() const
{
	return m_eyePoints->GetCount();
}

MESSAGE_EYEPOINT_STYLE MessageData::GetEyePointStyle( void )
{
	sint32 count = GetNumEyePoints();

	// An eye needs a destination for this recipient. Trade and diplomacy
	// can open a screen even when the message has no map location.
	if (count <= 1)
	{
		if ((count == 1 && GetEyePoint(0)->CanExecute(m_owner)) ||
		    GetEyeAction() != MESSAGE_EYE_ACTION_NONE)
			return MESSAGE_EYEPOINT_STYLE_STANDARD;
		return MESSAGE_EYEPOINT_STYLE_NONE;
	}

	if ( GetEyePointName( 0 ) )
		return MESSAGE_EYEPOINT_STYLE_DROPDOWN;
	else
		return MESSAGE_EYEPOINT_STYLE_LIST;
}

MESSAGE_EYE_ACTION MessageData::GetEyeAction( void ) const
{
	// A manager opened behind a modal prompt cannot be used until the
	// player answers. An explicit map target is still useful there.
	if (IsAlertBox())
		return MESSAGE_EYE_ACTION_NONE;

	if (m_slicSegment)
	{
		const MBCHAR *name = m_slicSegment->GetName();
		if (name)
		{
			// These notices describe a locked screen or a local event.
			// Their icons alone would send the player to the wrong screen.
			if (strcmp(name, "411DiplomacyStatusDisabled") == 0
			 || strcmp(name, "411TradeStatusDisabled") == 0
			 || strcmp(name, "402VictoryEnslavement") == 0
			 || strcmp(name, "911ForbiddenCityPeace") == 0)
				return MESSAGE_EYE_ACTION_NONE;

			// War / peace messages whose icon type is not DIPLOMATIC.
			if (strcmp(name, "128CivStartedWar") == 0
			 || strcmp(name, "401WarOver") == 0
			 || strcmp(name, "999CivStartedWarWithUs") == 0)
				return MESSAGE_EYE_ACTION_DIPLOMACY;
		}
	}

	if (!g_theMessageIconFileDB)
		return MESSAGE_EYE_ACTION_NONE;

	if (m_msgType == g_theMessageIconFileDB->FindTypeIndex("TRADE"))
		return MESSAGE_EYE_ACTION_TRADE;

	if (m_msgType == g_theMessageIconFileDB->FindTypeIndex("DIPLOMATIC")
	 || m_msgType == g_theMessageIconFileDB->FindTypeIndex("ANTIDIPLOMATIC")
	 || m_msgType == g_theMessageIconFileDB->FindTypeIndex("DEMANDS")
	 || m_msgType == g_theMessageIconFileDB->FindTypeIndex("TREATY")
	 || m_msgType == g_theMessageIconFileDB->FindTypeIndex("GIFT")
	 || m_msgType == g_theMessageIconFileDB->FindTypeIndex("EXCHANGE"))
		return MESSAGE_EYE_ACTION_DIPLOMACY;

	return MESSAGE_EYE_ACTION_NONE;
}

MESSAGE_RESPONSE_STYLE MessageData::GetResponseStyle( void )
{
	sint32 count = GetNumButtons();

	if ( count == 0 )
		return MESSAGE_RESPONSE_STYLE_NONE;
	else if ( count > 4 )
		return MESSAGE_RESPONSE_STYLE_SUBMIT;
	else
		return MESSAGE_RESPONSE_STYLE_SELECT;
}

void MessageData::SetSelectedAdvance(AdvanceType adv)
{
	m_advanceSet = TRUE;
	m_advance    = adv;
}

AdvanceType MessageData::GetSelectedAdvance() const
{
	return m_advance;
}

void MessageData::SetMsgCaption(const MBCHAR *caption)
{
	if (!caption || strlen(caption) >= sizeof(m_caption))
	{
		c3errors_FatalDialog("SLIC", "Caption requires at most %u UTF-8 bytes.",
		                     static_cast<unsigned>(sizeof(m_caption) - 1));
		return;
	}
	memset(m_caption, 0, sizeof(m_caption));
	memcpy(m_caption, caption, strlen(caption));
}

void MessageData::SetDuration(sint32 duration)
{
	m_expiration = g_turn->GetRound() + duration;
}

sint32 MessageData::GetExpiration() const
{
	return m_expiration;
}

void MessageData::SetTitle(MBCHAR *title)
{
	delete [] m_title;
	m_title = new MBCHAR[strlen(title) + 1];
	strcpy(m_title, title);
}

void MessageData::NotifySlicReload()
{
	while (m_buttonList->GetHead())
	{
		m_buttonList->RemoveHead();
	}

	if(m_lesser)
	{
		((MessageData *)m_lesser)->NotifySlicReload();
	}

	if(m_greater)
	{
		((MessageData *)m_greater)->NotifySlicReload();
	}
}

void MessageData::SetRead()
{
	m_isRead = TRUE;
	g_controlPanel->SetMessageRead(Message(m_id));
}
