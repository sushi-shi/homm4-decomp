#include "stdafx.h"

#include "edit_linked_object.h"

#include "dialog_template_data.h"
#include "editor_linked_object.h"
#include "linked_object_link_pane.h"
#include "mfc_control_item_insert_failure.h"
#include "owned_ptr.h"
#include "replace_keywords.h"
#include "resource.h"

namespace
{
	// The link of a random object that has nothing else to set.
	//
	// Evidence: the class's name stands in the type information. The names of the members are ours.
	class t_linked_object_properties_dialog : public CDialog
	{
	public:
		t_linked_object_properties_dialog(CWnd* parent, t_editor_linked_object& object,
		                                  t_edit_adv_object_context const& context);

		bool is_modified() const
		{
			return m_modified;
		}

	protected:
		virtual BOOL OnInitDialog();
		virtual void OnOK();

	private:
		t_edit_adv_object_context const&       m_context;
		t_dialog_template                      m_dialog_template;
		bool                                   m_modified;
		t_editor_linked_object&                m_object;
		t_owned_ptr<t_linked_object_link_pane> m_link_pane;
	};
}

VA(0x005278d0, 0x223)
t_linked_object_properties_dialog::t_linked_object_properties_dialog(CWnd* parent, t_editor_linked_object& object,
                                                                     t_edit_adv_object_context const& context)
	: m_context(context), m_modified(false), m_object(object)
{
	t_dialog_template_data data(IDD_LINKED_OBJECT_PROPERTIES);

	translate(data, "linked_object_properties");
	data.set_title(replace_keywords(data.get_title(), "%type_name", object.get_linked_object_name()));
	data.create_template(m_dialog_template);
	InitModalIndirect(m_dialog_template.get(), parent);
}

VA(0x00527b80, 0x92)
BOOL t_linked_object_properties_dialog::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_link_pane.reset(new t_linked_object_link_pane(this, m_object, m_context));
	replace_dlg_item(*this, IDC_PANE, *m_link_pane);
	m_link_pane->SetFocus();
	return FALSE;
}

VA(0x00527c20, 0x15)
void t_linked_object_properties_dialog::OnOK()
{
	CDialog::OnOK();
	m_modified = m_link_pane->apply();
}

VA(0x00527c40, 0x99)
bool edit_linked_object(CWnd* parent, t_editor_linked_object& object, t_edit_adv_object_context const& context)
{
	t_linked_object_properties_dialog dialog(parent, object, context);

	return dialog.DoModal() == IDOK && dialog.is_modified();
}
