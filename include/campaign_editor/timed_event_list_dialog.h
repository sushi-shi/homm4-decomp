// The list of the timed events of a map, a town or an army, in the order of their days. The user
// drags the events of one day to put them in another order.
//
// Evidence: the names of the classes are in the type information, those of the other members and
// of the file are ours. The template over the base is t_timed_event_list_dialog.
#ifndef TIMED_EVENT_LIST_DIALOG_H
#define TIMED_EVENT_LIST_DIALOG_H

#include <algorithm>
#include <string>
#include <vector>

#include "constructor_failure.h"
#include "dialog_template_data.h"
#include "drag_listbox.h"
#include "editor_timed_event.h"
#include "mfc_control_item_insert_failure.h"
#include "owned_ptr.h"
#include "resource.h"
#include "script_context_type.h"

class t_edit_script_context_info;
class t_timed_event_listbox;

class t_timed_event_listbox_client
{
public:
	virtual bool can_drop(t_timed_event_listbox& listbox, int source, int destination) = 0;
	virtual void on_drop(t_timed_event_listbox& listbox, int source, int destination) = 0;

protected:
	~t_timed_event_listbox_client()
	{
	}
}; // SIZE(t_timed_event_listbox_client, 0x4)

class t_timed_event_listbox : public t_drag_listbox
{
public:
	t_timed_event_listbox(t_timed_event_listbox_client& client)
		: m_client(client)
	{
	}

	virtual BOOL BeginDrag(CPoint pt);
	virtual UINT Dragging(CPoint pt);
	virtual void Dropped(int nSrcIndex, CPoint pt);

private:
	t_timed_event_listbox_client& m_client;
}; // SIZE(t_timed_event_listbox, 0x44)

// The order of the list.
struct t_timed_event_less
{
	bool operator()(t_editor_timed_event const& left, t_editor_timed_event const& right) const;
};

// Receives the messages: a message map of MFC cannot belong to a template.
class t_timed_event_list_dialog_base : public CDialog
{
protected:
	virtual void on_event_double_clicked() = 0;
	virtual void on_edit_clicked() = 0;
	virtual void on_new_clicked() = 0;
	virtual void on_remove_clicked() = 0;
	virtual void on_remove_all_clicked() = 0;
	virtual void on_selection_changed() = 0;
	virtual int  OnVKeyToItem(UINT nKey, CListBox* pListBox, UINT nIndex) = 0;
	DECLARE_MESSAGE_MAP()
}; // SIZE(t_timed_event_list_dialog_base, 0x5c)

std::string get_description(t_editor_timed_event const& event); // the name and the first day

// The list keeps the vector in the order of the days. The user of the template declares edit_event
// and create_event for its type of event.
template <class t_event>
class t_timed_event_list_dialog : public t_timed_event_list_dialog_base, private t_timed_event_listbox_client
{
public:
	typedef std::vector<t_event> t_event_vector;

	t_timed_event_list_dialog(UINT id, char const* table_name, CWnd* parent, t_script_context script_context,
	                          t_edit_script_context_info const& context, t_event_vector& events);

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	virtual bool can_drop(t_timed_event_listbox& listbox, int source, int destination);
	virtual void on_event_double_clicked();
	virtual void on_edit_clicked();
	virtual void on_new_clicked();
	virtual void on_remove_clicked();
	virtual void on_remove_all_clicked();
	virtual void on_selection_changed();
	virtual int  OnVKeyToItem(UINT nKey, CListBox* pListBox, UINT nIndex);
	virtual void on_drop(t_timed_event_listbox& listbox, int source, int destination);

private:
	void fill_list();
	void move_event(int source, int destination);

	t_script_context                   m_script_context;
	t_edit_script_context_info const&  m_context;
	t_event_vector&                    m_events;
	t_dialog_template                  m_dialog_template;
	t_owned_ptr<t_timed_event_listbox> m_event_list;
	CButton                            m_edit_button;
	CButton                            m_remove_button;
	CButton                            m_remove_all_button;
}; // SIZE(t_timed_event_list_dialog, 0x128)

template <class t_event>
t_timed_event_list_dialog<t_event>::t_timed_event_list_dialog(UINT id, char const* table_name, CWnd* parent,
                                                              t_script_context                  script_context,
                                                              t_edit_script_context_info const& context,
                                                              t_event_vector&                   events)
	: m_script_context(script_context), m_context(context), m_events(events)
{
	m_event_list.reset(new t_timed_event_listbox(*this));
	create_dialog_template(id, table_name, m_dialog_template);
	if (!CreateIndirect(m_dialog_template.get(), parent))
		throw t_constructor_failure<t_timed_event_list_dialog>();
}

// Only events of the same day can change their order.
template <class t_event>
bool t_timed_event_list_dialog<t_event>::can_drop(t_timed_event_listbox& listbox, int source, int destination)
{
	return m_events[source].get_first_occurrence() == m_events[destination].get_first_occurrence();
}

