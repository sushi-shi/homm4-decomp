#include "stdafx.h"

#include "select_skill.h"

#include "campaign_editor_strings.h"
#include "dialog_template_data.h"
#include "mfc_control_item_insert_failure.h"
#include "replace_keywords.h"
#include "resource.h"
#include "skill_properties.h"

namespace
{
	typedef std::bitset<k_skill_type_count> t_skill_type_set;

	// Evidence: the class's name stands in the type information. The names of the members are ours.
	class t_select_skill_dialog : public CDialog
	{
	public:
		t_select_skill_dialog(CWnd* parent, t_skill& skill, t_skill_type_set const& allowed_skills);

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();
		afx_msg void on_skill_changed();
		DECLARE_MESSAGE_MAP()

	private:
		t_skill&          m_skill;
		t_skill_type_set  m_allowed_skills;
		t_dialog_template m_template;
		CButton           m_ok_button;
		t_skill_mastery   m_mastery;
		CListBox          m_skill_list;
	};

	// With the primary skill in front if it is a secondary one.
	VA(0x0062b280, 0x268)
	std::string get_skill_name(t_skill_type skill)
	{
		std::string result;

		get_name(skill).swap(result);

		t_skill_type primary_skill = get_primary_skill(skill);

		if (primary_skill != skill)
		{
			std::string primary_name;

			get_name(primary_skill).swap(primary_name);
			replace_keywords(k_secondary_skill_fmt_str, "%primary", primary_name, "%secondary", result).swap(result);
		}
		return result;
	}

	VA(0x0062b4f0, 0x113)
	int insert_skill(CListBox& box, t_skill_type skill)
	{
		return insert_item(box, get_skill_name(skill).c_str(), skill);
	}

	BEGIN_MESSAGE_MAP(t_select_skill_dialog, CDialog)
		ON_LBN_SELCHANGE(IDC_SELECT_SKILL_SKILLS, on_skill_changed)
	END_MESSAGE_MAP()
}

VA(0x0062b620, 0x143)
t_select_skill_dialog::t_select_skill_dialog(CWnd* parent, t_skill& skill, t_skill_type_set const& allowed_skills)
	: m_skill(skill), m_allowed_skills(allowed_skills)
{
	create_dialog_template(IDD_SELECT_SKILL, "select_skill", m_template);
	InitModalIndirect(m_template.get(), parent);
}

VA(0x0062b800, 0x51)
void t_select_skill_dialog::DoDataExchange(CDataExchange* pDX)
{
	int mastery = m_mastery;

	DDX_Radio(pDX, IDC_SELECT_SKILL_BASIC, mastery);
	m_mastery = static_cast<t_skill_mastery>(mastery);
	DDX_Control(pDX, IDOK, m_ok_button);
	DDX_Control(pDX, IDC_SELECT_SKILL_SKILLS, m_skill_list);
}

VA(0x0062b860, 0xc1)
BOOL t_select_skill_dialog::OnInitDialog()
{
	m_mastery = k_mastery_basic;
	CDialog::OnInitDialog();
	for (int i = 0; i < k_primary_skill_count; i++)
	{
		t_skill_type primary_skill = static_cast<t_skill_type>(i);

		if (m_allowed_skills.test(primary_skill))
			insert_skill(m_skill_list, primary_skill);
		for (int j = k_primary_skill_count; j < k_skill_type_count; j++)
		{
			t_skill_type skill = static_cast<t_skill_type>(j);

			if (m_allowed_skills.test(skill) && get_primary_skill(skill) == primary_skill)
				insert_skill(m_skill_list, skill);
		}
	}
	m_ok_button.EnableWindow(m_skill_list.GetCurSel() != LB_ERR);
	return true;
}

VA(0x0062b930, 0x46)
void t_select_skill_dialog::OnOK()
{
	CDialog::OnOK();
	m_skill.type = static_cast<t_skill_type>(m_skill_list.GetItemData(m_skill_list.GetCurSel()));
	m_skill.mastery = m_mastery;
}

VA(0x0062b980, 0x2c)
void t_select_skill_dialog::on_skill_changed()
{
	m_ok_button.EnableWindow(m_skill_list.GetCurSel() != LB_ERR);
}

VA(0x0062b9b0, 0xac)
bool select_skill(CWnd* parent, t_skill& skill, std::bitset<k_skill_type_count> const& allowed_skills)
{
	t_select_skill_dialog dialog(parent, skill, allowed_skills);

	return dialog.DoModal() == IDOK;
}
