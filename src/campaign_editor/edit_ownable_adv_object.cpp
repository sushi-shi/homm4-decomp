#include "stdafx.h"

#include "edit_ownable_adv_object.h"

#include "dialog_template_data.h"
#include "editor_adv_object.h"
#include "editor_ownable_adv_object.h"
#include "mfc_control_item_insert_failure.h"
#include "ownable_owner_pane.h"
#include "owned_ptr.h"
#include "replace_keywords.h"
#include "resource.h"

namespace
{
	// The owner of an object that has nothing else to set.
	//
	// Evidence: the class's name stands in the type information. The names of the members are ours.
	class t_ownable_properties_dialog : public CDialog
	{
	public:
		t_ownable_properties_dialog(CWnd* parent, t_editor_ownable_adv_object& object,
		                            t_edit_adv_object_context const& context);

		bool is_modified() const
		{
			return m_modified;
		}

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();

	private:
		t_editor_ownable_adv_object&      m_object;
		t_edit_adv_object_context const&  m_context;
		t_dialog_template                 m_dialog_template;
		bool                              m_modified;
		t_player_color                    m_owner;
		t_owned_ptr<t_ownable_owner_pane> m_owner_pane;
	};
}

VA(0x00528440, 0x22e)
t_ownable_properties_dialog::t_ownable_properties_dialog(CWnd* parent, t_editor_ownable_adv_object& object,
                                                         t_edit_adv_object_context const& context)
	: m_object(object), m_context(context), m_modified(false)
{
	t_editor_adv_object&   adv_object = object.get_object();
	t_dialog_template_data data(IDD_OWNABLE_PROPERTIES);

	translate(data, "ownable_properties");
	data.set_title(replace_keywords(data.get_title(), "%type_name", adv_object.get_name()));
	data.create_template(m_dialog_template);
	InitModalIndirect(m_dialog_template.get(), parent);
}

VA(0x005286f0, 0x23)
void t_ownable_properties_dialog::DoDataExchange(CDataExchange* pDX)
{
	if (pDX->m_bSaveAndValidate && !m_owner_pane->UpdateData())
		pDX->Fail();
}

VA(0x00528720, 0x9b)
BOOL t_ownable_properties_dialog::OnInitDialog()
{
	m_modified = false;
	m_owner = m_object.get_owner();
	CDialog::OnInitDialog();
	m_owner_pane.reset(new t_ownable_owner_pane(this, m_owner, m_context));
	replace_dlg_item(*this, IDC_PANE, *m_owner_pane);
	return TRUE;
}

VA(0x005287c0, 0x1f)
void t_ownable_properties_dialog::OnOK()
{
	CDialog::OnOK();
	if (m_owner != m_object.get_owner())
	{
		m_modified = true;
		m_object.set_owner(m_owner);
	}
}

VA(0x005287e0, 0xa5)
bool edit_ownable_adv_object(CWnd* parent, t_editor_ownable_adv_object& object, t_edit_adv_object_context const& context)
{
	t_ownable_properties_dialog dialog(parent, object, context);

	return dialog.DoModal() == IDOK && dialog.is_modified();
}
