#include "stdafx.h"

#include "create_editor_artifact.h"

#include <bitset>
#include <stdlib.h>

#include "artifact_properties.h"
#include "artifact_slot.h"
#include "campaign_editor_strings.h"
#include "dialog_template_data.h"
#include "enum_operators.h"
#include "format_string.h"
#include "mfc_control_item_insert_failure.h"
#include "resource.h"
#include "select_spell.h"

// Evidence: the names of the four classes stand in the type information, those
// of the members are ours.
namespace
{
	// Asks for what the new artifact needs beside its type.
	class t_artifact_setup_func : private t_editor_artifact_visitor
	{
	public:
		t_artifact_setup_func(CWnd* parent)
			: m_parent(parent)
		{
		}

		bool operator()(t_editor_artifact& artifact)
		{
			m_result = false;
			artifact.accept(*this);
			return m_result;
		}

		virtual void visit(t_editor_simple_artifact& artifact);
		virtual void visit(t_editor_spell_artifact& artifact);

	private:
		CWnd* m_parent;
		bool  m_result;
	};

	class t_artifact_get_spell_type_func : private t_editor_artifact_visitor
	{
	public:
		t_spell operator()(t_editor_artifact const& artifact)
		{
			m_spell = k_spell_none;
			artifact.accept(*this);
			return m_spell;
		}

		virtual void visit(t_editor_spell_artifact const& artifact);

	private:
		t_spell m_spell;
	};

	class t_artifact_set_spell_type_func : private t_editor_artifact_visitor
	{
	public:
		void operator()(t_editor_artifact& artifact, t_spell spell)
		{
			m_spell = spell;
			artifact.accept(*this);
		}

		virtual void visit(t_editor_spell_artifact& artifact);

	private:
		t_spell m_spell;
	};

	class t_artifact_dialog : public CDialog
	{
	public:
		// The amount may be null. Then the dialog does not ask for a number.
		t_artifact_dialog(CWnd* parent, std::auto_ptr<t_editor_artifact>& artifact, t_artifact_slot slot,
		                  bool one_handed_only, t_artifact_type selected_type, int* amount, bool is_edit);

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();
		afx_msg void on_artifact_double_clicked();
		afx_msg void on_changed();
		DECLARE_MESSAGE_MAP()

	private:
		void enable_controls();
		void fill_list();

		int*                              m_amount;
		std::auto_ptr<t_editor_artifact>& m_artifact;
		t_artifact_slot                   m_slot;
		bool                              m_one_handed_only;
		t_artifact_type                   m_selected_type;
		t_dialog_template                 m_dialog_template;
		CStatic                           m_amount_label;
		CEdit                             m_amount_edit;
		CListBox                          m_artifact_list;
		CButton                           m_ok_button;
	};
}

VA(0x00499010, 0x7)
void t_artifact_setup_func::visit(t_editor_simple_artifact& artifact)
{
	m_result = true;
}

VA(0x00499020, 0x94)
void t_artifact_setup_func::visit(t_editor_spell_artifact& artifact)
{
	t_spell spell = artifact.get_spell();

	m_result = select_spell(m_parent, spell, ~std::bitset<k_spell_count>());
	if (m_result)
		artifact.set_spell(spell);
}

VA(0x004990c0, 0xd)
void t_artifact_get_spell_type_func::visit(t_editor_spell_artifact const& artifact)
{
	m_spell = artifact.get_spell();
}

VA(0x004990d0, 0xd)
void t_artifact_set_spell_type_func::visit(t_editor_spell_artifact& artifact)
{
	artifact.set_spell(m_spell);
}

BEGIN_MESSAGE_MAP(t_artifact_dialog, CDialog)
	ON_LBN_DBLCLK(IDC_ARTIFACT_LIST, on_artifact_double_clicked)
	ON_LBN_SELCHANGE(IDC_ARTIFACT_LIST, on_changed)
	ON_EN_CHANGE(IDC_CREATE_ARTIFACT_AMOUNT, on_changed)
END_MESSAGE_MAP()

VA(0x004990f0, 0x1a5)
t_artifact_dialog::t_artifact_dialog(CWnd* parent, std::auto_ptr<t_editor_artifact>& artifact, t_artifact_slot slot,
                                     bool one_handed_only, t_artifact_type selected_type, int* amount, bool is_edit)
	: m_amount(amount),
	  m_artifact(artifact),
	  m_slot(slot),
	  m_one_handed_only(one_handed_only),
	  m_selected_type(selected_type)
{
	t_dialog_template_data data(IDD_CREATE_ARTIFACT);

	translate(data, "create_artifact");
	if (is_edit)
		data.set_title(k_artifact_dialog_edit_title_str);
	data.create_template(m_dialog_template);
	InitModalIndirect(m_dialog_template.get(), parent);
}

VA(0x00499370, 0x4f)
void t_artifact_dialog::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_CREATE_ARTIFACT_AMOUNT_LABEL, m_amount_label);
	DDX_Control(pDX, IDC_CREATE_ARTIFACT_AMOUNT, m_amount_edit);
	DDX_Control(pDX, IDC_ARTIFACT_LIST, m_artifact_list);
	DDX_Control(pDX, IDOK, m_ok_button);
}

