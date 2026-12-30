#include "precompiled.h"

#include "editor_layout.h"

#include <stdexcept>
#include <string>

#include "dialogs/Dialog.h"
#include "dialogs/MainWindow.h"
#include "pointer_cache.h"
#include "string_table.h"

namespace
{
	t_cached_ptr<t_string_table> installed_texts()
	{
		t_pointer_cache<t_string_table> cache("campaign_editor.dialogs");
		auto table = cache.get();

		if (!table.get())
			throw std::runtime_error("Missing campaign_editor.dialogs in the installed game.");
		return table;
	}

	std::string translate(t_string_table const& table, std::string const& name, std::string const& text)
	{
		if (text.empty() || text[0] != '%')
			return text;
		std::string key = text.substr(1);

		if (key.starts_with('%'))
			return key;
		auto match = table.find(name + "." + key);

		if (match == table.end())
			match = table.find(key);
		return match == table.end() ? text : match->second;
	}

	std::string words(i32 id)
	{
		for (auto const& row : editor::layout.strings)
			if (row.id == id)
				return row.text;
		return {};
	}
}

std::string editor::translate_caption(std::string const& caption, std::string const& name)
{
	return translate(*installed_texts(), name, caption);
}

void editor::translate_dialog(dialogs::Dialog& dialog, std::string name)
{
	auto table = installed_texts();

	if (name.empty())
		name = layout.dialog(dialog.id()).name;

	dialog.setText(translate(*table, name, dialog.text()));
	for (auto* control : dialog.children())
		control->setText(translate(*table, name, control->text()));
}

void editor::label_menu(dialogs::Menu& menu)
{
	auto const* label = menu_texts.begin();

	for (auto& item : menu.items())
	{
		item.text = *label++;
		for (auto& child : item.submenu->items())
			if (child.kind != dialogs::MenuItemKind::Separator)
				child.text = *label++;
	}
}

std::string editor::command_text(i32 id)
{
	auto const* label = menu_texts.begin();

	for (auto const& item : layout.menu(IDR_CAMPAIGN).items)
	{
		if (item.kind == dialogs::MenuItemKind::Separator)
			continue;
		std::string text = *label++;

		if (item.command == id)
		{
			text = text.substr(0, text.find('\t'));
			std::erase(text, '&');
			return text;
		}
	}
	return {};
}

std::string editor::command_prompt(i32 id)
{
	auto text = words(id);

	return text.substr(0, text.find('\n'));
}

std::string editor::command_tip(i32 id)
{
	auto text = words(id);
	auto split = text.find('\n');

	return split == std::string::npos ? "" : text.substr(split + 1);
}
