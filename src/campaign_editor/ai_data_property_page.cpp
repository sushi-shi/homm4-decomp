#include "stdafx.h"

#include "ai_data_property_page.h"

#include "campaign_editor_strings.h"
#include "external_string.h"
#include "mfc_control_item_insert_failure.h"
#include "resource.h"

VA(0x0044e400, 0x137)
t_ai_data_property_page::t_ai_data_property_page(t_ai_importance importance, t_handler_1<t_ai_importance> handler)
	: m_importance(importance), m_modified(false), m_handler(handler)
{
	create_dialog_template(IDD_AI_DATA_PROPERTY_PAGE, "properties_ai_importance", m_dialog_template);
	m_psp.dwFlags |= PSP_DLGINDIRECT;
	m_psp.pResource = m_dialog_template.get();
}

VA(0x0044e600, 0x19)
void t_ai_data_property_page::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_AI_IMPORTANCE, m_importance_box);
}

VA(0x0044e620, 0x8e)
BOOL t_ai_data_property_page::OnInitDialog()
{
	CPropertyPage::OnInitDialog();
	m_modified = false;
	insert_item(m_importance_box, k_ai_importance_normal_str, k_ai_importance_normal);
	insert_item(m_importance_box, k_ai_importance_high_str, k_ai_importance_high);
	insert_item(m_importance_box, k_ai_importance_vital_str, k_ai_importance_vital);
	select_item(m_importance_box, m_importance);
	return TRUE;
}

VA(0x0044e6b0, 0x58)
void t_ai_data_property_page::OnOK()
{
	CPropertyPage::OnOK();

	t_ai_importance importance = static_cast<t_ai_importance>(m_importance_box.GetItemData(m_importance_box.GetCurSel()));

	if (importance != m_importance)
	{
		m_handler(importance);
		m_modified = true;
	}
}
