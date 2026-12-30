#include "stdafx.h"

#include "script_event_properties_script_page.h"

#include "mfc_control_item_insert_failure.h"
#include "resource.h"

t_script_event_properties_script_page::t_script_event_properties_script_page(t_editor_script_event& event,
                                                                             t_script_context script_context,
                                                                             t_edit_script_context_info const& context)
	: m_script_context(script_context), m_context(context), m_event(event), m_modified(false)
{
	create_dialog_template(IDD_EVENT_SCRIPT, "script_event_properties_script", m_dialog_template);
	m_psp.dwFlags |= PSP_DLGINDIRECT;
	m_psp.pResource = m_dialog_template.get();
}

t_script_event_properties_script_page::~t_script_event_properties_script_page()
{
}

void t_script_event_properties_script_page::DoDataExchange(CDataExchange* pDX)
{
	if (pDX->m_bSaveAndValidate && !m_script_pane->UpdateData())
		pDX->Fail();
}

BOOL t_script_event_properties_script_page::OnInitDialog()
{
	m_modified = false;

	BOOL result = CPropertyPage::OnInitDialog();

	m_script_pane = create_script_action_pane(this, m_script_context, m_context, m_event.get_script());
	replace_dlg_item(*this, IDC_PANE, *m_script_pane);
	return result;
}

void t_script_event_properties_script_page::OnOK()
{
	CPropertyPage::OnOK();

	std::auto_ptr<t_editor_script_action> script = m_script_pane->get_action();

	if (!script->equals(m_event.get_script()))
	{
		m_modified = true;
		m_event.set_script(script);
	}
}
