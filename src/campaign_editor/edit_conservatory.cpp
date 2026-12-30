#include "stdafx.h"

#include "edit_conservatory.h"

#include <bitset>

#include "conservatory_spell_counts.h"
#include "constructor_failure.h"
#include "dialog_template_data.h"
#include "editor_conservatory.h"
#include "enum_operators.h"
#include "format_string.h"
#include "linked_object_link_pane.h"
#include "mfc_control_item_insert_failure.h"
#include "owned_ptr.h"
#include "replace_keywords.h"
#include "resource.h"
#include "spell_properties.h"
#include "town_properties.h"

// Evidence: the names of the classes stand in the type information. The names of the functions and
// of the members are ours.
namespace
{
	// The spells of one alignment and one level: those that the building always has, and those
	// from which the game chooses the others. No more spells can be required than the building
	// has, and no fewer can be allowed.
	class t_spells_pane : public CDialog
	{
	public:
		t_spells_pane(CWnd* parent, t_editor_conservatory_base& object);

		// Gives the object what the controls show. True if that changes it.
		bool apply();
		void enable_alignment(bool enable);
		void set_alignment(t_town_type alignment);

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		afx_msg void on_potential_spell_checked();
		afx_msg void on_required_spell_checked();
		afx_msg void on_selection_changed();
		DECLARE_MESSAGE_MAP()

	private:
		void check_spells();
		void fill_alignment_box();
		void fill_level_box();
		void fill_spell_lists();
		VA(0x00519130, 0x30)
		int get_level() const
		{
			int index = m_level_box.GetCurSel();

			return m_level_box.GetItemData(index);
		}
		int  get_potential_spell_count();
		int  get_required_spell_count();
		void update_potential_list();
		void update_potential_spell(int index);
		void update_required_list();
		void update_required_spell(int index);

		t_editor_conservatory_base&             m_object;
		t_dialog_template                       m_dialog_template;
		t_editor_conservatory_base::t_spell_set m_required_spells;
		t_editor_conservatory_base::t_spell_set m_potential_spells;
		CComboBox                               m_alignment_box;
		CComboBox                               m_level_box;
		CCheckListBox                           m_required_list;
		CCheckListBox                           m_potential_list;
	};

	BEGIN_MESSAGE_MAP(t_spells_pane, CDialog)
		ON_CLBN_CHKCHANGE(IDC_POTENTIAL_SPELLS, on_potential_spell_checked)
		ON_CLBN_CHKCHANGE(IDC_REQUIRED_SPELLS, on_required_spell_checked)
		ON_CBN_SELCHANGE(IDC_SPELL_ALIGNMENT, on_selection_changed)
		ON_CBN_SELCHANGE(IDC_SPELL_LEVEL, on_selection_changed)
	END_MESSAGE_MAP()

	class t_conservatory_properties_dialog_base : public CDialog
	{
	public:
		t_conservatory_properties_dialog_base(CWnd* parent, t_editor_conservatory_base& object, UINT id);

		bool is_modified() const
		{
			return m_modified;
		}

	protected:
		virtual BOOL OnInitDialog();
		virtual void OnOK();
		void         set_modified()
		{
			m_modified = true;
		}

		t_owned_ptr<t_spells_pane> m_spells_pane;

	private:
		t_editor_conservatory_base& m_object;
		t_dialog_template           m_dialog_template;
		bool                        m_modified;
	};

	class t_conservatory_properties_dialog : public t_conservatory_properties_dialog_base
	{
	public:
		t_conservatory_properties_dialog(CWnd* parent, t_editor_conservatory& object);

	protected:
		virtual BOOL OnInitDialog();

	private:
		t_editor_conservatory& m_object;
	};

	class t_random_conservatory_properties_dialog : public t_conservatory_properties_dialog_base
	{
	public:
		t_random_conservatory_properties_dialog(CWnd* parent, t_editor_random_conservatory& object,
		                                        t_edit_adv_object_context const& context);

