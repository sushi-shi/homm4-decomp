#include "precompiled.h"

#include "edit_object.h"

#include "editor_layout.h"
#include "editor_random_altar.h"
#include "inventory.h"
#include "link_pane.h"
#include "replace_keywords.h"
#include "skill_properties.h"

namespace
{
	using namespace dialogs;

	class t_altar : public Dialog
	{
	public:
		t_altar(t_editor_random_altar& object, t_edit_adv_object_context const& context)
			: Dialog(IDD_RANDOM_ALTAR_PROPERTIES), m_object(object), m_list(get<CheckList>(IDC_SKILLS)), m_link(object, context)
		{
			editor::translate_dialog(*this);
			setText(replace_keywords(text(), "%type_name", object.get_name()));
			onCheck(IDC_SKILLS, &t_altar::keep_one);
		}

		bool changed = false;

	private:
		t_editor_random_altar& m_object;
		CheckList& m_list;
		editor::t_link_pane m_link;

		void onInit() override
		{
			Dialog::onInit();
			m_list.setColumnWidth(m_list.innerWidth() / 2);
			for (i32 i = k_skill_tactics; i < k_primary_skill_count; ++i)
			{
				i32 row = m_list.add(get_name(t_skill_type(i)));

				m_list.setItemData(row, i);
				m_list.setCheck(row, m_object.is_skill_allowed(t_skill_type(i)));
			}
			keep_one();
			editor::place_panel(*this, IDC_PANE, m_link);
			m_link.focus_choice();
		}

		// The last skill that is checked cannot be taken away.
		void keep_one()
		{
			i32 checked = 0;

			for (i32 row = 0; row < m_list.count(); ++row)
				checked += m_list.check(row);
			for (i32 row = 0; row < m_list.count(); ++row)
				m_list.enableItem(row, checked > 1 || !m_list.check(row));
		}

		void onOK() override
		{
			Dialog::onOK();
			changed = m_link.apply();
			for (i32 row = 0; row < m_list.count(); ++row)
			{
				auto skill = t_skill_type(m_list.itemData(row));
				bool allowed = m_list.check(row) != 0;

				if (allowed == m_object.is_skill_allowed(skill))
					continue;
				m_object.set_skill_allowed(skill, allowed);
				changed = true;
			}
		}
	};
}

bool editor::edit(t_editor_random_altar& altar, t_edit_adv_object_context const& context)
{
	t_altar dialog(altar, context);

	return dialog.run() == IDOK && dialog.changed;
}
