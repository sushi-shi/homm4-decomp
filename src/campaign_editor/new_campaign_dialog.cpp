#include "stdafx.h"

#include "new_campaign_dialog.h"

#include "resource.h"

t_new_map_dialog_base::t_new_map_dialog_base(UINT id, std::string const& table, CWnd* parent, t_new_map_options& options)
	: m_options(options)
{
	create_dialog_template(id, table, m_dialog_template);
	InitModalIndirect(m_dialog_template.get(), parent);
}

VA(0x00600060, 0x2e)
void t_new_map_dialog_base::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_NEW_MAP_TWO_LEVEL, m_two_level_button);
	DDX_Radio(pDX, IDC_NEW_MAP_SMALL, m_size);
}

VA(0x00600090, 0x3a)
BOOL t_new_map_dialog_base::OnInitDialog()
{
	m_size = m_options.m_size;

	BOOL result = CDialog::OnInitDialog();

	m_two_level_button.SetCheck(m_options.m_two_level);
	return result;
}

VA(0x006000d0, 0x36)
void t_new_map_dialog_base::OnOK()
{
	CDialog::OnOK();
	m_options.m_size = static_cast<t_map_size>(m_size);
	m_options.m_two_level = m_two_level_button.GetCheck() != BST_UNCHECKED;
}

VA(0x00600110, 0x11a)
t_new_map_dialog::t_new_map_dialog(CWnd* parent, t_new_map_options& options)
	: t_new_map_dialog_base(IDD_NEW_MAP, "new_map", parent, options)
{
}

VA(0x00600250, 0x125)
t_new_campaign_dialog::t_new_campaign_dialog(CWnd* parent, t_new_campaign_options& options)
	: t_new_map_dialog_base(IDD_NEW_CAMPAIGN, "new_campaign", parent, options), m_options(options)
{
}

VA(0x006003a0, 0x40)
void t_new_campaign_dialog::DoDataExchange(CDataExchange* pDX)
{
	t_new_map_dialog_base::DoDataExchange(pDX);
	DDX_Radio(pDX, IDC_NEW_CAMPAIGN_SINGLE_SCENARIO, m_multi_scenario);
}

VA(0x006003e0, 0x4b)
BOOL t_new_campaign_dialog::OnInitDialog()
{
	m_multi_scenario = m_options.m_multi_scenario;
	return t_new_map_dialog_base::OnInitDialog();
}

VA(0x00600430, 0x4a)
void t_new_campaign_dialog::OnOK()
{
	t_new_map_dialog_base::OnOK();
	m_options.m_multi_scenario = m_multi_scenario != 0;
}
