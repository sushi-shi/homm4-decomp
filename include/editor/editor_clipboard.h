// One object of the map on the system's clipboard, so that it can go to another map, to a palette, and to another run of
// the editor.
#ifndef EDITOR_CLIPBOARD_H
#define EDITOR_CLIPBOARD_H

#include <memory>

#include "bad_type_dialog.h"
#include "editor_adv_object.h"
#include "expansion_version.h"
#include "installed_expansion.h"

namespace editor
{
	inline bool supports_object_clipboard()
	{
		return get_installed_expansion() >= k_winds_of_war;
	}

	bool copy_to_clipboard(t_editor_adv_object const& object);
	// Null if there is none, or if it needs an addition to the game that is not there.
	std::unique_ptr<t_editor_adv_object> paste_from_clipboard(t_adv_object_source source);
	// Whether there is one. The menu and the toolbar ask for each picture, so the last answer is kept.
	bool can_paste_from_clipboard();
}

#endif
