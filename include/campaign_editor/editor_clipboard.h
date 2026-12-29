// An object of the map in the clipboard of Windows, for cutting, copying and pasting.
//
// Evidence: all names are ours. The unit stands between editor_carryover_hero and editor_coliseum,
// where the alphabet puts this one.
#ifndef EDITOR_CLIPBOARD_H
#define EDITOR_CLIPBOARD_H

#include <memory>

#include "bad_type_dialog.h"
#include "expansion_version.h"
#include "installed_expansion.h"

class CWnd;
class t_editor_adv_object;

inline bool supports_object_clipboard()
{
	return get_installed_expansion() >= k_winds_of_war;
}

bool copy_to_clipboard(CWnd& window, t_editor_adv_object const& object, unsigned int format);

// Null if the clipboard has no object, or one that the installed expansion does not know.
std::auto_ptr<t_editor_adv_object> paste_from_clipboard(CWnd& window, t_adv_object_source source, unsigned int format);

#endif
