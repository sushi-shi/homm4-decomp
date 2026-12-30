// Every dialog of the original: it can be made, it has its texts, and what does not fit is told.
#include "precompiled.h"

#include "editor_test.h"

#include <iostream>
#include <set>
#include <vector>

#include "dialogs/MainWindow.h"

namespace
{
	using namespace dialogs;
	using editor_test::check;

	// Dialogs with more names for their texts than the one in the table.
	struct t_variant
	{
		i32 dialog;
		std::vector<char const*> names;
	};
	t_variant const variants[] = {
		{ IDD_MAP_PROPERTIES_ALLOWED,
		  { "map_properties_allowed_heroes", "map_properties_allowed_spells", "map_properties_allowed_skills",
		    "map_properties_allowed_artifacts" } },
		{ IDD_TOWN_SKILLS,
		  { "town_properties_skills_random", "town_properties_skills_academy", "town_properties_skills_haven" } },
		{ IDD_SCHOOL_PROPERTIES,
		  { "magic_university_properties", "war_college_properties", "school_of_magic_properties", "school_of_war_properties",
		    "library_properties", "war_institute_properties", "witchs_hut_properties", "beastmasters_hut_properties" } },
	};

	// Captions that the installed table has no text for, so that the original shows the key. In the first two the program sets
	// the title.
	std::set<std::pair<i32, std::string>> const without_text = {
		{ IDD_QUEST_SITE_MESSAGE, "%title" },
		{ IDD_QUEST_SITE_SCRIPT, "%title" },
	};

	// Dialogs that nothing opens in the original.
	bool is_unused(i32 id)
	{
		return id == 420 || id == 421 || id == 424 || id == 425;
	}

	i32 check_texts(DialogTemplate const& shape, std::string const& name, i32& misfit_count)
	{
		Dialog dialog(shape.id);
		i32 missing = 0;
		auto see = [&](std::string const& text) {
			if (!text.starts_with('%') || text.starts_with("%type_name") || text.starts_with("%Type_name")
       || without_text.contains({ shape.id, text }))
				return;
			std::cout << "  " << shape.id << " " << name << " has no text for " << text << '\n';
			++missing;
		};

		editor::translate_dialog(dialog, name);
		see(dialog.text());
		for (auto* control : dialog.children())
			see(control->text());
		for (auto const& misfit : misfits(dialog))
		{
			std::cout << "  " << shape.id << " " << name << ": \"" << misfit.text << "\" needs " << misfit.needed << " of "
			          << misfit.room << '\n';
			++misfit_count;
		}
		return missing;
	}
}

static editor_test::t_test const test("layouts", [] {
	Script player;
	Desktop desktop(player, editor::layout);
	std::set<i32> ids;
	i32 missing = 0;
	i32 misfit_count = 0;

	for (auto const& shape : editor::layout.dialogs)
	{
		check(ids.insert(shape.id).second, "Two dialogs have the number " + std::to_string(shape.id));
		if (is_unused(shape.id))
			continue;
		std::vector<char const*> names = { shape.name };

		for (auto const& variant : variants)
			if (variant.dialog == shape.id)
				names = variant.names;
		for (auto const* name : names)
			missing += check_texts(shape, name, misfit_count);
	}
	std::cout << ids.size() << " dialogs, " << missing << " captions without a text, " << misfit_count << " too long\n";
	check(ids.size() == 163, "The original has 163 dialogs.");
	check(missing == 0, "Some captions have no text.");

	Menu menu(editor::layout.menu(IDR_CAMPAIGN));

	editor::label_menu(menu);
	for (auto const& submenu : menu.items())
		for (auto const& item : submenu.submenu->items())
			check(item.kind == MenuItemKind::Separator || !item.text.empty(), "A menu item has no text.");
	check(menu.items().back().submenu->items().back().command == ID_APP_ABOUT
       && menu.items().back().submenu->items().back().text == "&About Campaign Editor...", "The menu's texts are out of step.");
	for (auto command : editor::layout.toolbar(IDR_MAINFRAME).commands)
		check(!command || !editor::command_tip(command).empty(), "No words for button " + std::to_string(command));
});
