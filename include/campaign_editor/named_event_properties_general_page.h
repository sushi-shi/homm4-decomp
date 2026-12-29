// The name on the first page of an event's sheet.
//
// Evidence: the template is in the type information. The names of the members and of the file are
// ours.
#ifndef NAMED_EVENT_PROPERTIES_GENERAL_PAGE_H
#define NAMED_EVENT_PROPERTIES_GENERAL_PAGE_H

#include <string>

#include "editor_named_event.h"
#include "mfc_control_item_insert_failure.h"
#include "resource.h"
#include "script_event_properties_sheet.h"

template <class t_base>
class t_named_event_properties_general_page : public t_base
{
public:
	template <class t_event>
	t_named_event_properties_general_page(UINT id, char const* table_name, t_event_properties_parent_sheet& sheet,
	                                      t_event& event)
		: t_base(id, table_name, sheet, event), m_sheet(sheet), m_event(event), m_modified(false)
	{
	}

	bool is_modified() const;

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnCommand(WPARAM wParam, LPARAM lParam);
	virtual BOOL OnInitDialog();
	virtual void OnOK();

private:
	void on_name_changed();

	t_event_properties_parent_sheet& m_sheet;
	t_editor_named_event&            m_event;
	bool                             m_modified;
	std::string                      m_name;
	CEdit                            m_name_edit;
};

template <class t_base>
bool t_named_event_properties_general_page<t_base>::is_modified() const
{
	return t_base::is_modified() || m_modified;
}

template <class t_base>
void t_named_event_properties_general_page<t_base>::DoDataExchange(CDataExchange* pDX)
{
	t_base::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_NAME, m_name_edit);
}

template <class t_base>
BOOL t_named_event_properties_general_page<t_base>::OnCommand(WPARAM wParam, LPARAM lParam)
{
	if (lParam != 0 && LOWORD(wParam) == IDC_NAME && HIWORD(wParam) == EN_CHANGE)
	{
		on_name_changed();
		return TRUE;
	}
	return t_base::OnCommand(wParam, lParam);
}

template <class t_base>
BOOL t_named_event_properties_general_page<t_base>::OnInitDialog()
{
	m_modified = false;
	m_name = m_event.get_name();

	BOOL result = t_base::OnInitDialog();

	set_window_text(m_name_edit, m_name);
	return result;
}

template <class t_base>
void t_named_event_properties_general_page<t_base>::OnOK()
{
	t_base::OnOK();
	get_window_text(m_name_edit).swap(m_name);
	if (m_name != m_event.get_name())
	{
		m_modified = true;
		m_event.set_name(m_name);
	}
}

// An event without a name cannot be left with OK.
template <class t_base>
void t_named_event_properties_general_page<t_base>::on_name_changed()
{
	std::string name;

	get_window_text(m_name_edit).swap(name);
	if (is_valid_event_name(name))
	{
		if (!is_valid_event_name(m_name))
			m_sheet.enable_ok_button();
	}
	else if (is_valid_event_name(m_name))
		m_sheet.disable_ok_button();
	m_name.swap(name);
}

#endif
