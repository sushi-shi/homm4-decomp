#include "stdafx.h"

#include "campaign_view.h"

#include <algorithm>
#include <map>
#include <memory>
#include <stdexcept>
#include <string.h>
#include <utility>

#include "campaign_doc.h"
#include "constructor_failure.h"
#include "editor_campaign.h"
#include "map_window.h"
#include "resource.h"
#include "shared_ptr.h"

namespace
{

UINT const k_tab_control_id = 1;

class t_campaign_window;

class t_campaign_window_client
{
public:
	virtual void on_mouse_at(t_campaign_window& window, t_map_point_2d const& point) = 0;
	virtual void on_mouse_left(t_campaign_window& window) = 0;
	virtual void on_view_moved(t_campaign_window& window, t_screen_point const& pos) = 0;
	virtual void on_view_resized(t_campaign_window& window, t_screen_point const& pos, t_screen_point const& size) = 0;
	virtual void on_view_level_changed(t_campaign_window& window, int level) = 0;
	virtual void on_map_selected(t_campaign_window& window, int map_id) = 0;

protected:
	~t_campaign_window_client()
	{
	}
}; // SIZE(t_campaign_window_client, 0x4)

// What fills the view: it holds the windows of the maps.
class t_campaign_window : public CWnd,
                          public t_minimization_noticer,
                          private t_map_window_client,
                          private t_campaign_doc_body_viewer
{
public:
	virtual ~t_campaign_window();

	virtual int                 get_map_id() const = 0; // of the map that is shown, or k_no_map
	virtual t_map_window*       get_map_window() = 0;
	virtual t_map_window const* get_map_window() const = 0;
	virtual void                on_minimize();
	virtual void                on_restore();
	virtual BOOL                OnCmdMsg(UINT nID, int nCode, void* pExtra, AFX_CMDHANDLERINFO* pHandlerInfo);
	virtual void                select_map(int map_id) = 0;

protected:
	t_campaign_window(t_campaign_window_client& client, t_campaign_doc_body& doc_body, int minimized_count);

	std::auto_ptr<t_map_window> create_map_window(CWnd* parent, int map_id);
	t_campaign_window_client&   get_client() const
	{
		return m_client;
	}

	virtual void on_mouse_at(t_map_window& window, t_map_point_2d const& point);
	virtual void on_mouse_left(t_map_window& window);
	virtual void on_view_moved(t_map_window& window, t_screen_point const& pos);
	virtual void on_view_resized(t_map_window& window, t_screen_point const& pos, t_screen_point const& size);
	virtual void on_view_level_changed(t_map_window& window, int level);
	afx_msg void on_campaign_map_properties();
	afx_msg void on_update_campaign_map_properties(CCmdUI* command);
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	DECLARE_MESSAGE_MAP()

private:
	t_campaign_window_client& m_client;
	t_campaign_doc_body&      m_doc_body;
	// Evidence: 0x48f1a0 writes zeros at offsets 0x50 and 0x54, and nothing reads them.
	t_screen_point            m_unknown_50; // Dead in retail (never read): the constructor clears it
	int                       m_minimized_count;
}; // SIZE(t_campaign_window, 0x5c)

BEGIN_MESSAGE_MAP(t_campaign_window, CWnd)
	ON_COMMAND(ID_CAMPAIGN_MAP_PROPERTIES, on_campaign_map_properties)
	ON_UPDATE_COMMAND_UI(ID_CAMPAIGN_MAP_PROPERTIES, on_update_campaign_map_properties)
	ON_WM_ERASEBKGND()
END_MESSAGE_MAP()

VA(0x0048f010, 0xa7)
t_campaign_window::~t_campaign_window()
{
	m_doc_body.remove_viewer(*this);
}

VA(0x0048f110, 0x8)
void t_campaign_window::on_minimize()
{
	m_minimized_count++;
	t_minimization_noticer::on_minimize();
}

VA(0x0048f120, 0x11)
void t_campaign_window::on_restore()
{
	t_minimization_noticer::on_restore();
	m_minimized_count--;
}

VA(0x0048f140, 0x57)
BOOL t_campaign_window::OnCmdMsg(UINT nID, int nCode, void* pExtra, AFX_CMDHANDLERINFO* pHandlerInfo)
{
	t_map_window* window = get_map_window();

	return (window != NULL && window->OnCmdMsg(nID, nCode, pExtra, pHandlerInfo))
	       || CWnd::OnCmdMsg(nID, nCode, pExtra, pHandlerInfo);
}

VA(0x0048f1a0, 0x9e)
t_campaign_window::t_campaign_window(t_campaign_window_client& client, t_campaign_doc_body& doc_body,
                                     int minimized_count)
	: m_client(client), m_doc_body(doc_body), m_unknown_50(0, 0), m_minimized_count(minimized_count)
{
	m_doc_body.add_viewer(*this);
}

VA(0x0048f240, 0x86)
std::auto_ptr<t_map_window> t_campaign_window::create_map_window(CWnd* parent, int map_id)
{
	return std::auto_ptr<t_map_window>(new t_map_window(parent, m_doc_body, map_id, *this, m_minimized_count));
}

VA(0x0048f2d0, 0x2a)
void t_campaign_window::on_mouse_at(t_map_window& window, t_map_point_2d const& point)
{
	if (&window == get_map_window())
		m_client.on_mouse_at(*this, point);
}

VA(0x0048f300, 0x26)
void t_campaign_window::on_mouse_left(t_map_window& window)
{
	if (&window == get_map_window())
		m_client.on_mouse_left(*this);
}

VA(0x0048f330, 0x3c)
void t_campaign_window::on_view_moved(t_map_window& window, t_screen_point const& pos)
{
	if (&window == get_map_window())
		m_client.on_view_moved(*this, pos);
	else
		window.move_view(pos);
}

VA(0x0048f370, 0x1c)
void t_campaign_window::on_campaign_map_properties()
{
	int map_id = get_map_id();

	if (map_id != k_no_map)
		m_doc_body.edit_map_properties(this, map_id);
}

VA(0x0048f390, 0x22)
void t_campaign_window::on_update_campaign_map_properties(CCmdUI* command)
{
	command->Enable(get_map_id() != k_no_map);
}

VA(0x0048f3c0, 0xbe)
BOOL t_campaign_window::OnEraseBkgnd(CDC* pDC)
{
	CRect rect;

	pDC->GetClipBox(&rect);

	CBrush brush;

	brush.CreateSysColorBrush(COLOR_3DFACE);

	CBrush* old_brush = pDC->SelectObject(&brush);

	pDC->PatBlt(rect.left, rect.top, rect.Width(), rect.Height(), PATCOPY);
	pDC->SelectObject(old_brush);
	return TRUE;
}

VA(0x0048f480, 0x46)
void t_campaign_window::on_view_resized(t_map_window& window, t_screen_point const& pos, t_screen_point const& size)
{
	if (&window == get_map_window())
		m_client.on_view_resized(*this, pos, size);
	else
		window.resize_view(pos, size);
}

VA(0x0048f4d0, 0x3c)
void t_campaign_window::on_view_level_changed(t_map_window& window, int level)
{
	if (&window == get_map_window())
		m_client.on_view_level_changed(*this, level);
	else
		window.set_view_level(level);
}

class t_single_scenario_campaign_window : public t_campaign_window
{
public:
	t_single_scenario_campaign_window(CWnd* parent, t_campaign_window_client& client,
	                                  t_single_scenario_campaign_doc_body& doc_body, int minimized_count);

