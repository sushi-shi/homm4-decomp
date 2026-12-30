#include "precompiled.h"

#include "select_skill.h"

#include <string>

#include "campaign_editor_strings.h"
#include "control_items.h"
#include "dialogs/Dialog.h"
#include "editor_layout.h"
#include "enum_operators.h"
#include "replace_keywords.h"
#include "skill_properties.h"

namespace
{
	using namespace dialogs;
	using namespace editor;

	typedef std::bitset<k_skill_type_count> t_skill_type_set;

	class t_select_skill_dialog : public Dialog
	{
	public:
		t_select_skill_dialog(t_skill& skill, t_skill_type_set const& allowed_skills);

	protected:
		void onInit() override;
		void onOK() override;
		void on_skill_changed();

	private:
		t_skill&         m_skill;
		t_skill_type_set m_allowed_skills;
		i32              m_mastery;
		Button&          m_ok_button;
		List&            m_skill_list;
	};

	// With the primary skill in front if it is a secondary one.
	std::string get_skill_name(t_skill_type skill)
	{
		std::string result = get_name(skill);
		t_skill_type primary_skill = get_primary_skill(skill);

		if (primary_skill != skill)
			result = replace_keywords(k_secondary_skill_fmt_str, "%primary", get_name(primary_skill), "%secondary", result);
		return result;
	}

	i32 insert_skill(List& box, t_skill_type skill)
	{
		return insert_item(box, get_skill_name(skill), skill);
	}

	t_select_skill_dialog::t_select_skill_dialog(t_skill& skill, t_skill_type_set const& allowed_skills)
		: Dialog(IDD_SELECT_SKILL), m_skill(skill), m_allowed_skills(allowed_skills), m_mastery(k_mastery_basic),
		  m_ok_button(get<Button>(IDOK)), m_skill_list(get<List>(IDC_SELECT_SKILL_SKILLS))
	{
		translate_dialog(*this);
		bindRadio(IDC_SELECT_SKILL_BASIC, m_mastery);
		onSelect(IDC_SELECT_SKILL_SKILLS, &t_select_skill_dialog::on_skill_changed);
	}

	void t_select_skill_dialog::onInit()
	{
		m_mastery = k_mastery_basic;
		Dialog::onInit();
		for (t_skill_type primary_skill = k_skill_tactics; primary_skill < k_primary_skill_count; enum_incr(primary_skill))
		{
			if (m_allowed_skills.test(primary_skill))
				insert_skill(m_skill_list, primary_skill);
			for (t_skill_type skill = k_primary_skill_count; skill < k_skill_type_count; enum_incr(skill))
				if (m_allowed_skills.test(skill) && get_primary_skill(skill) == primary_skill)
					insert_skill(m_skill_list, skill);
		}
		on_skill_changed();
	}

	void t_select_skill_dialog::onOK()
	{
		Dialog::onOK();
		m_skill.type = t_skill_type(m_skill_list.itemData(m_skill_list.selected()));
		m_skill.mastery = t_skill_mastery(m_mastery);
	}

	void t_select_skill_dialog::on_skill_changed()
	{
		m_ok_button.enable(m_skill_list.selected() != -1);
	}
}

bool editor::select_skill(t_skill& skill, std::bitset<k_skill_type_count> const& allowed_skills)
{
	t_select_skill_dialog dialog(skill, allowed_skills);

	return dialog.run() == IDOK;
}
