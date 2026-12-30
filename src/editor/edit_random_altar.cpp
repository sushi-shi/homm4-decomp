#include "precompiled.h"

#include "edit_object.h"

#include <string>

#include "editor_layout.h"
#include "editor_random_altar.h"
#include "enum_operators.h"
#include "inventory.h"
#include "linked_object_link_pane.h"
#include "replace_keywords.h"
#include "skill_properties.h"

namespace
{
	using namespace dialogs;

	class t_random_altar_properties_dialog : public Dialog
	{
	public:
		t_random_altar_properties_dialog(t_editor_random_altar& object, t_edit_adv_object_context const& context);

		bool is_modified() const { return m_modified; }

	protected:
		void onInit() override;
		void onOK() override;
		void on_skill_checked();

	private:
		bool m_modified;
		CheckList& m_skill_list;
		editor::t_linked_object_link_pane m_link_pane;
		t_editor_random_altar& m_object;
	};
}

t_random_altar_properties_dialog::t_random_altar_properties_dialog(t_editor_random_altar& object,
                                                                   t_edit_adv_object_context const& context)
	: Dialog(IDD_RANDOM_ALTAR_PROPERTIES), m_modified(false), m_skill_list(get<CheckList>(IDC_SKILLS)),
	  m_link_pane(object, context), m_object(object)
{
	editor::translate_dialog(*this, "altar_properties");
	setText(replace_keywords(text(), "%type_name", m_object.get_name()));
	onCheck(IDC_SKILLS, &t_random_altar_properties_dialog::on_skill_checked);
}

void t_random_altar_properties_dialog::onInit()
{
	Dialog::onInit();
	m_skill_list.setColumnWidth(m_skill_list.innerWidth() / 2);

	for (t_skill_type skill = k_skill_tactics; skill < k_primary_skill_count; enum_incr(skill))
	{
		std::string name = get_name(skill);
		i32 index = m_skill_list.add(name);

		m_skill_list.setItemData(index, skill);
		m_skill_list.setCheck(index, m_object.is_skill_allowed(skill));
	}
	on_skill_checked();

	editor::place_panel(*this, IDC_PANE, m_link_pane);
	m_link_pane.set_focus();
}

void t_random_altar_properties_dialog::onOK()
{
	Dialog::onOK();
	if (m_link_pane.apply())
		m_modified = true;

	i32 count = m_skill_list.count();

	for (i32 i = 0; i < count; i++)
	{
		t_skill_type skill = static_cast<t_skill_type>(m_skill_list.itemData(i));
		bool is_checked = m_skill_list.check(i) != 0;

		if (is_checked != m_object.is_skill_allowed(skill))
		{
			m_modified = true;
			m_object.set_skill_allowed(skill, is_checked);
		}
	}
}

// The last skill that is checked cannot be taken away.
void t_random_altar_properties_dialog::on_skill_checked()
{
	i32 count = m_skill_list.count();
	i32 checked_count = 0;
	i32 i;

	for (i = 0; i < count; i++)
	{
		if (m_skill_list.check(i))
			checked_count++;
	}

	bool is_last = checked_count <= 1;

	for (i = 0; i < count; i++)
	{
		if (is_last && m_skill_list.check(i))
			m_skill_list.enableItem(i, false);
		else
			m_skill_list.enableItem(i, true);
	}
}

bool editor::edit(t_editor_random_altar& object, t_edit_adv_object_context const& context)
{
	t_random_altar_properties_dialog dialog(object, context);

	return dialog.run() == IDOK && dialog.is_modified();
}