	virtual int                 get_map_id() const;
	virtual t_map_window*       get_map_window();
	virtual t_map_window const* get_map_window() const;
	virtual void                select_map(int map_id);

protected:
	afx_msg void OnSetFocus(CWnd* pOldWnd);
	afx_msg void OnSize(UINT nType, int cx, int cy);
	DECLARE_MESSAGE_MAP()

private:
	t_single_scenario_campaign_doc_body& m_doc_body;
	t_owned_ptr<t_map_window>            m_map_window;
}; // SIZE(t_single_scenario_campaign_window, 0x64)

BEGIN_MESSAGE_MAP(t_single_scenario_campaign_window, t_campaign_window)
	ON_WM_SETFOCUS()
	ON_WM_SIZE()
END_MESSAGE_MAP()

VA(0x0048f520, 0x1a4)
t_single_scenario_campaign_window::t_single_scenario_campaign_window(CWnd* parent, t_campaign_window_client& client,
                                                                     t_single_scenario_campaign_doc_body& doc_body,
                                                                     int minimized_count)
	: t_campaign_window(client, doc_body, minimized_count), m_doc_body(doc_body)
{
	static CString const s_class_string = AfxRegisterWndClass(CS_DBLCLKS, LoadCursor(NULL, IDC_ARROW));
	CRect                rect;

	if (!CreateEx(0, s_class_string, NULL, WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN, CRect(0, 0, 0, 0), parent, 0))
		throw t_constructor_failure<t_single_scenario_campaign_window>();
	m_map_window = create_map_window(this, k_only_map);
	GetClientRect(&rect);
	m_map_window->MoveWindow(&rect);
}

int t_single_scenario_campaign_window::get_map_id() const
{
	return k_only_map;
}

t_map_window* t_single_scenario_campaign_window::get_map_window()
{
	return m_map_window.get();
}

VA(0x0048f920, 0x4)
t_map_window const* t_single_scenario_campaign_window::get_map_window() const
{
	return m_map_window.get();
}

void t_single_scenario_campaign_window::select_map(int map_id)
{
}

VA(0x0048f930, 0xb)
void t_single_scenario_campaign_window::OnSetFocus(CWnd* pOldWnd)
{
	m_map_window->SetFocus();
}

VA(0x0048f940, 0x1f)
void t_single_scenario_campaign_window::OnSize(UINT nType, int cx, int cy)
{
	if (m_map_window.get() != NULL)
		m_map_window->MoveWindow(0, 0, cx, cy);
}

// The windows of all maps, of which one is visible.
class t_multi_scenario_campaign_window : public t_campaign_window, private t_multi_scenario_campaign_doc_body_viewer
{
public:
	t_multi_scenario_campaign_window(CWnd* parent, t_campaign_window_client& client,
	                                 t_multi_scenario_campaign_doc_body& doc_body, int minimized_count);
	virtual ~t_multi_scenario_campaign_window();