	protected:
		virtual BOOL OnInitDialog();
		virtual void OnOK();

	private:
		t_edit_adv_object_context const&       m_context;
		t_editor_random_conservatory&          m_object;
		t_owned_ptr<t_linked_object_link_pane> m_link_pane;
	};

	VA(0x005178e0, 0x3f)
	void disable_checked_items(CCheckListBox& list)
	{
		int count = list.GetCount();

		for (int i = 0; i < count; i++)
		{
			if (list.GetCheck(i) != BST_UNCHECKED)
				list.Enable(i, FALSE);
		}
	}

	VA(0x00517920, 0x3e)
	void disable_unchecked_items(CCheckListBox& list)
	{
		int count = list.GetCount();

		for (int i = 0; i < count; i++)
		{
			if (list.GetCheck(i) == BST_UNCHECKED)
				list.Enable(i, FALSE);
		}
	}

	VA(0x00517960, 0x33)
	void enable_all_items(CCheckListBox& list)
	{
		int count = list.GetCount();

		for (int i = 0; i < count; i++)
			list.Enable(i);
	}
}

VA(0x005179a0, 0x201)
t_spells_pane::t_spells_pane(CWnd* parent, t_editor_conservatory_base& object)
	: m_object(object)
{
	create_dialog_template(IDD_CONSERVATORY_SPELLS, "spells", m_dialog_template);
	if (!CreateIndirect(m_dialog_template.get(), parent))
	{
		// Retail bug: even the spells pane reports a failure to construct the link pane.
		//
		// Evidence: 0x517b73 and 0x5ca805 both name the exception record at 0x7a7ba0.
		throw t_constructor_failure<t_linked_object_link_pane>();
	}
}

inline bool t_spells_pane::apply()
{
	if (m_required_spells != m_object.get_required_spells() || m_potential_spells != m_object.get_potential_spells())
	{
		m_object.set_required_spells(m_required_spells);
		m_object.set_potential_spells(m_potential_spells);
		return true;
	}
	return false;
}

inline void t_spells_pane::enable_alignment(bool enable)
{
	m_alignment_box.EnableWindow(enable);
}

inline void t_spells_pane::set_alignment(t_town_type alignment)
{
	select_item(m_alignment_box, alignment);
	on_selection_changed();
}

inline int t_spells_pane::get_potential_spell_count()
{
	int result = 0;
	int count = m_potential_list.GetCount();

	for (int i = 0; i < count; i++)
	{
		if (m_potential_spells[m_potential_list.GetItemData(i)])
			result++;
	}
	return result;
}

inline void t_spells_pane::update_potential_list()
{
	if (get_potential_spell_count() == k_conservatory_spell_counts[get_level() - 1])
		disable_checked_items(m_potential_list);
	else
		enable_all_items(m_potential_list);
}

inline void t_spells_pane::update_required_list()
{
	if (get_required_spell_count() == k_conservatory_spell_counts[get_level() - 1])
		disable_unchecked_items(m_required_list);
	else
		enable_all_items(m_required_list);
}

inline void t_spells_pane::update_potential_spell(int index)
{
	t_spell spell = static_cast<t_spell>(m_potential_list.GetItemData(index));

	if (m_potential_list.GetCheck(index) != BST_UNCHECKED)
	{
		if (!m_potential_spells[spell])
		{
			m_potential_spells.set(spell);
			enable_all_items(m_potential_list);
		}
	}
	else if (m_potential_spells[spell])
		m_potential_spells.reset(spell);
}

inline void t_spells_pane::update_required_spell(int index)
{
	t_spell spell = static_cast<t_spell>(m_required_list.GetItemData(index));

	if (m_required_list.GetCheck(index) != BST_UNCHECKED)
	{
		if (!m_required_spells[spell])
			m_required_spells.set(spell);
	}
	else if (m_required_spells[spell])
	{
		m_required_spells.reset(spell);
		enable_all_items(m_required_list);
	}
}

