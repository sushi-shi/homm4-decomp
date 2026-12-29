#include "stdafx.h"

#include "adv_object_palette_metagroup_window.h"

#include <memory>
#include <stdexcept>
#include <vector>

#include "adv_object_palette_group_window.h"
#include "constructor_failure.h"
#include "shared_ptr.h"

namespace
{

UINT const k_tab_ctrl_id = 1;

char const k_registry_section[] = "adv_object_palette";
char const k_registry_entry[] = "metagroup";

// Tabs with a window for each. The control owns the windows and shows the selected one.
class t_tab_ctrl_base : public CTabCtrl
{
public:
	t_tab_ctrl_base(CWnd* parent, UINT id);

	void clear()
	{
		select(-1);
		m_windows.clear();
	}
	BOOL delete_all_items()
	{
		BOOL result = CTabCtrl::DeleteAllItems();

		update_window_rect();
		return result;
	}
	BOOL delete_item(int item)
	{
		BOOL result = CTabCtrl::DeleteItem(item);

		update_window_rect();
		return result;
	}
	int get_selection() const
	{
		return m_selection;
	}
	CWnd* get_window(int index) const
	{
		return m_windows[index].get();
	}
	int get_window_count() const
	{
		return m_windows.size();
	}
	int  insert(std::auto_ptr<CWnd> window, int index);
	int  insert_item(int item, char const* text)
	{
		int result = CTabCtrl::InsertItem(item, text);

		if (result >= 0)
			update_window_rect();
		return result;
	}
	std::auto_ptr<CWnd> remove(int index);
	void                select(int index); // -1 for none
	int                 select_item(int item)
	{
		int result = CTabCtrl::SetCurSel(item);

		update_window_rect();
		return result;
	}

protected:
	afx_msg void OnSize(UINT nType, int cx, int cy);
	DECLARE_MESSAGE_MAP()

private:
	typedef std::vector<t_shared_ptr<CWnd> > t_window_list;

	// The room that the tabs leave.
	CRect get_window_rect()
	{
		CRect rect;

		GetWindowRect(&rect);
		ScreenToClient(&rect);
		if (!rect.IsRectEmpty())
			AdjustRect(FALSE, &rect);
		return rect;
	}
	void update_window_rect(); // the number of rows of tabs may have changed

	CFont         m_font;
	int           m_selection; // -1 for none
	t_window_list m_windows;
	CRect         m_window_rect;
}; // SIZE(t_tab_ctrl_base, 0x68)

BEGIN_MESSAGE_MAP(t_tab_ctrl_base, CTabCtrl)
	ON_WM_SIZE()
END_MESSAGE_MAP()

VA(0x004316e0, 0x188)
t_tab_ctrl_base::t_tab_ctrl_base(CWnd* parent, UINT id)
	: m_selection(-1)
{
	if (!Create(WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | TCS_FOCUSNEVER | TCS_MULTILINE, CRect(0, 0, 0, 0), parent,
	            id))
		throw t_constructor_failure<t_tab_ctrl_base>();
	m_font.CreateStockObject(DEFAULT_GUI_FONT);
	SetFont(&m_font);
	m_window_rect = get_window_rect();
}

VA(0x00431a80, 0xe9)
int t_tab_ctrl_base::insert(std::auto_ptr<CWnd> window, int index)
{
	window->ShowWindow(SW_HIDE);
	window->MoveWindow(m_window_rect, FALSE);
	m_windows.insert(m_windows.begin() + index, window);
	if (m_selection >= index)
		m_selection++;
	return index;
}

VA(0x00431b70, 0x143)
std::auto_ptr<CWnd> t_tab_ctrl_base::remove(int index)
{
	if (m_selection == index)
		select(-1);
	else if (m_selection > index)
		m_selection--;

	t_shared_ptr<CWnd> window = m_windows[index];

	m_windows.erase(m_windows.begin() + index);
	return window.release();
}

VA(0x00431cc0, 0x44)
void t_tab_ctrl_base::select(int index)
{
	if (index == m_selection)
		return;
	if (index != -1)
		m_windows[index]->ShowWindow(SW_SHOW);
	if (m_selection != -1)
		m_windows[m_selection]->ShowWindow(SW_HIDE);
	m_selection = index;
}

VA(0x00431d10, 0xf1)
void t_tab_ctrl_base::OnSize(UINT nType, int cx, int cy)
{
	CTabCtrl::OnSize(nType, cx, cy);
	if (cx > 0 && cy > 0)
		update_window_rect();
}

VA(0x00431e10, 0xd2)
void t_tab_ctrl_base::update_window_rect()
{
	CRect rect = get_window_rect();

	if (rect == m_window_rect)
		return;
	for (t_window_list::iterator window = m_windows.begin(); window != m_windows.end(); ++window)
		(*window)->MoveWindow(&rect);
	m_window_rect = rect;
}

}

class t_adv_object_palette_metagroup_window::t_tab_ctrl : public t_tab_ctrl_base
{
public:
	t_tab_ctrl(CWnd* parent, UINT id)
		: t_tab_ctrl_base(parent, id)
	{
	}

	t_editor_adv_object const* get_selected_object() const // null for none
	{
		if (get_selection() == -1)
			return NULL;
		return static_cast<t_adv_object_palette_group_window*>(get_window(get_selection()))->get_selected_object();
	}
}; // SIZE(t_adv_object_palette_metagroup_window::t_tab_ctrl, 0x68)

inline void t_adv_object_palette_metagroup_window::insert_groups()
{
	int count = m_metagroup.get_group_count();

	for (int i = 0; i < count; i++)
		insert_group(m_metagroup.get_group(i), i);
}

