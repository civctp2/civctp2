class ctp2_Window;
class ctp2_ListBox;
class ctp2_Static;

class ProfileVar;
union Cookie;

class ProfileEdit
{
  private:

	ctp2_Window *m_window;
	ctp2_ListBox *m_list;
	ctp2_Static *m_info;

	static void UpdateRowHover(aui_Control *control, ProfileVar *var);

  public:
	ProfileEdit(AUI_ERRCODE *err);
	~ProfileEdit();

	static AUI_ERRCODE Initialize();
	static AUI_ERRCODE Display();
	static AUI_ERRCODE Hide();
	static AUI_ERRCODE Cleanup();
	void FillList();

	static void ListCallback  (aui_Control *control, uint32 action, uint32 data, Cookie cookie);
	static void RowAction     (aui_Control *control, uint32 action, uint32 data, Cookie cookie);
	static void ShowOptionInfo(ProfileVar *var);

	static void ToggleBoolVar (aui_Control *control, uint32 action, uint32 data, Cookie cookie);
	static void SetNumVar     (aui_Control *control, uint32 action, uint32 data, Cookie cookie);

	static void CloseWindow   (aui_Control *control, uint32 action, uint32 data, Cookie cookie);
	static void EnableMessages(aui_Control *control, uint32 action, uint32 data, Cookie cookie);
};
