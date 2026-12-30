// The properties of an event of the editor's map that happens at one moment.
//
// Evidence: the class is in the type information. The names of the members and
// of the file are ours.
#ifndef DISCRETE_EVENT_PROPERTIES_SHEET_H
#define DISCRETE_EVENT_PROPERTIES_SHEET_H

#include "discrete_event_properties_effects_page.h"
#include "script_event_properties_sheet.h"

class t_discrete_event_properties_sheet : public t_script_event_properties_sheet
{
public:
	t_discrete_event_properties_sheet(CWnd* parent, std::string const& type_name, t_editor_discrete_event& event,
	                                  t_script_context script_context, t_edit_script_context_info const& context);
	~t_discrete_event_properties_sheet();

	void add_pages();
	bool is_modified() const;

private:
	t_owned_ptr<t_discrete_event_properties_effects_page> m_effects_page;
}; // SIZE(t_discrete_event_properties_sheet, 0xd4)

#endif
