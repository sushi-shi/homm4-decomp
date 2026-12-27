#include "stdafx.h"

#include "built_in_event_list_dialog.h"

#include "edit_ownable_event.h"
#include "mfc_control_item_insert_failure.h"
#include "resource.h"

BEGIN_MESSAGE_MAP(t_built_in_event_list_dialog_base, CDialog)
	ON_LBN_DBLCLK(IDC_EVENT_LIST, on_event_double_clicked)
	ON_BN_CLICKED(IDC_EDIT_BUTTON, on_edit_clicked)
	ON_LBN_SELCHANGE(IDC_EVENT_LIST, on_selection_changed)
END_MESSAGE_MAP()

VA(0x00460d70, 0x75)
t_built_in_event_list_dialog_base::t_built_in_event_list_dialog_base(t_edit_script_context const& context)
	: m_context(context)
{
}

VA(0x00460e70, 0x2e)
void t_built_in_event_list_dialog_base::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_EVENT_LIST, m_event_list);
	DDX_Control(pDX, IDC_EDIT_BUTTON, m_edit_button);
}

VA(0x00460ea0, 0x3e)
BOOL t_built_in_event_list_dialog_base::OnInitDialog()
{
	BOOL result = CDialog::OnInitDialog();

	fill_list();
	enable_controls();
	return result;
}

VA(0x00460ee0, 0x68)
void t_built_in_event_list_dialog_base::on_event_double_clicked()
{
	if (m_event_list.GetCurSel() != LB_ERR)
		on_edit_clicked();
}

VA(0x00460f50, 0x54)
void t_built_in_event_list_dialog_base::on_edit_clicked()
{
	int index = m_event_list.GetItemData(m_event_list.GetCurSel());
	t_editor_ownable_built_in_event& event = get_event(index);

	edit_ownable_event(this, event, get_script_context(index), m_context);
}

VA(0x00460fb0, 0x2c)
void t_built_in_event_list_dialog_base::on_selection_changed()
{
	enable_controls();
}

VA(0x00460fe0, 0xa8)
void t_built_in_event_list_dialog_base::fill_list()
{
	int count = get_event_count();
	int index;

	for (index = 0; index < count; index++)
		insert_item(m_event_list, get_event_name(index), index);
}

void t_built_in_event_list_dialog_base::enable_controls()
{
	m_edit_button.EnableWindow(m_event_list.GetCurSel() != LB_ERR);
}