VA(0x004993c0, 0xb5)
void t_artifact_dialog::enable_controls()
{
	bool can_accept = m_artifact_list.GetCurSel() != LB_ERR;

	if (can_accept && m_amount != NULL)
	{
		CString text;

		m_amount_edit.GetWindowText(text);
		if (atol(text) <= 0)
			can_accept = false;
	}
	m_ok_button.EnableWindow(can_accept);
}

VA(0x00499480, 0x1a6)
BOOL t_artifact_dialog::OnInitDialog()
{
	CDialog::OnInitDialog();
	fill_list();
	enable_controls();
	if (m_amount != NULL)
	{
		m_amount_label.ShowWindow(SW_SHOW);
		m_amount_edit.ShowWindow(SW_SHOW);

		std::string text = format_string("%d", *m_amount);

		m_amount_edit.SetWindowText(text.c_str());
	}
	else
	{
		// The list takes the place of the number as well.
		CRect amount_rect;
		CRect list_rect;

		m_amount_edit.GetWindowRect(&amount_rect);
		ScreenToClient(&amount_rect);
		m_artifact_list.GetWindowRect(&list_rect);
		ScreenToClient(&list_rect);
		list_rect |= amount_rect;
		m_artifact_list.MoveWindow(&list_rect);
	}
	return TRUE;
}

VA(0x00499630, 0x1f0)
void t_artifact_dialog::OnOK()
{
	int amount;

	if (m_amount != NULL)
	{
		CString text;

		m_amount_edit.GetWindowText(text);
		amount = atol(text);
		if (amount <= 0)
			return;
	}

	t_artifact_type                  type = static_cast<t_artifact_type>(m_artifact_list.GetItemData(m_artifact_list.GetCurSel()));
	std::auto_ptr<t_editor_artifact> artifact = create_artifact(type);

	if (m_artifact.get() != NULL)
	{
		t_artifact_get_spell_type_func get_spell_type;
		t_artifact_set_spell_type_func set_spell_type;

		set_spell_type(*artifact, get_spell_type(*m_artifact));
	}

	t_artifact_setup_func setup(this);

	if (!setup(*artifact))
		return;
	CDialog::OnOK();
	m_artifact = artifact;
	if (m_amount != NULL)
		*m_amount = amount;
}

VA(0x00499820, 0x5)
void t_artifact_dialog::on_changed()
{
	enable_controls();
}

VA(0x00499830, 0x2a)
void t_artifact_dialog::on_artifact_double_clicked()
{
	if (m_artifact_list.GetCurSel() != LB_ERR)
		OnOK();
}

VA(0x00499860, 0x1a7)
void t_artifact_dialog::fill_list()
{
	for (t_artifact_type type = k_artifact_adamantine_armor; type < k_artifact_type_count; enum_incr(type))
	{
		if (is_cut(type))
			continue;

		t_artifact_slot slot = get_slot(type);

		if (m_slot != k_artifact_slot_none && !get_hero_slots(slot)[m_slot])
			continue;
		if (m_one_handed_only && slot == k_artifact_slot_both_hands)
			continue;
		insert_item(m_artifact_list, get_artifact_type_name(type), type);
	}
	if (m_selected_type != k_artifact_none)
		select_item(m_artifact_list, m_selected_type);
}

VA(0x00499a10, 0x169)
std::auto_ptr<t_editor_artifact> create_editor_artifact(CWnd* parent, t_artifact_slot slot, bool one_handed_only,
                                                        t_artifact_type selected_type)
{
	std::auto_ptr<t_editor_artifact> result;
	t_artifact_dialog                dialog(parent, result, slot, one_handed_only, selected_type, NULL, false);

	if (dialog.DoModal() != IDOK)
		result = std::auto_ptr<t_editor_artifact>();
	return result;
}

VA(0x00499b80, 0x1de)
std::auto_ptr<t_editor_artifact> create_editor_artifact(CWnd* parent, int& amount)
{
	std::auto_ptr<t_editor_artifact> result;
	int                              new_amount = 1;
	t_artifact_dialog dialog(parent, result, k_artifact_slot_none, false, k_artifact_none, &new_amount, false);

	if (dialog.DoModal() == IDOK)
	{
		amount = new_amount;
		return result;
	}
	else
		return std::auto_ptr<t_editor_artifact>();
}

VA(0x00499d60, 0x208)
bool edit_editor_artifact(CWnd* parent, std::auto_ptr<t_editor_artifact>& artifact, int& amount)
{
	std::auto_ptr<t_editor_artifact> new_artifact;
	int                              new_amount = amount;
	t_artifact_dialog dialog(parent, new_artifact, k_artifact_slot_none, false, artifact->get_type(), &new_amount,
	                         true);

	if (dialog.DoModal() == IDOK)
	{
		amount = new_amount;
		artifact = new_artifact;
		return true;
	}
	return false;
}