VA(0x00517dc0, 0x55)
void t_spells_pane::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_SPELL_ALIGNMENT, m_alignment_box);
	DDX_Control(pDX, IDC_SPELL_LEVEL, m_level_box);
	DDX_Control(pDX, IDC_REQUIRED_SPELLS, m_required_list);
	DDX_Control(pDX, IDC_POTENTIAL_SPELLS, m_potential_list);
}

VA(0x00517e20, 0x269)
BOOL t_spells_pane::OnInitDialog()
{
	m_required_spells = m_object.get_required_spells();
	m_potential_spells = m_object.get_potential_spells();
	CDialog::OnInitDialog();
	fill_alignment_box();
	fill_level_box();
	fill_spell_lists();
	check_spells();
	update_potential_list();
	update_required_list();
	return TRUE;
}

VA(0x00518090, 0x8c)
int t_spells_pane::get_required_spell_count()
{
	int result = 0;
	int count = m_required_list.GetCount();

	for (int i = 0; i < count; i++)
	{
		if (m_required_spells[m_required_list.GetItemData(i)])
			result++;
	}
	return result;
}

// A spell that is no longer allowed cannot be required.
VA(0x00518120, 0x28d)
void t_spells_pane::on_potential_spell_checked()
{
	int index = m_potential_list.GetCurSel();

	update_potential_spell(index);

	t_spell spell = static_cast<t_spell>(m_potential_list.GetItemData(index));

	if (!m_potential_spells[spell] && m_required_spells[spell])
	{
		index = find_item(m_required_list, spell);
		m_required_list.SetCheck(index, BST_UNCHECKED);
		update_required_spell(index);
	}
	update_potential_list();
}

VA(0x005183b0, 0x287)
void t_spells_pane::on_required_spell_checked()
{
	int index = m_required_list.GetCurSel();

	update_required_spell(index);

	t_spell spell = static_cast<t_spell>(m_required_list.GetItemData(index));

	if (m_required_spells[spell] && !m_potential_spells[spell])
	{
		index = find_item(m_potential_list, spell);
		m_potential_list.SetCheck(index, BST_CHECKED);
		update_potential_spell(index);
	}
	update_required_list();
}

VA(0x00518640, 0x22b)
void t_spells_pane::on_selection_changed()
{
	fill_spell_lists();
	check_spells();
	update_potential_list();
	update_required_list();
}

VA(0x00518870, 0x13e)
void t_spells_pane::fill_spell_lists()
{
	t_town_type alignment = static_cast<t_town_type>(m_alignment_box.GetItemData(m_alignment_box.GetCurSel()));
	int         level = get_level();

	m_required_list.ResetContent();
	m_potential_list.ResetContent();
	for (t_spell spell = k_spell_acid; spell < k_spell_count; enum_incr(spell))
	{
		if (is_teachable(spell) && get_spell_alignment(spell) == alignment && get_spell_level(spell) == level)
		{
			std::string name = get_spell_name(spell);

			insert_item(m_required_list, name, spell);
			insert_item(m_potential_list, name, spell);
		}
	}
}

VA(0x005189b0, 0xa6)
void t_spells_pane::fill_level_box()
{
	for (int level = 1; level <= k_conservatory_level_count; level++)
		insert_item(m_level_box, format_string("%i", level), level);
	select_item(m_level_box, 1);
}

VA(0x00518a60, 0xab)
void t_spells_pane::fill_alignment_box()
{
	for (t_town_type alignment = k_town_life; alignment < k_town_type_count; enum_incr(alignment))
		insert_item(m_alignment_box, get_alignment_name(alignment), alignment);
	m_alignment_box.SetCurSel(0);
}

