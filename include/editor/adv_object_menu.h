// The menu of an object, on the map and in the lists.
#ifndef EDITOR_ADV_OBJECT_MENU_H
#define EDITOR_ADV_OBJECT_MENU_H

#include <functional>

#include "dialogs/MainWindow.h"

namespace editor
{
	// Opens it at the pointer. The function can add items. In a dialog the answer is the command, or 0; elsewhere the main
	// window has carried it out.
	i32 track_adv_object_menu(std::function<void(dialogs::Menu& menu)> const& add_items = {});
	void append_menu(dialogs::Menu& menu, i32 id, std::string const& text);
}

#endif