	virtual int                 get_map_id() const;
	virtual t_map_window*       get_map_window();
	virtual t_map_window const* get_map_window() const;
	virtual void                select_map(int map_id);

protected:
	virtual void on_map_inserted(int map_id);
	virtual void on_map_moved(int map_id, int old_position, int new_position);
	virtual void on_map_properties_changed(int map_id);
	virtual void on_redo();
	virtual void on_removing_map(int map_id);
	virtual void on_undo();
	afx_msg void on_add_scenario();
	afx_msg void on_campaign_properties();
	afx_msg void on_export_scenario();
	afx_msg void on_import_scenario();
	afx_msg void on_move_scenario_backward();
	afx_msg void on_move_scenario_forward();
	afx_msg void on_remove_scenario();
	afx_msg void on_tab_selected(NMHDR* header, LRESULT* result);
	afx_msg void on_update_export_scenario(CCmdUI* command);
	afx_msg void on_update_move_scenario_backward(CCmdUI* command);
	afx_msg void on_update_move_scenario_forward(CCmdUI* command);
	afx_msg void on_update_remove_scenario(CCmdUI* command);
	afx_msg void OnSetFocus(CWnd* pOldWnd);
	afx_msg void OnSize(UINT nType, int cx, int cy);
	DECLARE_MESSAGE_MAP()

private:
	void add_map(int map_id);
	void insert_tab(int map_id, int position);
	void update_tab(int position);
	void update_tabs();

