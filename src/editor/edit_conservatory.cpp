#include "precompiled.h"

#include "edit_object.h"

#include <string>

#include "conservatory_spell_counts.h"
#include "editor_conservatory.h"
#include "editor_layout.h"
#include "inventory.h"
#include "link_pane.h"
#include "replace_keywords.h"
#include "spell_properties.h"
#include "town_properties.h"

namespace
{
	using namespace dialogs;

	void enable_all_items(CheckList& list)
	{
		for (i32 row = 0; row < list.count(); ++row)
			list.enableItem(row, true);
	}

	// Those that are checked, or those that are not.
	void disable_items(CheckList& list, bool checked)
	{
		for (i32 row = 0; row < list.count(); ++row)
			if ((list.check(row) != 0) == checked)
				list.enableItem(row, false);
	}

	// The spells of one alignment and one level: those that the building always has, and those from which the game chooses
	// the others. No more spells can be required than the building has, and no fewer can be allowed.
	class t_spells_pane : public Dialog
	{
	public:
		explicit t_spells_pane(t_editor_conservatory_base& object)
			: Dialog(IDD_CONSERVATORY_SPELLS), m_object(object), m_required(object.get_required_spells()),
			  m_potential(object.get_potential_spells()), m_alignments(get<Combo>(IDC_SPELL_ALIGNMENT)),
			  m_levels(get<Combo>(IDC_SPELL_LEVEL)), m_required_list(get<CheckList>(IDC_REQUIRED_SPELLS)),
			  m_potential_list(get<CheckList>(IDC_POTENTIAL_SPELLS))
		{
			onSelect(IDC_SPELL_ALIGNMENT, &t_spells_pane::fill_lists);
			onSelect(IDC_SPELL_LEVEL, &t_spells_pane::fill_lists);
			onCheck(IDC_REQUIRED_SPELLS, &t_spells_pane::check_required);
			onCheck(IDC_POTENTIAL_SPELLS, &t_spells_pane::check_potential);
		}

		// Gives the object what the controls show. True if that changes it.
		bool apply()
		{
			if (m_required == m_object.get_required_spells() && m_potential == m_object.get_potential_spells())
				return false;
			m_object.set_required_spells(m_required);
			m_object.set_potential_spells(m_potential);
			return true;
		}

		void fix_alignment(t_town_type alignment)
		{
			m_alignments.select(m_alignments.itemWith(alignment));
			fill_lists();
			m_alignments.enable(false);
		}

	private:
		using t_spell_set = t_editor_conservatory_base::t_spell_set;

		t_editor_conservatory_base& m_object;
		t_spell_set m_required;
		t_spell_set m_potential;
		Combo& m_alignments;
		Combo& m_levels;
		CheckList& m_required_list;
		CheckList& m_potential_list;

		void onInit() override
		{
			for (i32 i = k_town_life; i < k_town_type_count; ++i)
				m_alignments.setItemData(m_alignments.add(get_alignment_name(t_town_type(i))), i);
			m_alignments.select(0);
			for (i32 level = 1; level <= k_conservatory_level_count; ++level)
				m_levels.setItemData(m_levels.add(std::to_string(level)), level);
			m_levels.select(0);
			fill_lists();
		}

		void fill_lists()
		{
			m_required_list.clear();
			m_potential_list.clear();
			for (i32 i = k_spell_acid; i < k_spell_count; ++i)
			{
				auto spell = t_spell(i);

				if (!is_teachable(spell) || get_spell_alignment(spell) != m_alignments.itemData(m_alignments.selected())
				    || get_spell_level(spell) != m_levels.itemData(m_levels.selected()))
					continue;
				add(m_required_list, spell, m_required[spell]);
				add(m_potential_list, spell, m_potential[spell]);
			}
			limit_potential();
			limit_required();
		}

		static void add(CheckList& list, t_spell spell, bool checked)
		{
			i32 row = list.add(get_spell_name(spell));

			list.setItemData(row, spell);
			list.setCheck(row, checked);
		}

