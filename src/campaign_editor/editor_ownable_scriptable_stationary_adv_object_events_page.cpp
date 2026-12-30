#include "stdafx.h"

#include "editor_ownable_scriptable_stationary_adv_object_events_page.h"

VA(0x00581c10, 0x26)
void t_editor_ownable_scriptable_stationary_adv_object_events_page::DoDataExchange(CDataExchange* pDX)
{
	if (pDX->m_bSaveAndValidate && !m_event_list->UpdateData())
		pDX->Fail();
}

VA(0x00581c40, 0x2e0)
BOOL t_editor_ownable_scriptable_stationary_adv_object_events_page::OnInitDialog()
{
	m_modified = false;
	m_events = m_object.get_triggerable_events();

	BOOL result = CPropertyPage::OnInitDialog();

	m_event_list.reset(new t_event_list_dialog(IDD_OWNABLE_SCRIPTABLE_EVENT_LIST, "event_list", this,
	                                           m_object.get_script_context(), m_context, m_events));
	replace_dlg_item(*this, IDC_PANE, *m_event_list);
	return result;
}

VA(0x00581f20, 0x166)
void t_editor_ownable_scriptable_stationary_adv_object_events_page::OnOK()
{
	CPropertyPage::OnOK();
	if (m_events != m_object.get_triggerable_events())
	{
		m_modified = true;
		m_object.set_triggerable_events(m_events);
	}
}
