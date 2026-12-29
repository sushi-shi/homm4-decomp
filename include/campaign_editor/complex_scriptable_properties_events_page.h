// The page with the events of an army, a hero, a garrison or a town. A combo box chooses between
// four lists: the events that every such object has, and the timed, triggerable and continuous
// events that the maker of the map adds.
//
// Evidence: the templates and the base of the page are in the type information. The names of the
// members and of the files are ours, as is t_complex_scriptable_traits, which holds what differs
// from kind to kind: the dialogs and the constants with the names of their tables.
#ifndef COMPLEX_SCRIPTABLE_PROPERTIES_EVENTS_PAGE_H
#define COMPLEX_SCRIPTABLE_PROPERTIES_EVENTS_PAGE_H

#include <string>
#include <vector>

#include "built_in_event_list_dialog.h"
#include "complex_scriptable_event_category.h"
#include "constructor_failure.h"
#include "dialog_template_data.h"
#include "edit_ownable_event.h"
#include "editor_ownable_event.h"
#include "enum_operators.h"
#include "mfc_control_item_insert_failure.h"
#include "named_event_list_dialog.h"
#include "owned_ptr.h"
#include "resource.h"
#include "script_context_type.h"
#include "static_vector.h"
#include "timed_event_list_dialog.h"

class t_edit_script_context_info;

// Every kind of object has its own version of it.
template <class t_object>
struct t_complex_scriptable_traits;

template <class t_object, size_t t_count>
class t_complex_scriptable_built_in_event_list_dialog : public t_built_in_event_list_dialog<t_count>
{
public:
	t_complex_scriptable_built_in_event_list_dialog(CWnd* parent, t_edit_script_context_info const& context,
	                                                t_static_vector<t_editor_ownable_built_in_event, t_count>& events);

protected:
	virtual t_script_context get_script_context(int index) const;
	virtual std::string      get_event_name(int index) const;

private:
	t_dialog_template m_dialog_template;
}; // SIZE(t_complex_scriptable_built_in_event_list_dialog, 0xe0)

template <class t_object, size_t t_count>
t_complex_scriptable_built_in_event_list_dialog<t_object, t_count>::t_complex_scriptable_built_in_event_list_dialog(
	CWnd* parent, t_edit_script_context_info const& context, t_static_vector<t_editor_ownable_built_in_event, t_count>& events)
	: t_built_in_event_list_dialog<t_count>(context, events)
{
	typedef t_complex_scriptable_traits<t_object> t_traits;

	create_dialog_template(t_traits::k_built_in_event_list_id, t_traits::k_built_in_event_list_table_name, m_dialog_template);
	if (!CreateIndirect(m_dialog_template.get(), parent))
		throw t_constructor_failure<t_complex_scriptable_built_in_event_list_dialog>();
}

template <class t_object, size_t t_count>
t_script_context t_complex_scriptable_built_in_event_list_dialog<t_object, t_count>::get_script_context(int index) const
{
	return t_object::get_script_context(index);
}

template <class t_object, size_t t_count>
std::string t_complex_scriptable_built_in_event_list_dialog<t_object, t_count>::get_event_name(int index) const
{
	return t_complex_scriptable_traits<t_object>::get_built_in_event_name(index);
}

class t_complex_scriptable_properties_events_page_base : public CPropertyPage
{
public:
	t_complex_scriptable_properties_events_page_base(UINT id, char const* table_name)
	{
		create_dialog_template(id, table_name, m_dialog_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_dialog_template.get();
	}

private:
	t_dialog_template m_dialog_template;
}; // SIZE(t_complex_scriptable_properties_events_page_base, 0x90)

template <class t_object>
class t_complex_scriptable_properties_events_page : public t_complex_scriptable_properties_events_page_base
{
public:
	t_complex_scriptable_properties_events_page(t_object& object, t_edit_script_context_info const& context);

