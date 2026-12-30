//----------------------------------------------------------------------------
//
// Project      : Call To Power 2
// File type    : C++ source
// Description  : Save and load game window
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
// _JAPANESE
// - Adds special modifications for a japanese version of the executable
//
//----------------------------------------------------------------------------
//
// Modifications from the original Activision code:
//
// - Repaired memory leak.
// - Removed refferences to the civilisation database. (Aug 20th 2005 Martin Gühmann)
// - Initialized local variables. (Sep 9th 2005 Martin Gühmann)
// - Standartized code (May 2006 Martin Gühmann)
// - Moved graph functionality to LineGraph (30-Sep-2007 Martin Gühmann)
// - Replaced CIV_INDEX by sint32. (2-Jan-2008 Martin Gühmann)
// - The civ list has no empty rows, anymore. (19-Jan-2019 Martin Gühmann)
//
//----------------------------------------------------------------------------

#include "c3.h"
#include "loadsavewindow.h"

#include "aui.h"
#include "aui_ldl.h"
#include "ldl_data.hpp"
#include "aui_control.h"
#include "aui_mouse.h"
#include "aui_ranger.h"
#include "aui_surface.h"
#include "aui_uniqueid.h"
#include "aui_imagebase.h"
#include "aui_textbase.h"
#include "aui_textfield.h"
#include "aui_stringtable.h"
#include "aui_tabgroup.h"
#include "c3ui.h"
#include "c3_button.h"
#include "c3_static.h"
#include "c3_listbox.h"
#include "c3_listitem.h"
#include "c3_dropdown.h"
#include "texttab.h"
#include "pointerlist.h"
#include "c3textfield.h"
#include "CivPaths.h"
#include "civapp.h"
#include "MessageBoxDialog.h"
#ifndef WIN32
#include <sys/stat.h>
#endif
#include "colorset.h"               // g_colorSet
#include "player.h"                 // g_player
#include "StrDB.h"                  // g_theStringDB
#include "profileDB.h"              // g_theProfileDB
#include "TurnCnt.h"                // g_turn
#include "spnewgamewindow.h"
#include "linegraph.h"
#include "radarmap.h"
#include "pixelutils.h"
#include "SelItem.h"                // g_selected_item
#include "TurnYearStatus.h"

#include <memory>

extern CivApp *g_civApp;

extern C3UI							*g_c3ui;
extern sint32						g_is565Format;

LoadSaveWindow::LoadSaveWindow(AUI_ERRCODE *retval, uint32 id,
		const MBCHAR *ldlBlock, sint32 bpp, AUI_WINDOW_TYPE type, bool bevel)
