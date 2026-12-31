//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : The options window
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
// - Removed refferences to the civilisation database. (Aug 20th 2005 Martin Gühmann)
// - Added language button. (2025-May-03 Martin Gühmann)
//
//----------------------------------------------------------------------------

#include "c3.h"

#include "aui.h"
#include "aui_ldl.h"
#include "aui_surface.h"
#include "aui_uniqueid.h"
#include "aui_imagebase.h"
#include "aui_textbase.h"
#include "aui_bitmapfont.h"
#include "aui_textfield.h"
#include "aui_stringtable.h"
#include "c3ui.h"
#include "c3_button.h"
#include "c3_static.h"
#include "c3_listitem.h"
#include "c3_dropdown.h"
#include "StrDB.h"
#include "network.h"
#include "civapp.h"

#include "spnewgamewindow.h"
#include "optionswindow.h"

extern CivApp *g_civApp;
extern StringDB						*g_theStringDB;
extern Network						g_network;

OptionsWindow::OptionsWindow( AUI_ERRCODE *retval, uint32 id, const MBCHAR *ldlBlock, sint32 bpp,
							 AUI_WINDOW_TYPE type, bool bevel) :
c3_PopupWindow(retval,id,ldlBlock,bpp,type,bevel)
{
	m_graphics    = spNew_ctp2_Button(retval, ldlBlock, "GraphicsButton",    optionsscreen_graphicsPress);
	m_sound       = spNew_ctp2_Button(retval, ldlBlock, "SoundButton",       optionsscreen_soundPress);
	m_music       = spNew_ctp2_Button(retval, ldlBlock, "MusicButton",       optionsscreen_musicPress);
	m_newgame     = spNew_ctp2_Button(retval, ldlBlock, "NewGameButton",     optionsscreen_quitToShellPress);
	m_savegame    = spNew_ctp2_Button(retval, ldlBlock, "SaveGameButton",    optionsscreen_savegamePress);
	m_exportNetwork = spNew_ctp2_Button(retval, ldlBlock, "ExportNetworkButton", optionsscreen_exportNetworkPress);
	m_loadgame    = spNew_ctp2_Button(retval, ldlBlock, "LoadGameButton",    optionsscreen_loadgamePress);
	m_restart     = spNew_ctp2_Button(retval, ldlBlock, "RestartButton",     optionsscreen_restartPress);
	m_gameplay    = spNew_ctp2_Button(retval, ldlBlock, "GamePlayButton",    optionsscreen_gameplayPress);
	m_mapeditor   = spNew_ctp2_Button(retval, ldlBlock, "MapEditorButton",   optionsscreen_mapeditorPress);
	m_keyboard    = spNew_ctp2_Button(retval, ldlBlock, "KeyboardButton",    optionsscreen_keyboardPress);
	m_language    = spNew_ctp2_Button(retval, ldlBlock, "LanguageButton",    optionsscreen_languagePress);
	m_quittoshell = spNew_ctp2_Button(retval, ldlBlock, "QuitToShellButton", optionsscreen_quitPress);

	m_configHeader = spNew_c3_Static(retval,ldlBlock,"ConfigHeader");
	m_gameHeader = spNew_c3_Static(retval,ldlBlock,"GameHeader");

	// Use the free button slot next to Language, even with older layouts.
	m_gameIdentity = new c3_Static(retval, aui_UniqueId(), m_quittoshell->X(), m_language->Y(),
		m_quittoshell->Width(), m_language->Height(), NULL, "", 32, 0, 0);
	m_gameIdentity->SetTextColor(m_gameHeader->GetTextColor());
	m_gameIdentity->SetTextFontSize(10);
	m_gameIdentity->TextFlags() |= k_AUI_BITMAPFONT_DRAWFLAG_WORDWRAP;
	m_gameIdentity->SetBlindness(TRUE);
	AddChild(m_gameIdentity);

	AddClose( optionsscreen_returnPress );
}

OptionsWindow::~OptionsWindow()
{
#define mycleanup(mypointer) delete mypointer

	mycleanup(m_graphics);
	mycleanup(m_sound);
	mycleanup(m_music);
	mycleanup(m_newgame);
	mycleanup(m_savegame);
	mycleanup(m_exportNetwork);
	mycleanup(m_loadgame);
	mycleanup(m_restart);
	mycleanup(m_gameplay);
	mycleanup(m_mapeditor);
	mycleanup( m_keyboard );
	mycleanup( m_language );
	mycleanup( m_quittoshell );

	mycleanup(m_configHeader);
	mycleanup(m_gameHeader);
	mycleanup(m_gameIdentity);

#undef mycleanup
}

void OptionsWindow::UpdateGameIdentity(bool inGame)
{
	MBCHAR text[32] = "";
	if (inGame && g_civApp)
		g_civApp->FormatGameIdentity(text, sizeof(text));
	m_gameIdentity->SetText(text);
}

sint32 OptionsWindow::EnableButtons( void )
{

	m_newgame->Enable( TRUE );
	m_savegame->Enable( TRUE );

	m_restart->Enable( TRUE );
	m_mapeditor->Enable( TRUE );
	m_quittoshell->Enable( TRUE );

	return 0;
}

sint32 OptionsWindow::DisableButtons( void )
{

	m_newgame->Enable( FALSE );
	m_savegame->Enable( FALSE );

	m_restart->Enable( FALSE );
	m_mapeditor->Enable( FALSE );
	m_quittoshell->Enable( FALSE );

	return 0;
}

void OptionsWindow::RemoveQuitToWindowsButton( void )
{
	if ( m_quittoshell && GetChild( m_quittoshell->Id() ) )
		RemoveChild( m_quittoshell->Id() );
}

void OptionsWindow::AddQuitToWindowsButton( void )
{
	if ( m_quittoshell && !GetChild( m_quittoshell->Id() ) )
		AddChild( m_quittoshell );
}