inline void t_adv_object_palette_metagroup_window::remove_groups()
{
	while (m_tab_ctrl->get_window_count() > 0)
		remove_group(m_tab_ctrl->get_window_count() - 1);
}

inline void t_adv_object_palette_metagroup_window::select_group(int index)
{
	m_tab_ctrl->select_item(index);
	m_tab_ctrl->select(index);
}

BEGIN_MESSAGE_MAP(t_adv_object_palette_metagroup_window, CWnd)
	ON_NOTIFY(TCN_SELCHANGE, k_tab_ctrl_id, on_select_group)
	ON_WM_SIZE()
END_MESSAGE_MAP()

VA(0x00431f00, 0x254)
t_adv_object_palette_metagroup_window::t_adv_object_palette_metagroup_window(CWnd* parent,
                                                                             t_adv_object_palette_metagroup& metagroup)
	: m_metagroup(metagroup)
{
	if (!Create(NULL, NULL, WS_CHILD | WS_VISIBLE, CRect(0, 0, 0, 0), parent, 0))
		throw t_constructor_failure<t_adv_object_palette_metagroup_window>();
	m_tab_ctrl.reset(new t_tab_ctrl(this, k_tab_ctrl_id));
	insert_groups();
	if (m_tab_ctrl->get_window_count() > 0)
		select_group(0);
	m_metagroup.add_viewer(this);

	int selection = AfxGetApp()->GetProfileInt(k_registry_section, k_registry_entry, 0);

	if (m_metagroup.get_group_count() <= selection)
		selection = 0;
	select_group(selection);
}

VA(0x004323a0, 0x87)
t_adv_object_palette_metagroup_window::~t_adv_object_palette_metagroup_window()
{
	m_metagroup.remove_viewer(this);
}

VA(0x00432430, 0x1d)
t_editor_adv_object const* t_adv_object_palette_metagroup_window::get_selected_object() const
{
	return m_tab_ctrl->get_selected_object();
}

VA(0x00432450, 0x223)
void t_adv_object_palette_metagroup_window::insert_group(t_adv_object_palette_group& group, int index)
{
	bool is_first = m_tab_ctrl->get_window_count() == 0;

	m_tab_ctrl->insert(std::auto_ptr<CWnd>(new t_adv_object_palette_group_window(m_tab_ctrl.get(), group)), index);
	try
	{
		if (m_tab_ctrl->insert_item(index, group.get_name().c_str()) == -1)
			throw std::runtime_error("");
	}
	catch (...)
	{
		m_tab_ctrl->remove(index);
		throw;
	}
	if (is_first)
	{
		m_tab_ctrl->SetCurSel(0);
		m_tab_ctrl->select(0);
	}
}

VA(0x00432680, 0x5f)
void t_adv_object_palette_metagroup_window::on_clearing(t_adv_object_palette_metagroup& metagroup)
{
	remove_groups();
}

VA(0x004326e0, 0x3)
void t_adv_object_palette_metagroup_window::on_destroyed(t_adv_object_palette_metagroup& metagroup)
{
}

void t_adv_object_palette_metagroup_window::on_moving_palette_group(t_adv_object_palette_metagroup& metagroup,
                                                                    int old_index, int new_index)
{
	on_removing_palette_group(metagroup, old_index);
}

VA(0x004326f0, 0x1e)
void t_adv_object_palette_metagroup_window::on_palette_group_inserted(t_adv_object_palette_metagroup& metagroup,
                                                                      int index)
{
	insert_group(m_metagroup.get_group(index), index);
}

void t_adv_object_palette_metagroup_window::on_palette_group_moved(t_adv_object_palette_metagroup& metagroup,
                                                                   int old_index, int new_index)
{
	on_palette_group_inserted(metagroup, new_index);
}

VA(0x00432710, 0x10)
void t_adv_object_palette_metagroup_window::on_removing_palette_group(t_adv_object_palette_metagroup& metagroup,
                                                                      int index)
{
	remove_group(index);
}

VA(0x00432720, 0x1df)
void t_adv_object_palette_metagroup_window::on_replaced(t_adv_object_palette_metagroup& metagroup)
{
	m_metagroup.remove_viewer(this);
	try
	{
		insert_groups();
		if (m_tab_ctrl->get_window_count() > 0)
			select_group(0);
	}
	catch (...)
	{
		m_metagroup.add_viewer(this);
		throw;
	}
	m_metagroup.add_viewer(this);
}

VA(0x00432950, 0x14d)
void t_adv_object_palette_metagroup_window::on_replacing(t_adv_object_palette_metagroup& metagroup)
{
	m_tab_ctrl->clear();
	m_tab_ctrl->delete_all_items();
}

VA(0x00432aa0, 0xfe)
void t_adv_object_palette_metagroup_window::remove_group(int index)
{
	m_tab_ctrl->delete_item(index);
	m_tab_ctrl->remove(index);
}

VA(0x00432ba0, 0x8f)
void t_adv_object_palette_metagroup_window::on_select_group(NMHDR* header, LRESULT* result)
{
	m_tab_ctrl->select(m_tab_ctrl->GetCurSel());
	AfxGetApp()->WriteProfileInt(k_registry_section, k_registry_entry, m_tab_ctrl->GetCurSel());
}

VA(0x00432c30, 0x28)
void t_adv_object_palette_metagroup_window::OnSize(UINT nType, int cx, int cy)
{
	CWnd::OnSize(nType, cx, cy);
	if (m_tab_ctrl.get() != NULL)
		m_tab_ctrl->MoveWindow(0, 0, cx, cy);
}
