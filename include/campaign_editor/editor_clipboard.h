// An object of the map in the clipboard of Windows, for cutting, copying and pasting.
#ifndef EDITOR_CLIPBOARD_H
#define EDITOR_CLIPBOARD_H

#include <memory>

#include "fixed_ints.h"
#include "bad_type_dialog.h"
#include "expansion_version.h"
#include "installed_expansion.h"

class CWnd;
class t_editor_adv_object;

inline bool supports_object_clipboard()
{
	return get_installed_expansion() >= k_winds_of_war;
}

bool copy_to_clipboard(CWnd& window, t_editor_adv_object const& object, u32 format);

// Null if the clipboard has no object, or one that the installed expansion does not know.
std::auto_ptr<t_editor_adv_object> paste_from_clipboard(CWnd& window, t_adv_object_source source, u32 format);

#endif
