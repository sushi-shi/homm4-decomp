#include "stdafx.h"

#include "edit_placed_event_trigger.h"

#include "dialog_template_data.h"
#include "edit_adv_object_context.h"
#include "editor_placed_event_trigger.h"
#include "mfc_control_item_insert_failure.h"
#include "owned_ptr.h"
#include "resource.h"

namespace
{
	// The placed event that the object triggers: any of those that the map has, or
	// a name that has none yet.
	//
	// Evidence: the class's name stands in the type information. The names of the members are ours.
	class t_placed_event_trigger_properties_dialog : public CDialog
	{
	public:
		t_placed_event_trigger_properties_dialog(CWnd* parent, t_editor_placed_event_trigger& object,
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
		t_dialog_template                m_dialog_template;
		t_editor_placed_event_trigger&   m_object;
		t_edit_adv_object_context const& m_context;
		bool                             m_modified;
		CComboBox                        m_name_box;
	};
}

VA(0x0052c030, 0x127)
t_placed_event_trigger_properties_dialog::t_placed_event_trigger_properties_dialog(CWnd* parent,
                                                                                   t_editor_placed_event_trigger& object,
                                                                                   t_edit_adv_object_context const& context)
	: m_object(object), m_context(context), m_modified(false)
{
	create_dialog_template(IDD_PLACED_EVENT_TRIGGER_PROPERTIES, "placed_event_trigger_properties", m_dialog_template);
	InitModalIndirect(m_dialog_template.get(), parent);
}

VA(0x0052c1e0, 0x16)
void t_placed_event_trigger_properties_dialog::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_EVENT_NAME, m_name_box);
}

VA(0x0052c200, 0x88)
BOOL t_placed_event_trigger_properties_dialog::OnInitDialog()
{
	m_modified = false;

	BOOL                              result = CDialog::OnInitDialog();
	t_editor_name_set const&          names = m_context.get_placed_event_names();
	t_editor_name_set::const_iterator end = names.end();

	for (t_editor_name_set::const_iterator i = names.begin(); i != end; ++i)
		insert_item(m_name_box, *i, 0);
	set_window_text(m_name_box, m_object.get_event_name());
	return result;
}

VA(0x0052c290, 0x131)
void t_placed_event_trigger_properties_dialog::OnOK()
{
	CDialog::OnOK();

	std::string name;

	get_window_text(m_name_box).swap(name);
	if (name != m_object.get_event_name())
	{
		m_modified = true;
		m_object.set_event_name(name);
	}
}

VA(0x0052c3d0, 0x9d)
bool edit_placed_event_trigger(CWnd* parent, t_editor_placed_event_trigger& object, t_edit_adv_object_context const& context)
{
	t_placed_event_trigger_properties_dialog dialog(parent, object, context);

	return dialog.DoModal() == IDOK && dialog.is_modified();
}
