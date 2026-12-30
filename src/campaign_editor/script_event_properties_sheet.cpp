#include "stdafx.h"

#include "script_event_properties_sheet.h"

#include "campaign_editor_strings.h"
#include "external_string.h"
#include "replace_keywords.h"

namespace
{
	VA(0x006283a0, 0x101)
	std::string get_title(std::string const& type_name)
	{
		return replace_keywords(k_object_properties_fmt_str, "%type_name", type_name);
	}
}

VA(0x006284b0, 0x103)
t_script_event_properties_sheet::t_script_event_properties_sheet(CWnd* parent, std::string const& type_name,
                                                                 t_editor_script_event& event,
                                                                 t_script_context script_context,
                                                                 t_edit_script_context_info const& context)
	: CPropertySheet(get_title(type_name).c_str(), parent),
	  m_script_page(new t_script_event_properties_script_page(event, script_context, context))
{
	m_psh.dwFlags |= PSH_NOAPPLYNOW;
}

VA(0x006285f0, 0x98)
t_script_event_properties_sheet::~t_script_event_properties_sheet()
{
	RemovePage(m_script_page.get());
}

VA(0x00628690, 0xd)
void t_script_event_properties_sheet::add_pages()
{
	AddPage(m_script_page.get());
}

void t_script_event_properties_sheet::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDOK, m_ok_button);
}

VA(0x006286a0, 0x1d)
BOOL t_script_event_properties_sheet::OnInitDialog()
{
	m_ok_button_disable_count = 0;
	UpdateData(FALSE);
	return CPropertySheet::OnInitDialog();
}

VA(0x006286c0, 0xd)
bool t_script_event_properties_sheet::is_modified() const
{
	return m_script_page->is_modified();
}

VA(0x006286d0, 0x17)
void t_script_event_properties_sheet::disable_ok_button()
{
	if (m_ok_button_disable_count++ == 0)
		m_ok_button.EnableWindow(FALSE);
}

VA(0x006286f0, 0x14)
void t_script_event_properties_sheet::enable_ok_button()
{
	if (--m_ok_button_disable_count == 0)
		m_ok_button.EnableWindow();
}
