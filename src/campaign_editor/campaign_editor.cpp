// The application object of the editor: it finds the resource files, opens the main window, and
// shows a small window while that takes time.
//
// Evidence: classes of the unnamed namespace name the file. The names of the functions are ours.
#include "stdafx.h"
#include "campaign_editor.h"

#include <htmlhelp.h>
#include <mbstring.h>
#include <memory>
#include <new.h>
#include <new>
#include <stdexcept>
#include <stdlib.h>

#include "adv_object_listing_window_base.h"
#include "campaign_doc.h"
#include "campaign_editor_strings.h"
#include "campaign_view.h"
#include "child_frame.h"
#include "constructor_failure.h"
#include "convert_16_bit.h"
#include "dialog_template_data.h"
#include "expansion_version.h"
#include "external_string.h"
#include "game_time.h"
#include "idle_processor.h"
#include "installed_expansion.h"
#include "main_frame.h"
#include "map_window.h"
#include "pointer_cache.h"
#include "resource.h"
#include "resource_directory.h"
#include "string_table.h"

t_campaign_editor_app theApp;

namespace
{

int const k_error_message_size = 256;

// The editor uses RGB555 for 16-bit pixels.
unsigned short const k_red_mask = 0x7c00;
unsigned short const k_green_mask = 0x03e0;
unsigned short const k_blue_mask = 0x001f;

class t_about_box : public CDialog
{
public:
	t_about_box();

protected:
	virtual void DoDataExchange(CDataExchange* pDX);

	DECLARE_MESSAGE_MAP()

private:
	t_dialog_template m_template;
}; // SIZE(t_about_box, 0x60)

} // namespace

t_about_box::t_about_box()
{
	create_dialog_template(IDD_ABOUTBOX, "about_box", m_template);
	InitModalIndirect(m_template.get());
}

// Evidence: the table leads to 0x4326e0, where LINK keeps empty functions that are not
// inline. That of CWnd is inline and stands at 0x428460.
void t_about_box::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(t_about_box, CDialog)
END_MESSAGE_MAP()

namespace
{

VA(0x004701b0, 0x76)
CString load_resource_string(UINT id)
{
	CString result;

	result.LoadString(id);
	return result;
}

// MFC's operator new throws a CMemoryException, the game's code expects the exception of the
// standard.
VA(0x00470230, 0x20)
int __cdecl throw_bad_alloc(size_t size)
{
	throw std::bad_alloc();
}

class t_new_handler
{
public:
	t_new_handler(_PNH handler)
		: m_old_handler(AfxSetNewHandler(handler))
	{
	}
	~t_new_handler()
	{
		AfxSetNewHandler(m_old_handler);
	}

private:
	_PNH m_old_handler;
}; // SIZE(t_new_handler, 0x4)

t_new_handler g_new_handler(throw_bad_alloc);

// All windows of campaigns are inside of the one main window.
class t_campaign_doc_template : public CMultiDocTemplate
{
public:
	t_campaign_doc_template(UINT id, CRuntimeClass* doc_class, CRuntimeClass* frame_class, CRuntimeClass* view_class,
	                        t_main_frame* main_frame);

	virtual CDocument* CreateNewDocument();
	virtual CFrameWnd* CreateNewFrame(CDocument* pDoc, CFrameWnd* pOther);

private:
	t_main_frame* m_main_frame;
}; // SIZE(t_campaign_doc_template, 0x90)

} // namespace

t_campaign_doc_template::t_campaign_doc_template(UINT id, CRuntimeClass* doc_class, CRuntimeClass* frame_class,
                                                 CRuntimeClass* view_class, t_main_frame* main_frame)
	: CMultiDocTemplate(id, doc_class, frame_class, view_class), m_main_frame(main_frame)
{
}

VA(0x00470340, 0x62)
CDocument* t_campaign_doc_template::CreateNewDocument()
{
	t_owned_ptr<t_campaign_doc> document(new t_campaign_doc);

	AddDocument(document.get());
	return document.release();
}

