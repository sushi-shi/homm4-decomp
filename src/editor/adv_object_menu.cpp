#include "precompiled.h"

#include "adv_object_menu.h"

#include "campaign_editor_strings.h"
#include "editor_ids.h"

i32 editor::track_adv_object_menu(std::function<void(dialogs::Menu& menu)> const& add_items)
{
	dialogs::Menu menu{ dialogs::Rows<dialogs::MenuItemTemplate>() };

	append_menu(menu, ID_EDIT_PROPERTIES, k_context_menu_properties_str);
	append_menu(menu, ID_EDIT_DELETE, k_context_menu_delete_str);
	if (add_items)
		add_items(menu);
	bool is_in_dialog = dialogs::Desktop::current().front() != nullptr;
	i32 command = dialogs::runContextMenu(menu);

	return is_in_dialog ? command : 0;
}

void editor::append_menu(dialogs::Menu& menu, i32 id, std::string const& text)
{
	dialogs::MenuItem item;

	item.command = id;
	item.text = text;
	menu.items().push_back(std::move(item));
}
