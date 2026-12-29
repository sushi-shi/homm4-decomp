#include "stdafx.h"

#include "edit_school.h"

#include <bitset>

#include "adv_object_model.h"
#include "adv_object_type_properties.h"
#include "dialog_template_data.h"
#include "disabled_check_listbox.h"
#include "editor_school_of_magic.h"
#include "enum_operators.h"
#include "resource.h"
#include "skill_properties.h"

namespace
{
	// The skills that a school teaches: a crossed-out one never, a checked one always, and the game
	// chooses out of the others.
	//
	// Evidence: the class's name stands in the type information. The names of the members are ours.
	class t_school_properties_dialog : public CDialog
	{
	public:
		t_school_properties_dialog(CWnd* parent, t_editor_school_base& object);

		bool is_changed() const
		{
			return m_changed;
		}

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnCommand(WPARAM wParam, LPARAM lParam);
		virtual BOOL OnInitDialog();
		virtual void OnOK();
		DECLARE_MESSAGE_MAP()

	private:
		void enable_skills();

		t_disabled_check_listbox m_skill_list;
		t_dialog_template        m_template;
		t_editor_school_base&    m_object;
		bool                     m_changed;
	};
}

VA(0x005317a0, 0x11f)
t_school_properties_dialog::t_school_properties_dialog(CWnd* parent, t_editor_school_base& object)
	: m_object(object)
{
	m_changed = false;

	t_qualified_adv_object_type const&           type = object.get_model().get_qualified_type();
	t_adv_object_type_properties const&          type_properties = get_adv_object_type_properties(type.get());
	t_adv_object_major_subtype_properties const& properties = type_properties.get_subtype_properties(type.major_subtype());
	t_dialog_template_data                       data(IDD_SCHOOL_PROPERTIES);

	translate(data, properties.get_keyword() + "_properties");
	data.create_template(m_template);
	InitModalIndirect(m_template.get(), parent);
}

// A school keeps enough skills to teach, and cannot promise more than it teaches.
VA(0x00531940, 0xc2)
void t_school_properties_dialog::enable_skills()
{
	int count = m_skill_list.GetCount();
	int checked_count = m_skill_list.get_checked_count();
	int disabled_count = m_skill_list.get_disabled_count();
	int i;

	if (checked_count >= m_object.get_maximum_preferred_skills())
	{
		for (i = 0; i < count; i++)
			m_skill_list.Enable(i, m_skill_list.is_checked(i));
	}
	else if (count - disabled_count <= m_object.get_minimum_allowed_skills())
	{
		for (i = 0; i < count; i++)
			m_skill_list.Enable(i, m_skill_list.is_disabled(i));
	}
	else
	{
		for (i = 0; i < count; i++)
			m_skill_list.Enable(i);
	}
}

VA(0x00531a10, 0x16)
void t_school_properties_dialog::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_SCHOOL_SKILLS, m_skill_list);
}

BEGIN_MESSAGE_MAP(t_school_properties_dialog, CDialog)
END_MESSAGE_MAP()

VA(0x00531a40, 0x29)
BOOL t_school_properties_dialog::OnCommand(WPARAM wParam, LPARAM lParam)
{
	if (HIWORD(wParam) == CLBN_CHKCHANGE)
		enable_skills();
	return CDialog::OnCommand(wParam, lParam);
}

VA(0x00531a70, 0x170)
void t_school_properties_dialog::OnOK()
{
	CDialog::OnOK();

	// Dead in retail (never read): OnOK asks for the available skills and uses only the list.
	t_skill_set const& available_skills = m_object.get_default_available_skill_set();
	t_skill_set        allowed_skills;
	t_skill_set        preferred_skills;
	int                count = m_skill_list.GetCount();
	int                i;

	for (i = 0; i < count; i++)
	{
		t_skill_type skill = static_cast<t_skill_type>(m_skill_list.GetItemData(i));

		if (m_skill_list.is_checked(i))
		{
			allowed_skills[skill] = true;
			preferred_skills[skill] = true;
		}
		else if (m_skill_list.is_disabled(i))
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
		m_changed = true;
	m_object.set_allowed_skills(allowed_skills);
	m_object.set_preferred_skills(preferred_skills);
}

VA(0x00531be0, 0x183)
BOOL t_school_properties_dialog::OnInitDialog()
{
	CDialog::OnInitDialog();

	t_skill_set const&          available_skills = m_object.get_default_available_skill_set();
	t_editor_school_base const& object = m_object;

	for (t_skill_type skill = k_skill_tactics; skill < k_skill_type_count; enum_incr(skill))
	{
		if (!available_skills.test(skill))
			continue;

		std::string name = get_name(skill);
		int         index = m_skill_list.AddString(name.c_str());

		m_skill_list.SetItemData(index, skill);

		t_skill_set const& allowed_skills = object.get_allowed_skills();
		t_skill_set const& preferred_skills = object.get_preferred_skills();

		if (allowed_skills[skill])
		{
			if (preferred_skills[skill])
				m_skill_list.set_checked(index);
			else
				m_skill_list.set_unchecked(index);
		}
		else
			m_skill_list.set_disabled(index);
	}
	enable_skills();
	return TRUE;
}

VA(0x00531d70, 0x9b)
bool edit_school(CWnd* parent, t_editor_school_base& object, t_edit_adv_object_context const& context)
{
	t_school_properties_dialog dialog(parent, object);

	return dialog.DoModal() == IDOK && dialog.is_changed();
}
