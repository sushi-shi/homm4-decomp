#include "precompiled.h"

#include "edit_object.h"

#include "adv_object_model.h"
#include "adv_object_type_properties.h"
#include "editor_layout.h"
#include "editor_school_of_magic.h"
#include "skill_properties.h"

namespace
{
	using namespace dialogs;

	// The skills that a school teaches: a crossed-out one never, a checked one always, and the game chooses out of the
	// others. The eight kinds of schools have texts of their own.
	class t_school : public Dialog
	{
	public:
		explicit t_school(t_editor_school_base& object)
			: Dialog(IDD_SCHOOL_PROPERTIES), m_object(object), m_list(get<CheckList>(IDC_SCHOOL_SKILLS))
		{
			auto const& type = object.get_model().get_qualified_type();
			auto const& kinds = get_adv_object_type_properties(type.get());

			editor::translate_dialog(*this, kinds.get_subtype_properties(type.major_subtype()).get_keyword() + "_properties");
			onCheck(IDC_SCHOOL_SKILLS, &t_school::enable_skills);
		}

		bool changed = false;

	private:
		enum t_choice : i32 { k_possible, k_preferred, k_excluded };

		t_editor_school_base& m_object;
		CheckList& m_list;

		void onInit() override
		{
			Dialog::onInit();
			// What the three signs mean.
			get<Button>(IDI_CHECK_LISTBOX_DISABLED).setCheck(k_excluded);
			get<Button>(IDI_CHECK_LISTBOX_UNCHECKED).setCheck(k_possible);
			get<Button>(IDI_CHECK_LISTBOX_CHECKED).setCheck(k_preferred);

			m_list.setColumnWidth(m_list.innerWidth() / 2);
			for (i32 i = k_skill_tactics; i < k_skill_type_count; ++i)
			{
				if (!m_object.get_default_available_skill_set()[i])
					continue;
				i32 row = m_list.add(get_name(t_skill_type(i)));

				m_list.setItemData(row, i);
				m_list.setCheck(row, !m_object.get_allowed_skills()[i] ? k_excluded
				                     : m_object.get_preferred_skills()[i] ? k_preferred : k_possible);
			}
			enable_skills();
		}

		i32 count(t_choice choice) const
		{
			i32 result = 0;

			for (i32 row = 0; row < m_list.count(); ++row)
				result += m_list.check(row) == choice;
			return result;
		}

		// A school keeps enough skills to teach, and cannot promise more than it teaches.
		void enable_skills()
		{
			bool const all_preferred = count(k_preferred) >= m_object.get_maximum_preferred_skills();
			bool const none_to_spare = m_list.count() - count(k_excluded) <= m_object.get_minimum_allowed_skills();

			for (i32 row = 0; row < m_list.count(); ++row)
				m_list.enableItem(row, all_preferred ? m_list.check(row) == k_preferred
				                       : !none_to_spare || m_list.check(row) == k_excluded);
		}

		void onOK() override
		{
			t_skill_set allowed;
			t_skill_set preferred;

			Dialog::onOK();
			for (i32 row = 0; row < m_list.count(); ++row)
			{
				allowed[m_list.itemData(row)] = m_list.check(row) != k_excluded;
				preferred[m_list.itemData(row)] = m_list.check(row) == k_preferred;
			}
			changed = allowed != m_object.get_allowed_skills() || preferred != m_object.get_preferred_skills();
			m_object.set_allowed_skills(allowed);
			m_object.set_preferred_skills(preferred);
		}
	};
}

bool editor::edit(t_editor_school_base& school, t_edit_adv_object_context const&)
{
	t_school dialog(school);

	return dialog.run() == IDOK && dialog.changed;
}
