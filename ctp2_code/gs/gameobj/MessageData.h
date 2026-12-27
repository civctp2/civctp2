//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ header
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
// HAVE_PRAGMA_ONCE
//
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - Made GetMessageWindow const. (Oct 16th 2005 Martin Gühmann)
//
//----------------------------------------------------------------------------

#ifdef HAVE_PRAGMA_ONCE
#pragma once
#endif
#ifndef __MESSAGEDATA_H__
#define __MESSAGEDATA_H__

#include "GameObj.h"
#include "ID.h"
#include "MapPoint.h"

class CivArchive;
class SlicObject ;
class SlicButton;
template <class T> class PointerList;
class SlicEyePoint;
class MessageWindow;
class UnitDynamicArray;
class SlicSegment;

typedef sint32 AdvanceType;
typedef sint32 PLAYER_INDEX;

#define k_MAX_MSG_LEN	256

#define k_MAX_MESSAGES_KEPT	30
// A human player's message log keeps more: 30 is often less than a turn's worth
#define k_MAX_MESSAGES_KEPT_HUMAN	300

enum MESSAGE_RESPONSE_TYPE
{
	MESSAGE_RESPONSE_TYPE_REJECT,
	MESSAGE_RESPONSE_TYPE_ACCEPT,
	MESSAGE_RESPONSE_TYPE_INVALID,
	MESSAGE_RESPONSE_TYPE_MAX,
};

#if 0
enum MESSAGE_TYPE
{
	MESSAGE_TYPE_EVENT,
	MESSAGE_TYPE_DIPLOMATIC,
	MESSAGE_TYPE_TRADE,
	MESSAGE_TYPE_MILITARY,
	MESSAGE_TYPE_KNOWLEDGE,
	MESSAGE_TYPE_WONDER,
	MESSAGE_TYPE_NULL,
	MESSAGE_TYPE_MAX
};
#endif
typedef sint32 MESSAGE_TYPE;

enum MESSAGE_EYEPOINT_STYLE
{
	MESSAGE_EYEPOINT_STYLE_NONE,
	MESSAGE_EYEPOINT_STYLE_STANDARD,
	MESSAGE_EYEPOINT_STYLE_DROPDOWN,
	MESSAGE_EYEPOINT_STYLE_LIST
};

// Default action performed by the eye button / message double-click when the
// message has no eyepoint, or when the action takes priority over the eyepoint
// (trade messages open the trade manager instead of jumping to a city).
enum MESSAGE_EYE_ACTION
{
	MESSAGE_EYE_ACTION_NONE,
	MESSAGE_EYE_ACTION_DIPLOMACY,
	MESSAGE_EYE_ACTION_TRADE
};

enum MESSAGE_RESPONSE_STYLE
{
	MESSAGE_RESPONSE_STYLE_NONE,
	MESSAGE_RESPONSE_STYLE_SELECT,
	MESSAGE_RESPONSE_STYLE_SUBMIT
};

class MessageData : public GameObj
{
private:

//----------------------------------------------------------------------------
// Do not change anything in the types or order of the following variable
// declarations. Doing so will break reading in of save files.
// See the Serialize implementation for more details.
//----------------------------------------------------------------------------

	PLAYER_INDEX               m_owner;
	PLAYER_INDEX               m_sender;

	BOOL                       m_isRead;
	MESSAGE_TYPE               m_msgType;
	MESSAGE_TYPE               m_msgSelectedType;

	sint32                     m_timestamp;
	AdvanceType                m_advance;

	BOOL                       m_advanceSet;
	sint32                     m_expiration;
	BOOL                       m_isHelpBox;
	BOOL                       m_isAlertBox;
	BOOL                       m_isInstant;
	sint32                     m_class;
	BOOL                       m_closeDisabled;
	BOOL                       m_isDiplomaticResponse;
	BOOL                       m_useDirector;

	MBCHAR                     m_caption[k_MAX_MSG_LEN];

//----------------------------------------------------------------------------
// Changing the order below this line should not break anything.
//----------------------------------------------------------------------------

	MBCHAR*                    m_text;
	UnitDynamicArray*          m_cityList;

	ID                         m_request;
	ID                         m_tradeOffer;

	PointerList<SlicButton>*   m_buttonList;
	PointerList<SlicEyePoint>* m_eyePoints;

	MessageWindow*             m_window;

	SlicSegment*               m_slicSegment;
	MBCHAR*                    m_title;

	friend class NetMessage;
	friend class SlicFrame;

public:
	MessageData(const ID id) ;
	MessageData(CivArchive &archive);
	MessageData(const ID id, const PLAYER_INDEX owner, const PLAYER_INDEX sender, const MESSAGE_TYPE type, MBCHAR *s) ;
	MessageData(const ID id, MessageData *copy, uint32 excludedCity = 0);
	~MessageData();

