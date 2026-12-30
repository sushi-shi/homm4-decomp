#include "stdafx.h"

#include "artifact_list_dialog.h"

#include "constructor_failure.h"
#include "create_editor_artifact.h"
#include "mfc_control_item_insert_failure.h"
#include "resource.h"

BEGIN_MESSAGE_MAP(t_artifact_list_dialog, CDialog)
	ON_BN_CLICKED(IDC_NEW_BUTTON, on_new_clicked)
	ON_BN_CLICKED(IDC_REMOVE_BUTTON, on_remove_clicked)
	ON_BN_CLICKED(IDC_REMOVE_ALL_BUTTON, on_remove_all_clicked)
	ON_LBN_SELCHANGE(IDC_ARTIFACT_LIST, on_selection_changed)
	ON_WM_VKEYTOITEM()
END_MESSAGE_MAP()

VA(0x00451c10, 0x93)
t_artifact_list_dialog::t_artifact_list_dialog(t_artifact_vector& artifacts)
	: m_artifacts(artifacts)
{
}

VA(0x00451cf0, 0x1aa)
t_artifact_list_dialog::t_artifact_list_dialog(UINT id, CWnd* parent, t_artifact_vector& artifacts)
	: m_artifacts(artifacts)
{
	create(id, parent);
}

VA(0x00451ea0, 0x7e)
t_artifact_list_dialog::~t_artifact_list_dialog()
{
}

VA(0x00451f20, 0x40)
void t_artifact_list_dialog::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_ARTIFACT_LIST, m_artifact_list);
	DDX_Control(pDX, IDC_REMOVE_BUTTON, m_remove_button);
	DDX_Control(pDX, IDC_REMOVE_ALL_BUTTON, m_remove_all_button);
}

VA(0x00451f60, 0x18d)
void t_artifact_list_dialog::create(UINT id, CWnd* parent)
{
	create_dialog_template(id, "artifact_backpack", m_dialog_template);
	if (!CreateIndirect(m_dialog_template.get(), parent))
		throw t_constructor_failure<t_artifact_list_dialog>();
}

VA(0x00452250, 0x16)
BOOL t_artifact_list_dialog::OnInitDialog()
{
	CDialog::OnInitDialog();
	fill_list();
	return TRUE;
}

// Retail bug: adding the first artifact selects it but leaves Remove disabled.
// The list sends a selection change only when the user selects an item.
VA(0x00452270, 0x184)
void t_artifact_list_dialog::on_new_clicked()
{
	t_shared_ptr<t_editor_artifact> artifact(create_editor_artifact(this));

	if (artifact.get() == NULL)
		return;
	m_artifacts.push_back(artifact);
	try
	{
		m_artifact_list.SetCurSel(insert_item(m_artifact_list, artifact->get_name(), 0));
		m_remove_all_button.EnableWindow();
	}
	catch (...)
	{
		m_artifacts.pop_back();
		throw;
	}
}

VA(0x00452430, 0x11e)
void t_artifact_list_dialog::on_remove_clicked()
{
	int index = m_artifact_list.GetCurSel();

	m_artifact_list.DeleteString(index);
	m_artifacts.erase(m_artifacts.begin() + index);
	if (m_artifacts.size() != 0)
	{
		if (index == m_artifact_list.GetCount())
			index--;
		m_artifact_list.SetCurSel(index);
	}
	else
	{
		m_remove_button.EnableWindow(FALSE);
		m_remove_all_button.EnableWindow(FALSE);
	}
}

VA(0x00452550, 0x113)
void t_artifact_list_dialog::on_remove_all_clicked()
{
	m_artifact_list.ResetContent();
	m_artifacts.clear();
	m_remove_button.EnableWindow(FALSE);
	m_remove_all_button.EnableWindow(FALSE);
}

VA(0x00452670, 0x2f)
void t_artifact_list_dialog::on_selection_changed()
{
	m_remove_button.EnableWindow(m_artifact_list.GetCurSel() != LB_ERR);
}

VA(0x004526a0, 0x163)
int t_artifact_list_dialog::OnVKeyToItem(UINT nKey, CListBox* pListBox, UINT nIndex)
{
	if (m_artifact_list.GetCurSel() != LB_ERR && nKey == VK_DELETE)
	{
		on_remove_clicked();
		return -2; // nothing else to do for the list box
	}
	return CDialog::OnVKeyToItem(nKey, pListBox, nIndex);
}

VA(0x00452810, 0xea)
void t_artifact_list_dialog::fill_list()
{
	t_artifact_vector::const_iterator const end = m_artifacts.end();
	t_artifact_vector::const_iterator       artifact;

	for (artifact = m_artifacts.begin(); artifact != end; ++artifact)
		insert_item(m_artifact_list, (*artifact)->get_name(), 0);
	m_remove_button.EnableWindow(FALSE);
	m_remove_all_button.EnableWindow(m_artifacts.size() != 0);
}