:
    c3_PopupWindow              (retval, id, ldlBlock, bpp, type, bevel),
    m_type                      (LSS_TOTAL),
    m_nameString                (NULL),
    m_gameInfo                  (NULL),
    m_saveInfo                  (NULL),
    m_saveInfoRemember          (NULL),
    m_saveInfoToSave            (NULL),
    m_fileList                  (NULL),
    m_titlePanel                (NULL),
    m_gameText                  (NULL),
    m_gameTextBox               (NULL),
    m_saveText                  (NULL),
    m_saveTextBox               (NULL),
    m_noteText                  (NULL),
    m_noteTextBox               (NULL),
    m_playerText                (NULL),
    m_civText                   (NULL),
    m_fileId                    (NULL),
    m_listOne                   (NULL),
    m_listTwo                   (NULL),
    m_tabGroup                  (NULL),
    m_powerTab                  (NULL),
    m_powerTabImage             (NULL),
    m_powerTabImageBackup       (NULL),
    m_mapTab                    (NULL),
    m_mapTabImage               (NULL),
    m_mapTabImageBackup         (NULL),
    m_civsTab                   (NULL),
    m_civsList                  (NULL),
    m_deleteButton              (NULL)
    // MBCHAR m_mostRecentName[_MAX_PATH]
{
	m_mostRecentName[0] = '\0';

	MBCHAR  block[k_AUI_LDL_MAXBLOCK + 1];
	sprintf(block, "%s.%s", ldlBlock, "Name");
	AddTitle(block);
	AddCancel(loadsavescreen_backPress);
	AddOk(loadsavescreen_executePress, nullptr, "c3_PopupOk");
	Ok()->SetText(g_theStringDB->GetNameStr("str_ldl_CAPS_OK"));

	m_deleteButton = spNew_ctp2_Button(
		retval,
		ldlBlock,
		"DeleteButton",
		loadsavescreen_deletePress );

	m_nameString = spNewStringTable(retval, "LSSStringTable");

	sprintf(block, "%s.%s", ldlBlock, "TitlePanel");
	m_titlePanel = new c3_Static(retval, aui_UniqueId(), block);

	m_gameText = spNew_c3_Static(retval, block, "GameText");
	m_fileId = new c3_Static(retval, aui_UniqueId(), m_titlePanel->X(), m_titlePanel->Y() - 24,
		m_titlePanel->Width(), 20, NULL, "", 32, 0, 0);
	m_fileId->SetTextColor(m_gameText->GetTextColor());
	m_fileId->SetTextFontSize(10);
	m_fileId->SetBlindness(TRUE);
	AddChild(m_fileId);

	m_gameTextBox = spNewTextEntry(retval, block, "GameTextBox");
	m_gameTextBox->SetIsFileName(TRUE);

	m_saveText = spNew_c3_Static(retval, block, "SaveText");

	m_saveTextBox = spNewTextEntry(retval, block, "SaveTextBox");
	m_saveTextBox->SetIsFileName(TRUE);
	m_saveTextBox->SetActionFuncAndCookie(
		[](aui_Control *field, uint32 action, uint32, Cookie cookie)
		{
			LoadSaveWindow *window = static_cast<LoadSaveWindow *>(cookie.m_voidPtr);
			if (action == AUI_TEXTFIELD_ACTION_EXECUTE && !window->IsLoadMode() &&
			    !field->IsDisabled() && !field->IsHidden())
			{
				loadsavescreen_executePress(field, AUI_BUTTON_ACTION_EXECUTE, 0, nullptr);
			}
		}, this);

	m_noteText = spNew_c3_Static(retval, block, "NoteText");

	m_noteTextBox = spNewTextEntry(retval, block, "NoteTextBox");
	Assert(m_noteTextBox);

	m_playerText = spNew_c3_Static(retval, block, "PlayerText");

	m_civText = spNew_c3_Static(retval, block, "CivText");

	m_listOne = spNew_c3_ListBox(retval, ldlBlock, "ListOne",
									loadsavescreen_ListOneHandler, (void *)this);

	m_listTwo = spNew_c3_ListBox(retval, ldlBlock, "ListTwo",
									loadsavescreen_ListTwoHandler, (void *)this);

	MBCHAR			tabGroupBlock[ k_AUI_LDL_MAXBLOCK + 1 ];
	sprintf(tabGroupBlock, "%s.%s", ldlBlock, "LoadTabGroup" );

	m_tabGroup = new aui_TabGroup(retval, aui_UniqueId(), tabGroupBlock );
	m_tabGroup->SetDrawMask( k_AUI_REGION_DRAWFLAG_UPDATE );

	MBCHAR			tabBlock[ k_AUI_LDL_MAXBLOCK + 1 ];
	sprintf(tabBlock, "%s.%s", tabGroupBlock, "InfoTab");

	m_powerTab = new TextTab(retval, aui_UniqueId(), tabBlock, NULL);

	sprintf(block, "%s.pane.%s", tabBlock, "InfoImage");
	m_powerTabImage = new c3_Static(retval, aui_UniqueId(), block);

	m_powerTabImageBackup = new aui_Image(retval, m_powerTabImage->GetImage()->GetFilename());
	m_powerTabImageBackup->Load();

	sprintf(tabBlock, "%s.%s", tabGroupBlock, "MapTab");
	m_mapTab = new TextTab(retval, aui_UniqueId(), tabBlock, NULL);

	sprintf(block, "%s.pane.%s", tabBlock, "MapImage");
	m_mapTabImage = new c3_Static(retval, aui_UniqueId(), block);

	m_mapTabImageBackup = new aui_Image(retval, m_mapTabImage->GetImage()->GetFilename());
	m_mapTabImageBackup->Load();

	sprintf(tabBlock, "%s.%s", tabGroupBlock, "CivsTab");
	m_civsTab = new TextTab(retval, aui_UniqueId(), tabBlock, NULL);

	m_civsList = spNew_c3_ListBox(retval, tabGroupBlock, "CivsTab.pane.CivsList",
									loadsavescreen_CivListHandler, (void *)this);
	m_civsList->GetHeader()->Enable( FALSE );
}

//----------------------------------------------------------------------------
//
// Name       : LoadSaveWindow::~LoadSaveWindow
//
// Description: Destructor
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
LoadSaveWindow::~LoadSaveWindow()
{
	CleanUpSaveInfo();

	if (m_fileList)
	{
		m_fileList->DeleteAll();
	}

	delete m_fileList;
	delete m_nameString;
	delete m_titlePanel;
	delete m_gameText;
	delete m_gameTextBox;
	delete m_saveText;
	delete m_saveTextBox;
	delete m_noteText;
	delete m_noteTextBox;
	delete m_playerText;
	delete m_civText;
	delete m_fileId;
	delete m_listOne;
	delete m_listTwo;
	delete m_tabGroup;
	delete m_powerTab;
	delete m_powerTabImage;
	delete m_powerTabImageBackup;
	delete m_mapTab;
	delete m_mapTabImage;
	delete m_mapTabImageBackup;
	delete m_civsTab;
	delete m_civsList;
	delete m_deleteButton;
}

void LoadSaveWindow::FillListOne(void)
{
	if (!m_fileList) return;
	if (m_fileList->GetCount() <= 0) return;
	if (!m_listOne) return;

	m_listOne->Clear();

	AUI_ERRCODE		errcode = AUI_ERRCODE_OK;

	for
	(
	    PointerList<GameInfo>::Walker walker = PointerList<GameInfo>::Walker(m_fileList);
	    walker.IsValid();
	    walker.Next()
	)
	{
		m_listOne->AddItem
		    (new LSGamesListItem(&errcode, "LSGamesListItem", walker.GetObj()));
	}
}

void LoadSaveWindow::FillListTwo(GameInfo *info)
{
	Assert(m_listTwo);
	if (!m_listTwo) return;

	m_listTwo->Clear();

	switch ( m_type )
	{
	case LSS_LOAD_GAME:
	case LSS_LOAD_MP:
	case LSS_LOAD_SCEN:
	case LSS_LOAD_SCEN_MP:
		Ok()->Enable(FALSE);
		break;

	default:
		Ok()->Enable(TRUE);
		break;
	}

	SetSaveInfo(NULL);

	if (info)
	{
		AUI_ERRCODE		errcode = AUI_ERRCODE_OK;

		for
		(
		    PointerList<SaveInfo>::Walker walker = PointerList<SaveInfo>::Walker(info->files);
		    walker.IsValid();
		    walker.Next()
		)
		{
			m_listTwo->AddItem
			    (new LSSavesListItem(&errcode, "LSSavesListItem", walker.GetObj()));
		}
	}
}

