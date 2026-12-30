#include "precompiled.h"

#include "edit_object.h"

#include <string>

#include "adv_object_model.h"
#include "adv_object_type_properties.h"
#include "editor_layout.h"
#include "editor_school_of_magic.h"
#include "enum_operators.h"
#include "skill_properties.h"

namespace
{
	using namespace dialogs;

	// The states of an item, as t_disabled_check_listbox of the original names them.
	enum t_item_state : i32
	{
		k_item_unchecked,
		k_item_checked,
		k_item_disabled
	};

	i32 get_count(CheckList const& list, t_item_state state)
	{
		i32 count = 0;

		for (i32 i = 0; i < list.count(); i++)
		{
			if (list.check(i) == state)
				count++;
		}
		return count;
	}

	// The skills that a school teaches: a crossed-out one never, a checked one always, and the game chooses out of the
	// others.
	class t_school_properties_dialog : public Dialog
	{
	public:
		explicit t_school_properties_dialog(t_editor_school_base& object);

		bool is_modified() const { return m_modified; }

	protected:
		void onInit() override;
		void onOK() override;

	private:
		void enable_skills();

		CheckList& m_skill_list;
		t_editor_school_base& m_object;
		bool m_modified;
	};
}

t_school_properties_dialog::t_school_properties_dialog(t_editor_school_base& object)
	: Dialog(IDD_SCHOOL_PROPERTIES), m_skill_list(get<CheckList>(IDC_SCHOOL_SKILLS)), m_object(object)
{
	m_modified = false;

	t_qualified_adv_object_type const& type = object.get_model().get_qualified_type();
	t_adv_object_type_properties const& type_properties = get_adv_object_type_properties(type.get());
	t_adv_object_major_subtype_properties const& properties = type_properties.get_subtype_properties(type.major_subtype());

	editor::translate_dialog(*this, properties.get_keyword() + "_properties");
	onCheck(IDC_SCHOOL_SKILLS, &t_school_properties_dialog::enable_skills);
}

// A school keeps enough skills to teach, and cannot promise more than it teaches.
void t_school_properties_dialog::enable_skills()
{
	i32 count = m_skill_list.count();
	i32 checked_count = get_count(m_skill_list, k_item_checked);
	i32 disabled_count = get_count(m_skill_list, k_item_disabled);
	i32 i;

	if (checked_count >= m_object.get_maximum_preferred_skills())
	{
		for (i = 0; i < count; i++)
			m_skill_list.enableItem(i, m_skill_list.check(i) == k_item_checked);
	}
	else if (count - disabled_count <= m_object.get_minimum_allowed_skills())
	{
		for (i = 0; i < count; i++)
			m_skill_list.enableItem(i, m_skill_list.check(i) == k_item_disabled);
	}
	else
	{
		for (i = 0; i < count; i++)
			m_skill_list.enableItem(i, true);
	}
}

void t_school_properties_dialog::onOK()
{
	Dialog::onOK();

	t_skill_set allowed_skills;
	t_skill_set preferred_skills;
	i32 count = m_skill_list.count();
	i32 i;

	for (i = 0; i < count; i++)
	{
		t_skill_type skill = static_cast<t_skill_type>(m_skill_list.itemData(i));

		if (m_skill_list.check(i) == k_item_checked)
		{
			allowed_skills[skill] = true;
			preferred_skills[skill] = true;
		}
		else if (m_skill_list.check(i) == k_item_disabled)
		{
			allowed_skills[skill] = false;
			preferred_skills[skill] = false;
		}
		else
		{
			allowed_skills[skill] = true;
			preferred_skills[skill] = false;
		}
	}
	if (allowed_skills != m_object.get_allowed_skills() || preferred_skills != m_object.get_preferred_skills())
		m_modified = true;
	m_object.set_allowed_skills(allowed_skills);
	m_object.set_preferred_skills(preferred_skills);
}

void t_school_properties_dialog::onInit()
{
	Dialog::onInit();
	// The original has pictures of the three signs beside their meanings.
	get<Button>(IDI_CHECK_LISTBOX_DISABLED).setCheck(k_item_disabled);
	get<Button>(IDI_CHECK_LISTBOX_UNCHECKED).setCheck(k_item_unchecked);
	get<Button>(IDI_CHECK_LISTBOX_CHECKED).setCheck(k_item_checked);
	m_skill_list.setColumnWidth(m_skill_list.innerWidth() / 2);

	t_skill_set const& available_skills = m_object.get_default_available_skill_set();
	t_skill_set const& allowed_skills = m_object.get_allowed_skills();
	t_skill_set const& preferred_skills = m_object.get_preferred_skills();

	for (t_skill_type skill = k_skill_tactics; skill < k_skill_type_count; enum_incr(skill))
	{
		if (!available_skills[skill])
			continue;

		std::string name = get_name(skill);
		i32 index = m_skill_list.add(name);

		m_skill_list.setItemData(index, skill);
		if (allowed_skills[skill])
		{
			if (preferred_skills[skill])
				m_skill_list.setCheck(index, k_item_checked);
			else
				m_skill_list.setCheck(index, k_item_unchecked);
		}
		else
			m_skill_list.setCheck(index, k_item_disabled);
	}
	enable_skills();
}

bool editor::edit(t_editor_school_base& object, t_edit_adv_object_context const&)
{
	t_school_properties_dialog dialog(object);

	return dialog.run() == IDOK && dialog.is_modified();
}
