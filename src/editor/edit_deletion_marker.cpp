// Two objects that only have the name of something else on the map: any of those that the map has, or one that nothing has
// yet.
#include "precompiled.h"

#include "edit_object.h"

#include "edit_adv_object_context.h"
#include "editor_deletion_marker.h"
#include "editor_layout.h"
#include "editor_placed_event_trigger.h"
#include "replace_keywords.h"

namespace
{
	using namespace dialogs;

	// True if the player accepted another name.
	bool choose_name(Dialog& dialog, i32 id, t_editor_name_set const& names, std::string& name)
	{
		auto& choices = dialog.get<Combo>(id);

		for (auto const& other : names)
			choices.add(other);
		choices.setText(name);
		if (dialog.run() != IDOK || choices.text() == name)
			return false;
		name = choices.text();
		return true;
	}
}

namespace editor
{
	bool edit(t_editor_deletion_marker& marker, t_edit_adv_object_context const& context)
	{
		Dialog dialog(IDD_DELETION_MARKER_PROPERTIES);
		auto name = marker.get_marker_name();

		translate_dialog(dialog);
		dialog.setText(replace_keywords(dialog.text(), "%type_name", marker.get_name()));
		if (!choose_name(dialog, IDC_DELETION_MARKER_NAME, context.get_deletion_marker_names(), name))
			return false;
		marker.set_marker_name(name);
		return true;
	}

	bool edit(t_editor_placed_event_trigger& trigger, t_edit_adv_object_context const& context)
	{
		Dialog dialog(IDD_PLACED_EVENT_TRIGGER_PROPERTIES);
		auto name = trigger.get_event_name();

		translate_dialog(dialog);
		if (!choose_name(dialog, IDC_EVENT_NAME, context.get_placed_event_names(), name))
			return false;
		trigger.set_event_name(name);
		return true;
	}
}