VA(0x004703b0, 0x74)
CFrameWnd* t_campaign_doc_template::CreateNewFrame(CDocument* pDoc, CFrameWnd* pOther)
{
	CCreateContext context;

	context.m_pCurrentFrame = pOther;
	context.m_pCurrentDoc = pDoc;
	context.m_pNewViewClass = m_pViewClass;
	context.m_pNewDocTemplate = this;
	return m_main_frame->create_child_frame(m_nIDResource, &context).release();
}

namespace
{

// Says that the editor is being loaded.
class t_splash_window : public CWnd
{
public:
	t_splash_window(CWinApp* app); // throw( t_constructor_failure<t_splash_window> )

protected:
	afx_msg void OnPaint();
	DECLARE_MESSAGE_MAP()
}; // SIZE(t_splash_window, 0x3c)

// Whether the space around letters is painted.
class t_dc_background_mode
{
public:
	t_dc_background_mode(CDC& dc, int mode)
		: m_dc(dc), m_old_mode(dc.SetBkMode(mode))
	{
	}
	~t_dc_background_mode()
	{
		m_dc.SetBkMode(m_old_mode);
	}

private:
	CDC& m_dc;
	int  m_old_mode;
}; // SIZE(t_dc_background_mode, 0x8)

} // namespace

BEGIN_MESSAGE_MAP(t_splash_window, CWnd)
	ON_WM_PAINT()
END_MESSAGE_MAP()

// Chosen for the match, not proven: keep the CreateEx result in a local.
//
// Evidence: testing the call directly changes the comparison at 0x4704eb.
VA(0x00470440, 0x274)
t_splash_window::t_splash_window(CWinApp* app)
{
	CString class_name = AfxRegisterWndClass(CS_DBLCLKS, ::LoadCursor(NULL, IDC_WAIT),
	                                         reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1), app->LoadIcon(IDR_MAINFRAME));
	CString title;

	title.LoadString(IDR_MAINFRAME);

	BOOL is_created = CreateEx(0, class_name, title, WS_POPUP | WS_CAPTION | WS_SYSMENU, CRect(0, 0, 0, 0), NULL, 0);

	if (!is_created)
		throw t_constructor_failure<t_splash_window>();

	try
	{
		CSize text_size;

		GetSystemMenu(FALSE)->EnableMenuItem(SC_CLOSE, MF_BYCOMMAND | MF_DISABLED);
		{
			CClientDC dc(this);

			text_size =
			    dc.GetTextExtent(k_splash_window_message_str.c_str(), k_splash_window_message_str.get().length());
		}

		CRect rect(0, 0, 2 * text_size.cx, 2 * text_size.cy);

		if (!AdjustWindowRect(&rect, GetStyle(), FALSE))
			throw t_constructor_failure<t_splash_window>();
		MoveWindow(&rect, FALSE);
		CenterWindow();
		ShowWindow(SW_SHOW);
		UpdateWindow();
	}
	catch (t_constructor_failure<t_splash_window> const&)
	{
		DestroyWindow();
		throw;
	}
}

VA(0x00470850, 0x165)
void t_splash_window::OnPaint()
{
	CPaintDC dc(this);
	CRect    rect;

	GetClientRect(&rect);

	CSize text_size =
	    dc.GetTextExtent(k_splash_window_message_str.c_str(), k_splash_window_message_str.get().length());
	int                  y = (rect.Height() - text_size.cy) / 2;
	int                  x = (rect.Width() - text_size.cx) / 2;
	t_dc_background_mode background_mode(dc, TRANSPARENT);

	dc.TextOut(x, y, k_splash_window_message_str.c_str(), k_splash_window_message_str.get().length());
}