	t_multi_scenario_campaign_doc_body&        m_doc_body;
	t_editor_campaign const&                   m_campaign;
	t_owned_ptr<CTabCtrl>                      m_tab_control;
	std::map<int, t_shared_ptr<t_map_window> > m_map_windows; // by the numbers of the maps
	int                                        m_map_id;      // of the map that is shown, or k_no_map
	t_map_window*                              m_map_window;
	CFont                                      m_font;
}; // SIZE(t_multi_scenario_campaign_window, 0x8c)

BEGIN_MESSAGE_MAP(t_multi_scenario_campaign_window, t_campaign_window)
	ON_COMMAND(ID_CAMPAIGN_NEW_SCENARIO, on_add_scenario)
	ON_COMMAND(ID_CAMPAIGN_CAMPAIGN_PROPERTIES, on_campaign_properties)
	ON_COMMAND(ID_CAMPAIGN_EXPORT_SCENARIO, on_export_scenario)
	ON_COMMAND(ID_CAMPAIGN_IMPORT_SCENARIO, on_import_scenario)
	ON_COMMAND(ID_CAMPAIGN_MOVE_SCENARIO_BACKWARD, on_move_scenario_backward)
	ON_COMMAND(ID_CAMPAIGN_MOVE_SCENARIO_FORWARD, on_move_scenario_forward)
	ON_COMMAND(ID_CAMPAIGN_REMOVE_SCENARIO, on_remove_scenario)
	ON_NOTIFY(TCN_SELCHANGE, k_tab_control_id, on_tab_selected)
	ON_UPDATE_COMMAND_UI(ID_CAMPAIGN_EXPORT_SCENARIO, on_update_export_scenario)
	ON_UPDATE_COMMAND_UI(ID_CAMPAIGN_MOVE_SCENARIO_BACKWARD, on_update_move_scenario_backward)
	ON_UPDATE_COMMAND_UI(ID_CAMPAIGN_MOVE_SCENARIO_FORWARD, on_update_move_scenario_forward)
	ON_UPDATE_COMMAND_UI(ID_CAMPAIGN_REMOVE_SCENARIO, on_update_remove_scenario)
	ON_WM_SETFOCUS()
	ON_WM_SIZE()
END_MESSAGE_MAP()

// The room that the tabs leave, in the coordinates of the control.
VA(0x0048f970, 0xbc)
CRect get_display_rect(CTabCtrl& tab_control)
{
	int const k_tab_margin = 2;
	CRect     rect;

	tab_control.GetWindowRect(&rect);
	tab_control.AdjustRect(FALSE, &rect);
	rect.DeflateRect(GetSystemMetrics(SM_CXBORDER), GetSystemMetrics(SM_CYBORDER));
	if (!(tab_control.GetStyle() & TCS_BOTTOM))
		rect.top += k_tab_margin;
	else
		rect.bottom -= k_tab_margin;
	if (rect.right < rect.left)
		rect.right = rect.left;
	if (rect.bottom < rect.top)
		rect.bottom = rect.top;
	tab_control.ScreenToClient(&rect);
	return rect;
}

VA(0x0048fa30, 0x2c2)
t_multi_scenario_campaign_window::t_multi_scenario_campaign_window(CWnd* parent, t_campaign_window_client& client,
                                                                   t_multi_scenario_campaign_doc_body& doc_body,
                                                                   int minimized_count)
	: t_campaign_window(client, doc_body, minimized_count), m_doc_body(doc_body), m_campaign(doc_body.get_campaign()),
	  m_map_id(k_no_map), m_map_window(NULL)
{
	static CString const s_class_string = AfxRegisterWndClass(CS_DBLCLKS, LoadCursor(NULL, IDC_ARROW));
	CRect                rect;

	if (!CreateEx(0, s_class_string, NULL, WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN, CRect(0, 0, 0, 0), parent, 0))
		throw t_constructor_failure<t_multi_scenario_campaign_window>();
	GetClientRect(&rect);
	m_tab_control.reset(new CTabCtrl);
	if (!m_tab_control->Create(WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | TCS_FOCUSNEVER | TCS_BOTTOM, rect, this,
	                           k_tab_control_id))
		throw t_constructor_failure<t_multi_scenario_campaign_window>();
	m_font.CreateStockObject(DEFAULT_GUI_FONT);
	m_tab_control->SetFont(&m_font);

	int map_count = m_campaign.get_map_count();

	for (int i = 0; i < map_count; i++)
		add_map(m_campaign.get_map_id(i));
	m_doc_body.add_viewer(*this);
}

VA(0x0048ffc0, 0x18e)
t_multi_scenario_campaign_window::~t_multi_scenario_campaign_window()
{
	m_doc_body.remove_viewer(*this);
}

VA(0x00490150, 0x4)
int t_multi_scenario_campaign_window::get_map_id() const
{
	return m_map_id;
}

VA(0x00490160, 0xf5)
void t_multi_scenario_campaign_window::select_map(int map_id)
{
	if (map_id == m_map_id)
		return;

	t_map_window* window;

	if (map_id != k_no_map)
	{
		int position = m_campaign.get_map_position(map_id);

		m_tab_control->SetCurSel(position);
		window = m_map_windows.find(map_id)->second.get();

		CRect rect = get_display_rect(*m_tab_control);

		window->SetWindowPos(NULL, rect.left, rect.top, rect.Width(), rect.Height(), SWP_SHOWWINDOW | SWP_NOZORDER);

		CWnd* old_window = m_map_window;

		if (old_window == NULL)
			old_window = this;
		if (GetFocus() == old_window)
			window->SetFocus();
	}
	else
	{
		m_tab_control->SetCurSel(-1);
		window = NULL;
	}
	m_map_id = map_id;
	std::swap(m_map_window, window);
	if (window != NULL)
		window->SetWindowPos(NULL, 0, 0, 0, 0, SWP_HIDEWINDOW | SWP_NOZORDER);
}

VA(0x00490260, 0x173)
void t_multi_scenario_campaign_window::insert_tab(int map_id, int position)
{
	char const*         name = m_campaign.get_map(map_id).get_map_name().c_str();
	int                 length = strlen(name);
	t_owned_array<char> buffer(new char[length + 1]);
	TCITEM              item;

	std::copy(name, name + length + 1, buffer.get());
	item.mask = TCIF_TEXT | TCIF_PARAM;
	item.pszText = buffer.get();
	item.lParam = map_id;
	if (m_tab_control->InsertItem(position, &item) != position)
		throw std::runtime_error("");
}

VA(0x004903e0, 0xdf)
void t_multi_scenario_campaign_window::update_tab(int position)
{
	int                 map_id = m_campaign.get_map_id(position);
	char const*         name = m_campaign.get_map(map_id).get_map_name().c_str();
	int                 length = strlen(name);
	// Read one extra character to detect an old name that starts with the whole new name.
	t_owned_array<char> buffer(new char[length + 2]);
	TCITEM              item;

	item.mask = TCIF_TEXT;
	item.pszText = buffer.get();
	item.cchTextMax = length + 2;
	m_tab_control->GetItem(position, &item);
	if (!std::equal(name, name + length + 1, buffer.get()))
	{
		std::copy(name, name + length + 1, buffer.get());
		m_tab_control->SetItem(position, &item);
	}
}

void t_multi_scenario_campaign_window::update_tabs()
{
	int map_count = m_campaign.get_map_count();

	for (int i = 0; i < map_count; i++)
		update_tab(i);
}

VA(0x004904c0, 0x178)
void t_multi_scenario_campaign_window::add_map(int map_id)
{
	t_shared_ptr<t_map_window> window(create_map_window(m_tab_control.get(), map_id));

	insert_tab(map_id, m_campaign.get_map_position(map_id));
	m_map_windows.insert(std::make_pair(map_id, window));
	if (m_map_id == k_no_map)
		get_client().on_map_selected(*this, map_id);
}

t_map_window* t_multi_scenario_campaign_window::get_map_window()
{
	return m_map_window;
}

VA(0x00490680, 0x7)
t_map_window const* t_multi_scenario_campaign_window::get_map_window() const
{
	return m_map_window;
}

VA(0x00490690, 0x1c)
void t_multi_scenario_campaign_window::on_add_scenario()
{
	int map_id = m_doc_body.create_map();

	if (map_id != k_no_map)
		get_client().on_map_selected(*this, map_id);
}

VA(0x004906b0, 0xa)
void t_multi_scenario_campaign_window::on_campaign_properties()
{
	m_doc_body.edit_campaign_properties(this);
}

VA(0x004906c0, 0x12)
void t_multi_scenario_campaign_window::on_export_scenario()
{
	if (m_map_id != k_no_map)
		m_doc_body.export_map(m_map_id);
}

VA(0x004906e0, 0x1c)
void t_multi_scenario_campaign_window::on_import_scenario()
{
	int map_id = m_doc_body.import_map();

	if (map_id != k_no_map)
		get_client().on_map_selected(*this, map_id);
}

VA(0x00490700, 0x10)
void t_multi_scenario_campaign_window::on_map_inserted(int map_id)
{
	add_map(map_id);
}

VA(0x00490710, 0x50)
void t_multi_scenario_campaign_window::on_map_moved(int map_id, int old_position, int new_position)
{
	m_tab_control->DeleteItem(old_position);
	insert_tab(map_id, new_position);
	if (map_id == m_map_id)
		m_tab_control->SetCurSel(new_position);
}

VA(0x00490760, 0x1d)
void t_multi_scenario_campaign_window::on_map_properties_changed(int map_id)
{
	update_tab(m_campaign.get_map_position(map_id));
}

VA(0x00490780, 0x34)
void t_multi_scenario_campaign_window::on_move_scenario_backward()
{
	if (m_map_id == k_no_map)
		return;

	int new_position = m_campaign.get_map_position(m_map_id) + 1;

	if (new_position < m_campaign.get_map_count())
		m_doc_body.move_map(m_map_id, new_position);
}

VA(0x004907c0, 0x26)
void t_multi_scenario_campaign_window::on_move_scenario_forward()
{
	if (m_map_id == k_no_map)
		return;

	int new_position = m_campaign.get_map_position(m_map_id) - 1;

	if (new_position >= 0)
		m_doc_body.move_map(m_map_id, new_position);
}

VA(0x004907f0, 0x26)
void t_multi_scenario_campaign_window::on_remove_scenario()
{
	if (m_map_id != k_no_map)
		m_doc_body.remove_map(m_map_id);
}

VA(0x00490820, 0x172)
void t_multi_scenario_campaign_window::on_removing_map(int map_id)
{
	if (map_id == m_map_id)
	{
		int map_count = m_campaign.get_map_count();
		int new_map_id;

		if (map_count > 1)
		{
			int position = m_campaign.get_map_position(map_id);

			if (position + 1 < map_count)
				position++;
			else
				position--;
			new_map_id = m_campaign.get_map_id(position);
		}
		else
			new_map_id = k_no_map;
		get_client().on_map_selected(*this, new_map_id);
	}
	m_tab_control->DeleteItem(m_campaign.get_map_position(map_id));
	m_map_windows.erase(map_id);
}

VA(0x004909a0, 0x92)
void t_multi_scenario_campaign_window::on_tab_selected(NMHDR* header, LRESULT* result)
{
	int    selected_position = m_tab_control->GetCurSel();
	TCITEM item;

	item.mask = TCIF_PARAM;
	m_tab_control->GetItem(selected_position, &item);
	get_client().on_map_selected(*this, item.lParam);

	int position = m_map_id != k_no_map ? m_campaign.get_map_position(m_map_id) : -1;

	if (m_tab_control->GetCurSel() != position)
		m_tab_control->SetCurSel(position);
}

void t_multi_scenario_campaign_window::on_redo()
{
	update_tabs();
}

VA(0x00490a40, 0x27)
void t_multi_scenario_campaign_window::on_undo()
{
	update_tabs();
}

void t_multi_scenario_campaign_window::on_update_export_scenario(CCmdUI* command)
{
	command->Enable(m_map_id != k_no_map);
}

VA(0x00490a70, 0x4d)
void t_multi_scenario_campaign_window::on_update_move_scenario_backward(CCmdUI* command)
{
	command->Enable(m_map_id != k_no_map && m_campaign.get_map_position(m_map_id) < m_campaign.get_map_count() - 1);
}

VA(0x00490ac0, 0x34)
void t_multi_scenario_campaign_window::on_update_move_scenario_forward(CCmdUI* command)
{
	command->Enable(m_map_id != k_no_map && m_campaign.get_map_position(m_map_id) > 0);
}

VA(0x00490b00, 0x1d)
void t_multi_scenario_campaign_window::on_update_remove_scenario(CCmdUI* command)
{
	command->Enable(m_map_id != k_no_map);
}

VA(0x00490b20, 0x12)
void t_multi_scenario_campaign_window::OnSetFocus(CWnd* pOldWnd)
{
	if (m_map_window != NULL)
		m_map_window->SetFocus();
}

VA(0x00490b40, 0x7e)
void t_multi_scenario_campaign_window::OnSize(UINT nType, int cx, int cy)
{
	if (m_tab_control.get() == NULL)
		return;

	int border_height = GetSystemMetrics(SM_CYBORDER);
	int border_width = GetSystemMetrics(SM_CXBORDER);

	m_tab_control->MoveWindow(border_width, border_height, cx - 2 * border_width, cy - 2 * border_height);
	if (m_map_window != NULL)
		m_map_window->MoveWindow(get_display_rect(*m_tab_control));
}

// Makes the window that suits the kind of the campaign.
class t_campaign_window_creater : private t_campaign_doc_body_visitor
{
public:
	t_campaign_window_creater(CWnd* parent, t_campaign_window_client& client, int minimized_count)
		: m_parent(parent), m_client(client), m_minimized_count(minimized_count)
	{
	}

