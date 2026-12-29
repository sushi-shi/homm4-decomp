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

	t_level_map_point_2d exercise_brush(editor::t_editor_window& window)
	{
		auto& view = window.view();
		auto& options = window.contents()->get<Dialog>(IDD_TERRAIN_TOOL);
		auto area = view.client();
		Point middle{ area.width / 2, area.height / 2 };
		auto tile = [&](t_level_map_point_2d pos) -> auto const& { return window.current()->map().get_const_tile(pos); };

		check(window.state(ID_TOOLS_TERRAIN_TOOL).checked && options.isVisible(), "Terrain choices did not open.");
		press(options, IDC_MEDIUM_BRUSH);
		view.movePointer(middle, true);
		auto start = view.brush_position();

		check(start.has_value(), "The brush missed the map.");
		auto original = tile(*start).get_terrain();
		t_terrain_type first = original == k_terrain_dirt ? k_terrain_rough : k_terrain_dirt;

		choose(options, IDC_TERRAIN_TYPE, 2 * first);
		view.pressButton(MouseButton::Left);
		view.movePointer({ middle.x + 120, middle.y + 40 }, true);
		auto end = view.brush_position();

		view.releaseButton(MouseButton::Left);
		check(end && *start != *end, "Dragging the brush did not move it.");
		check(tile(*start).get_terrain() == first && tile(*end).get_terrain() == first, "A stroke missed its end.");
		check(tile(*end + t_map_point_2d(1, 1)).get_terrain() == first, "Medium brush did not cover two tiles.");
		check(window.command(ID_EDIT_UNDO) && tile(*start).get_terrain() == original && tile(*end).get_terrain() == original,
		      "One stroke should be one change.");
		check(window.command(ID_EDIT_REDO) && tile(*start).get_terrain() == first, "Redo lost a terrain change.");
		check(window.command(ID_TOOLS_ROAD_TOOL), "Could not switch to roads.");
		press(options, IDC_SMALL_BRUSH);
		choose(options, IDC_TERRAIN_TYPE, k_road_dirt);
		view.movePointer(middle, true);
		auto road = *view.brush_position();

		view.pressButton(MouseButton::Left);
		view.releaseButton(MouseButton::Left);
		check(tile(road).get_road_type() == k_road_dirt, "Road did not take.");
		check(window.command(ID_TOOLS_ROCK_TERRAIN_TOOL), "Could not switch to rock.");
		choose(options, IDC_TERRAIN_TYPE, k_rock_cave);
		view.pressButton(MouseButton::Left);
		view.releaseButton(MouseButton::Left);
		check(tile(road).get_rock_terrain_type() == k_rock_cave, "Cave wall did not take.");
		choose(options, IDC_TERRAIN_TYPE, k_rock_none);
		view.pressButton(MouseButton::Left);
		view.releaseButton(MouseButton::Left);
		check(tile(road).get_rock_terrain_type() == k_rock_none, "Rock eraser failed.");
		check(window.command(ID_TOOLS_ROAD_TOOL) && options.get<Combo>(IDC_TERRAIN_TYPE).selected() == k_road_dirt,
		      "Tool switch lost the road type.");
		check(window.command(ID_TOOLS_ELEVATION_TOOL), "Could not switch to elevation.");
		auto& sliders = window.contents()->get<Dialog>(IDD_ELEVATION_TOOL);

		check(sliders.isVisible() && !options.isVisible(), "Both tool panels are visible.");
		auto center = *view.vertex_at_pointer();
		auto height = [&] { return window.current()->map().get_const_tile_vertex(center).get_height(); };
		i32 start_height = height();

		view.pressButton(MouseButton::Left);
		view.movePointer({ middle.x, middle.y - 16 }, true);
		view.movePointer({ middle.x, middle.y - 32 }, true);
		view.releaseButton(MouseButton::Left);
		check(height() == start_height + 32, "Elevation drifted away from the mouse.");
		check(window.command(ID_EDIT_UNDO) && height() == start_height, "Undo lost the original height.");
		check(window.command(ID_EDIT_REDO) && height() == start_height + 32, "Redo lost a height change.");
		check(window.command(ID_TOOLS_SELECTION_TOOL) && !options.isVisible() && !view.brush_position(),
		      "Selection left a brush active.");
		return road;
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
		auto road = exercise_brush(window);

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
		check(doc->map().get_const_tile(road).get_road_type() == k_road_dirt, "The road disappeared on save.");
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