	PLAYER_INDEX GetOwner(void) const { return (m_owner) ; }
	void SetOwner(PLAYER_INDEX o) { m_owner = o; }

	PLAYER_INDEX GetSender(void) const { return (m_sender) ; }
	MESSAGE_TYPE GetMsgType(void) const { return (m_msgType) ; }
	void SetMsgType(MESSAGE_TYPE type) { m_msgType = type; }
	MESSAGE_TYPE GetSelectedMsgType(void) const { return m_msgSelectedType; }
	void SetSelectedMsgType(MESSAGE_TYPE type) { m_msgSelectedType = type; }

	void ToString(MBCHAR *s) ;
	MBCHAR *GetMsgText(void) { return (m_text) ; }

	void SetMsgText(MBCHAR const * s);

	const MBCHAR *GetMsgCaption() const { return m_caption; }
	void SetMsgCaption(const MBCHAR *caption);

	void SetDuration(sint32 duration);
	sint32 GetExpiration() const;

	MESSAGE_RESPONSE_TYPE Reject(void) ;
	MESSAGE_RESPONSE_TYPE Accept(void) ;

	MESSAGE_EYEPOINT_STYLE GetEyePointStyle(void);
	const MBCHAR *GetEyePointName( sint32 index );
	BOOL GetEyePointMapPosition( sint32 index, MapPoint &point );
	MESSAGE_EYE_ACTION GetEyeAction(void) const;

	MESSAGE_RESPONSE_STYLE GetResponseStyle(void);

	void SetMessageWindow( MessageWindow *window ) { m_window = window; }
	MessageWindow *GetMessageWindow( void ) const { return m_window; }
	void KillMessageWindow( void );

	void IgnoreMessage( );

	const MBCHAR *GetMsgOpenSound( void ) { return NULL; }
	const MBCHAR *GetMsgSound( void ) { return NULL; }

	sint32 GetNumEyePoints() const;
	bool EyePointCallback( sint32 index );
	void EyeDropdownCallback( sint32 index );

	const MBCHAR *GetSubmitString() { return NULL; }
	const MBCHAR *GetTipText() { return NULL; }

	BOOL GetGreatLibraryButton( void ) { return FALSE; }
	void GreatLibraryCallback( void ) { ; }

	sint32 GetTimeStamp( void ) { return m_timestamp; }

	void AddButton(SlicButton *button);
	sint32 GetNumButtons() const;
	SlicButton *GetButton(sint32 index);
	SlicButton *GetCloseEvent();

	void AddEyePoint(SlicEyePoint *eyePoint);
	SlicEyePoint *GetEyePoint(sint32 index);

	void Dump(const sint32 i) ;
	void Serialize(CivArchive &archive) ;

	void SetSelectedAdvance(AdvanceType adv);
	AdvanceType GetSelectedAdvance() const;

	void SetIsHelpBox() { m_isHelpBox = TRUE; }
	BOOL IsHelpBox() const { return m_isHelpBox; }

	bool IsRuinNotification() const;
	void SetIsAlertBox() { m_isAlertBox = TRUE; }
	BOOL IsAlertBox() const { return m_isAlertBox; }

	MessageData *GetGreater() { return (MessageData*)m_greater; }
	MessageData *GetLesser() { return (MessageData*)m_lesser; }

	void SetIsInstantMessage() { m_isInstant = TRUE; }
	BOOL IsInstantMessage() const { return m_isInstant; }

	BOOL IsRead() const { return m_isRead; }
	void SetRead();

	void SetSlicSegment(SlicSegment *segment) { m_slicSegment = segment; }
	const SlicSegment *GetSlicSegment() { return m_slicSegment; }
	const SlicSegment *GetEndTurnWarningSegment() const;

	void SetClass(sint32 mclass) { m_class = mclass; }
	sint32 GetClass() const { return m_class; }

	MBCHAR *GetTitle() { return m_title; }
	void SetTitle(MBCHAR *title);

	void DisableClose(BOOL dis) { m_closeDisabled = dis; }
	BOOL IsCloseDisabled() const { return m_closeDisabled; }

	void SetIsDiplomaticResponse() { m_isDiplomaticResponse = TRUE; }
	BOOL IsDiplomaticResponse() const { return m_isDiplomaticResponse; }

	void SetUseDirector() { m_useDirector = TRUE; }
	BOOL UseDirector() const { return m_useDirector; }

	void NotifySlicReload();
} ;

#endif