	std::auto_ptr<t_campaign_window> create(t_campaign_doc_body& doc_body);

	virtual void visit(t_multi_scenario_campaign_doc_body& doc_body);
	virtual void visit(t_single_scenario_campaign_doc_body& doc_body);

private:
	CWnd*                            m_parent;
	t_campaign_window_client&        m_client;
	int                              m_minimized_count;
	std::auto_ptr<t_campaign_window> m_window;
}; // SIZE(t_campaign_window_creater, 0x18)

VA(0x00490bc0, 0x2e)
std::auto_ptr<t_campaign_window> t_campaign_window_creater::create(t_campaign_doc_body& doc_body)
{
	doc_body.accept(*this);
	return m_window;
}

VA(0x00490bf0, 0xcc)
void t_campaign_window_creater::visit(t_multi_scenario_campaign_doc_body& doc_body)
{
	m_window = std::auto_ptr<t_campaign_window>(
		new t_multi_scenario_campaign_window(m_parent, m_client, doc_body, m_minimized_count));
}

VA(0x00490cc0, 0xc9)
void t_campaign_window_creater::visit(t_single_scenario_campaign_doc_body& doc_body)
{
	m_window = std::auto_ptr<t_campaign_window>(
		new t_single_scenario_campaign_window(m_parent, m_client, doc_body, m_minimized_count));
}

} // namespace