	bool is_modified() const
	{
		return m_modified;
	}

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnCommand(WPARAM wParam, LPARAM lParam);
	virtual BOOL OnInitDialog();
	virtual void OnOK();

private:
	typedef t_complex_scriptable_traits<t_object> t_traits;
	enum
	{
		k_built_in_event_count = t_traits::k_built_in_event_count
	};
	typedef t_complex_scriptable_built_in_event_list_dialog<t_object, k_built_in_event_count> t_built_in_event_list;
	typedef typename t_built_in_event_list::t_event_vector                                    t_built_in_event_vector;
	typedef std::vector<t_editor_ownable_timed_event>                                         t_timed_event_vector;
	typedef std::vector<t_editor_ownable_triggerable_event>                                   t_triggerable_event_vector;
	typedef std::vector<t_editor_ownable_continuous_event>                                    t_continuous_event_vector;

	void create_event_lists();
	bool have_built_in_events_changed() const;
	void init_category_box();
	void read_built_in_events();
	void select_category(t_event_category category);
	void write_built_in_events();

	t_object&                         m_object;
	t_edit_script_context_info const& m_context;
	bool                              m_modified;
	t_built_in_event_vector           m_built_in_events;
	t_timed_event_vector              m_timed_events;
	t_triggerable_event_vector        m_triggerable_events;
	t_continuous_event_vector         m_continuous_events;
	t_event_category                  m_category; // the list that can be seen
	CComboBox                         m_category_box;
	t_owned_ptr<CDialog>              m_event_lists[k_event_category_count];
}; // SIZE(t_complex_scriptable_properties_events_page, 0x1fc) with four built-in events

template <class t_object>
t_complex_scriptable_properties_events_page<t_object>::t_complex_scriptable_properties_events_page(
	t_object& object, t_edit_script_context_info const& context)
	: t_complex_scriptable_properties_events_page_base(t_traits::k_events_page_id, t_traits::k_events_page_table_name),
	  m_object(object), m_context(context), m_modified(false)
{
}

template <class t_object>
void t_complex_scriptable_properties_events_page<t_object>::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_EVENT_CATEGORY, m_category_box);
}

// Evidence: a template cannot have a message map of MFC.
template <class t_object>
BOOL t_complex_scriptable_properties_events_page<t_object>::OnCommand(WPARAM wParam, LPARAM lParam)
{
	if (lParam != 0 && LOWORD(wParam) == IDC_EVENT_CATEGORY && HIWORD(wParam) == CBN_SELCHANGE)
	{
		t_event_category category = static_cast<t_event_category>(m_category_box.GetItemData(m_category_box.GetCurSel()));

		if (category != m_category)
		{
			m_event_lists[category]->ShowWindow(SW_SHOW);
			m_event_lists[m_category]->ShowWindow(SW_HIDE);
			m_category = category;
		}
		return TRUE;
	}
	return CPropertyPage::OnCommand(wParam, lParam);
}

template <class t_object>
BOOL t_complex_scriptable_properties_events_page<t_object>::OnInitDialog()
{
	m_modified = false;
	read_built_in_events();
	m_timed_events = m_object.get_timed_events();
	m_triggerable_events = m_object.get_triggerable_events();
	m_continuous_events = m_object.get_continuous_events();

	BOOL result = CPropertyPage::OnInitDialog();

	init_category_box();
	create_event_lists();
	return result;
}

template <class t_object>
void t_complex_scriptable_properties_events_page<t_object>::read_built_in_events()
{
	for (int i = 0; i < k_built_in_event_count; i++)
		m_built_in_events[i] = m_object.get_built_in_event(i);
}

template <class t_object>
bool t_complex_scriptable_properties_events_page<t_object>::have_built_in_events_changed() const
{
	for (int i = 0; i < k_built_in_event_count; i++)
	{
		if (!(m_built_in_events[i] == m_object.get_built_in_event(i)))
			return true;
	}
	return false;
}

