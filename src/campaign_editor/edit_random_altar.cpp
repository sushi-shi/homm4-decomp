#include "stdafx.h"

#include "edit_random_altar.h"

#include "dialog_template_data.h"
#include "enum_operators.h"
#include "editor_random_altar.h"
#include "linked_object_link_pane.h"
#include "mfc_control_item_insert_failure.h"
#include "owned_ptr.h"
#include "replace_keywords.h"
#include "resource.h"
#include "skill_properties.h"

namespace
{
	// Evidence: the class's name stands in the type information. The names of the members are ours.
	class t_random_altar_properties_dialog : public CDialog
	{
	public:
		t_random_altar_properties_dialog(CWnd* parent, t_editor_random_altar& object,
		                                 t_edit_adv_object_context const& context);

		bool is_modified() const
		{
			return m_modified;
		}

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();
		afx_msg void on_skill_checked();
		DECLARE_MESSAGE_MAP()

	private:

		t_edit_adv_object_context const&       m_context;
		t_dialog_template                      m_dialog_template;
		bool                                   m_modified;
		CCheckListBox                          m_skill_list;
		t_owned_ptr<t_linked_object_link_pane> m_link_pane;
		t_editor_random_altar&                 m_object;
	};

	BEGIN_MESSAGE_MAP(t_random_altar_properties_dialog, CDialog)
		ON_CLBN_CHKCHANGE(IDC_SKILLS, on_skill_checked)
	END_MESSAGE_MAP()
}

VA(0x0052ed70, 0x24b)
t_random_altar_properties_dialog::t_random_altar_properties_dialog(CWnd* parent, t_editor_random_altar& object,
                                                                   t_edit_adv_object_context const& context)
	: m_context(context), m_modified(false), m_object(object)
{
	t_dialog_template_data data(IDD_RANDOM_ALTAR_PROPERTIES);

	translate(data, "altar_properties");
	data.set_title(replace_keywords(data.get_title(), "%type_name", m_object.get_name()));
	data.create_template(m_dialog_template);
	InitModalIndirect(m_dialog_template.get(), parent);
}

VA(0x0052f050, 0x16)
void t_random_altar_properties_dialog::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_SKILLS, m_skill_list);
}

VA(0x0052f070, 0x20a)
BOOL t_random_altar_properties_dialog::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_skill_list.SetCheckStyle(BS_AUTOCHECKBOX);

	for (t_skill_type skill = k_skill_tactics; skill < k_primary_skill_count; enum_incr(skill))
	{
		std::string name = get_name(skill);
		int         index = m_skill_list.AddString(name.c_str());

		m_skill_list.SetItemData(index, skill);
		m_skill_list.SetCheck(index, m_object.is_skill_allowed(skill));
	}
	on_skill_checked();

	m_link_pane.reset(new t_linked_object_link_pane(this, m_object, m_context));
	replace_dlg_item(*this, IDC_PANE, *m_link_pane);
	m_link_pane->SetFocus();
	return FALSE;
}

VA(0x0052f280, 0x106)
void t_random_altar_properties_dialog::OnOK()
{
	CDialog::OnOK();
	if (m_link_pane->apply())
		m_modified = true;

	int count = m_skill_list.GetCount();

	for (int i = 0; i < count; i++)
	{
		t_skill_type skill = static_cast<t_skill_type>(m_skill_list.GetItemData(i));
		bool         is_checked = m_skill_list.GetCheck(i) != BST_UNCHECKED;

		if (is_checked != m_object.is_skill_allowed(skill))
		{
			m_modified = true;
			m_object.set_skill_allowed(skill, is_checked);
		}
	}
}

// The last skill that is checked cannot be taken away.
VA(0x0052f390, 0x7c)
void t_random_altar_properties_dialog::on_skill_checked()
{
	int count = m_skill_list.GetCount();
	int checked_count = 0;
	int i;

	for (i = 0; i < count; i++)
	{
		if (m_skill_list.GetCheck(i) != BST_UNCHECKED)
			checked_count++;
	}

	bool is_last = checked_count <= 1;

	for (i = 0; i < count; i++)
	{
		if (is_last && m_skill_list.GetCheck(i) != BST_UNCHECKED)
			m_skill_list.Enable(i, FALSE);
		else
			m_skill_list.Enable(i);
	}
}

VA(0x0052f410, 0xbf)
bool edit_random_altar(CWnd* parent, t_editor_random_altar& object, t_edit_adv_object_context const& context)
{
	t_random_altar_properties_dialog dialog(parent, object, context);

	return dialog.DoModal() == IDOK && dialog.is_modified();
}
