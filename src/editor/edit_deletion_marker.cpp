#include "precompiled.h"

#include "edit_object.h"

#include <string>

#include "control_items.h"
#include "edit_adv_object_context.h"
#include "editor_deletion_marker.h"
#include "editor_layout.h"
#include "replace_keywords.h"

namespace
{
	using namespace dialogs;

	// The name of a deletion marker: any of those that the map has, or a new one.
	class t_deletion_marker_properties_dialog : public Dialog
	{
	public:
		t_deletion_marker_properties_dialog(t_editor_deletion_marker& object, t_edit_adv_object_context const& context);

		bool is_modified() const { return m_modified; }

	protected:
		void onInit() override;
		void onOK() override;

	private:
		t_editor_deletion_marker& m_object;
		t_edit_adv_object_context const& m_context;
		bool m_modified = false;
		Combo& m_name_box;
	};
}

t_deletion_marker_properties_dialog::t_deletion_marker_properties_dialog(t_editor_deletion_marker& object,
                                                                         t_edit_adv_object_context const& context)
	: Dialog(IDD_DELETION_MARKER_PROPERTIES), m_object(object), m_context(context),
	  m_name_box(get<Combo>(IDC_DELETION_MARKER_NAME))
{
	editor::translate_dialog(*this);
	setText(replace_keywords(text(), "%type_name", object.get_name()));
}

void t_deletion_marker_properties_dialog::onInit()
{
	Dialog::onInit();

	t_editor_name_set const& names = m_context.get_deletion_marker_names();
	t_editor_name_set::const_iterator end = names.end();

	for (t_editor_name_set::const_iterator i = names.begin(); i != end; ++i)
		editor::insert_item(m_name_box, *i, 0);
	m_name_box.setText(m_object.get_marker_name());
}

void t_deletion_marker_properties_dialog::onOK()
{
	Dialog::onOK();

	std::string name = m_name_box.text();

	if (name != m_object.get_marker_name())
	{
		m_modified = true;
		m_object.set_marker_name(name);
	}
}

bool editor::edit(t_editor_deletion_marker& object, t_edit_adv_object_context const& context)
{
	t_deletion_marker_properties_dialog dialog(object, context);

	return dialog.run() == IDOK && dialog.is_modified();
}
