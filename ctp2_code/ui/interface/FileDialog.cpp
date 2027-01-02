#include "c3.h"
#include "FileDialog.h"
#include "aui_ldl.h"
#include "ctp2_Window.h"
#include "ctp2_listitem.h"
#include "ctp2_listbox.h"
#include "c3ui.h"
#include "ctp2_Static.h"
#include "ctp2_button.h"
#include "ctp2_textfield.h"
#include "MessageBoxDialog.h"
#include "StrDB.h"

static const MBCHAR *s_block = "GenericFileDialog";
extern C3UI *g_c3ui;

FileDialog::FileDialog()
{
	m_window = (ctp2_Window *)aui_Ldl::BuildHierarchyFromRoot(s_block);
	Assert(m_window);

	m_list = (ctp2_ListBox *)aui_Ldl::GetObject(s_block, "List");
	Assert(m_list);

	m_field = (ctp2_TextField *)aui_Ldl::GetObject(s_block, "NameField");
	Assert(m_field);

	aui_Ldl::SetActionFuncAndCookie(s_block, "LoadButton", LoadCallback, this);
	aui_Ldl::SetActionFuncAndCookie(s_block, "SaveButton", SaveCallback, this);
	aui_Ldl::SetActionFuncAndCookie(s_block, "CancelButton", CancelCallback, this);
	aui_Ldl::SetActionFuncAndCookie(s_block, "NameField", NameCallback, this);
	aui_Ldl::SetActionFuncAndCookie(s_block, "List", ListCallback, this);
	m_mode = FILE_DIALOG_LOAD;
}

FileDialog::~FileDialog()
{
	if(m_window) {
		aui_Ldl::DeleteHierarchyFromRoot(s_block);
		m_window = NULL;
	}

	m_list = NULL;
}

void FileDialog::Open(FILE_DIALOG_MODE mode, FileDialogCallback *cb, Cookie cookie, const MBCHAR *dirPath)
{
	Assert(m_window);
	if(!m_window) return;

	m_callback = cb;
	m_directory = SavePath(dirPath);
	if (!m_directory.EnsureDirectory())
	{
		MessageBoxDialog::Information("SAVE_NAME_UNAVAILABLE", nullptr);
		return;
	}
	m_field->SetMaxFieldLen(256);
	m_cookie = cookie;

	Fill();

	m_field->SetFieldText("");
	g_c3ui->AddWindow(m_window);
	m_window->Show();

	m_mode = mode;
	ctp2_Button *saveButt = (ctp2_Button *)aui_Ldl::GetObject(s_block, "SaveButton");
	ctp2_Button *loadButt = (ctp2_Button *)aui_Ldl::GetObject(s_block, "LoadButton");

	switch(mode) {
		case FILE_DIALOG_LOAD:
			saveButt->Hide();
			loadButt->Show();
			break;
		case FILE_DIALOG_SAVE:
			loadButt->Hide();
			saveButt->Show();
			break;
	}
}

void FileDialog::Close()
{
	if(!m_window)
		return;

	g_c3ui->RemoveWindow(m_window->Id());
}

void FileDialog::AddFile(const MBCHAR *path, Cookie cookie)
{
	Assert(m_list);
	if(!m_list) return;

	ctp2_ListItem *item = (ctp2_ListItem *)aui_Ldl::BuildHierarchyFromRoot("GenericFileItem");
	Assert(item);
	if(!item) return;

	ctp2_Static *box = (ctp2_Static *)item->GetChildByIndex(0);

	Assert(box);
	if(!box) return;

	box->SetFittedText(path, TextFit::Middle);

	// That may be supossed to be unit32 or sint32 or indeed void*
	// Actually only call from FileDialog::Fill(), with NULL as argument
	item->SetUserData(cookie);
	m_list->AddItem(item);
}

void FileDialog::Fill()
{
	m_list->Clear();
	for (const SavePath &path : m_directory.List(SavePath::Kind::FILES))
	{
		const std::string file = path.DisplayName();
		if (SavePath::ValidName(file) && !SavePath::ReservedForGame(file))
			AddFile(file.c_str(), nullptr);
	}
}

