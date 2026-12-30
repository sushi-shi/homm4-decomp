#include "precompiled.h"

#include "edit_object.h"

#include <bitset>
#include <string>

#include "conservatory_spell_counts.h"
#include "control_items.h"
#include "editor_conservatory.h"
#include "editor_layout.h"
#include "enum_operators.h"
#include "format_string.h"
#include "inventory.h"
#include "linked_object_link_pane.h"
#include "replace_keywords.h"
#include "spell_properties.h"
#include "town_properties.h"

namespace
{
	using namespace dialogs;
	using editor::find_item;
	using editor::insert_item;
	using editor::select_item;

	// The spells of one alignment and one level: those that the building always has, and those from which the game chooses
	// the others. No more spells can be required than the building has, and no fewer can be allowed.
	class t_spells_pane : public Dialog
	{
	public:
		explicit t_spells_pane(t_editor_conservatory_base& object);

		// Gives the object what the controls show. True if that changes it.
		bool apply();
		void enable_alignment(bool enable);
		void set_alignment(t_town_type alignment);

	protected:
		void onInit() override;
		void on_potential_spell_checked();
		void on_required_spell_checked();
		void on_selection_changed();

	private:
		void check_spells();
		void fill_alignment_box();
		void fill_level_box();
		void fill_spell_lists();
		i32 get_level() const
		{
			i32 index = m_level_box.selected();

			return i32(m_level_box.itemData(index));
		}
		i32 get_potential_spell_count();
		i32 get_required_spell_count();
		void update_potential_list();
		void update_potential_spell(i32 index);
		void update_required_list();
		void update_required_spell(i32 index);

		t_editor_conservatory_base& m_object;
		t_editor_conservatory_base::t_spell_set m_required_spells;
		t_editor_conservatory_base::t_spell_set m_potential_spells;
		Combo& m_alignment_box;
		Combo& m_level_box;
		CheckList& m_required_list;
		CheckList& m_potential_list;
	};

	class t_conservatory_properties_dialog_base : public Dialog
	{
	public:
		t_conservatory_properties_dialog_base(t_editor_conservatory_base& object, i32 id);

		bool is_modified() const { return m_modified; }

	protected:
		void onInit() override;
		void onOK() override;
		void set_modified() { m_modified = true; }

		t_spells_pane m_spells_pane;

	private:
		bool m_modified = false;
	};

	class t_conservatory_properties_dialog : public t_conservatory_properties_dialog_base
	{
	public:
		explicit t_conservatory_properties_dialog(t_editor_conservatory& object);

	protected:
		void onInit() override;

	private:
		t_editor_conservatory& m_object;
	};

	class t_random_conservatory_properties_dialog : public t_conservatory_properties_dialog_base
	{
	public:
		t_random_conservatory_properties_dialog(t_editor_random_conservatory& object, t_edit_adv_object_context const& context);

	protected:
		void onInit() override;
		void onOK() override;

	private:
		editor::t_linked_object_link_pane m_link_pane;
	};

	void disable_checked_items(CheckList& list)
	{
		i32 count = list.count();

		for (i32 i = 0; i < count; i++)
		{
			if (list.check(i))
				list.enableItem(i, false);
		}
	}

	void disable_unchecked_items(CheckList& list)
	{
		i32 count = list.count();

		for (i32 i = 0; i < count; i++)
		{
			if (!list.check(i))
				list.enableItem(i, false);
		}
	}

	void enable_all_items(CheckList& list)
	{
		i32 count = list.count();

		for (i32 i = 0; i < count; i++)
			list.enableItem(i, true);
	}
}

t_spells_pane::t_spells_pane(t_editor_conservatory_base& object)
	: Dialog(IDD_CONSERVATORY_SPELLS), m_object(object), m_alignment_box(get<Combo>(IDC_SPELL_ALIGNMENT)),
	  m_level_box(get<Combo>(IDC_SPELL_LEVEL)), m_required_list(get<CheckList>(IDC_REQUIRED_SPELLS)),
	  m_potential_list(get<CheckList>(IDC_POTENTIAL_SPELLS))
{
	onCheck(IDC_POTENTIAL_SPELLS, &t_spells_pane::on_potential_spell_checked);
	onCheck(IDC_REQUIRED_SPELLS, &t_spells_pane::on_required_spell_checked);
	onSelect(IDC_SPELL_ALIGNMENT, &t_spells_pane::on_selection_changed);
	onSelect(IDC_SPELL_LEVEL, &t_spells_pane::on_selection_changed);
}

bool t_spells_pane::apply()
{
	if (m_required_spells != m_object.get_required_spells() || m_potential_spells != m_object.get_potential_spells())
	{
		m_object.set_required_spells(m_required_spells);
		m_object.set_potential_spells(m_potential_spells);
		return true;
	}
	return false;
}

void t_spells_pane::enable_alignment(bool enable)
{
	m_alignment_box.enable(enable);
}

void t_spells_pane::set_alignment(t_town_type alignment)
{
	select_item(m_alignment_box, alignment);
	on_selection_changed();
}

i32 t_spells_pane::get_potential_spell_count()
{
	i32 result = 0;
	i32 count = m_potential_list.count();

	for (i32 i = 0; i < count; i++)
	{
		if (m_potential_spells[m_potential_list.itemData(i)])
			result++;
	}
	return result;
}

void t_spells_pane::update_potential_list()
{
	if (get_potential_spell_count() == k_conservatory_spell_counts[get_level() - 1])
		disable_checked_items(m_potential_list);
	else
		enable_all_items(m_potential_list);
}