void LoadSaveWindow::FillCivList(SaveInfo *info)
{
	Assert(m_civsList);
	if (!m_civsList) return;

	m_civsList->Clear();

	if (info)
	{
		AUI_ERRCODE		errcode = AUI_ERRCODE_OK;

		for (sint32 i = 0; i < info->numCivs; i++)
		{
			if(info->networkGUID[i].civIndex != -1)
			{
				m_civsList->AddItem
				(new LSCivsListItem(&errcode, "LSCivsListItem", info->civList[i]));
			}
		}
	}
}

// Match only a direct child of the configured games directory. Other save
// roots may contain a folder with the same name.
static bool GetLoadedGameFolder(MBCHAR *folder)
{
	const MBCHAR *file = g_civApp ? g_civApp->GetLoadedGamePath() : NULL;
	MBCHAR root[_MAX_PATH];
	if (!file || !*file || !g_civPaths->GetSavePath(C3SAVEDIR_GAME, root))
		return false;

	// GetSavePath includes the trailing separator. Some paths add a second one.
	const size_t length = strlen(root);
#ifdef WIN32
	if (strnicmp(file, root, length) != 0)
#else
	if (strncmp(file, root, length) != 0)
#endif
		return false;

	const MBCHAR *first = file + length;
	while (*first == FILE_SEPC)
		++first;
	const MBCHAR *end = strchr(first, FILE_SEPC);
	if (!end || end == first || strchr(end + 1, FILE_SEPC))
		return false;

	memcpy(folder, first, end - first);
	folder[end - first] = '\0';
	return true;
}

void LoadSaveWindow::SelectCurrentGame(void)
{
	if (!m_listOne) return;

	MBCHAR currentGame[_MAX_PATH] = {0};
	const bool fromFile = m_type == LSS_LOAD_GAME && GetLoadedGameFolder(currentGame);
	if (fromFile || GetGameName(currentGame))
	{
		for (sint32 i = 0; i < m_listOne->NumItems(); i++)
		{
			LSGamesListItem	*   item = (LSGamesListItem *) m_listOne->GetItemByIndex(i);
			GameInfo *          info = item ? item->GetGameInfo() : NULL;

			if (!info)
				continue;
#ifdef WIN32
			const bool match = fromFile ? stricmp(info->name, currentGame) == 0 : strcmp(info->name, currentGame) == 0;
#else
			const bool match = strcmp(info->name, currentGame) == 0;
#endif
			if (match)
			{
				m_listOne->SelectItem(i);
				if (fromFile)
				{
					// The folder was picked by the game. Wait for an explicit selection
					// before offering deletion, and let the first arrow pick a file.
					GetDeleteButton()->Enable(FALSE);
					if (m_listTwo->NumItems())
						m_listTwo->SetKeyboardFocus();

					aui_Ranger *ranger = m_listOne->GetVerticalRanger();
					if (ranger && (i < ranger->GetValueY() || i >= ranger->GetValueY() + ranger->GetPageY()))
						ranger->SetValue(ranger->GetValueX(), std::min(i, ranger->GetMaximumY()));
				}
				return;
			}
		}
	}
}

void LoadSaveWindow::SelectCurrentSave(void)
{
	if (!m_listTwo) return;

	MBCHAR saveName[_MAX_PATH] = {0};
	if (GetSaveName(saveName))
	{
		for (sint32 i = 0; i < m_listTwo->NumItems(); i++)
		{
			LSSavesListItem	*   item = (LSSavesListItem *) m_listTwo->GetItemByIndex(i);
			SaveInfo *          info = item ? item->GetSaveInfo() : NULL;

			if (info && (0 == strcmp(info->fileName, saveName)))
			{
				m_listTwo->SelectItem(i);
				return;
			}
		}
	}
}

bool LoadSaveWindow::IsLoadMode() const
{
	return m_type == LSS_LOAD_GAME || m_type == LSS_LOAD_MP
		|| m_type == LSS_LOAD_SCEN || m_type == LSS_LOAD_SCEN_MP;
}

void LoadSaveWindow::SetType(uint32 type)
{
	m_type = type;
	m_fileId->SetText("");

	if((m_type>=LSS_FIRST) && (m_type<LSS_TOTAL))
	{
		TitleText()->SetText(m_nameString->GetString(m_type));
	}
	else
		Assert(0);

	const bool loadMode = IsLoadMode();
	m_listOne->SetIgnoreEmptyLeftClicks(loadMode);
	m_listTwo->SetIgnoreEmptyLeftClicks(loadMode);
	EnableFields(!loadMode);

	switch (m_type)
	{
	case LSS_LOAD_GAME :
	case LSS_SAVE_GAME :

		if (m_fileList)
		{
			m_fileList->DeleteAll();
			FillListOne();
		}
		delete m_fileList;
		m_fileList = GameFile::BuildSaveList(C3SAVEDIR_GAME);
		m_gameInfo = NULL;
		break;
	case LSS_LOAD_MP :
	case LSS_SAVE_MP :

		if (m_fileList)
		{
			m_fileList->DeleteAll();
		}
		delete m_fileList;
		m_fileList = GameFile::BuildSaveList(C3SAVEDIR_MP);
		m_gameInfo = NULL;
		break;
	case LSS_LOAD_SCEN :
	case LSS_SAVE_SCEN :
	case LSS_LOAD_SCEN_MP :

		if (m_fileList)
		{
			m_fileList->DeleteAll();
		}
		delete m_fileList;
		m_fileList = GameFile::BuildSaveList(C3SAVEDIR_SCEN);
		m_gameInfo = NULL;
		break;
	}

	FillListOne();

	if ((m_type == LSS_SAVE_GAME || m_type == LSS_SAVE_MP || m_type == LSS_SAVE_SCEN))
	{
		if ( CreateSaveInfoIfNeeded( m_saveInfoRemember ) )
			m_saveInfo = m_saveInfoRemember;

		CreateSaveInfoIfNeeded( m_saveInfoToSave );

		BuildDefaultSaveName(
			m_gameInfo ? m_gameInfo->name : NULL,
			m_saveInfoToSave->fileName);

		FillCivList(m_saveInfoToSave);
	}
	else
	{
		if ( m_listTwo->NumItems() > 0 && m_listTwo->GetSelectedItem() )
		{
			Ok()->Enable( TRUE );
		}
		else
		{
			Ok()->Enable( FALSE );
		}
	}

	SelectCurrentGame();
	SelectCurrentSave();
}

