// The days on the first page of an event's sheet.
//
// Evidence: the template is in the type information. The names of the members and of the file are
// ours.
#ifndef TIMED_EVENT_PROPERTIES_GENERAL_PAGE_H
#define TIMED_EVENT_PROPERTIES_GENERAL_PAGE_H

#include <limits.h>
#include <string>

#include "editor_timed_event.h"
#include "mfc_control_item_insert_failure.h"
#include "resource.h"
#include "script_event_properties_sheet.h"

template <class t_base>
class t_timed_event_properties_general_page : public t_base
{
public:
	template <class t_event>
	t_timed_event_properties_general_page(UINT id, char const* table_name, t_event_properties_parent_sheet& sheet,
	                                      t_event& event)
		: t_base(id, table_name, sheet, event), m_event(event), m_modified(false)
	{
	}

	bool is_modified() const;

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnCommand(WPARAM wParam, LPARAM lParam);
	virtual BOOL OnInitDialog();
	virtual void OnOK();

private:
	enum { k_day_digits = 5 };

	void init_first_occurrence_controls();
	void init_recurrence_controls();
	void on_recurrence_clicked();

	t_editor_timed_event& m_event;
	bool                  m_modified;
	int                   m_first_occurrence;
	int                   m_recurrence_interval; // or k_never_recurs
	bool                  m_recurs;
	CEdit                 m_first_occurrence_edit;
	CSpinButtonCtrl       m_first_occurrence_spin;
	CButton               m_never_recur_button;
	CButton               m_recur_button;
	CEdit                 m_recurrence_interval_edit;
	CSpinButtonCtrl       m_recurrence_interval_spin;
};

template <class t_base>
bool t_timed_event_properties_general_page<t_base>::is_modified() const
{
	return t_base::is_modified() || m_modified;
}

template <class t_base>
void t_timed_event_properties_general_page<t_base>::DoDataExchange(CDataExchange* pDX)
{
	t_base::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_FIRST_OCCURRENCE, m_first_occurrence_edit);
	DDX_Control(pDX, IDC_FIRST_OCCURRENCE_SPIN, m_first_occurrence_spin);
	DDX_Control(pDX, IDC_NEVER_RECUR, m_never_recur_button);
	DDX_Control(pDX, IDC_RECUR, m_recur_button);
	DDX_Control(pDX, IDC_RECURRENCE_INTERVAL, m_recurrence_interval_edit);
	DDX_Control(pDX, IDC_RECURRENCE_INTERVAL_SPIN, m_recurrence_interval_spin);
	if (pDX->m_bSaveAndValidate)
	{
		m_first_occurrence = get_window_int(m_first_occurrence_edit, 1, SHRT_MAX);
		if (m_recurs)
			m_recurrence_interval = get_window_int(m_recurrence_interval_edit, 1, SHRT_MAX);
		else
			m_recurrence_interval = k_never_recurs;
	}
}

template <class t_base>
BOOL t_timed_event_properties_general_page<t_base>::OnCommand(WPARAM wParam, LPARAM lParam)
{
	if (lParam != 0)
	{
		switch (LOWORD(wParam))
		{
			case IDC_NEVER_RECUR:
			case IDC_RECUR:
				if (HIWORD(wParam) == BN_CLICKED)
				{
					on_recurrence_clicked();
					return TRUE;
				}
				break;
			case IDC_FIRST_OCCURRENCE:
				if (HIWORD(wParam) == EN_KILLFOCUS)
				{
					limit_window_int(m_first_occurrence_edit, 1, SHRT_MAX);
					return TRUE;
				}
				break;
			case IDC_RECURRENCE_INTERVAL:
				if (HIWORD(wParam) == EN_KILLFOCUS)
				{
					limit_window_int(m_recurrence_interval_edit, 1, SHRT_MAX);
					return TRUE;
				}
				break;
		}
	}
	return t_base::OnCommand(wParam, lParam);
}

template <class t_base>
BOOL t_timed_event_properties_general_page<t_base>::OnInitDialog()
{
	m_modified = false;
	m_first_occurrence = m_event.get_first_occurrence();
	m_recurrence_interval = m_event.get_recurrence_interval();
	m_recurs = m_recurrence_interval > 0;

	BOOL result = t_base::OnInitDialog();

	init_first_occurrence_controls();
	init_recurrence_controls();
	return result;
}

template <class t_base>
void t_timed_event_properties_general_page<t_base>::OnOK()
{
	t_base::OnOK();
	if (m_first_occurrence != m_event.get_first_occurrence())
	{
		m_modified = true;
		m_event.set_first_occurrence(m_first_occurrence);
	}
	if (m_recurrence_interval != m_event.get_recurrence_interval())
	{
		m_modified = true;
		m_event.set_recurrence_interval(m_recurrence_interval);
	}
}

template <class t_base>
void t_timed_event_properties_general_page<t_base>::init_first_occurrence_controls()
{
	m_first_occurrence_edit.SetLimitText(k_day_digits);
	m_first_occurrence_spin.SetRange(1, SHRT_MAX);
	set_window_int(m_first_occurrence_edit, m_event.get_first_occurrence());
}

template <class t_base>
void t_timed_event_properties_general_page<t_base>::init_recurrence_controls()
{
	CButton* button;

	m_recurrence_interval_edit.SetLimitText(k_day_digits);
	m_recurrence_interval_spin.SetRange(1, SHRT_MAX);
	if (m_recurs)
	{
		button = &m_recur_button;
		set_window_int(m_recurrence_interval_edit, m_event.get_recurrence_interval());
	}
	else
	{
		button = &m_never_recur_button;
		set_window_text(m_recurrence_interval_edit, std::string());
		m_recurrence_interval_edit.EnableWindow(FALSE);
		m_recurrence_interval_spin.EnableWindow(FALSE);
	}
	button->SetCheck(BST_CHECKED);
}

template <class t_base>
void t_timed_event_properties_general_page<t_base>::on_recurrence_clicked()
{
	bool recurs = m_recur_button.GetCheck() != BST_UNCHECKED;

	if (recurs == m_recurs)
		return;
	m_recurs = recurs;
	m_recurrence_interval_edit.EnableWindow(m_recurs);
	m_recurrence_interval_spin.EnableWindow(m_recurs);
	if (m_recurs)
		set_window_int(m_recurrence_interval_edit, 1);
	else
		set_window_text(m_recurrence_interval_edit, std::string());
}

#endif
