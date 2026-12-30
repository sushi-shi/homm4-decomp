// The list of the events that the maker of a map adds and names.
//
// Evidence: the base and the template over it are in the type information. The names of the members
// and of the file are ours.
#ifndef NAMED_EVENT_LIST_DIALOG_H
#define NAMED_EVENT_LIST_DIALOG_H

#include <algorithm>
#include <string>
#include <vector>

#include "constructor_failure.h"
#include "dialog_template_data.h"
#include "mfc_control_item_insert_failure.h"
#include "resource.h"
#include "script_context_type.h"
#include "string_insensitive_compare.h"

class t_edit_script_context_info;

// Receives the messages: a message map of MFC cannot belong to a template.
class t_named_event_list_dialog_base : public CDialog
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
}; // SIZE(t_named_event_list_dialog_base, 0x5c)

// The order of the events in the list: that of their names, without regard to case.
template <class t_event>
struct t_event_name_less
{
	bool operator()(t_event const& left, t_event const& right) const
	{
		return string_insensitive_compare(left.get_name(), right.get_name()) < 0;
	}
};

// The list keeps the vector in the order of the names. The user of the template declares edit_event
// and create_event for its type of event.
template <class t_event>
class t_named_event_list_dialog : public t_named_event_list_dialog_base
{
public:
	typedef std::vector<t_event> t_event_vector;

	t_named_event_list_dialog(UINT id, char const* table_name, CWnd* parent, t_script_context script_context,
	                          t_edit_script_context_info const& context, t_event_vector& events);

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	virtual void on_event_double_clicked();
	virtual void on_edit_clicked();
	virtual void on_new_clicked();
	virtual void on_remove_clicked();
	virtual void on_remove_all_clicked();
	virtual void on_selection_changed();
	virtual int  OnVKeyToItem(UINT nKey, CListBox* pListBox, UINT nIndex);

private:
	t_script_context                  m_script_context;
	t_edit_script_context_info const& m_context;
	t_event_vector&                   m_events;
	t_dialog_template                 m_dialog_template;
	CListBox                          m_event_list;
	CButton                           m_edit_button;
	CButton                           m_remove_button;
	CButton                           m_remove_all_button;
}; // SIZE(t_named_event_list_dialog, 0x15c)

template <class t_event>
t_named_event_list_dialog<t_event>::t_named_event_list_dialog(UINT id, char const* table_name, CWnd* parent,
                                                              t_script_context                  script_context,
                                                              t_edit_script_context_info const& context,
                                                              t_event_vector&                   events)
	: m_script_context(script_context), m_context(context), m_events(events)
{
	create_dialog_template(id, table_name, m_dialog_template);
	if (!CreateIndirect(m_dialog_template.get(), parent))
		throw t_constructor_failure<t_named_event_list_dialog>();
}

template <class t_event>
void t_named_event_list_dialog<t_event>::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_EVENT_LIST, m_event_list);
	DDX_Control(pDX, IDC_EDIT_BUTTON, m_edit_button);
	DDX_Control(pDX, IDC_REMOVE_BUTTON, m_remove_button);
	DDX_Control(pDX, IDC_REMOVE_ALL_BUTTON, m_remove_all_button);
}

template <class t_event>
BOOL t_named_event_list_dialog<t_event>::OnInitDialog()
{
	std::stable_sort(m_events.begin(), m_events.end(), t_event_name_less<t_event>());

	BOOL result = CDialog::OnInitDialog();

	t_event_vector::iterator const end = m_events.end();

	for (t_event_vector::iterator event = m_events.begin(); event != end; ++event)
		insert_item(m_event_list, event->get_name(), 0);
	m_edit_button.EnableWindow(FALSE);
	m_remove_button.EnableWindow(FALSE);
	m_remove_all_button.EnableWindow(!m_events.empty());
	return result;
}

template <class t_event>
void t_named_event_list_dialog<t_event>::on_event_double_clicked()
{
	if (m_event_list.GetCurSel() != LB_ERR)
		on_edit_clicked();
}

// Retail bug: upper_bound also searches the event whose name just changed.
// Renaming E to A in [C, E] leaves [C, A].
template <class t_event>
void t_named_event_list_dialog<t_event>::on_edit_clicked()
{
	int         index = m_event_list.GetCurSel();
	t_event&    event = m_events[index];
	std::string old_name = event.get_name();

	if (edit_event(this, event, m_script_context, m_context) && event.get_name() != old_name)
	{
		int i = index;
		int new_index;

		if (string_insensitive_compare(event.get_name(), old_name) != 0)
		{
			new_index = std::upper_bound(m_events.begin(), m_events.end(), event, t_event_name_less<t_event>()) - m_events.begin();
			if (new_index > index)
				new_index--;
		}
		else
			new_index = index;
		m_event_list.DeleteString(index);
		insert_item(m_event_list, new_index, event.get_name(), 0);
		m_event_list.SetCurSel(new_index);
		if (index != new_index)
		{
			if (index < new_index)
			{
				do
				{
					m_events[i].swap(m_events[i + 1]);
					i++;
				} while (i < new_index);
			}
			else
			{
				do
				{
					m_events[i].swap(m_events[i - 1]);
					i--;
				} while (i > new_index);
			}
		}
	}
}

template <class t_event>
void t_named_event_list_dialog<t_event>::on_new_clicked()
{
	t_event event;

	if (!create_event(this, event, m_script_context, m_context))
		return;

	int index = std::upper_bound(m_events.begin(), m_events.end(), event, t_event_name_less<t_event>()) - m_events.begin();

	insert_item(m_event_list, index, event.get_name(), 0);
	m_event_list.SetCurSel(index);
	m_events.insert(m_events.begin() + index, event);
	m_edit_button.EnableWindow();
	m_remove_button.EnableWindow();
	m_remove_all_button.EnableWindow();
}

template <class t_event>
void t_named_event_list_dialog<t_event>::on_remove_clicked()
{
	int index = m_event_list.GetCurSel();

	m_event_list.DeleteString(index);
	m_events.erase(m_events.begin() + index);
	if (!m_events.empty())
	{
		if (index >= m_events.size())
			index--;
		m_event_list.SetCurSel(index);
	}
	else
	{
		m_edit_button.EnableWindow(FALSE);
		m_remove_button.EnableWindow(FALSE);
		m_remove_all_button.EnableWindow(FALSE);
	}
}

template <class t_event>
void t_named_event_list_dialog<t_event>::on_remove_all_clicked()
{
	m_event_list.ResetContent();
	m_events.clear();
	m_edit_button.EnableWindow(FALSE);
	m_remove_button.EnableWindow(FALSE);
	m_remove_all_button.EnableWindow(FALSE);
}

template <class t_event>
void t_named_event_list_dialog<t_event>::on_selection_changed()
{
	bool selected = m_event_list.GetCurSel() != LB_ERR;

	m_edit_button.EnableWindow(selected);
	m_remove_button.EnableWindow(selected);
}

template <class t_event>
int t_named_event_list_dialog<t_event>::OnVKeyToItem(UINT nKey, CListBox* pListBox, UINT nIndex)
{
	if (nKey == VK_DELETE && m_event_list.GetCurSel() != LB_ERR)
	{
		on_remove_clicked();
		return -2; // the list box does nothing more with the key
	}
	return CDialog::OnVKeyToItem(nKey, pListBox, nIndex);
}

#endif