bool LoadSaveWindow::CreateSaveInfoIfNeeded( SaveInfo *&info )
{
	if ( info == NULL) {
		info = new SaveInfo();

		GameFile::GetExtendedInfoFromProfile(info);
		GetPowerGraph(info);
		GetRadarMap(info);
		SetPowerGraph(info);
		SetRadarMap(info);

		m_tabGroup->ShouldDraw(TRUE);

		sint32 numCivs = 0;
		sint32 i;
		for (i=1; i<k_MAX_PLAYERS; i++)
		{
			MBCHAR			s[_MAX_PATH];
			PLAYER_INDEX	currentCiv = g_selected_item->GetVisiblePlayer();

			if ((g_player[i]) && (!g_player[i]->IsDead()) && (i!=currentCiv))
			{
				if (g_player[currentCiv]->HasContactWith(i))
				{
					g_player[i]->GetSingularCivName(s) ;

					strcpy(info->civList[numCivs], s);
					numCivs++;
				}
			}
		}
		info->numCivs = numCivs;

		for (sint32 j = 0; j < k_MAX_PLAYERS; ++j)
		{
			info->playerCivIndexList[j] =
				(g_player[j])
				? g_player[j]->GetCivilisation()->GetCivilisation()
				: 0;
		}

		return true;
	}

	return false;
}

void LoadSaveWindow::CleanUpSaveInfo( void )
{
	delete m_saveInfoToSave;
	m_saveInfoToSave = NULL;

	delete m_saveInfoRemember;
	m_saveInfoRemember = NULL;

	m_saveInfo = NULL;
	m_gameInfo = NULL;
}

void LoadSaveWindow::GetPowerGraph(SaveInfo *info)
{
	CapturePowerGraph(info, m_powerTabImage->Width(), m_powerTabImage->Height());
}

void LoadSaveWindow::GetAutoSavePowerGraph(SaveInfo *info)
{
	ldl_datablock *block =
	    aui_Ldl::FindDataBlock("LoadSaveWindow.LoadTabGroup.InfoTab.pane.InfoImage");
	if (block)
	{
		CapturePowerGraph(info, block->GetInt(k_AUI_LDL_HABSSIZE),
		                        block->GetInt(k_AUI_LDL_VABSSIZE));
	}
}

void LoadSaveWindow::CapturePowerGraph(SaveInfo *info, sint32 width, sint32 height)
{
	if (width <= 0 || height <= 0) return;

	AUI_ERRCODE errcode = AUI_ERRCODE_OK;
	LineGraph graph(&errcode, aui_UniqueId(), 0, 0, width, height);
	aui_Surface *surface = graph.GetGraphSurface();
	if (errcode != AUI_ERRCODE_OK || !surface) return;

	graph.EnableYLabel(FALSE);
	graph.EnableYNumber(FALSE);
	graph.EnablePrecision(FALSE);

	double **graphData = NULL;
	sint32 xCount, yCount;
	graph.GenrateGraph(xCount, yCount, &graphData, kRankingOverall);
	if (graphData)
	{
		for (sint32 i = 0; i < yCount; ++i)
		{
			delete [] graphData[i];
		}
		delete [] graphData;
	}
	if (yCount <= 0) return;

	std::unique_ptr<Pixel16[]> pixels(new Pixel16[width * height]);
	Pixel16 *buffer;
	if (surface->Lock(NULL, (LPVOID *)&buffer, 0) != AUI_ERRCODE_OK) return;

	const sint32 pitch = surface->Pitch() / sizeof(Pixel16);
	for (sint32 row = 0; row < height; ++row)
	{
		memcpy(pixels.get() + row * width, buffer + row * pitch, width * sizeof(Pixel16));
	}
	surface->Unlock(buffer);

	delete [] info->powerGraphData;
	info->powerGraphWidth = width;
	info->powerGraphHeight = height;
	info->powerGraphData = pixels.release();
}

