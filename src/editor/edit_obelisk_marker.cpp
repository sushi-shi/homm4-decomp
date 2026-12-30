#include "precompiled.h"

#include "edit_object.h"

#include <limits.h>
#include <string>

#include "control_items.h"
#include "editor_layout.h"
#include "editor_obelisk_marker.h"
#include "replace_keywords.h"

namespace
{
	using namespace dialogs;

	class t_marker_properties_dialog : public Dialog
	{
	public:
		explicit t_marker_properties_dialog(t_editor_obelisk_marker& object);

		bool is_modified() const { return m_modified; }

	protected:
		void onOK() override;
		void on_radius_change();

	private:
		Button& m_ok_button;
		std::string m_radius_text;
		// The original does not set it, and can take a marker for changed whose radius is the one it had.
		bool m_modified = false;
		t_editor_obelisk_marker& m_object;
	};
}

t_marker_properties_dialog::t_marker_properties_dialog(t_editor_obelisk_marker& object)
	: Dialog(IDD_OBELISK_MARKER_PROPERTIES), m_ok_button(get<Button>(IDOK)),
	  m_radius_text(std::to_string(object.get_radius())), m_object(object)
{
	editor::translate_dialog(*this);
	setText(replace_keywords(text(), "%type_name", object.get_name()));
	bindText(IDC_OBELISK_MARKER_RADIUS, m_radius_text);
	onChange(IDC_OBELISK_MARKER_RADIUS, &t_marker_properties_dialog::on_radius_change);
}

void t_marker_properties_dialog::onOK()
{
	Dialog::onOK();

	i32 radius = editor::get_number(m_radius_text);

	if (radius < 0 || radius > USHRT_MAX)
	{
		if (radius < 0)
			radius = 0;
		else
			radius = USHRT_MAX;
	}

	if (radius != m_object.get_radius())
		m_modified = true;
	m_object.set_radius(u16(radius));
}

void t_marker_properties_dialog::on_radius_change()
{
	takeValues();

	i32 radius = editor::get_number(m_radius_text);

	if (radius >= 0 && radius <= USHRT_MAX)
		m_ok_button.enable();
	else
		m_ok_button.enable(false);
}

bool editor::edit(t_editor_obelisk_marker& object, t_edit_adv_object_context const&)
{
	t_marker_properties_dialog dialog(object);

	return dialog.run() == IDOK && dialog.is_modified();
}
