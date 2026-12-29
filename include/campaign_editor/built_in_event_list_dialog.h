// The list of the events that every object of a kind has, such as those of a hero or a town.
//
// Evidence: the template and its base are in the type information: 3 events of an army, 4 of a
// garrison. The names of the members are ours.
#ifndef BUILT_IN_EVENT_LIST_DIALOG_H
#define BUILT_IN_EVENT_LIST_DIALOG_H

#include <string>

#include "editor_ownable_event.h"
#include "script_context_type.h"
#include "static_vector.h"

class t_edit_script_context_info;

class t_built_in_event_list_dialog_base : public CDialog
{
public:
	t_built_in_event_list_dialog_base(t_edit_script_context_info const& context);

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	afx_msg void on_event_double_clicked();
	afx_msg void on_edit_clicked();
	afx_msg void on_selection_changed();
	DECLARE_MESSAGE_MAP()

	virtual t_editor_ownable_built_in_event& get_event(int index) = 0;
	virtual int                              get_event_count() const = 0;
	virtual t_script_context                 get_script_context(int index) const = 0;
	virtual std::string                      get_event_name(int index) const = 0;

private:
	void enable_controls();
	void fill_list();

	t_edit_script_context_info const& m_context;
	CListBox                          m_event_list;
	CButton                           m_edit_button;
}; // SIZE(t_built_in_event_list_dialog_base, 0xd8)

template <size_t t_count>
class t_built_in_event_list_dialog : public t_built_in_event_list_dialog_base
{
public:
	typedef t_static_vector<t_editor_ownable_built_in_event, t_count> t_event_vector;

	t_built_in_event_list_dialog(t_edit_script_context_info const& context, t_event_vector& events);

protected:
	virtual t_editor_ownable_built_in_event& get_event(int index);
	virtual int                              get_event_count() const;

private:
	t_event_vector& m_events;
}; // SIZE(t_built_in_event_list_dialog, 0xdc)

template <size_t t_count>
t_built_in_event_list_dialog<t_count>::t_built_in_event_list_dialog(t_edit_script_context_info const& context,
                                                                    t_event_vector& events)
	: t_built_in_event_list_dialog_base(context), m_events(events)
{
}

template <size_t t_count>
t_editor_ownable_built_in_event& t_built_in_event_list_dialog<t_count>::get_event(int index)
{
	return m_events[index];
}

template <size_t t_count>
int t_built_in_event_list_dialog<t_count>::get_event_count() const
{
	return t_count;
}

#endif
