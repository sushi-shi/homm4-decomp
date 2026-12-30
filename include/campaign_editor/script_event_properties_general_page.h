// The first page of an event's sheet: the name, the days and the players, as far as the kind of
// event has them. Each of these is a template over the page that it adds itself to.
//
// Evidence: the class is in the type information, as the last base of all these templates. The
// names of the members and of the file are ours.
#ifndef SCRIPT_EVENT_PROPERTIES_GENERAL_PAGE_H
#define SCRIPT_EVENT_PROPERTIES_GENERAL_PAGE_H

#include "dialog_template_data.h"
#include "script_event_properties_sheet.h"

class t_script_event_properties_general_page : public CPropertyPage
{
public:
	t_script_event_properties_general_page(UINT id, char const* table_name, t_event_properties_parent_sheet& sheet,
	                                       t_editor_script_event& event)
	{
		create_dialog_template(id, table_name, m_dialog_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_dialog_template.get();
	}

	bool is_modified() const
	{
		return false;
	}

private:
	t_dialog_template m_dialog_template;
}; // SIZE(t_script_event_properties_general_page, 0x90)

#endif