class t_campaign_view::t_impl : public t_campaign_window_client
{
public:
	t_impl(t_campaign_view& view, t_campaign_view_client& client, int minimized_count)
		: m_view(view), m_client(client), m_minimized_count(minimized_count)
	{
	}

	virtual void on_mouse_at(t_campaign_window& window, t_map_point_2d const& point);
	virtual void on_mouse_left(t_campaign_window& window);
	virtual void on_view_moved(t_campaign_window& window, t_screen_point const& pos);
	virtual void on_view_resized(t_campaign_window& window, t_screen_point const& pos, t_screen_point const& size);
	virtual void on_view_level_changed(t_campaign_window& window, int level);
	virtual void on_map_selected(t_campaign_window& window, int map_id);

	t_campaign_view&               m_view;
	t_campaign_view_client&        m_client;
	t_owned_ptr<t_campaign_window> m_window;
	int                            m_minimized_count;
}; // SIZE(t_campaign_view::t_impl, 0x14)

VA(0x00490d90, 0x22)
void t_campaign_view::t_impl::on_mouse_at(t_campaign_window& window, t_map_point_2d const& point)
{
	if (&window == m_window.get())
		m_client.on_mouse_at(m_view, point);
}

VA(0x00490dc0, 0x1c)
void t_campaign_view::t_impl::on_mouse_left(t_campaign_window& window)
{
	if (&window == m_window.get())
		m_client.on_mouse_left(m_view);
}

