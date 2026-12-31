#ifndef __LOBBYWINDOW_H__
#define __LOBBYWINDOW_H__

#include "ns_window.h"
#include "aui_action.h"
#include "ns_string.h"

class aui_StringTable;
class LobbyWindow;
extern LobbyWindow *g_lobbyWindow;


#define k_PP_PUBLIC		0
#define k_PP_PRIVATE	1


class LobbyWindow : public ns_Window
{
public:

	LobbyWindow( AUI_ERRCODE *retval );
	virtual ~LobbyWindow();

protected:
	LobbyWindow() : ns_Window() {}
	AUI_ERRCODE	InitCommon( void );
	AUI_ERRCODE CreateControls( void );

public:
	void	Update( BOOL init = TRUE );
	virtual AUI_ERRCODE Idle( void );
	virtual AUI_ERRCODE SetParent( aui_Region *region );

	void PasswordScreenDone( const MBCHAR *password );
	static void DirectIPResponse(bool response, const char *text, Cookie cookie);
	void CancelDirectIP();
	void JoinFailed() { m_joinError = "str_ldl_lan_join_failed"; }




	enum CONTROL
	{
		CONTROL_FIRST = 0,

		CONTROL_TITLESTATICTEXT = CONTROL_FIRST,
		CONTROL_GAMESSTATICTEXT,
		CONTROL_GAMESLISTBOX,
		CONTROL_CHATBOX,
		CONTROL_CHANGEBUTTON,
		CONTROL_JOINBUTTON,
		CONTROL_IPBUTTON,
		CONTROL_CREATEBUTTON,
		CONTROL_CURRENTLOBBYSTATICTEXT,
		CONTROL_CURRENTLOBBYTEXTFIELD,
		CONTROL_CURRENTSERVERSTATICTEXT,
		CONTROL_CURRENTSERVERTEXTFIELD,
		CONTROL_PLAYERSSTATICTEXT,
		CONTROL_PLAYERSLISTBOX,
		CONTROL_INFOBUTTON,
		CONTROL_MUTESWITCH,
		CONTROL_WHISPERSWITCH,
		CONTROL_REVIEWBUTTON,
		CONTROL_BACKBUTTON,
		CONTROL_LAST,
		CONTROL_MAX = CONTROL_LAST - CONTROL_FIRST
	};

	void SpitOutDetails( void );
	void UpdatePlayerButtons( void );

public:
	AUI_ACTION_BASIC(JoinButtonAction);
	AUI_ACTION_BASIC(DirectIPButtonAction);
	AUI_ACTION_BASIC(CreateButtonAction);
    AUI_ACTION_BASIC(InfoButtonAction);
	AUI_ACTION_BASIC(MuteSwitchAction);
	AUI_ACTION_BASIC(WhisperSwitchAction);
	AUI_ACTION_BASIC(ReviewButtonAction);
	AUI_ACTION_BASIC(BackButtonAction);
	AUI_ACTION_BASIC(PlayersListBoxAction);
	AUI_ACTION_BASIC(DialogBoxPopDownAction);
	AUI_ACTION_BASIC(GamesListBoxAction);

	friend class WhisperSwitchAction;

protected:
	ns_String	*m_messageLobbyEnter;

	aui_StringTable *m_PPStrings;

	bool m_wait;
	char m_directAddress[64];
	uint32 m_directStarted;
	bool m_directPending;
	const char *m_joinError;

	aui_Action *m_dbActionArray[ 1 ];

	AUI_ACTION_BASIC(ChangeButtonAction);
};

#endif
