#include "precompiled.h"

#include "editor_test.h"

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <utility>

#include "adv_object_palette.h"
#include "adv_object_palette_group.h"
#include "adv_object_palette_metagroup.h"
#include "campaign_io.h"
#include "editor_adventure_map.h"
#include "editor_resources.h"
#include "objects.h"
#include "platform/file.h"
#include "platform/window.h"
#include "resource_directory.h"

namespace
{
	std::map<std::string, void (*)()>& tests()
	{
		static std::map<std::string, void (*)()> all;

		return all;
	}

	std::string g_running;
}

namespace editor_test
{
	t_test::t_test(char const* name, void (*run)())
	{
		tests().emplace(name, run);
	}

	void check(bool ok, std::string const& description)
	{
		if (!ok)
			throw std::runtime_error(description);
	}

	void turn_to(dialogs::Dialog& dialog, dialogs::Page& page)
	{
		auto& sheet = dynamic_cast<dialogs::Sheet&>(dialog);
		auto const& pages = sheet.pages();

		for (auto* control : dialog.children())
			if (auto* tabs = dynamic_cast<dialogs::TabStrip*>(control))
				tabs->choose(std::find(pages.begin(), pages.end(), &page) - pages.begin());
		check(sheet.activePage() == &page, "The sheet did not turn to \"" + page.text() + "\".");
		// The player sees the page before the step goes on.
		dialogs::Desktop::current().refresh();
	}

	std::string const& running()
	{
		return g_running;
	}

	dialogs::Page& tab(dialogs::Dialog& dialog, i32 id)
	{
		auto& sheet = dynamic_cast<dialogs::Sheet&>(dialog);

		for (auto* page : sheet.pages())
			if (page->id() == id)
			{
				turn_to(dialog, *page);
				check(!page->text().starts_with('%'), "Untranslated tab title " + std::to_string(id));
				return *page;
			}
		throw std::runtime_error("Missing property page " + std::to_string(id));
	}

	t_session::t_session() : desktop(player, editor::layout)
	{
		window.placeContents({ 0, 0, 1100, 700 });
	}

	i32 open_with(editor::t_editor_window& window, t_wanted const& wanted)
	{
		for (auto const& entry : std::filesystem::recursive_directory_iterator(platform::installed_maps()))
		{
			if (entry.path().extension() != ".h4c")
				continue;
			auto campaign = editor::open_campaign(entry.path().string());

			for (i32 position = 0; position < campaign->get_map_count(); ++position)
			{
				auto const& map = std::as_const(*campaign).get_map(campaign->get_map_id(position));

				for (i32 id = map.get_first_object_id(); id != -1; id = map.get_next_object_id(id))
					if (wanted(map.get_editor_object(id)))
					{
						std::cout << "Editing " << map.get_editor_object(id).get_name() << " of " << entry.path().filename().string()
						          << ", scenario " << position + 1 << '\n';
						window.open(entry.path().string());
						window.show_scenario(position);
						window.view().select(id);
						return id;
					}
			}
		}
		throw std::runtime_error("No installed map has such an object.");
	}

	i32 place_new(t_session& session, t_wanted const& wanted)
	{
		t_adv_object_palette_metagroup groups;

		check(editor::load_palettes(groups), "The game has no object palettes.");
		for (i32 group = 0; group < groups.get_group_count(); ++group)
			for (i32 i = 0; i < groups.get_group(group).get_palette_count(); ++i)
			{
				auto& palette = groups.get_group(group).get_palette(i);

				for (i32 index = 0; index < palette.get_object_count(); ++index)
				{
					auto const& object = palette.get_object(index);

					if (!wanted(object))
						continue;
					session.player.then([](dialogs::Dialog& dialog) { press(dialog, IDOK); });
					check(session.window.command(ID_FILE_NEW), "There is no new map.");
					auto& document = *session.window.current();
					i32 const middle = document.map().get_size() / 2;

					std::cout << "Editing a new " << object.get_name() << '\n';
					i32 id = editor::place_object(document, editor::copy_object(object), { middle, middle, 0 });

					session.window.view().select(id);
					return id;
				}
			}
		throw std::runtime_error("No palette has such an object.");
	}

	std::unique_ptr<editor::t_document> reread(editor::t_document const& document)
	{
		std::stringbuf file;

		editor::write_campaign(file, document.campaign(), "Again.h4c");
		auto again = std::make_unique<editor::t_document>(editor::read_campaign(file, "Again.h4c"));

		again->select(document.position());
		return again;
	}
}

// The command line names the test.
i32 game_main(char const* name)
{
	std::cout << std::unitbuf;
	g_running = name;
	auto test = tests().find(name);

	if (test == tests().end())
	{
		std::cerr << "There is no test \"" << name << "\".\n";
		return 1;
	}
	try
	{
		editor::load_resources();
		test->second();
		close_resource_directory();
		return 0;
	}
	catch (std::exception const& error)
	{
		std::cerr << name << ": " << error.what() << '\n';
		close_resource_directory();
		return 1;
	}
}