namespace
{

void show_fatal_error(char const* text)
{
	CString message = load_resource_string(IDS_FATAL_ERROR);

	if (*text != '\0')
	{
		message += "\n\n";
		message += text;
	}
	AfxMessageBox(message, MB_ICONSTOP);
}

// Called inside the MFC exception handlers. Rethrow if there is no message.
void show_fatal_error(CException* error)
{
	char text[k_error_message_size];

	if (!error->GetErrorMessage(text, sizeof(text)))
		throw;
	error->Delete();
	show_fatal_error(text);
}

bool contains_game(std::string const& directory)
{
	WIN32_FIND_DATA find_data;
	HANDLE          file = FindFirstFile((directory + "data\\heroes4.h4r").c_str(), &find_data);

	if (file == INVALID_HANDLE_VALUE)
		return false;
	FindClose(file);
	return true;
}

// The folder of the program if the game is there, or else the current one.
VA(0x004709c0, 0x2f3)
std::string find_directory() // throw( std::runtime_error )
{
	char path[MAX_PATH];
	char drive[_MAX_DRIVE];
	char folder[_MAX_DIR];

	GetModuleFileName(NULL, path, sizeof(path));
	_splitpath(path, drive, folder, NULL, NULL);

	std::string result(drive);

	result += folder;
	if (!contains_game(result))
	{
		GetCurrentDirectory(sizeof(path), path);
		result = path;
		result += '\\';
		if (!contains_game(result))
			throw std::runtime_error("");
	}
	return result;
}

// Opens the resource files in the order of the game's start (t_game::initialize), and the texts.
VA(0x00470cc0, 0x538)
void load_resources(std::string const& directory, std::string const& data_directory)
{
	add_resource_file((data_directory + "new.h4r").c_str());
	add_resource_folder(data_directory.c_str());

	bool has_storm = get_installed_expansion() >= k_gathering_storm;
	bool has_x2 = get_installed_expansion() >= k_winds_of_war;

	if (has_x2)
	{
		add_resource_file((data_directory + "x2_updates.h4r").c_str());
		add_resource_file((data_directory + "x2_override.h4r").c_str());
	}
	if (has_storm)
	{
		add_resource_file((data_directory + "storm_updates.h4r").c_str());
		add_resource_file((data_directory + "storm_override.h4r").c_str());
	}
	add_resource_file((data_directory + "updates.h4r").c_str());
	add_resource_file((data_directory + "text.h4r").c_str());
	if (has_x2)
		add_resource_file((data_directory + "x2.h4r").c_str());
	if (has_storm)
		add_resource_file((data_directory + "storm.h4r").c_str());
	add_resource_file((data_directory + "heroes4.h4r").c_str());
	add_resource_folder(directory.c_str());
	add_resource_file((directory + "heroes4.h4r").c_str());
	{
		t_pointer_cache<t_string_table> text("text");

		t_external_string::add_table(*text.get());
	}
	{
		t_pointer_cache<t_string_table> text("campaign_editor.text");

		t_external_string::add_table(t_string_table(*text.get(), "camp_ed"));
	}
}

void register_adv_object_clipboard_format() // throw( std::runtime_error )
{
	UINT format = RegisterClipboardFormat("Heroes of Might and Magic IV Campaign Editor adventure object clipboard format");

	if (format == 0)
		throw std::runtime_error(k_failed_to_register_clipboard_format_str);
	t_map_window::set_adv_object_clipboard_format(format);
	t_adv_object_listing_window_base::set_clipboard_format(format);
}

// Evidence: the text is an array of its own, not the empty literal that the other functions share.
DATA_AT(0x007236d8) static char const k_no_dialog_texts_message[] = "";

VA(0x00471260, 0x225)
void load_dialog_texts() // throw( std::runtime_error )
{
	t_pointer_cache<t_string_table> cache("campaign_editor.dialogs");
	t_cached_ptr<t_string_table>    table = cache.get();

	if (table.get() == NULL)
		throw std::runtime_error(k_no_dialog_texts_message);
	set_dialog_string_table(table);
}

} // namespace

