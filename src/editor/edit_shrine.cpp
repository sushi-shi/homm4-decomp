#include "precompiled.h"

#include "edit_object.h"

#include <bitset>

#include "editor_layout.h"
#include "editor_shrine.h"
#include "inventory.h"
#include "link_pane.h"
#include "replace_keywords.h"
#include "spell_properties.h"

namespace
{
	using namespace dialogs;

	// The spells that a hero can learn at a shrine: those of its level, and of its alignment if it has one.
	class t_shrine : public Dialog
	{
	public:
		using t_alignment_set = std::bitset<k_town_might>; // of the towns with magic

		t_shrine(i32 id, t_editor_shrine_base& object, t_alignment_set const& alignments)
			: Dialog(id), m_object(object), m_alignments(alignments), m_spells(object.get_allowed_spells())
		{
			editor::translate_dialog(*this);
			setText(replace_keywords(text(), "%type_name", object.get_name()));
			onCheck(IDC_SPELLS, &t_shrine::check_spell);
		}

		bool changed = false;

	protected:
		void onInit() override
		{
			Dialog::onInit();
			auto& list = get<CheckList>(IDC_SPELLS);

			for (i32 i = k_spell_acid; i < k_spell_count; ++i)
			{
				auto spell = t_spell(i);
				auto alignment = get_spell_alignment(spell);

				if (!is_teachable(spell) || get_spell_level(spell) != m_object.get_spell_level() || alignment < k_town_life
				    || alignment >= k_town_might || !m_alignments[alignment])
					continue;
				i32 row = list.add(get_spell_name(spell));

				list.setItemData(row, spell);
				list.setCheck(row, m_spells[spell]);
			}
		}

		void onOK() override
		{
			Dialog::onOK();
			changed = m_spells != m_object.get_allowed_spells();
			m_object.set_allowed_spells(m_spells);
		}

	private:
		t_editor_shrine_base& m_object;
		t_alignment_set m_alignments;
		t_editor_shrine_base::t_spell_set m_spells;

		// Whether the shrine has another spell of the same alignment.
		bool has_another(t_spell spell) const
		{
			for (i32 i = k_spell_acid; i < k_spell_count; ++i)
			{
				auto other = t_spell(i);

				if (other != spell && m_spells[other] && is_teachable(other)
				    && get_spell_alignment(other) == get_spell_alignment(spell)
				    && get_spell_level(other) == m_object.get_spell_level())
					return true;
			}
			return false;
		}

		// The last spell of an alignment cannot be taken away.
		void check_spell()
		{
			auto& list = get<CheckList>(IDC_SPELLS);
			i32 row = list.selected();
			auto spell = t_spell(list.itemData(row));

			if (!list.check(row) && m_spells[spell] && !has_another(spell))
				list.setCheck(row, 1);
			m_spells.set(spell, list.check(row) != 0);
		}
	};

	class t_random_shrine : public t_shrine
	{
	public:
		t_random_shrine(t_editor_random_shrine& object, t_edit_adv_object_context const& context)
			: t_shrine(IDD_RANDOM_SHRINE_PROPERTIES, object, ~t_alignment_set()), m_link(object, context)
		{
		}

	protected:
		void onInit() override
		{
			t_shrine::onInit();
			editor::place_panel(*this, IDC_PANE, m_link);
		}

		void onOK() override
		{
			t_shrine::onOK();
			changed |= m_link.apply();
		}

	private:
		editor::t_link_pane m_link;
	};
}

namespace editor
{
	bool edit(t_editor_shrine& shrine, t_edit_adv_object_context const&)
	{
		t_shrine dialog(IDD_SHRINE_PROPERTIES, shrine, t_shrine::t_alignment_set(1) << shrine.get_alignment());

		return dialog.run() == IDOK && dialog.changed;
	}

	bool edit(t_editor_random_shrine& shrine, t_edit_adv_object_context const& context)
	{
		t_random_shrine dialog(shrine, context);

		return dialog.run() == IDOK && dialog.changed;
	}
}