void LoadSaveWindow::GetRadarMap(SaveInfo *info)
{
	AUI_ERRCODE	    errcode     = AUI_ERRCODE_OK;
	sint32 const    width       = m_powerTabImage->Width();
	sint32 const    height      = m_powerTabImage->Height();
	RadarMap *      radarMap    =
	    new RadarMap(&errcode, aui_UniqueId(), 0, 0, width, height, m_pattern->GetFilename());
	aui_Surface	*   surf        = radarMap->GetMapSurface();
	radarMap->RenderMap(surf);

	if (info->radarMapWidth > 0 &&
		info->radarMapHeight > 0)
	{
		delete [] info->radarMapData;
	}

	info->radarMapWidth     = width;
	info->radarMapHeight    = height;
	info->radarMapData      = new Pixel16[width*height];

	Pixel16 *   buffer;
	if (surf->Lock(NULL, (LPVOID *)&buffer, 0) != AUI_ERRCODE_OK) return;

	sint32      halfPitch       = surf->Pitch() / 2;
	Pixel16 *   radarDataPtr    = info->radarMapData;

	for (sint32 i = 0; i < height; i++)
	{
		Pixel16 * bufferDataPtr = buffer + i * halfPitch;
		memcpy(radarDataPtr, bufferDataPtr, width * sizeof(Pixel16));

		if (!g_is565Format) {
			for (sint32 j=0; j<width; j++) {
				radarDataPtr[j] = pixelutils_Convert555to565(radarDataPtr[j]);
			}
		}

		radarDataPtr += width;
	}

	surf->Unlock(buffer);

	delete radarMap;
}

void LoadSaveWindow::SetPowerGraph(SaveInfo *info)
{
	aui_Image *image = m_powerTabImage->GetImage();
	Assert(image != NULL);
	if (!image) return;

	aui_Surface *surface = image->TheSurface();
	aui_Surface *background = m_powerTabImageBackup->TheSurface();
	RECT rect = { 0, 0, background->Width(), background->Height() };
	g_c3ui->TheBlitter()->Blt(surface, 0, 0, background, &rect, k_AUI_BLITTER_FLAG_COPY);
	m_powerTabImage->ShouldDraw();

	if (!info || !info->powerGraphData) return;

	const sint32 width = info->powerGraphWidth;
	const sint32 height = info->powerGraphHeight;
	if (width <= 0 || width > surface->Width() ||
	    height <= 0 || height > surface->Height()) return;

	Pixel16 *buffer;
	if (surface->Lock(NULL, (LPVOID *)&buffer, 0) != AUI_ERRCODE_OK) return;

	const sint32 pitch = surface->Pitch() / sizeof(Pixel16);
	for (sint32 row = 0; row < height; ++row)
	{
		memcpy(buffer + row * pitch, info->powerGraphData + row * width, width * sizeof(Pixel16));
	}
	surface->Unlock(buffer);
}

void LoadSaveWindow::SetRadarMap(SaveInfo *info)
{
	aui_Image		*image = m_mapTabImage->GetImage();

	Assert( image != NULL );
	if (image == NULL) return;

	RECT rect =
	{
		0,
		0,
		m_mapTabImageBackup->TheSurface()->Width(),
		m_mapTabImageBackup->TheSurface()->Height()
	};

	if ( !info )
	{
		g_c3ui->TheBlitter()->Blt(
			m_mapTabImage->GetImage()->TheSurface(),
			0, 0,
			m_mapTabImageBackup->TheSurface(),
			&rect,
			k_AUI_BLITTER_FLAG_COPY );

		m_mapTabImage->ShouldDraw();

		return;
	}

	sint32 height = info->radarMapHeight;
	sint32 width = info->radarMapWidth;

	Assert( width <= rect.right );
	if ( width > rect.right ) return;
	Assert( height <= rect.bottom );
	if ( height > rect.bottom ) return;

	aui_Surface	*   surface = image->TheSurface();

	Pixel16	*       buffer;
	if (surface->Lock(NULL, (LPVOID *)&buffer, 0) != AUI_ERRCODE_OK)
	{
		delete surface;
		delete image;
		return;
	}

	Pixel16 *   radarDataPtr = info->radarMapData;
	sint32      pitch = surface->Pitch();

	for (sint32 i=0; i<height; i++)
	{
		Pixel16 * bufferDataPtr = buffer + i * (pitch/2);
		memcpy(bufferDataPtr, radarDataPtr, width * sizeof(Pixel16));

		radarDataPtr += width;
	}

	surface->Unlock(buffer);
}

void LoadSaveWindow::SetGameName(const MBCHAR *name)
{
	if (!m_gameTextBox) return;
	m_gameTextBox->SetFieldText(name);
}

void LoadSaveWindow::SetSaveName(const MBCHAR *name)
{
	if (!m_saveTextBox) return;
	m_saveTextBox->SetFieldText(name);
}

void LoadSaveWindow::SetLeaderName(const MBCHAR *name)
{
	if (!m_playerText) return;
	m_playerText->SetText(name);
}

void LoadSaveWindow::SetCivName(const MBCHAR *name)
{
	if (!m_civText) return;
	m_civText->SetText(name);
}

void LoadSaveWindow::SetNote( const MBCHAR *note)
{
	if (!m_noteTextBox) return;
	m_noteTextBox->SetFieldText(note);
}

BOOL LoadSaveWindow::GetGameName( MBCHAR *name)
{
	Assert(m_gameTextBox);
	if (!m_gameTextBox) return FALSE;

	m_gameTextBox->GetFieldText(name, _MAX_PATH);

	return TRUE;
}

BOOL LoadSaveWindow::GetSaveName( MBCHAR *name)
{
	Assert(m_saveTextBox);
	if (!m_saveTextBox) return FALSE;

	m_saveTextBox->GetFieldText(name, _MAX_PATH);

	return TRUE;
}

const MBCHAR *LoadSaveWindow::GetLeaderName(void)
{
	Assert(m_playerText);
	if (!m_playerText) return NULL;

	return m_playerText->GetText();
}

const MBCHAR *LoadSaveWindow::GetCivName(void)
{
	Assert(m_civText);
	if (!m_civText) return NULL;

	return m_civText->GetText();
}