// FLAGGED FOR CLEANUP (accepted for 100%): the two const references to the flags, which nobody
// needs. The original keeps each flag as a byte in the frame and reads it again for SetCheck. See
// docs/cleanup/levers.editor.md.
VA(0x00518b10, 0xf0)
void t_spells_pane::check_spells()
{
	int count = m_required_list.GetCount();

	for (int i = 0; i < count; i++)
	{
		bool const& is_required = m_required_spells[m_required_list.GetItemData(i)];
		m_required_list.SetCheck(i, is_required);

		bool const& is_potential = m_potential_spells[m_potential_list.GetItemData(i)];
		m_potential_list.SetCheck(i, is_potential);
	}
}

VA(0x00518c00, 0x218)
t_conservatory_properties_dialog_base::t_conservatory_properties_dialog_base(CWnd* parent,
                                                                             t_editor_conservatory_base& object, UINT id)
	: m_object(object)
{
	t_dialog_template_data data(id);

	translate(data, "conservatory_properties");
	data.set_title(replace_keywords(data.get_title(), "%type_name", object.get_name()));
	data.create_template(m_dialog_template);
	InitModalIndirect(m_dialog_template.get(), parent);
}

VA(0x00518ea0, 0x8d)
BOOL t_conservatory_properties_dialog_base::OnInitDialog()
{
	m_modified = false;
	CDialog::OnInitDialog();
	m_spells_pane.reset(new t_spells_pane(this, m_object));
	replace_dlg_item(*this, IDC_CONSERVATORY_SPELLS_PANE, *m_spells_pane);
	return TRUE;
}

VA(0x00518f30, 0x77)
void t_conservatory_properties_dialog_base::OnOK()
{
	CDialog::OnOK();
	if (m_spells_pane->apply())
		set_modified();
}

t_conservatory_properties_dialog::t_conservatory_properties_dialog(CWnd* parent, t_editor_conservatory& object)
	: t_conservatory_properties_dialog_base(parent, object, IDD_CONSERVATORY_PROPERTIES), m_object(object)
{
}

VA(0x00519030, 0xf5)
BOOL t_conservatory_properties_dialog::OnInitDialog()
{
	t_conservatory_properties_dialog_base::OnInitDialog();
	m_spells_pane->set_alignment(m_object.get_alignment());
	m_spells_pane->enable_alignment(false);
	return TRUE;
}

t_random_conservatory_properties_dialog::t_random_conservatory_properties_dialog(
	CWnd* parent, t_editor_random_conservatory& object, t_edit_adv_object_context const& context)
	: t_conservatory_properties_dialog_base(parent, object, IDD_RANDOM_CONSERVATORY_PROPERTIES),
	  m_context(context), m_object(object)
{
}

VA(0x00519200, 0xff)
BOOL t_random_conservatory_properties_dialog::OnInitDialog()
{
	t_conservatory_properties_dialog_base::OnInitDialog();
	m_link_pane.reset(new t_linked_object_link_pane(this, m_object, m_context));
	replace_dlg_item(*this, IDC_CONSERVATORY_LINK_PANE, *m_link_pane);
	return TRUE;
}

VA(0x00519300, 0x6c)
void t_random_conservatory_properties_dialog::OnOK()
{
	t_conservatory_properties_dialog_base::OnOK();
	if (m_link_pane->apply())
		set_modified();
}

VA(0x00519370, 0xaf)
bool edit_conservatory(CWnd* parent, t_editor_conservatory& object, t_edit_adv_object_context const& context)
{
	t_conservatory_properties_dialog dialog(parent, object);

	return dialog.DoModal() == IDOK && dialog.is_modified();
}

VA(0x00519420, 0xe3)
bool edit_conservatory(CWnd* parent, t_editor_random_conservatory& object, t_edit_adv_object_context const& context)
{
	t_random_conservatory_properties_dialog dialog(parent, object, context);

	return dialog.DoModal() == IDOK && dialog.is_modified();
}
