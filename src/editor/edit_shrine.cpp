#include "precompiled.h"

#include "edit_object.h"

#include <bitset>

#include "control_items.h"
#include "editor_layout.h"
#include "editor_shrine.h"
#include "enum_operators.h"
#include "inventory.h"
#include "linked_object_link_pane.h"
#include "replace_keywords.h"
#include "spell_properties.h"

namespace
{
	using namespace dialogs;

	// The spells that a hero can learn at a shrine: those of its level, and of its alignment if it has one.
	class t_shrine_properties_dialog_base : public Dialog
	{
	public:
		typedef std::bitset<k_town_might> t_alignment_set; // of the towns with magic

		t_shrine_properties_dialog_base(t_editor_shrine_base& object, t_alignment_set const& alignments, i32 id);

		bool is_modified() const { return m_modified; }

	protected:
		void onInit() override;
		void onOK() override;
		void on_spell_checked();

	private:
		void check_spells();
		void fill_spell_list();

		t_editor_shrine_base& m_object;
		t_alignment_set m_alignments;

	protected:
		bool m_modified = false;

	private:
		t_editor_shrine_base::t_spell_set m_spells;
		CheckList& m_spell_list;
	};

	class t_shrine_properties_dialog : public t_shrine_properties_dialog_base
	{
	public:
		explicit t_shrine_properties_dialog(t_editor_shrine& object);
	};

	class t_random_shrine_properties_dialog : public t_shrine_properties_dialog_base
	{
	public:
		t_random_shrine_properties_dialog(t_editor_random_shrine& object, t_edit_adv_object_context const& context);

	protected:
		void onInit() override;
		void onOK() override;

	private:
		editor::t_linked_object_link_pane m_link_pane;
	};
}

t_shrine_properties_dialog_base::t_shrine_properties_dialog_base(t_editor_shrine_base& object,
                                                                 t_alignment_set const& alignments, i32 id)
	: Dialog(id), m_object(object), m_alignments(alignments), m_spell_list(get<CheckList>(IDC_SPELLS))
{
	editor::translate_dialog(*this, "shrine_properties");
	setText(replace_keywords(text(), "%type_name", object.get_name()));
	onCheck(IDC_SPELLS, &t_shrine_properties_dialog_base::on_spell_checked);
}

void t_shrine_properties_dialog_base::onInit()
{
	m_modified = false;
	m_spells = m_object.get_allowed_spells();
	Dialog::onInit();
	fill_spell_list();
	check_spells();
}

void t_shrine_properties_dialog_base::onOK()
{
	Dialog::onOK();
	m_modified = m_spells != m_object.get_allowed_spells();
	m_object.set_allowed_spells(m_spells);
}

void t_shrine_properties_dialog_base::check_spells()
{
	i32 count = m_spell_list.count();

	for (i32 i = 0; i < count; i++)
		m_spell_list.setCheck(i, m_spells[m_spell_list.itemData(i)]);
}

// The last spell of an alignment cannot be taken away.
void t_shrine_properties_dialog_base::on_spell_checked()
{
	i32 index = m_spell_list.selected();
	bool is_checked = m_spell_list.check(index) != 0;
	t_spell spell = static_cast<t_spell>(m_spell_list.itemData(index));

	if (!is_checked && m_spells[spell])
	{
		t_town_type alignment = get_spell_alignment(spell);
		i32 level = m_object.get_spell_level();

		for (t_spell other = k_spell_acid; ; enum_incr(other))
		{
			if (other == spell)
				continue;
			if (other >= k_spell_count)
			{
				is_checked = true;
				m_spell_list.setCheck(index, 1);
				break;
			}

			if (get_spell_alignment(other) == alignment && get_spell_level(other) == level && is_teachable(other)
			    && m_spells[other])
				break;
		}
	}
	m_spells.set(spell, is_checked);
}

void t_shrine_properties_dialog_base::fill_spell_list()
{
	i32 level = m_object.get_spell_level();

	for (t_spell spell = k_spell_acid; spell < k_spell_count; enum_incr(spell))
	{
		t_town_type alignment = get_spell_alignment(spell);

		// The set has no place for an alignment without magic.
		if (alignment < k_town_life || alignment >= k_town_might)
			continue;
		if (get_spell_level(spell) == level && m_alignments[alignment] && is_teachable(spell))
			editor::insert_item(m_spell_list, get_spell_name(spell), spell);
	}
}

t_shrine_properties_dialog::t_shrine_properties_dialog(t_editor_shrine& object)
	: t_shrine_properties_dialog_base(object, t_alignment_set(1) << object.get_alignment(), IDD_SHRINE_PROPERTIES)
{
}

t_random_shrine_properties_dialog::t_random_shrine_properties_dialog(t_editor_random_shrine& object,
                                                                     t_edit_adv_object_context const& context)
	: t_shrine_properties_dialog_base(object, ~t_alignment_set(), IDD_RANDOM_SHRINE_PROPERTIES), m_link_pane(object, context)
{
}

void t_random_shrine_properties_dialog::onInit()
{
	t_shrine_properties_dialog_base::onInit();
	editor::place_panel(*this, IDC_PANE, m_link_pane);
}

void t_random_shrine_properties_dialog::onOK()
{
	t_shrine_properties_dialog_base::onOK();
	if (m_link_pane.apply())
		m_modified = true;
}

namespace editor
{
	bool edit(t_editor_shrine& object, t_edit_adv_object_context const&)
	{
		t_shrine_properties_dialog dialog(object);

		return dialog.run() == IDOK && dialog.is_modified();
	}

	bool edit(t_editor_random_shrine& object, t_edit_adv_object_context const& context)
	{
		t_random_shrine_properties_dialog dialog(object, context);

		return dialog.run() == IDOK && dialog.is_modified();
	}
}
