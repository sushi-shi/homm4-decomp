#include "stdafx.h"

#include "discrete_event_properties_sheet.h"

t_discrete_event_properties_sheet::t_discrete_event_properties_sheet(CWnd* parent, std::string const& type_name,
                                                                     t_editor_discrete_event& event,
                                                                     t_script_context script_context,
                                                                     t_edit_script_context_info const& context)
	: t_script_event_properties_sheet(parent, type_name, event, script_context, context),
	  m_effects_page(new t_discrete_event_properties_effects_page(event))
{
}

t_discrete_event_properties_sheet::~t_discrete_event_properties_sheet()
{
	RemovePage(m_effects_page.get());
}

void t_discrete_event_properties_sheet::add_pages()
{
	AddPage(m_effects_page.get());
	t_script_event_properties_sheet::add_pages();
}

bool t_discrete_event_properties_sheet::is_modified() const
{
	return t_script_event_properties_sheet::is_modified() || m_effects_page->is_modified();
}