BEGIN_MESSAGE_MAP(t_campaign_editor_app, CWinApp)
	ON_COMMAND(ID_APP_ABOUT, on_help_about_campaign_editor)
	ON_COMMAND(ID_HELP_USING, on_help_contents)
	ON_COMMAND(ID_FILE_NEW, CWinApp::OnFileNew)
	ON_COMMAND(ID_FILE_OPEN, CWinApp::OnFileOpen)
END_MESSAGE_MAP()

VA(0x004714a0, 0x3b)
t_campaign_editor_app::t_campaign_editor_app()
{
}

namespace
{

VA(0x00471950, 0x20)
inline std::string get_data_directory(std::string const& directory)
{
	return directory + "data\\";
}

} // namespace

VA(0x00471500, 0x445)
BOOL t_campaign_editor_app::InitInstance()
{
	try
	{
		find_directory().swap(m_directory);

		std::string data_directory;

		get_data_directory(m_directory).swap(data_directory);
		load_resources(m_directory, data_directory);

		t_owned_ptr<t_splash_window> splash_window(new t_splash_window(this));

		register_adv_object_clipboard_format();
		set_pixel_masks(k_red_mask, k_green_mask, k_blue_mask);
		load_dialog_texts();
		AfxOleInit();
		AfxEnableControlContainer();
		Enable3dControlsStatic();
		SetRegistryKey("New World Computing");
		// SetRegistryKey duplicates the application name. Replace its copy.
		if (m_pszProfileName != NULL)
			free(const_cast<char*>(m_pszProfileName));
		m_pszProfileName = _tcsdup("Heroes of Might and Magic IV Campaign Editor");
		LoadStdProfileSettings();
		m_main_frame.reset(new t_main_frame(IDR_MAINFRAME, data_directory));
		AddDocTemplate(new t_campaign_doc_template(IDR_CAMPAIGN, RUNTIME_CLASS(t_campaign_doc),
		                                           RUNTIME_CLASS(t_child_frame), RUNTIME_CLASS(t_campaign_view),
		                                           m_main_frame.get()));
		m_pMainWnd = m_main_frame.get();
		m_pMainWnd->DragAcceptFiles();
		EnableShellOpen();
		RegisterShellFileTypes();
		m_pMainWnd->ShowWindow(m_nCmdShow);
		m_pMainWnd->UpdateWindow();

		CCommandLineInfo command_line;

		ParseCommandLine(command_line);
		if (command_line.m_strFileName.IsEmpty())
			SetCurrentDirectory((m_directory + "maps").c_str());
		splash_window.reset();
		if (!ProcessShellCommand(command_line))
			return FALSE;
		return TRUE;
	}
	catch (std::exception const& error)
	{
		show_fatal_error(error.what());
	}
	catch (CException* error)
	{
		show_fatal_error(error);
	}
	return FALSE;
}

VA(0x00471970, 0x12a)
void t_campaign_editor_app::on_help_about_campaign_editor()
{
	t_about_box about_box;

	about_box.DoModal();
}

VA(0x00471aa0, 0x5f)
void t_campaign_editor_app::on_help_contents()
{
	HtmlHelp(NULL, (m_directory + "campaign_editor_help.chm").c_str(), HH_DISPLAY_TOPIC, 0);
}

VA(0x00471b00, 0x12b)
int t_campaign_editor_app::Run()
{
	try
	{
		return CWinApp::Run();
	}
	catch (std::exception const& error)
	{
		show_fatal_error(error.what());
	}
	catch (CException* error)
	{
		show_fatal_error(error);
	}
	return -1;
}

VA(0x00471c30, 0x26)
BOOL t_campaign_editor_app::OnIdle(LONG lCount)
{
	if (!CWinApp::OnIdle(lCount))
	{
		unsigned long delay = t_idle_processor::run();

		if (delay > 0)
			sleep_for(delay);
	}
	return TRUE;
}