VA(0x00490de0, 0x38)
void t_campaign_view::t_impl::on_view_moved(t_campaign_window& window, t_screen_point const& pos)
{
	if (&window == m_window.get())
		m_client.on_view_moved(m_view, pos);
	else
		window.get_map_window()->move_view(pos);
}

VA(0x00490e20, 0x42)
void t_campaign_view::t_impl::on_view_resized(t_campaign_window& window, t_screen_point const& pos,
                                              t_screen_point const& size)
{
	if (&window == m_window.get())
		m_client.on_view_resized(m_view, pos, size);
	else
		window.get_map_window()->resize_view(pos, size);
}

VA(0x00490e70, 0x38)
void t_campaign_view::t_impl::on_view_level_changed(t_campaign_window& window, int level)
{
	if (&window == m_window.get())
		m_client.on_view_level_changed(m_view, level);
	else
		window.get_map_window()->set_view_level(level);
}

VA(0x00490eb0, 0x31)
void t_campaign_view::t_impl::on_map_selected(t_campaign_window& window, int map_id)
{
	if (&window == m_window.get())
		m_client.on_map_selected(m_view, map_id);
	else
		window.select_map(map_id);
}

IMPLEMENT_DYNAMIC(t_campaign_view, CView)

BEGIN_MESSAGE_MAP(t_campaign_view, CView)
	ON_WM_SIZE()
	ON_WM_SETFOCUS()
	ON_WM_DESTROY()
END_MESSAGE_MAP()

VA(0x00490f10, 0x15e)
t_campaign_view::t_campaign_view(CWnd* parent, UINT id, CCreateContext* context, t_campaign_view_client& client,
                                 int minimized_count)
	: m_impl(new t_impl(*this, client, minimized_count))
{
	if (!Create(NULL, NULL, WS_CHILD | WS_VISIBLE | WS_BORDER, CRect(0, 0, 0, 0), parent, id, context))
		throw t_constructor_failure<t_campaign_view>();
}

VA(0x004911f0, 0x94)
t_campaign_view::~t_campaign_view()
{
}

VA(0x004912a0, 0x4)
t_campaign_doc* t_campaign_view::get_document() const
{
	return static_cast<t_campaign_doc*>(m_pDocument);
}

VA(0x004912b0, 0xe)
int t_campaign_view::get_map_id() const
{
	return m_impl->m_window->get_map_id();
}

VA(0x004912c0, 0x15)
int t_campaign_view::get_view_level() const
{
	t_campaign_window const& window = *m_impl->m_window;

	return window.get_map_window()->get_view_level();
}