template <class t_event>
void t_timed_event_list_dialog<t_event>::on_drop(t_timed_event_listbox& listbox, int source, int destination)
{
	std::string text = get_item_text(*m_event_list, source);

	m_event_list->DeleteString(source);
	insert_item(*m_event_list, destination, text, 0);
	m_event_list->SetCurSel(destination);
	move_event(source, destination);
}

template <class t_event>
void t_timed_event_list_dialog<t_event>::move_event(int source, int destination)
{
	if (destination < source)
	{
		do
		{
			m_events[source - 1].swap(m_events[source]);
			source--;
		} while (source > destination);
	}
	else
	{
		do
		{
			m_events[source + 1].swap(m_events[source]);
			source++;
		} while (source < destination);
	}
}

template <class t_event>
void t_timed_event_list_dialog<t_event>::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_TIMED_EVENT_LIST, *m_event_list);
	DDX_Control(pDX, IDC_EDIT_BUTTON, m_edit_button);
	DDX_Control(pDX, IDC_REMOVE_BUTTON, m_remove_button);
	DDX_Control(pDX, IDC_REMOVE_ALL_BUTTON, m_remove_all_button);
}

template <class t_event>
BOOL t_timed_event_list_dialog<t_event>::OnInitDialog()
{
	std::stable_sort(m_events.begin(), m_events.end(), t_timed_event_less());

	BOOL result = CDialog::OnInitDialog();

	fill_list();
	m_edit_button.EnableWindow(FALSE);
	m_remove_button.EnableWindow(FALSE);
	m_remove_all_button.EnableWindow(!m_events.empty());
	return result;
}

template <class t_event>
void t_timed_event_list_dialog<t_event>::fill_list()
{
	t_event_vector::iterator const end = m_events.end();

	for (t_event_vector::iterator event = m_events.begin(); event != end; ++event)
		insert_item(*m_event_list, get_description(*event), 0);
}

template <class t_event>
void t_timed_event_list_dialog<t_event>::on_event_double_clicked()
{
	if (m_event_list->GetCurSel() != LB_ERR)
		on_edit_clicked();
}

// Retail bug: upper_bound also searches the event whose day just changed.
// Changing day 5 to 1 in [3, 5] leaves [3, 1].
template <class t_event>
void t_timed_event_list_dialog<t_event>::on_edit_clicked()
{
	int      index = m_event_list->GetCurSel();
	t_event& event = m_events[index];
	int      old_day = event.get_first_occurrence();

	if (edit_event(this, event, m_script_context, m_context))
	{
		int new_index;

		if (event.get_first_occurrence() != old_day)
		{
			new_index = std::upper_bound(m_events.begin(), m_events.end(), event, t_timed_event_less()) - m_events.begin();
			if (new_index > index)
				new_index--;
		}
		else
			new_index = index;
		m_event_list->DeleteString(index);
		insert_item(*m_event_list, new_index, get_description(event), 0);
		m_event_list->SetCurSel(new_index);
		if (new_index != index)
			move_event(index, new_index);
	}
}

template <class t_event>
void t_timed_event_list_dialog<t_event>::on_new_clicked()
{
	t_event event;

	if (!create_event(this, event, m_script_context, m_context))
		return;

	int index = std::upper_bound(m_events.begin(), m_events.end(), event, t_timed_event_less()) - m_events.begin();

	insert_item(*m_event_list, index, get_description(event), 0);
	m_event_list->SetCurSel(index);
	m_events.insert(m_events.begin() + index, event);
	m_edit_button.EnableWindow();
	m_remove_button.EnableWindow();
	m_remove_all_button.EnableWindow();
}

template <class t_event>
void t_timed_event_list_dialog<t_event>::on_remove_clicked()
{
	int index = m_event_list->GetCurSel();

	m_event_list->DeleteString(index);
	m_events.erase(m_events.begin() + index);
	if (!m_events.empty())
	{
		if (index >= m_events.size())
			index--;
		m_event_list->SetCurSel(index);
	}
	else
	{
		m_edit_button.EnableWindow(FALSE);
		m_remove_button.EnableWindow(FALSE);
		m_remove_all_button.EnableWindow(FALSE);
	}
}

template <class t_event>
void t_timed_event_list_dialog<t_event>::on_remove_all_clicked()
{
	m_event_list->ResetContent();
	m_events.clear();
	m_edit_button.EnableWindow(FALSE);
	m_remove_button.EnableWindow(FALSE);
	m_remove_all_button.EnableWindow(FALSE);
}

template <class t_event>
void t_timed_event_list_dialog<t_event>::on_selection_changed()
{
	bool selected = m_event_list->GetCurSel() != LB_ERR;

	m_edit_button.EnableWindow(selected);
	m_remove_button.EnableWindow(selected);
}

template <class t_event>
int t_timed_event_list_dialog<t_event>::OnVKeyToItem(UINT nKey, CListBox* pListBox, UINT nIndex)
{
	if (nKey == VK_DELETE && m_event_list->GetCurSel() != LB_ERR)
	{
		on_remove_clicked();
		return -2; // the list box does nothing more with the key
	}
	return CDialog::OnVKeyToItem(nKey, pListBox, nIndex);
}

#endif
