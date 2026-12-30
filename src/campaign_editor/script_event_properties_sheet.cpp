#include "stdafx.h"

#include "script_event_properties_sheet.h"

#include "campaign_editor_strings.h"
#include "external_string.h"
#include "replace_keywords.h"

namespace
{
	std::string get_title(std::string const& type_name)
	{
		return replace_keywords(k_object_properties_fmt_str, "%type_name", type_name);
	}
}

t_script_event_properties_sheet::t_script_event_properties_sheet(CWnd* parent, std::string const& type_name,
                                                                 t_editor_script_event& event,
                                                                 t_script_context script_context,
                                                                 t_edit_script_context_info const& context)
	: CPropertySheet(get_title(type_name).c_str(), parent),
	  m_script_page(new t_script_event_properties_script_page(event, script_context, context))
{
	m_psh.dwFlags |= PSH_NOAPPLYNOW;
}

t_script_event_properties_sheet::~t_script_event_properties_sheet()
{
	RemovePage(m_script_page.get());
}

void t_script_event_properties_sheet::add_pages()
{
	AddPage(m_script_page.get());
}

void t_script_event_properties_sheet::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDOK, m_ok_button);
}

BOOL t_script_event_properties_sheet::OnInitDialog()
{
	m_ok_button_disable_count = 0;
	UpdateData(FALSE);
	return CPropertySheet::OnInitDialog();
}

bool t_script_event_properties_sheet::is_modified() const
{
	return m_script_page->is_modified();
}

void t_script_event_properties_sheet::disable_ok_button()
{
	if (m_ok_button_disable_count++ == 0)
		m_ok_button.EnableWindow(FALSE);
}

void t_script_event_properties_sheet::enable_ok_button()
{
	if (--m_ok_button_disable_count == 0)
		m_ok_button.EnableWindow();
}
