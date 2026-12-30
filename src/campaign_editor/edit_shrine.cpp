#include "stdafx.h"

#include "edit_shrine.h"

#include <bitset>

#include "dialog_template_data.h"
#include "editor_shrine.h"
#include "enum_operators.h"
#include "linked_object_link_pane.h"
#include "mfc_control_item_insert_failure.h"
#include "owned_ptr.h"
#include "replace_keywords.h"
#include "resource.h"
#include "spell_properties.h"

namespace
{
	// The spells that a hero can learn at a shrine: those of its level, and of its
	// alignment if it has one.
	//
	// Evidence: the names of the three classes stand in the type information. The names of the
	// members are ours.
	class t_shrine_properties_dialog_base : public CDialog
	{
	public:
		typedef std::bitset<k_town_might> t_alignment_set; // of the towns with magic

		t_shrine_properties_dialog_base(CWnd* parent, t_editor_shrine_base& object, t_alignment_set const& alignments,
		                                UINT id);

		bool is_modified() const
		{
			return m_modified;
		}

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();
		afx_msg void on_spell_checked();
		DECLARE_MESSAGE_MAP()

	private:
		void check_spells();
		void fill_spell_list();

		t_editor_shrine_base& m_object;
		t_alignment_set       m_alignments;
		t_dialog_template     m_dialog_template;

	protected:
		bool m_modified;

	private:
		t_editor_shrine_base::t_spell_set m_spells;
		CCheckListBox                     m_spell_list;
	};

	class t_shrine_properties_dialog : public t_shrine_properties_dialog_base
	{
	public:
		t_shrine_properties_dialog(CWnd* parent, t_editor_shrine& object);
	};

	class t_random_shrine_properties_dialog : public t_shrine_properties_dialog_base
	{
	public:
		t_random_shrine_properties_dialog(CWnd* parent, t_editor_random_shrine& object,
		                                  t_edit_adv_object_context const& context);

	protected:
		virtual BOOL OnInitDialog();
		virtual void OnOK();

	private:
		t_edit_adv_object_context const&       m_context;
		t_editor_random_shrine&                m_object;
		t_owned_ptr<t_linked_object_link_pane> m_link_pane;
	};

	BEGIN_MESSAGE_MAP(t_shrine_properties_dialog_base, CDialog)
		ON_CLBN_CHKCHANGE(IDC_SPELLS, on_spell_checked)
	END_MESSAGE_MAP()
}

VA(0x00531ed0, 0x251)
t_shrine_properties_dialog_base::t_shrine_properties_dialog_base(CWnd* parent, t_editor_shrine_base& object,
                                                                 t_alignment_set const& alignments, UINT id)
	: m_object(object), m_alignments(alignments)
{
	t_dialog_template_data data(id);

	translate(data, "shrine_properties");
	data.set_title(replace_keywords(data.get_title(), "%type_name", object.get_name()));
	data.create_template(m_dialog_template);
	InitModalIndirect(m_dialog_template.get(), parent);
}

VA(0x005321b0, 0x19)
void t_shrine_properties_dialog_base::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_SPELLS, m_spell_list);
}

VA(0x005321d0, 0xad)
BOOL t_shrine_properties_dialog_base::OnInitDialog()
{
	m_modified = false;
	m_spells = m_object.get_allowed_spells();
	CDialog::OnInitDialog();
	fill_spell_list();
	check_spells();
	return TRUE;
}

VA(0x00532280, 0x4f)
void t_shrine_properties_dialog_base::OnOK()
{
	CDialog::OnOK();
	m_modified = m_spells != m_object.get_allowed_spells();
	m_object.set_allowed_spells(m_spells);
}

VA(0x005322d0, 0x7f)
void t_shrine_properties_dialog_base::check_spells()
{
	int count = m_spell_list.GetCount();

	for (int i = 0; i < count; i++)
		m_spell_list.SetCheck(i, m_spells[m_spell_list.GetItemData(i)]);
}

// The last spell of an alignment cannot be taken away.
VA(0x00532350, 0x172)
void t_shrine_properties_dialog_base::on_spell_checked()
{
	int     index = m_spell_list.GetCurSel();
	bool    is_checked = m_spell_list.GetCheck(index) != BST_UNCHECKED;
	t_spell spell = static_cast<t_spell>(m_spell_list.GetItemData(index));

	if (!is_checked && m_spells[spell])
	{
		t_town_type alignment = get_spell_alignment(spell);
		int         level = m_object.get_spell_level();

		for (t_spell other = k_spell_acid; ; enum_incr(other))
		{
			if (other == spell)
				continue;
			if (other >= k_spell_count)
			{
				is_checked = true;
				m_spell_list.SetCheck(index, BST_CHECKED);
				break;
			}

			if (get_spell_alignment(other) == alignment && get_spell_level(other) == level && is_teachable(other) &&
			    m_spells[other])
				break;
		}
	}
	m_spells.set(spell, is_checked);
}

VA(0x005324d0, 0x146)
void t_shrine_properties_dialog_base::fill_spell_list()
{
	int level = m_object.get_spell_level();

	for (t_spell spell = k_spell_acid; spell < k_spell_count; enum_incr(spell))
	{
		if (get_spell_level(spell) == level && m_alignments[get_spell_alignment(spell)] && is_teachable(spell))
			insert_item(m_spell_list, get_spell_name(spell), spell);
	}
}

t_shrine_properties_dialog::t_shrine_properties_dialog(CWnd* parent, t_editor_shrine& object)
	: t_shrine_properties_dialog_base(parent, object, t_alignment_set(1) << object.get_alignment(),
	                                  IDD_SHRINE_PROPERTIES)
{
}

t_random_shrine_properties_dialog::t_random_shrine_properties_dialog(CWnd* parent, t_editor_random_shrine& object,
                                  t_edit_adv_object_context const& context)
	: t_shrine_properties_dialog_base(parent, object, ~t_alignment_set(), IDD_RANDOM_SHRINE_PROPERTIES),
	  m_context(context), m_object(object)
{
}

VA(0x00532740, 0x144)
BOOL t_random_shrine_properties_dialog::OnInitDialog()
{
	t_shrine_properties_dialog_base::OnInitDialog();
	m_link_pane.reset(new t_linked_object_link_pane(this, m_object, m_context));
	replace_dlg_item(*this, IDC_PANE, *m_link_pane);
	return TRUE;
}

VA(0x00532890, 0x62)
void t_random_shrine_properties_dialog::OnOK()
{
	t_shrine_properties_dialog_base::OnOK();
	if (m_link_pane->apply())
		m_modified = true;
}

VA(0x00532900, 0x109)
bool edit_shrine(CWnd* parent, t_editor_shrine& object, t_edit_adv_object_context const& context)
{
	t_shrine_properties_dialog dialog(parent, object);

	return dialog.DoModal() == IDOK && dialog.is_modified();
}

VA(0x00532a10, 0xfd)
bool edit_shrine(CWnd* parent, t_editor_random_shrine& object, t_edit_adv_object_context const& context)
{
	t_random_shrine_properties_dialog dialog(parent, object, context);

	return dialog.DoModal() == IDOK && dialog.is_modified();
}
