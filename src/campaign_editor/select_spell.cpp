#include "stdafx.h"

#include "select_spell.h"

#include "dialog_template_data.h"
#include "enum_operators.h"
#include "mfc_control_item_insert_failure.h"
#include "resource.h"
#include "spell_properties.h"

namespace
{
	// Evidence: the class's name stands in the type information. The names of the members are ours.
	class t_select_spell_dialog : public CDialog
	{
	public:
		t_select_spell_dialog(CWnd* parent, t_spell& spell, std::bitset<k_spell_count> const& allowed_spells);

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();
		afx_msg void on_spell_double_clicked();
		DECLARE_MESSAGE_MAP()

	private:
		void fill_spell_list();

		std::bitset<k_spell_count> const& m_allowed_spells;
		t_spell&                          m_spell;
		t_dialog_template                 m_dialog_template;
		CListBox                          m_spell_list;
	};

	BEGIN_MESSAGE_MAP(t_select_spell_dialog, CDialog)
		ON_LBN_DBLCLK(IDC_SPELLS, on_spell_double_clicked)
	END_MESSAGE_MAP()
}

VA(0x0062ba90, 0x123)
t_select_spell_dialog::t_select_spell_dialog(CWnd* parent, t_spell& spell,
                                             std::bitset<k_spell_count> const& allowed_spells)
	: m_allowed_spells(allowed_spells), m_spell(spell)
{
	create_dialog_template(IDD_SELECT_SPELL, "select_spell", m_dialog_template);
	InitModalIndirect(m_dialog_template.get(), parent);
}

VA(0x0062bc40, 0x16)
void t_select_spell_dialog::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_SPELLS, m_spell_list);
}

VA(0x0062bc60, 0x16)
BOOL t_select_spell_dialog::OnInitDialog()
{
	CDialog::OnInitDialog();
	fill_spell_list();
	return TRUE;
}

VA(0x0062bc80, 0x3a)
void t_select_spell_dialog::OnOK()
{
	CDialog::OnOK();
	m_spell = static_cast<t_spell>(m_spell_list.GetItemData(m_spell_list.GetCurSel()));
}

VA(0x0062bcc0, 0x8)
void t_select_spell_dialog::on_spell_double_clicked()
{
	OnOK();
}

VA(0x0062bcd0, 0x15e)
void t_select_spell_dialog::fill_spell_list()
{
	for (t_spell spell = k_spell_acid; spell < k_spell_count; enum_incr(spell))
		if (is_teachable(spell) && m_allowed_spells[spell])
			insert_item(m_spell_list, get_spell_name(spell), spell);
	if (m_spell == k_spell_none)
		m_spell_list.SetCurSel(0);
	else
		select_item(m_spell_list, m_spell);
}

VA(0x0062be30, 0x98)
bool select_spell(CWnd* parent, t_spell& spell, std::bitset<k_spell_count> const& allowed_spells)
{
	t_select_spell_dialog dialog(parent, spell, allowed_spells);

	return dialog.DoModal() == IDOK;
}
