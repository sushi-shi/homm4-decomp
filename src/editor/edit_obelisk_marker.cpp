#include "precompiled.h"

#include "edit_object.h"

#include <algorithm>
#include <limits>

#include "editor_layout.h"
#include "editor_obelisk_marker.h"
#include "replace_keywords.h"
#include "typed_number.h"

namespace
{
	using namespace dialogs;

	i32 const k_maximum_radius = std::numeric_limits<u16>::max();

	class t_marker : public Dialog
	{
	public:
		explicit t_marker(t_editor_obelisk_marker& object) : Dialog(IDD_OBELISK_MARKER_PROPERTIES), m_object(object)
		{
			editor::translate_dialog(*this);
			setText(replace_keywords(text(), "%type_name", object.get_name()));
			control(IDC_OBELISK_MARKER_RADIUS).setText(std::to_string(object.get_radius()));
			onChange(IDC_OBELISK_MARKER_RADIUS, &t_marker::check_radius);
		}

		bool changed = false;

	private:
		t_editor_obelisk_marker& m_object;

		i32 radius() const { return editor::typed_number(control(IDC_OBELISK_MARKER_RADIUS).text()); }

		void check_radius() { control(IDOK).enable(radius() >= 0 && radius() <= k_maximum_radius); }

		// The original could also take a marker for changed whose radius is the one it had: nothing set its flag.
		void onOK() override
		{
			i32 const value = std::clamp(radius(), 0, k_maximum_radius);

			Dialog::onOK();
			changed = value != m_object.get_radius();
			m_object.set_radius(u16(value));
		}
	};
}

bool editor::edit(t_editor_obelisk_marker& marker, t_edit_adv_object_context const&)
{
	t_marker dialog(marker);

	return dialog.run() == IDOK && dialog.changed;
}