void FileDialog::Choose()
{
	const std::string name = m_field->GetFieldText();
	m_choice = m_directory.Child(name.c_str());
	if (SavePath::ReservedForGame(name) || !m_choice.Observe(m_seen) ||
	    (m_mode == FILE_DIALOG_LOAD && !m_seen.present))
	{
		MessageBoxDialog::Information("SAVE_NAME_UNAVAILABLE", nullptr);
		return;
	}

	if (m_mode == FILE_DIALOG_SAVE && m_seen.present)
	{
		MessageBoxDialog::Query(g_theStringDB->GetNameStr("SAVE_OVERWRITE"), nullptr, Finish, this);
		return;
	}
	Finish(true, this);
}

void FileDialog::Finish(bool confirmed, Cookie cookie)
{
	if (!confirmed) return;
	FileDialog *dialog = static_cast<FileDialog *>(cookie.m_voidPtr);
	if (!dialog->m_choice.Matches(dialog->m_seen))
	{
		MessageBoxDialog::Information("SAVE_FILE_CHANGED", nullptr);
		return;
	}
	const std::string path = dialog->m_choice.Utf8Path();
	const uint32 action = dialog->m_mode == FILE_DIALOG_LOAD ? k_FILE_DIALOG_LOAD : k_FILE_DIALOG_SAVE;
	if (dialog->m_callback)
		dialog->m_callback(dialog, action, path.c_str(), dialog->m_cookie);
	dialog->Close();
}

void FileDialog::LoadCallback(aui_Control *, uint32 action, uint32, Cookie cookie)
{
	if (action == AUI_BUTTON_ACTION_EXECUTE)
		static_cast<FileDialog *>(cookie.m_voidPtr)->Choose();
}

void FileDialog::SaveCallback(aui_Control *, uint32 action, uint32, Cookie cookie)
{
	if (action == AUI_BUTTON_ACTION_EXECUTE)
		static_cast<FileDialog *>(cookie.m_voidPtr)->Choose();
}

void FileDialog::CancelCallback(aui_Control *control, uint32 action, uint32 data, Cookie cookie)
{
	if(action != AUI_BUTTON_ACTION_EXECUTE) return;
	FileDialog *di = (FileDialog *)cookie.m_voidPtr;
	if(di->m_callback) {
		di->m_callback(di, k_FILE_DIALOG_CANCEL, NULL, di->m_cookie);
	}
	di->Close();

}

void FileDialog::ListCallback(aui_Control *control, uint32 action, uint32 data, Cookie cookie)
{
	if(action != AUI_LISTBOX_ACTION_SELECT && action != AUI_LISTBOX_ACTION_DOUBLECLICKSELECT) {
		return;
	}

	FileDialog *di = (FileDialog *)cookie.m_voidPtr;
	Assert(di);
	if(!di) return;

	Assert(di->m_list);
	if(!di->m_list) return;

	ctp2_ListItem *item = (ctp2_ListItem *)di->m_list->GetSelectedItem();
	if(!item) return;

	ctp2_Static *box = (ctp2_Static *)item->GetChildByIndex(0);
	Assert(box);
	if(!box) return;

	Assert(di->m_field);
	if(!di->m_field) return;

	di->m_field->SetFieldText(box->GetText());

	if(action == AUI_LISTBOX_ACTION_DOUBLECLICKSELECT) {
		if(di->m_mode == FILE_DIALOG_LOAD) {
			LoadCallback(control, AUI_BUTTON_ACTION_EXECUTE, data, cookie);
		} else {
			SaveCallback(control, AUI_BUTTON_ACTION_EXECUTE, data, cookie);
		}
	}
}

void FileDialog::NameCallback(aui_Control *control, uint32 action, uint32 data, Cookie cookie)
{
	if(action != AUI_TEXTFIELD_ACTION_EXECUTE) return;
	FileDialog *di = (FileDialog *)cookie.m_voidPtr;
	Assert(di);
	if(!di) return;

	Assert(di->m_list);
	if(!di->m_list) return;

	di->m_list->DeselectItem(di->m_list->GetSelectedItem());

	MBCHAR fieldText[_MAX_PATH];
	Assert(di->m_field);
	if(!di->m_field) return;

	di->m_field->GetFieldText(fieldText, _MAX_PATH);

	ctp2_ListItem *item = NULL;
	sint32 i;
	for(i = 0; i < di->m_list->NumItems(); i++) {
		item = (ctp2_ListItem *)di->m_list->GetItemByIndex(i);
		if(item) {
			ctp2_Static *box = (ctp2_Static *)item->GetChildByIndex(0);
			if(box) {
				if(!strcmp(box->GetText(), fieldText)) {
					di->m_list->SelectItem(item);
					return;
				}
			}
		}
	}
}