VA(0x004912e0, 0x21)
t_screen_rect t_campaign_view::get_view_rect() const
{
	t_campaign_window const& window = *m_impl->m_window;

	return window.get_map_window()->get_view_rect();
}

VA(0x00491310, 0x15)
int t_campaign_view::get_selected_object_id() const
{
	t_campaign_window const& window = *m_impl->m_window;

	return window.get_map_window()->get_selected_object_id();
}

VA(0x00491330, 0x1d)
void t_campaign_view::move_view(t_screen_point const& pos)
{
	m_impl->m_window->get_map_window()->move_view(pos);
}

VA(0x00491350, 0xb)
void t_campaign_view::on_minimize()
{
	m_impl->m_minimized_count++;
	t_minimization_noticer::on_minimize();
}

VA(0x00491360, 0x14)
void t_campaign_view::on_restore()
{
	t_minimization_noticer::on_restore();
	m_impl->m_minimized_count--;
}

VA(0x00491380, 0x22)
void t_campaign_view::resize_view(t_screen_point const& pos, t_screen_point const& size)
{
	m_impl->m_window->get_map_window()->resize_view(pos, size);
}

VA(0x004913b0, 0x3e)
void t_campaign_view::set_num_levels(int num_levels)
{
	get_document()->get_body().set_num_levels(get_map_id(), num_levels);
	m_impl->m_window->get_map_window()->set_num_levels(num_levels);
}

VA(0x004913f0, 0x1d)
void t_campaign_view::set_view_level(int level)
{
	m_impl->m_window->get_map_window()->set_view_level(level);
}

VA(0x00491410, 0x16)
void t_campaign_view::select_map(int map_id)
{
	m_impl->m_window->select_map(map_id);
}

VA(0x00491430, 0x1d)
void t_campaign_view::select_object(int const& object_id)
{
	m_impl->m_window->get_map_window()->select_object(object_id);
}

VA(0x00491450, 0x46)
BOOL t_campaign_view::PreCreateWindow(CREATESTRUCT& cs)
{
	BOOL result = CView::PreCreateWindow(cs);

	cs.lpszClass = AfxRegisterWndClass(CS_DBLCLKS, LoadCursor(NULL, IDC_ARROW));
	cs.style |= WS_CLIPCHILDREN;
	cs.dwExStyle &= ~WS_EX_CLIENTEDGE;
	return result;
}

void t_campaign_view::PostNcDestroy()
{
}

VA(0x004914a0, 0x22)
void t_campaign_view::OnSize(UINT nType, int cx, int cy)
{
	if (m_impl->m_window.get() != NULL)
		m_impl->m_window->MoveWindow(0, 0, cx, cy);
}

VA(0x004914d0, 0x4f)
BOOL t_campaign_view::OnCmdMsg(UINT nID, int nCode, void* pExtra, AFX_CMDHANDLERINFO* pHandlerInfo)
{
	if (m_impl->m_window.get() != NULL && m_impl->m_window->OnCmdMsg(nID, nCode, pExtra, pHandlerInfo))
		return TRUE;
	return CView::OnCmdMsg(nID, nCode, pExtra, pHandlerInfo);
}

VA(0x00491520, 0xd9)
void t_campaign_view::OnInitialUpdate()
{
	CView::OnInitialUpdate();

	t_impl&                         impl = *m_impl;
	t_owned_ptr<t_campaign_window>& window = impl.m_window;
	CRect                           rect;

	window = t_campaign_window_creater(this, impl, impl.m_minimized_count).create(get_document()->get_body());
	GetClientRect(&rect);
	window->MoveWindow(&rect);
}

VA(0x004916a0, 0x31)
void t_campaign_view::OnActivateView(BOOL bActivate, CView* pActivateView, CView* pDeactiveView)
{
	CView::OnActivateView(bActivate, pActivateView, pDeactiveView);
	m_impl->m_client.on_activated(*this, bActivate != FALSE);
}

void t_campaign_view::OnDraw(CDC* pDC)
{
}

VA(0x004916e0, 0x12)
void t_campaign_view::OnSetFocus(CWnd* pOldWnd)
{
	if (m_impl->m_window.get() != NULL)
		m_impl->m_window->SetFocus();
}

VA(0x00491700, 0x18)
void t_campaign_view::OnDestroy()
{
	m_impl->m_client.on_destroyed(*this);
	CView::OnDestroy();
}

VA(0x00491720, 0xe)
t_map_window* t_campaign_view::get_map_window()
{
	return m_impl->m_window->get_map_window();
}
