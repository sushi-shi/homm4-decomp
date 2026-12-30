#include "stdafx.h"

#include "edit_deletion_marker.h"

#include "constructor_failure.h"
#include "dialog_template_data.h"
#include "edit_adv_object_context.h"
#include "editor_deletion_marker.h"
#include "mfc_control_item_insert_failure.h"
#include "owned_ptr.h"
#include "replace_keywords.h"
#include "resource.h"

namespace
{
	// The name of a deletion marker: any of those that the map has, or a new one.
	class t_deletion_marker_properties_dialog : public CDialog
	{
	public:
		t_deletion_marker_properties_dialog(CWnd* parent, t_editor_deletion_marker& object, t_edit_adv_object_context const& context);

		bool is_modified() const
		{
			return m_modified;
		}

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();

	private:
		t_editor_deletion_marker&        m_object;
		t_edit_adv_object_context const& m_context;
		bool                             m_modified;
		t_dialog_template                m_dialog_template;
		CComboBox                        m_name_box;
	};
}

t_deletion_marker_properties_dialog::t_deletion_marker_properties_dialog(CWnd* parent, t_editor_deletion_marker& object,
                                                                         t_edit_adv_object_context const& context)
	: m_object(object), m_context(context)
{
	t_dialog_template_data data(IDD_DELETION_MARKER_PROPERTIES);

	translate(data, "deletion_marker_properties");
	data.set_title(replace_keywords(data.get_title(), "%type_name", object.get_name()));
	data.create_template(m_dialog_template);
	if (!InitModalIndirect(m_dialog_template.get(), parent))
		throw t_constructor_failure<t_deletion_marker_properties_dialog>();
}

void t_deletion_marker_properties_dialog::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_DELETION_MARKER_NAME, m_name_box);
}

BOOL t_deletion_marker_properties_dialog::OnInitDialog()
{
	m_modified = false;

	BOOL                              result = CDialog::OnInitDialog();
	t_editor_name_set const&          names = m_context.get_deletion_marker_names();
	t_editor_name_set::const_iterator end = names.end();

	for (t_editor_name_set::const_iterator i = names.begin(); i != end; ++i)
		insert_item(m_name_box, *i, 0);
	set_window_text(m_name_box, m_object.get_marker_name());
	return result;
}

void t_deletion_marker_properties_dialog::OnOK()
{
	CDialog::OnOK();

	std::string name;

	get_window_text(m_name_box).swap(name);
	if (name != m_object.get_marker_name())
	{
		m_modified = true;
		m_object.set_marker_name(name);
	}
}

bool edit_deletion_marker(CWnd* parent, t_editor_deletion_marker& object, t_edit_adv_object_context const& context)
{
	t_deletion_marker_properties_dialog dialog(parent, object, context);

	return dialog.DoModal() == IDOK && dialog.is_modified();
}