BOOL LoadSaveWindow::GetNote(MBCHAR *note)
{
	Assert(m_noteTextBox);
	if (!m_noteTextBox) return FALSE;

	m_noteTextBox->GetFieldText(note, _MAX_PATH);

	return TRUE;
}

void LoadSaveWindow::SetGameInfo(GameInfo *info)
{
	m_gameInfo = info;
	const MBCHAR *noname = "";
	SetGameName(info ? info->name : noname);
	FillListTwo(info);
}

void LoadSaveWindow::SetSaveInfo(SaveInfo *info)
{
	m_doubleClickedFile = -1;
	m_saveInfo = info;
	MBCHAR text[32] = "";
	if (IsLoadMode() && info && info->fileId[0])
		snprintf(text, sizeof(text), "ID %s", info->fileId);
	m_fileId->SetText(text);

	if (info != NULL) {
		SetSaveName(info->fileName);
		SetLeaderName(info->leaderName);
		SetCivName(info->civName);
		SetNote(info->note);

		FillCivList(info);

		SetPowerGraph(info);
		SetRadarMap(info);
	}
	else
	{
		switch ( m_type )
		{
		case LSS_LOAD_GAME:
		case LSS_LOAD_MP:
		case LSS_LOAD_SCEN:
		case LSS_LOAD_SCEN_MP:
			SetSaveName("");
			SetLeaderName("");
			SetCivName("");
			SetNote("");

			FillCivList(NULL);

			SetPowerGraph(NULL);
			SetRadarMap(NULL);
			break;

		default:
			CreateSaveInfoIfNeeded( m_saveInfoToSave );
			SetSaveName(m_saveInfoToSave->fileName);
			SetLeaderName(m_saveInfoToSave->leaderName);
			SetCivName(m_saveInfoToSave->civName);
			SetNote(m_saveInfoToSave->note);

			FillCivList(m_saveInfoToSave);

			SetPowerGraph(m_saveInfoToSave);
			SetRadarMap(m_saveInfoToSave);
			break;
		}
	}

	m_tabGroup->ShouldDraw(TRUE);
}

void LoadSaveWindow::BuildDefaultSaveName(const MBCHAR *gameName, MBCHAR *name)
{
	MBCHAR		civName[k_MAX_NAME_LEN];
	g_player[g_selected_item->GetVisiblePlayer()]->m_civilisation->GetSingularCivName(civName);
#if !defined(_JAPANESE)
	civName[4] = 0;
#endif
	c3files_StripSpaces(civName);

	const MBCHAR* theYear = TurnYearStatus::GetCurrentYear();

	MBCHAR		theGameName[_MAX_PATH];
	if (gameName == NULL)
	{
		if (g_startInfoType == STARTINFOTYPE_CIVS ||
			g_startInfoType == STARTINFOTYPE_POSITIONSFIXED)
		{
			strcpy(theGameName, g_theProfileDB->GetGameName());
		}
		else
		{
			strcpy(theGameName, g_theProfileDB->GetLeaderName());
		}
	}
	else
	{
		strcpy(theGameName, gameName);
	}
#if !defined(_JAPANESE)
	theGameName[SAVE_LEADER_NAME_SIZE] = '\0';
#endif
	c3files_StripSpaces(theGameName);

	if (gameName == NULL)
	{
		SetGameName(theGameName);
	}

	MBCHAR		saveName[_MAX_PATH];
	if (g_startInfoType == STARTINFOTYPE_CIVS ||
		g_startInfoType == STARTINFOTYPE_POSITIONSFIXED)
	{
		MBCHAR tempName[k_MAX_NAME_LEN];
		strcpy(tempName, g_theProfileDB->GetLeaderName());
#if !defined(_JAPANESE)
		tempName[SAVE_LEADER_NAME_SIZE] = '\0';
		c3files_StripSpaces(tempName);
		sprintf(saveName, "%s-%s-%s", tempName, civName, theYear);
	}
	else
	{
		sprintf(saveName, "%s-%s-%s", theGameName, civName, theYear);
#else
		c3files_StripSpaces(tempName);
		sprintf(saveName, "%s-%s", theYear, tempName);
	} else {
		sprintf(saveName, "%s-%s", theYear, theGameName);
#endif
	}

	strcpy(name, saveName);

	SetSaveName(saveName);
}

void LoadSaveWindow::EnableFields( BOOL enable )
{
	m_gameTextBox->Enable( enable );
	m_saveTextBox->Enable( enable );
	m_noteTextBox->Enable( enable );
}

// The dialog must test the actual target, even when it is not in the list.
// On Linux the asset lookup can match a different spelling of the file name.
static bool SaveTargetExists(const MBCHAR *path)
{
#ifdef WIN32
	return GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES;
#else
	struct stat entry;
	return stat(path, &entry) == 0;
#endif
}