template <class t_object>
void t_complex_scriptable_properties_events_page<t_object>::write_built_in_events()
{
	for (int i = 0; i < k_built_in_event_count; i++)
		m_object.set_built_in_event(i, m_built_in_events[i]);
}

template <class t_object>
void t_complex_scriptable_properties_events_page<t_object>::init_category_box()
{
	for (t_event_category category = k_event_category_built_in; category < k_event_category_count; enum_incr(category))
		insert_item(m_category_box, get_event_category_name(category), category);
	select_category(k_event_category_built_in);
}

template <class t_object>
void t_complex_scriptable_properties_events_page<t_object>::select_category(t_event_category category)
{
	m_category = category;
	select_item(m_category_box, category);
}

template <class t_object>
void t_complex_scriptable_properties_events_page<t_object>::create_event_lists()
{
	typedef t_timed_event_list_dialog<t_editor_ownable_timed_event>                           t_timed_event_list;
	typedef t_named_event_list_dialog<t_editor_ownable_triggerable_event>                     t_triggerable_event_list;
	typedef t_named_event_list_dialog<t_editor_ownable_continuous_event>                      t_continuous_event_list;

	CWnd* placeholder = GetDlgItem(IDC_PANE);
	CRect rect;

	placeholder->GetWindowRect(&rect);
	ScreenToClient(&rect);
	m_event_lists[k_event_category_built_in].reset(new t_built_in_event_list(this, m_context, m_built_in_events));
	m_event_lists[k_event_category_built_in]->SetWindowPos(placeholder, rect.left, rect.top, rect.Width(), rect.Height(),
	                                                       SWP_HIDEWINDOW);
	m_event_lists[k_event_category_timed].reset(
		new t_timed_event_list(t_traits::k_timed_event_list_id, t_traits::k_timed_event_list_table_name, this,
	                           t_traits::get_script_context(), m_context, m_timed_events));
	m_event_lists[k_event_category_timed]->SetWindowPos(placeholder, rect.left, rect.top, rect.Width(), rect.Height(),
	                                                    SWP_HIDEWINDOW);
	m_event_lists[k_event_category_triggerable].reset(
		new t_triggerable_event_list(t_traits::k_named_event_list_id, t_traits::k_named_event_list_table_name, this,
	                                 t_traits::get_script_context(), m_context, m_triggerable_events));
	m_event_lists[k_event_category_triggerable]->SetWindowPos(placeholder, rect.left, rect.top, rect.Width(), rect.Height(),
	                                                          SWP_HIDEWINDOW);
	m_event_lists[k_event_category_continuous].reset(
		new t_continuous_event_list(t_traits::k_named_event_list_id, t_traits::k_named_event_list_table_name, this,
	                                t_traits::get_script_context(), m_context, m_continuous_events));
	m_event_lists[k_event_category_continuous]->SetWindowPos(placeholder, rect.left, rect.top, rect.Width(), rect.Height(),
	                                                         SWP_HIDEWINDOW);
	placeholder->DestroyWindow();
	m_event_lists[m_category]->ShowWindow(SW_SHOW);
}

template <class t_object>
void t_complex_scriptable_properties_events_page<t_object>::OnOK()
{
	CPropertyPage::OnOK();
	for (t_event_category category = k_event_category_built_in; category < k_event_category_count; enum_incr(category))
		m_event_lists[category]->UpdateData();
	if (have_built_in_events_changed())
	{
		m_modified = true;
		write_built_in_events();
	}
	if (m_timed_events != m_object.get_timed_events())
	{
		m_modified = true;
		m_object.set_timed_events(m_timed_events);
	}
	if (m_triggerable_events != m_object.get_triggerable_events())
	{
		m_modified = true;
		m_object.set_triggerable_events(m_triggerable_events);
	}
	if (m_continuous_events != m_object.get_continuous_events())
	{
		m_modified = true;
		m_object.set_continuous_events(m_continuous_events);
	}
}

#endif