void t_spells_pane::update_required_list()
{
	if (get_required_spell_count() == k_conservatory_spell_counts[get_level() - 1])
		disable_unchecked_items(m_required_list);
	else
		enable_all_items(m_required_list);
}

void t_spells_pane::update_potential_spell(i32 index)
{
	t_spell spell = static_cast<t_spell>(m_potential_list.itemData(index));

	if (m_potential_list.check(index))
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

void t_spells_pane::update_required_spell(i32 index)
{
	t_spell spell = static_cast<t_spell>(m_required_list.itemData(index));

	if (m_required_list.check(index))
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

void t_spells_pane::onInit()
{
	m_required_spells = m_object.get_required_spells();
	m_potential_spells = m_object.get_potential_spells();
	Dialog::onInit();
	fill_alignment_box();
	fill_level_box();
	fill_spell_lists();
	check_spells();
	update_potential_list();
	update_required_list();
}

i32 t_spells_pane::get_required_spell_count()
{
	i32 result = 0;
	i32 count = m_required_list.count();

	for (i32 i = 0; i < count; i++)
	{
		if (m_required_spells[m_required_list.itemData(i)])
			result++;
	}
	return result;
}

// A spell that is no longer allowed cannot be required.
void t_spells_pane::on_potential_spell_checked()
{
	i32 index = m_potential_list.selected();

	update_potential_spell(index);

	t_spell spell = static_cast<t_spell>(m_potential_list.itemData(index));

	if (!m_potential_spells[spell] && m_required_spells[spell])
	{
		index = find_item(m_required_list, spell);
		m_required_list.setCheck(index, 0);
		update_required_spell(index);
	}
	update_potential_list();
}

void t_spells_pane::on_required_spell_checked()
{
	i32 index = m_required_list.selected();

	update_required_spell(index);

	t_spell spell = static_cast<t_spell>(m_required_list.itemData(index));

	if (m_required_spells[spell] && !m_potential_spells[spell])
	{
		index = find_item(m_potential_list, spell);
		m_potential_list.setCheck(index, 1);
		update_potential_spell(index);
	}
	update_required_list();
}

void t_spells_pane::on_selection_changed()
{
	fill_spell_lists();
	check_spells();
	update_potential_list();
	update_required_list();
}

void t_spells_pane::fill_spell_lists()
{
	t_town_type alignment = static_cast<t_town_type>(m_alignment_box.itemData(m_alignment_box.selected()));
	i32 level = get_level();

	m_required_list.clear();
	m_potential_list.clear();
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

void t_spells_pane::fill_level_box()
{
	for (i32 level = 1; level <= k_conservatory_level_count; level++)
		insert_item(m_level_box, format_string("%i", level), level);
	select_item(m_level_box, 1);
}

void t_spells_pane::fill_alignment_box()
{
	for (t_town_type alignment = k_town_life; alignment < k_town_type_count; enum_incr(alignment))
		insert_item(m_alignment_box, get_alignment_name(alignment), alignment);
	m_alignment_box.select(0);
}

void t_spells_pane::check_spells()
{
	i32 count = m_required_list.count();

	for (i32 i = 0; i < count; i++)
	{
		m_required_list.setCheck(i, m_required_spells[m_required_list.itemData(i)]);
		m_potential_list.setCheck(i, m_potential_spells[m_potential_list.itemData(i)]);
	}
}

t_conservatory_properties_dialog_base::t_conservatory_properties_dialog_base(t_editor_conservatory_base& object, i32 id)
	: Dialog(id), m_spells_pane(object)
{
	editor::translate_dialog(*this, "conservatory_properties");
	setText(replace_keywords(text(), "%type_name", object.get_name()));
}

void t_conservatory_properties_dialog_base::onInit()
{
	m_modified = false;
	Dialog::onInit();
	editor::place_panel(*this, IDC_CONSERVATORY_SPELLS_PANE, m_spells_pane);
}

void t_conservatory_properties_dialog_base::onOK()
{
	Dialog::onOK();
	if (m_spells_pane.apply())
		set_modified();
}

t_conservatory_properties_dialog::t_conservatory_properties_dialog(t_editor_conservatory& object)
	: t_conservatory_properties_dialog_base(object, IDD_CONSERVATORY_PROPERTIES), m_object(object)
{
}

void t_conservatory_properties_dialog::onInit()
{
	t_conservatory_properties_dialog_base::onInit();
	m_spells_pane.set_alignment(m_object.get_alignment());
	m_spells_pane.enable_alignment(false);
}

t_random_conservatory_properties_dialog::t_random_conservatory_properties_dialog(t_editor_random_conservatory& object,
                                                                                 t_edit_adv_object_context const& context)
	: t_conservatory_properties_dialog_base(object, IDD_RANDOM_CONSERVATORY_PROPERTIES), m_link_pane(object, context)
{
}

void t_random_conservatory_properties_dialog::onInit()
{
	t_conservatory_properties_dialog_base::onInit();
	editor::place_panel(*this, IDC_CONSERVATORY_LINK_PANE, m_link_pane);
}

void t_random_conservatory_properties_dialog::onOK()
{
	t_conservatory_properties_dialog_base::onOK();
	if (m_link_pane.apply())
		set_modified();
}

namespace editor
{
	bool edit(t_editor_conservatory& object, t_edit_adv_object_context const&)
	{
		t_conservatory_properties_dialog dialog(object);

		return dialog.run() == IDOK && dialog.is_modified();
	}

	bool edit(t_editor_random_conservatory& object, t_edit_adv_object_context const& context)
	{
		t_random_conservatory_properties_dialog dialog(object, context);

		return dialog.run() == IDOK && dialog.is_modified();
	}
}
