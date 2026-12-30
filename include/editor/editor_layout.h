// The original editor's dialogs, menu and toolbar, and the texts that the installed game has for them.
//
// The tables are in editor_tables.cpp and the numbers in editor_ids.h. tools/editor_layouts.py writes both.
#ifndef EDITOR_LAYOUT_H
#define EDITOR_LAYOUT_H

#include <string>

#include "dialogs/Resources.h"
#include "editor_ids.h"

namespace dialogs
{
	class Dialog;
	class Menu;
}

namespace editor
{
	extern dialogs::Resources const layout;
	// Of the menu's items in their order, without the separators.
	extern dialogs::Rows<char const*> const menu_texts;

	// A caption "%key" is a key of the table campaign_editor.dialogs in the installed game: first as "name.key", then as
	// "key" alone. The name is the table's of the dialog, unless a dialog serves several purposes with texts of their own.
	std::string translate_caption(std::string const& caption, std::string const& name);
	void translate_dialog(dialogs::Dialog& dialog, std::string name = {});
	void label_menu(dialogs::Menu& menu);
	// The menu's words for a command, and those of the original's status bar and toolbar. Empty where there are none.
	std::string command_text(i32 id);
	std::string command_prompt(i32 id);
	std::string command_tip(i32 id);
}

#endif