static bool PrepareSaveFolder(const MBCHAR *folder)
{
#ifdef WIN32
	const DWORD attributes = GetFileAttributesA(folder);
	if (attributes != INVALID_FILE_ATTRIBUTES)
		return (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
	return CreateDirectoryA(folder, NULL) != FALSE;
#else
	struct stat entry;
	if (stat(folder, &entry) == 0)
		return S_ISDIR(entry.st_mode);
	return mkdir(folder, 0777) == 0;
#endif
}

static bool FixSaveName(MBCHAR *name)
{
	bool changed = false;
	for (; *name; ++name)
	{
		if (strchr("\\*\"/:|?<>", *name))
		{
			*name = '#';
			changed = true;
		}
	}
	return changed;
}

SaveInfo *LoadSaveWindow::PrepareSave(bool &overwrite, const MBCHAR *usePath, const MBCHAR *useName)
{
	overwrite = false;
	SaveInfo *info = m_saveInfoToSave;
	if (!info || !GetGameName(info->gameName) || !GetSaveName(info->fileName)
	    || !GetNote(info->note) || (!useName && !*info->fileName))
		return NULL;

	if (!*info->gameName)
	{
		if (m_gameInfo)
			strcpy(info->gameName, m_gameInfo->name);
		else
		{
			BuildDefaultSaveName(NULL, info->gameName);
			info->gameName[SAVE_LEADER_NAME_SIZE] = '\0';
			// Building a folder name also fills in the file field.
			SetSaveName(info->fileName);
		}
		SetGameName(info->gameName);
	}

	MBCHAR root[_MAX_PATH];
	if (!usePath)
	{
		const C3SAVEDIR dir = m_type == LSS_SAVE_MP ? C3SAVEDIR_MP
		                    : m_type == LSS_SAVE_SCEN ? C3SAVEDIR_SCEN : C3SAVEDIR_GAME;
		if (!g_civPaths->GetSavePath(dir, root)) return NULL;
		usePath = root;
	}

	bool changed = false;
	MBCHAR folder[_MAX_PATH];
	if (useName)
	{
		// Scenario packs supply a fixed path and never use the dialog's selection.
		if (strlen(useName) >= sizeof(info->fileName)) return NULL;
		strcpy(info->fileName, useName);
	}
	else
	{
		// The two text fields may show only the start of a long name.
		if (m_gameInfo && !strncmp(info->gameName, m_gameInfo->name, m_gameTextBox->GetMaxFieldLen() - 1))
			strcpy(info->gameName, m_gameInfo->name);
		else
			changed = FixSaveName(info->gameName);

		if (m_gameInfo && m_saveInfo && m_saveInfo != m_saveInfoRemember &&
		    !strncmp(info->fileName, m_saveInfo->fileName, m_saveTextBox->GetMaxFieldLen() - 1))
			strcpy(info->fileName, m_saveInfo->fileName);
		else
		{
			if (FixSaveName(info->fileName)) changed = true;
			const size_t last = strlen(info->fileName) - 1;
			if (info->fileName[last] == '.')
			{
				info->fileName[last] = '\0';
				if (!*info->fileName) return NULL;
				SetSaveName(info->fileName);
			}
		}

		const int len = snprintf(folder, sizeof(folder), "%s%s%s", usePath, FILE_SEP, info->gameName);
		if (len < 0 || static_cast<size_t>(len) >= sizeof(folder))
		{
			MessageBoxDialog::Information("SAVE_FAILED_TO_SAVE", "SaveError");
			return NULL;
		}
		usePath = folder;
	}

	const int len = snprintf(info->pathName, sizeof(info->pathName), "%s%s%s", usePath, FILE_SEP, info->fileName);
	if (len < 0 || static_cast<size_t>(len) >= sizeof(info->pathName) ||
	    (!useName && !PrepareSaveFolder(folder)))
	{
		MessageBoxDialog::Information("SAVE_FAILED_TO_SAVE", "SaveError");
		return NULL;
	}

	overwrite = !useName && SaveTargetExists(info->pathName);
	if (changed)
	{
		SetGameName(info->gameName);
		SetSaveName(info->fileName);
		if (!overwrite)
			MessageBoxDialog::Information("str_ldl_InvalidCharsFixed", "InfoInvalidCharsFixed");
	}
	return info;
}

LSCivsListItem::LSCivsListItem(AUI_ERRCODE *retval, const MBCHAR *ldlBlock, const MBCHAR *name)
:
	aui_ImageBase(ldlBlock),
	aui_TextBase(ldlBlock, (MBCHAR *)NULL),
	c3_ListItem( retval, ldlBlock),
	m_myItem(NULL)
{
	m_myItem = spNew_c3_Static(retval, ldlBlock, "CivText");
	if(m_myItem) {

		MBCHAR tempName[ _MAX_PATH + 1 ];
		strncpy( tempName, name, _MAX_PATH );

		if ( !m_myItem->GetTextFont() )
			m_myItem->TextReloadFont();

		m_myItem->GetTextFont()->TruncateString(
			tempName,
			m_myItem->Width() );

		m_myItem->SetText(tempName);
		AddChild(m_myItem);
	}
}

LSCivsListItem::~LSCivsListItem()
{
}

sint32 LSCivsListItem::Compare(c3_ListItem *item2, uint32 column)
{
//	LSCivsListItem *item = (LSCivsListItem *)item2;

	return 0;
}

LSGamesListItem::LSGamesListItem(AUI_ERRCODE *retval, const MBCHAR *ldlBlock, GameInfo *info)
:
	c3_ListItem     (retval, ldlBlock),
	m_itemIcon      (NULL),
	m_itemText      (NULL),
	m_info          (info)
{
	m_itemIcon = spNew_c3_Static(retval, ldlBlock, "GamesIcon");
	if (m_itemIcon)
	{
		AddChild(m_itemIcon);
	}

	m_itemText = spNew_c3_Static(retval, ldlBlock, "GamesText");
	if (m_itemText)
	{
		m_itemText->Resize(Width()-m_itemIcon->Width()-5, Height());
		m_itemText->Move(m_itemIcon->Width()+5, m_itemText->Y());

		MBCHAR name[ _MAX_PATH + 1 ];
		strncpy( name, info->name, _MAX_PATH );

		if ( !m_itemText->GetTextFont() )
			m_itemText->TextReloadFont();

		m_itemText->GetTextFont()->TruncateString(
			name,
			m_itemText->Width() );

		m_itemText->SetText(name);

		m_itemIcon->AddChild(m_itemText);
	}
}

LSGamesListItem::~LSGamesListItem()
{
	delete m_itemText;
	delete m_itemIcon;

	m_childList->DeleteAll();
}

sint32 LSGamesListItem::Compare(c3_ListItem *item2, uint32 column)
{
//	LSGamesListItem *item = (LSGamesListItem *)item2;

	return 0;
}

LSSavesListItem::LSSavesListItem(AUI_ERRCODE *retval, const MBCHAR *ldlBlock, SaveInfo *info)
:
    c3_ListItem (retval, ldlBlock),
    m_itemIcon  (NULL),
    m_itemText  (NULL),
    m_info      (info)
{
	m_itemIcon = spNew_c3_Static(retval, ldlBlock, "SavesIcon");
	if (m_itemIcon)
	{
		AddChild(m_itemIcon);
	}

	m_itemText = spNew_c3_Static(retval, ldlBlock, "SavesText");
	if (m_itemText)
	{
		m_itemText->Resize(Width()-m_itemIcon->Width()-5, Height());
		m_itemText->Move(m_itemIcon->Width()+5, m_itemText->Y());

		MBCHAR name[ _MAX_PATH + 1 ];
		strncpy( name, info->fileName, _MAX_PATH );

		if ( !m_itemText->GetTextFont() )
			m_itemText->TextReloadFont();

		m_itemText->GetTextFont()->TruncateString(
			name,
			m_itemText->Width() );

		m_itemText->SetText(name);

		if (strstr(name, g_theStringDB->GetNameStr("AUTOSAVE_NAME")))
		{
			m_itemText->SetTextColor(g_colorSet->GetColorRef(COLOR_GRAY));
		}
		else if (info->isScenario)
		{
			m_itemText->SetTextColor(g_colorSet->GetColorRef(COLOR_DARK_GREEN));
		}
		else if (info->startInfoType != STARTINFOTYPE_NONE)
		{
			m_itemText->SetTextColor(g_colorSet->GetColorRef(COLOR_BLUE));
		}
		// else No action: Keep default color

		m_itemIcon->AddChild(m_itemText);
	}
}

LSSavesListItem::~LSSavesListItem()
{
	delete m_itemIcon;
	delete m_itemText;

	m_childList->DeleteAll();
}

sint32 LSSavesListItem::Compare(c3_ListItem *item2, uint32 column)
{
	return 0;
}

void LoadSaveWindow::PostChildrenCallback(aui_MouseEvent *mouseData)
{
	c3_PopupWindow::PostChildrenCallback(mouseData);

	// A list reports the double-click on button down. Wait for release so
	// the same click cannot press OK in the overwrite prompt under the pointer.
	if (m_doubleClickedFile < 0 || mouseData->lbutton)
		return;

	const sint32 index = m_doubleClickedFile;
	m_doubleClickedFile = -1;
	if (m_listTwo->IsInside(mouseData->position.x - X(), mouseData->position.y - Y()))
		ActivateFile(index);
}

void LoadSaveWindow::ActivateFile(sint32 index)
{
	m_doubleClickedFile = -1;
	if (index < 0 || index != m_listTwo->GetSelectedItemIndex() || !m_saveInfo)
		return;
	if (!m_listTwo->IsDisabled() && !m_listTwo->IsHidden() && !Ok()->IsDisabled() && !Ok()->IsHidden())
		Ok()->SendKeyboardAction();
}

bool LoadSaveWindow::HandleKey(uint32 wParam)
{
	if (wParam == '\r' + 128 && aui_Control::GetKeyboardFocus() == m_listTwo)
	{
		ActivateFile(m_listTwo->GetSelectedItemIndex());
		return true;
	}
	if (wParam == '\t' + 128)
	{
		c3_ListBox *list = aui_Control::GetKeyboardFocus() == m_listOne ? m_listTwo : m_listOne;
		if (!list->IsDisabled() && !list->IsHidden()) list->SetKeyboardFocus();
		return true;
	}
#if defined(__AUI_USE_SDL__)
	if (wParam == SDLK_UP + 256) wParam = VK_UP + 256;
	if (wParam == SDLK_DOWN + 256) wParam = VK_DOWN + 256;
#endif
	if (wParam == VK_UP + 256 || wParam == VK_DOWN + 256)
	{
		aui_Control *focus = aui_Control::GetKeyboardFocus();
		c3_ListBox *list = focus == m_listOne ? m_listOne :
			focus == m_listTwo ? m_listTwo : NULL;
		if (list && !list->IsDisabled() && !list->IsHidden())
		{
			if (!list->NumItems()) return true;
			sint32 index = list->GetSelectedItemIndex();
			if (index < 0) index = 0;
			else index += wParam == VK_UP + 256 ? -1 : 1;
			index = std::max<sint32>(0, std::min<sint32>(index, list->NumItems() - 1));
			if (index != list->GetSelectedItemIndex()) list->SelectItem(index);
			aui_Ranger *ranger = list->GetVerticalRanger();
			if (ranger)
			{
				sint32 top = ranger->GetValueY();
				sint32 page = std::max<sint32>(1, ranger->GetPageY());
				if (index < top) ranger->SetValue(ranger->GetValueX(), index);
				else if (index >= top + page) ranger->SetValue(ranger->GetValueX(), index - page + 1);
			}
			return true;
		}
	}
	return c3_PopupWindow::HandleKey(wParam);
}
