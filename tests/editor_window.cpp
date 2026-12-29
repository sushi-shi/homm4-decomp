// Exercise the real commands with a scripted player, then paint a map with
// the same renderer and window as the editor. All writes go under the test root.
#include "precompiled.h"

#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

#include "dialogs/Layout.h"
#include "dialogs/Script.h"
#include "dialogs/WindowPainter.h"
#include "editor_layout.h"
#include "editor_resources.h"
#include "editor_window.h"
#include "map_size.h"
#include "platform/file.h"
#include "platform/window.h"
#include "resource_directory.h"

namespace
{
	namespace fs = std::filesystem;
	using namespace dialogs;

	void check(bool ok, std::string const& description)
	{
		if (!ok)
			throw std::runtime_error(description);
	}

	void exercise_commands()
	{
		Script player;
		Desktop desktop(player, editor::layout);
		editor::t_editor_window window;

		window.placeContents({ 0, 0, 1100, 700 });
		check(!window.command(ID_FILE_SAVE), "Save needs a document.");
		player.then([](Dialog& dialog) {
			check(dialog.id() == IDD_NEW_CAMPAIGN && dialog.text() != "%title", "New Campaign needs its installed texts.");
			check(dialog.radio(IDC_NEW_MAP_SMALL) == k_map_size_medium, "The default map size changed.");
			press(dialog, IDC_NEW_CAMPAIGN_MULTI_SCENARIO);
			press(dialog, IDC_NEW_MAP_SMALL);
			press(dialog, IDOK);
		});
		check(window.command(ID_FILE_NEW), "New failed.");
		auto* doc = window.current();

		check(doc && doc->multiple() && doc->map().get_size() == k_small_map_size, "New campaign or size was lost.");
		check(!window.command(ID_VIEW_UNDERGROUND), "A new one-level map cannot show the underground.");
		check(window.command(ID_CAMPAIGN_ADD_SECOND_LEVEL) && window.view().level() == 1, "Could not add the underground.");
		player.then([](Dialog& dialog) {
			auto& page = *dynamic_cast<Sheet&>(dialog).activePage();

			type(page, IDC_NAME, "The gate");
			type(page, IDC_MAP_DESCRIPTION, "At the castle\nunder the hill.");
			press(page, IDC_MULTIPLAYER);
			press(dialog, IDOK);
		});
		check(window.command(ID_CAMPAIGN_MAP_PROPERTIES), "The general page failed.");
		check(doc->map().get_map_name() == "The gate", "The map name was not applied.");
		check(doc->map().get_map_description() == "At the castle\nunder the hill.", "The description changed.");
		player.then([](Dialog& dialog) {
			auto& page = *dynamic_cast<Sheet&>(dialog).activePage();

			type(page, IDC_NAME, "Test Campaign");
			press(dialog, IDOK);
		});
		check(window.command(ID_CAMPAIGN_CAMPAIGN_PROPERTIES), "The campaign properties failed.");
		player.then([](Dialog& dialog) {
			press(dialog, IDC_NEW_MAP_SMALL);
			press(dialog, IDOK);
		});
		check(window.command(ID_CAMPAIGN_NEW_SCENARIO) && doc->position() == 1, "The new map was not selected.");
		check(window.command(ID_CAMPAIGN_MOVE_SCENARIO_FORWARD) && doc->position() == 0, "Move forward failed.");
		check(window.command(ID_EDIT_UNDO) && doc->position() == 1, "Undo lost the selected map.");
		check(window.command(ID_EDIT_REDO) && doc->position() == 0, "Redo lost the selected map.");
		window.show_scenario(1);
		check(doc->map().get_map_name() == "The gate" && window.hasChanges(), "Scenario selection failed.");
		auto path = platform::file_to_write("Maps/Editor test.h4c");

		doc->save(path);
		check(!window.hasChanges(), "Saved file is still marked as changed.");
		check(window.command(ID_EDIT_UNDO) && window.hasChanges(), "Undo across Save forgot the change.");
		check(window.command(ID_EDIT_REDO) && !window.hasChanges(), "Redo across Save lost the saved revision.");
		check(window.command(ID_FILE_CLOSE) && !window.current(), "Close left a document open.");
		window.open(path);
		doc = window.current();
		check(doc->multiple()->get_name() == "Test Campaign", "Campaign name lost on save.");
		check(doc->campaign().get_map_count() == 2, "Wrong number of scenarios after save.");
		window.show_scenario(1);
		check(doc->map().get_num_levels() == 2 && doc->map().get_map_name() == "The gate", "Map order or levels lost on save.");
		player.then([](Dialog& dialog) { press(dialog, IDYES); });
		check(window.command(ID_CAMPAIGN_REMOVE_SCENARIO) && doc->campaign().get_map_count() == 1,
		      "Remove Scenario failed.");
		check(!window.command(ID_CAMPAIGN_REMOVE_SCENARIO), "Cannot remove the last scenario.");
		check(window.command(ID_EDIT_UNDO) && doc->campaign().get_map_count() == 2, "Undo failed to restore the map.");
		check(player.isDone(), "The editor did not show an expected dialog.");
		check(window.onClose(), "Close cancelled on a clean revision.");
		std::cout << "Created, edited, reordered and reopened the two-scenario campaign.\n";
	}

	void exercise_painter()
	{
		auto painter = openWindow(editor::k_window_title, { 1240, 820 }, roomForDialogs(editor::layout));
		Desktop desktop(*painter, editor::layout);
		editor::t_editor_window window;

		desktop.refresh();
		window.placeContents({ 0, 0, 1200, 720 });
		std::string map;
		for (auto const& entry : fs::recursive_directory_iterator(platform::installed_maps()))
			if (entry.path().extension() == ".h4c")
			{
				map = entry.path().string();
				break;
			}
		check(!map.empty(), "No installed .h4c map to draw.");
		std::cout << "Drawing " << map << std::endl;
		window.open(map);
		desktop.refresh();
		desktop.refresh();
		auto& view = window.view();
		auto area = view.client();

		view.movePointer({ area.width / 2, area.height / 2 }, true);
		auto before = view.tile_at_pointer();

		check(before.has_value(), "No tile at the center.");
		view.turnWheel(3);
		check(view.tile_at_pointer() && *view.tile_at_pointer() != *before, "Wheel did not move the map.");
		window.command(ID_VIEW_TILE_GRID);
		check(window.state(ID_VIEW_TILE_GRID).checked, "View options lost the grid.");
		desktop.refresh();
		check(painter->savePicture(platform::file_to_write("editor-grid.png")), "Could not capture the grid.");
		window.command(ID_VIEW_TILE_GRID);
		desktop.refresh();
		check(painter->savePicture(platform::file_to_write("editor-map.png")), "Could not capture the map.");
		window.command(ID_VIEW_PASSABILITY);
		desktop.refresh();
		check(!window.hasChanges(), "Changing the view marked an installed map as changed.");
		check(window.onClose(), "The editor did not close.");
	}
}

i32 game_main(char const*)
{
	std::cout << std::unitbuf;
	try
	{
		editor::load_resources();
		exercise_commands();
		exercise_painter();
		close_resource_directory();
		return 0;
	}
	catch (std::exception const& error)
	{
		std::cerr << "editor_window: " << error.what() << '\n';
		close_resource_directory();
		return 1;
	}
}