		// How many spells of the list are in the set, and whether that is the number that the building has.
		bool is_full(CheckList const& list, t_spell_set const& spells) const
		{
			i32 count = 0;

			for (i32 row = 0; row < list.count(); ++row)
				count += spells[list.itemData(row)];
			return count == k_conservatory_spell_counts[m_levels.itemData(m_levels.selected()) - 1];
		}

		void limit_potential()
		{
			if (is_full(m_potential_list, m_potential))
				disable_items(m_potential_list, true);
			else
				enable_all_items(m_potential_list);
		}

		void limit_required()
		{
			if (is_full(m_required_list, m_required))
				disable_items(m_required_list, false);
			else
				enable_all_items(m_required_list);
		}

		void take_potential(i32 row)
		{
			auto spell = m_potential_list.itemData(row);
			bool checked = m_potential_list.check(row) != 0;

			if (checked && !m_potential[spell])
				enable_all_items(m_potential_list);
			m_potential[spell] = checked;
		}

		void take_required(i32 row)
		{
			auto spell = m_required_list.itemData(row);
			bool checked = m_required_list.check(row) != 0;

			if (!checked && m_required[spell])
				enable_all_items(m_required_list);
			m_required[spell] = checked;
		}

		// A spell that is no longer allowed cannot be required.
		void check_potential()
		{
			i32 row = m_potential_list.selected();
			auto spell = m_potential_list.itemData(row);

			take_potential(row);
			if (!m_potential[spell] && m_required[spell])
			{
				row = m_required_list.itemWith(spell);
				m_required_list.setCheck(row, 0);
				take_required(row);
			}
			limit_potential();
		}

		void check_required()
		{
			i32 row = m_required_list.selected();
			auto spell = m_required_list.itemData(row);

			take_required(row);
			if (m_required[spell] && !m_potential[spell])
			{
				row = m_potential_list.itemWith(spell);
				m_potential_list.setCheck(row, 1);
				take_potential(row);
			}
			limit_required();
		}
	};

	class t_conservatory : public Dialog
	{
	public:
		t_conservatory(i32 id, t_editor_conservatory_base& object) : Dialog(id), m_spells(object)
		{
			editor::translate_dialog(*this);
			setText(replace_keywords(text(), "%type_name", object.get_name()));
		}

		bool changed = false;

	protected:
		void onInit() override { editor::place_panel(*this, IDC_CONSERVATORY_SPELLS_PANE, m_spells); }

		void onOK() override
		{
			Dialog::onOK();
			changed = m_spells.apply();
		}

		t_spells_pane m_spells;
	};

	class t_fixed_conservatory : public t_conservatory
	{
	public:
		explicit t_fixed_conservatory(t_editor_conservatory& object)
			: t_conservatory(IDD_CONSERVATORY_PROPERTIES, object), m_alignment(object.get_alignment())
		{
		}

	private:
		t_town_type m_alignment;

		void onInit() override
		{
			t_conservatory::onInit();
			m_spells.fix_alignment(m_alignment);
		}
	};

	class t_random_conservatory : public t_conservatory
	{
	public:
		t_random_conservatory(t_editor_random_conservatory& object, t_edit_adv_object_context const& context)
			: t_conservatory(IDD_RANDOM_CONSERVATORY_PROPERTIES, object), m_link(object, context)
		{
		}

	private:
		editor::t_link_pane m_link;

		void onInit() override
		{
			t_conservatory::onInit();
			editor::place_panel(*this, IDC_CONSERVATORY_LINK_PANE, m_link);
		}

		void onOK() override
		{
			t_conservatory::onOK();
			changed |= m_link.apply();
		}
	};
}

namespace editor
{
	bool edit(t_editor_conservatory& conservatory, t_edit_adv_object_context const&)
	{
		t_fixed_conservatory dialog(conservatory);

		return dialog.run() == IDOK && dialog.changed;
	}

	bool edit(t_editor_random_conservatory& conservatory, t_edit_adv_object_context const& context)
	{
		t_random_conservatory dialog(conservatory, context);

		return dialog.run() == IDOK && dialog.changed;
	}
}
