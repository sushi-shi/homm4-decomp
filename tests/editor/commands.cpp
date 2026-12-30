// The commands of the main window, as the original carries them out: files, scenarios, levels, the clipboard, the search and
// what the pointer does on the map.
#include "precompiled.h"

#include "editor_test.h"

#include <filesystem>
#include <fstream>
#include <stdexcept>

#include "campaign_editor_strings.h"
#include "campaign_io.h"
#include "dialogs/FileDialog.h"
#include "editor_ownable_adv_object.h"
#include "format_string.h"
#include "objects.h"
#include "platform/file.h"
#include "replace_keywords.h"
#include "settings.h"

namespace
{
	namespace fs = std::filesystem;
	using namespace dialogs;
	using editor_test::check;
	using editor_test::t_session;

	auto const k_accept = [](Dialog& dialog) { press(dialog, IDOK); };

	// All texts of a message box, one after the other.
	std::string words(Dialog const& dialog)
	{
		std::string all = dialog.text();

		for (auto* control : dialog.children())
			if (control->kind() == Kind::Text)
				all += '\n' + control->text();
		return all;
	}

	auto expect(std::string const& text, i32 answer)
	{
		return [=](Dialog& dialog) {
			// The box breaks its lines at spaces.
			auto plain = [](std::string s) {
				std::erase_if(s, [](char c) { return c == '\n' || c == ' '; });
				return s;
			};

			check(plain(words(dialog)).find(plain(text)) != std::string::npos,
			      "Expected the message \"" + text + "\" and got \"" + words(dialog) + "\".");
			press(dialog, answer);
		};
	}

	t_editor_adventure_map const& map_of(t_session& session)
	{
		return session.window.current()->map();
	}

	void new_map(t_session& session, bool campaign)
	{
		session.player.then([campaign](Dialog& dialog) {
			if (campaign)
				press(dialog, IDC_NEW_CAMPAIGN_MULTI_SCENARIO);
			press(dialog, IDC_NEW_MAP_SMALL);
			press(dialog, IDOK);
		});
		check(session.window.command(ID_FILE_NEW), "There is no new map.");
	}

	i32 count_objects(t_editor_adventure_map const& map)
	{
		i32 count = 0;

		for (i32 id = map.get_first_object_id(); id != -1; id = map.get_next_object_id(id))
			++count;
		return count;
	}

	Point middle(Canvas const& canvas)
	{
		return { canvas.client().width / 2, canvas.client().height / 2 };
	}

	// Where on the view an object can be taken hold of.
	Point point_of(editor::t_map_view& view, i32 id)
	{
		auto area = view.client();

		for (i32 y = 4; y < area.height; y += 8)
			for (i32 x = 4; x < area.width; x += 8)
			{
				view.movePointer({ x, y }, true);
				if (view.object_at_pointer() == id)
					return { x, y };
			}
		throw std::runtime_error("The object is not in sight.");
	}

	void drag(editor::t_map_view& view, Point from, Point to, u32 first_keys, u32 last_keys)
	{
		view.movePointer(from, true, first_keys);
		view.pressButton(MouseButton::Left, first_keys);
		view.movePointer({ from.x + 10, from.y + 10 }, true, first_keys);
		view.movePointer(to, true, last_keys);
		view.releaseButton(MouseButton::Left, last_keys);
	}

	void test_start(t_session& session)
	{
		auto& window = session.window;
		auto& area = dynamic_cast<editor::t_work_area&>(*window.contents());

		check(window.state(ID_VIEW_ANIMATION).checked, "The animation is off at the start.");
		check(window.state(ID_TOOLS_TERRAIN_TOOL).checked && area.brush_side() == 2, "The first brush does not have 2 x 2 tiles.");
		check(area.elevation().size == 1 && area.elevation().distance == 1, "The elevation tool begins with other options.");
		check(window.command(ID_TOOLS_ERASER), "There is no eraser without a map.");
		auto& options = area.get<Dialog>(IDD_TERRAIN_TOOL);

		check(options.control(IDC_TERRAIN_TYPE).isVisible() && !options.control(IDC_TERRAIN_TYPE).isEnabled(),
		      "The eraser has a type of terrain.");
		check(window.command(ID_TOOLS_TERRAIN_TOOL), "The terrain tool is gone.");
		// Every item of the menu has a handler, and what is disabled now needs a map or a campaign.
		new_map(session, true);
		for (auto& menu : window.menu().items())
			for (auto& item : menu.submenu->items())
				if (item.command)
				{
					auto state = window.state(item.command);
					bool later = item.command == ID_EDIT_UNDO || item.command == ID_EDIT_REDO || item.command == ID_EDIT_CUT
					          || item.command == ID_EDIT_COPY || item.command == ID_EDIT_PASTE || item.command == ID_EDIT_DELETE
					          || item.command == ID_EDIT_PROPERTIES || item.command == ID_VIEW_UNDERGROUND
					          || item.command == ID_CAMPAIGN_MOVE_SCENARIO_FORWARD
					          || item.command == ID_CAMPAIGN_MOVE_SCENARIO_BACKWARD
					          || (item.command >= ID_FILE_MRU_FIRST && item.command < ID_FILE_MRU_FIRST + 4);

					check(state.enabled || later, "Disabled without a reason: " + item.text);
				}
		check(window.command(ID_FILE_CLOSE) && !window.current(), "An untouched campaign did not close.");
	}

	void test_files(t_session& session)
	{
		auto& window = session.window;
		auto folder = fs::path(platform::file_to_write("Maps/x")).parent_path();
		auto broken = (folder / "Broken.h4c").string();
		auto newer = (folder / "Newer.h4c").string();

		std::ofstream(broken, std::ios::binary) << "This is no campaign.";
		std::ofstream(newer, std::ios::binary) << "H4CAMPAIGN" << char(99) << char(0) << char(0) << char(0) << char(0);
		session.player.then(expect(format_string(k_campaign_file_invalid_fmt_str.get(), broken.c_str()), IDOK));
		window.open(broken);
		check(!window.current(), "A broken file opened.");
		session.player.then(expect(format_string(k_incorrect_campaign_version_str.get(), newer.c_str(), 22, 99), IDOK));
		window.open(newer);
		check(!window.current(), "A file of another version opened.");

		// No for the first and Cancel for the second closes neither.
		new_map(session, false);
		auto* first = window.current();

		new_map(session, false);
		auto* second = window.current();

		check(first->name() != second->name(), "Two new maps have the same title.");
		for (auto* document : { first, second })
			document->set_num_levels(2);
		session.player.then(expect("Save changes to " + first->name() + "?", IDNO));
		session.player.then(expect("Save changes to " + second->name() + "?", IDCANCEL));
		check(!window.onClose() && window.current() == second && window.command(ID_NEXT_PANE) && window.current() == first,
		      "Cancel lost a file.");

		// An untitled map gets the name of its file, which is a step to undo.
		auto path = (folder / "Commands.h4c").string();

		fs::remove(path);
		check(!first->map().is_map_name_set(), "A new map has a name.");
		session.player.then([&](Dialog& dialog) { typeFile(dialog, path); });
		check(window.command(ID_FILE_SAVE) && !first->modified() && first->map().get_map_name() == "Commands",
		      "The map did not get the name of the file.");
		check(window.command(ID_EDIT_UNDO) && !first->map().is_map_name_set() && first->modified(),
		      "Undo did not take the name away.");
		check(window.command(ID_EDIT_REDO) && !first->modified(), "Redo lost the saved state.");
		check(window.title() == "Commands - " + std::string(editor::k_window_title), "Wrong title: " + window.title());

		// The files opened last, the last one first.
		auto& recent = editor::get_settings().recent_files;

		check(recent.size() == 1 && recent[0] == path, "The saved file is not in the menu.");
		check(window.state(ID_FILE_MRU_FIRST).text == "&1 Commands.h4c" && window.state(ID_FILE_MRU_FIRST + 1).hidden,
		      "The menu does not show the recent file.");
		check(window.command(ID_FILE_CLOSE), "Could not close the saved map.");
		i32 number = 0;

		for (auto const& entry : fs::recursive_directory_iterator(platform::installed_maps()))
			if (entry.path().extension() == ".h4c" && number < 4)
			{
				window.open(entry.path().string());
				check(window.current() && window.command(ID_FILE_CLOSE), "Could not open and close an installed map.");
				++number;
				check(recent[0] == fs::absolute(entry.path()).lexically_normal().string(), "The last file is not the first.");
			}
		check(number == 4 && recent.size() == 4 && window.state(ID_FILE_MRU_FIRST + 3).enabled
		      && std::find(recent.begin(), recent.end(), path) == recent.end(), "The menu does not have the last four files.");
		std::string fourth = recent[3];

		check(window.command(ID_FILE_MRU_FIRST + 3) && window.current()->path() == fourth && recent[0] == fourth,
		      "The fourth file did not open.");
		check(window.command(ID_FILE_CLOSE), "Could not close the fourth file.");
		window.show_document(0);
		session.player.then(expect("Save changes to " + window.current()->name() + "?", IDNO));
		check(window.command(ID_FILE_CLOSE) && !window.current(), "A map stayed open.");
		for (auto const& file : { broken, newer, path })
			fs::remove(file);
	}

	void test_scenarios(t_session& session)
	{
		auto& window = session.window;
		auto& view = window.view();
		auto folder = fs::path(platform::file_to_write("Maps/x")).parent_path();
		auto single = (folder / "Single.h4c").string();
		auto several = (folder / "Several.h4c").string();

		new_map(session, true);
		auto& document = *window.current();
		auto count = [&] { return document.campaign().get_map_count(); };

		// Three scenarios, each new one at the end although the first is shown.
		for (i32 expected = 2; expected <= 3; ++expected)
		{
			window.show_scenario(0);
			session.player.then(k_accept);
			check(window.command(ID_CAMPAIGN_NEW_SCENARIO) && count() == expected && document.position() == expected - 1,
			      "A new scenario did not go to the end.");
		}
		document.save(several);

		// The name that a scenario is exported under is its own. An untitled one has none.
		fs::remove(single);
		document.map().set_map_name("The last one");
		session.player.then([&](Dialog& dialog) {
			for (auto* control : dialog.children())
				if (control->kind() == Kind::Edit)
					check(control->text() == "The last one.h4c", "Exporting offers " + control->text());
			typeFile(dialog, single);
		});
		check(window.command(ID_CAMPAIGN_EXPORT_SCENARIO) && fs::exists(single), "The scenario was not exported.");
		window.show_scenario(0);
		session.player.then([&](Dialog& dialog) { typeFile(dialog, single); });
		check(window.command(ID_CAMPAIGN_IMPORT_SCENARIO) && count() == 4 && document.position() == 3
		      && document.map().get_map_name() == "The last one", "The imported scenario is not the last.");
		session.player.then([&](Dialog& dialog) { typeFile(dialog, several); });
		session.player.then(expect(replace_keywords(k_file_is_not_single_scenario_fmt_str, "%file_name", several), IDOK));
		check(window.command(ID_CAMPAIGN_IMPORT_SCENARIO) && count() == 4, "A campaign was imported as a scenario.");
		check(window.command(ID_EDIT_UNDO) && count() == 3 && document.position() == 2, "Undo did not show the neighbor.");

		// Each scenario stays where it was, with its level and its grid.
		window.show_scenario(1);
		view.move({ 700, 500 });
		check(window.command(ID_VIEW_TILE_GRID), "There is no grid.");
		auto before = view.state();

		window.show_scenario(0);
		check(!window.state(ID_VIEW_TILE_GRID).checked, "The grid is on for all scenarios.");
		view.move({ 100, 200 });
		window.show_scenario(1);
		check(view.state().position == before.position && window.state(ID_VIEW_TILE_GRID).checked,
		      "A scenario did not come back as it was.");

		// A step changes its own scenario and leaves the one that is shown.
		window.show_scenario(0);
		session.player.then(expect(k_query_create_second_level_str, IDCANCEL));
		check(window.state(ID_CAMPAIGN_ADD_SECOND_LEVEL).text == k_caption_create_second_level_str.get()
		      && window.command(ID_CAMPAIGN_ADD_SECOND_LEVEL) && document.map().get_num_levels() == 1, "Cancel added a level.");
		session.player.then(k_accept);
		check(window.command(ID_CAMPAIGN_ADD_SECOND_LEVEL) && document.map().get_num_levels() == 2 && view.level() == 0,
		      "The second level did not come.");
		window.show_scenario(1);
		check(window.command(ID_EDIT_UNDO) && document.position() == 1, "Undo went to another scenario.");
		window.show_scenario(0);
		check(document.map().get_num_levels() == 1 && window.command(ID_EDIT_REDO) && document.map().get_num_levels() == 2,
		      "Undo or Redo did not reach the scenario behind.");

		// An object of the second level goes with it.
		check(window.command(ID_VIEW_UNDERGROUND) && view.level() == 1, "There is no underground.");
		check(session.window.state(ID_CAMPAIGN_ADD_SECOND_LEVEL).text == k_caption_destroy_second_level_str.get(),
		      "The command does not offer to destroy the level.");
		t_adv_object_palette_metagroup groups;

		check(editor::load_palettes(groups), "No palettes.");
		auto const& object = groups.get_group(0).get_palette(0).get_object(0);
		i32 center = document.map().get_size() / 2;

		view.select(editor::place_object(document, editor::copy_object(object), { center, center, 1 }));
		check(count_objects(document.map()) == 1, "The object is not there.");
		session.player.then(expect(k_query_destroy_second_level_str, IDOK));
		check(window.command(ID_CAMPAIGN_ADD_SECOND_LEVEL) && document.map().get_num_levels() == 1
		      && count_objects(document.map()) == 0 && view.level() == 0 && view.selected() == -1, "The second level left something.");
		check(window.command(ID_EDIT_UNDO) && document.map().get_num_levels() == 2 && count_objects(document.map()) == 1,
		      "Undo did not bring the level back.");
		document.save(several);
		check(window.command(ID_FILE_CLOSE), "The campaign did not close.");
		fs::remove(single);
		fs::remove(several);
	}

	void test_pointer(t_session& session)
	{
		auto& window = session.window;
		auto& view = window.view();
		i32 id = editor_test::place_new<t_editor_ownable_adv_object>(session);
		auto& document = *window.current();
		auto name = map_of(session).get_editor_object(id).get_name();

		check(window.command(ID_TOOLS_SELECTION_TOOL), "No selection tool.");

		// The status bar counts from one.
		view.movePointer(middle(view), true);
		auto tile = *view.tile_at_pointer();
		auto& panes = window.statusBar().panes();

		check(panes[1].text.ends_with(" " + std::to_string(tile.row + 1)) && panes[2].text.ends_with(" " + std::to_string(tile.column + 1))
		      && panes[3].text.ends_with(" 1"), "Wrong place: " + panes[1].text + ", " + panes[2].text + ", " + panes[3].text);

		// The pointer names the object, a click selects it, the right button opens its menu.
		Point handle = point_of(view, id);

		check(view.tip() == name, "The object has no tip.");
		view.pressButton(MouseButton::Left);
		view.releaseButton(MouseButton::Left);
		check(view.selected() == id, "A click did not select the object.");
		auto where = map_of(session).get_object_pos(id);
		i32 const steps = document.can_undo();

		// Ctrl counts when the button comes up.
		Point target{ handle.x + 200, handle.y + 60 };

		drag(view, handle, target, 0, kControl);
		i32 copy = view.selected();

		check(copy != id && count_objects(map_of(session)) == 2 && map_of(session).get_object_pos(id) == where
		      && map_of(session).get_object_pos(copy) != where, "Ctrl at the drop did not copy.");
		check(window.command(ID_EDIT_UNDO) && count_objects(map_of(session)) == 1 && view.selected() == -1, "The copy stayed.");
		drag(view, point_of(view, id), target, kControl, 0);
		check(count_objects(map_of(session)) == 1 && map_of(session).get_object_pos(id) != where, "Ctrl at the start copied.");
		check(window.command(ID_EDIT_UNDO) && map_of(session).get_object_pos(id) == where, "The object did not go back.");

		// Escape gives the object up where it is.
		view.movePointer(handle, true);
		view.pressButton(MouseButton::Left);
		view.movePointer(target, true);
		check(view.holding(), "Nothing is dragged.");
		session.desktop.pressKey({ Key::Escape, 0 });
		view.releaseButton(MouseButton::Left);
		check(!view.holding() && map_of(session).get_object_pos(id) == where, "Escape did not end the drag.");

		// The menu: Delete, and nothing beside the object.
		session.player.thenDesktop([](Desktop& desktop) {
			auto& items = desktop.contextMenu()->items();

			check(items.size() == 2 && items[0].text == k_context_menu_properties_str.get()
			      && items[1].text == k_context_menu_delete_str.get(), "Wrong menu.");
			desktop.chooseFromContextMenu(ID_EDIT_DELETE);
		});
		view.movePointer(handle, true);
		view.pressButton(MouseButton::Right);
		view.releaseButton(MouseButton::Right);
		check(count_objects(map_of(session)) == 0 && window.command(ID_EDIT_UNDO), "The menu did not delete the object.");
		view.movePointer({ 5, 5 }, true);
		view.pressButton(MouseButton::Right);
		view.releaseButton(MouseButton::Right);
		check(session.player.isDone(), "A menu opened on the ground.");

		// The right button drags the map, and so does Shift alone.
		auto position = view.state().position;

		view.movePointer(middle(view), true);
		view.pressButton(MouseButton::Right);
		view.movePointer({ middle(view).x - 50, middle(view).y - 30 }, true);
		view.releaseButton(MouseButton::Right);
		check(view.state().position == position + t_screen_point(50, 30), "The right button did not drag the map.");
		view.movePointer(middle(view), true);
		view.movePointer({ middle(view).x + 50, middle(view).y + 30 }, true, kShift);
		check(view.state().position == position, "Shift did not move the map.");

		// A double click and Enter open the properties.
		for (bool with_key : { false, true })
		{
			bool opened = false;

			session.player.then([&](Dialog& dialog) {
				opened = true;
				press(dialog, IDCANCEL);
			});
			view.movePointer(point_of(view, id), true);
			view.pressButton(MouseButton::Left);
			view.releaseButton(MouseButton::Left);
			if (with_key)
				session.desktop.pressKey({ Key::Enter, 0 });
			else
				view.doubleClick();
			view.releaseButton(MouseButton::Left);
			check(opened, "The properties did not open.");
		}
		check(steps == document.can_undo(), "Selecting made a step.");
		// Retail bug: the object stays selected where nobody sees it.
		session.player.then(k_accept);
		check(window.command(ID_CAMPAIGN_ADD_SECOND_LEVEL) && window.command(ID_VIEW_UNDERGROUND) && view.selected() == id,
		      "The object lost its selection with the level.");
		check(window.command(ID_EDIT_DELETE) && count_objects(map_of(session)) == 0, "Delete did not reach the other level.");
		document.save(platform::file_to_write("Maps/Pointer.h4c"));
		check(window.command(ID_FILE_CLOSE), "The map did not close.");
		fs::remove(platform::file_to_write("Maps/Pointer.h4c"));
	}

	void test_clipboard(t_session& session)
	{
		auto& window = session.window;
		auto& view = window.view();
		i32 id = editor_test::place_new<t_editor_ownable_adv_object>(session);
		auto* source = window.current();
		auto name = map_of(session).get_editor_object(id).get_name();
		auto where = map_of(session).get_object_pos(id);

		check(window.command(ID_EDIT_COPY) && window.state(ID_EDIT_PASTE).enabled, "Nothing was copied.");
		// Paste puts it beside the selected one and goes there, wherever the pointer is.
		view.move({ 0, 0 });
		view.movePointer(middle(view), true);
		check(window.command(ID_EDIT_PASTE), "Paste failed.");
		i32 pasted = view.selected();

		check(pasted != id && map_of(session).get_object_pos(pasted) == where + t_map_point_2d(0, 2), "Paste chose another place.");
		check(view.state().position != t_screen_point(0, 0), "Paste did not go to the object.");
		// Ctrl+V puts it at the pointer.
		view.movePointer({ 300, 200 }, true);
		auto tile = *view.tile_at_pointer();

		session.desktop.pressKey({ Key('V'), kControl });
		check(map_of(session).get_object_pos(view.selected()) == tile, "Ctrl+V did not paste at the pointer.");
		check(map_of(session).get_editor_object(view.selected()).get_name() == name, "Another object was pasted.");
		// And with the pointer elsewhere beside the selected one.
		tile = map_of(session).get_object_pos(view.selected());
		view.movePointer({ -20, -20 }, false);
		session.desktop.pressKey({ Key('V'), kControl });
		check(map_of(session).get_object_pos(view.selected()) == tile + t_map_point_2d(0, 2), "Ctrl+V needs the pointer.");
		// Rock takes it too; only a drag is refused there.
		check(window.command(ID_TOOLS_ROCK_TERRAIN_TOOL), "No rock tool.");
		auto& options = window.contents()->get<Dialog>(IDD_TERRAIN_TOOL);

		choose(options, IDC_TERRAIN_TYPE, 1);
		press(options, IDC_LARGE_BRUSH);
		view.movePointer(middle(view), true);
		view.pressButton(MouseButton::Left);
		view.releaseButton(MouseButton::Left);
		tile = *view.tile_at_pointer();
		check(map_of(session).get_const_tile(tile).get_rock_terrain_type() != k_rock_none, "There is no rock.");
		session.desktop.pressKey({ Key('V'), kControl });
		check(map_of(session).get_object_pos(view.selected()) == tile && window.state(ID_TOOLS_SELECTION_TOOL).checked,
		      "Rock refused the object.");

		// Another map, and another run of the editor.
		check(window.command(ID_EDIT_CUT) && view.selected() == -1, "Cut left the object.");
		new_map(session, false);
		check(window.command(ID_EDIT_PASTE) && count_objects(map_of(session)) == 1, "The other map did not get the object.");
		session.player.setClipboardData("text/plain", "A text");
		check(!window.command(ID_EDIT_PASTE), "A text was pasted.");
		session.player.then(expect("Save changes to", IDNO));
		check(window.command(ID_FILE_CLOSE) && window.current() == source, "The map did not close.");
		session.player.then(expect("Save changes to", IDNO));
		check(window.command(ID_FILE_CLOSE), "The map did not close.");
	}

	void test_search(t_session& session)
	{
		auto& window = session.window;
		auto& view = window.view();
		i32 first = editor_test::place_new<t_editor_ownable_adv_object>(session);
		auto& document = *window.current();
		auto place = map_of(session).get_object_pos(first);
		auto const& object = map_of(session).get_editor_object(first);
		auto& names = window.object_names();
		i32 index = std::find(names.begin(), names.end(), object.get_name()) - names.begin();

		check(names.size() > 300 && index < i32(names.size()), "The box does not have the types of all objects.");
		// Four of a kind, the third on the other level.
		document.set_num_levels(2);
		window.show_document(0);
		i32 ids[4]{ first };

		for (i32 i = 1; i < 4; ++i)
			ids[i] = editor::place_object(document, editor::copy_object(map_of(session).get_editor_object(first)),
			                              { place.row + 6 * (i % 2), place.column + 6 * (i / 2), i == 2 ? 1 : 0 });
		window.set_find_index(index);
		check(view.selected() == ids[0] && window.boxes().find_box().selected() == index, "The box did not find the first.");
		check(window.command(ID_EDIT_FIND_NEXT) && view.selected() == ids[1], "Find Next did not go on.");
		// Another selection does not matter.
		view.select(ids[3]);
		check(window.command(ID_EDIT_FIND_NEXT) && view.selected() == ids[2] && view.level() == 1, "The search forgot its place.");
		check(window.command(ID_EDIT_FIND_PREVIOUS) && view.selected() == ids[1] && view.level() == 0, "Find Previous went wrong.");
		// When the object goes, the search is at the one before it.
		view.select(ids[1]);
		check(window.command(ID_EDIT_DELETE) && window.command(ID_EDIT_FIND_NEXT) && view.selected() == ids[2],
		      "The search did not survive the deletion.");
		check(window.command(ID_EDIT_FIND_NEXT) && window.command(ID_EDIT_FIND_NEXT) && view.selected() == ids[0],
		      "The search did not begin again.");
		// Ctrl+F needs a click on the object, and looks for its type from the first on.
		window.set_find_index(index == 0 ? 1 : 0);
		check(window.command(ID_TOOLS_SELECTION_TOOL), "No selection tool.");
		view.center_on_object(ids[3]);
		view.movePointer(point_of(view, ids[3]), true);
		view.pressButton(MouseButton::Left);
		view.releaseButton(MouseButton::Left);
		session.desktop.pressKey({ Key('F'), kControl });
		check(window.boxes().find_box().selected() == index && view.selected() == ids[0], "Ctrl+F did not find the type.");
		// The menu asks for the type.
		view.select(-1);
		session.player.then([&](Dialog& dialog) {
			auto& list = dialog.get<List>(1'200);

			check(list.count() == i32(names.size()) && list.selected() == index, "The question has other types.");
			press(dialog, IDOK);
		});
		check(window.command(ID_EDIT_FIND_OBJECT_TYPE) && view.selected() == ids[0], "The menu did not find the type.");
		session.player.then(expect("Save changes to", IDNO));
		check(window.command(ID_FILE_CLOSE) && !window.command(ID_EDIT_FIND_NEXT), "The search works without a map.");
	}

	void test_players(t_session& session)
	{
		auto& window = session.window;
		auto& box = window.boxes().player_box();

		check(box.count() == 7 && box.itemText(0) == k_gray_player_name_str.get() && window.get_player() == k_player_gray,
		      "Wrong players in the toolbar.");
		box.choose(box.itemWith(k_player_green));
		check(window.get_player() == k_player_green && window.state(ID_PLAYER_GREEN).checked, "The box did not choose the player.");
		session.player.thenDesktop([](Desktop& desktop) {
			auto& items = desktop.contextMenu()->items();

			check(items.size() == 7 && items[0].command == ID_PLAYER_GRAY && items[1].command == ID_PLAYER_RED, "Wrong menu.");
			desktop.chooseFromContextMenu(ID_PLAYER_BLUE);
		});
		check(window.command(ID_TOOLS_PLAYER) && window.get_player() == k_player_blue && box.selectedData(-1) == k_player_blue,
		      "The menu did not choose the player.");
		// An object from a palette is that player's.
		new_map(session, false);
		auto& area = dynamic_cast<editor::t_work_area&>(*window.contents());
		auto& palette = *area.palettes.get_active_window();
		auto& view = window.view();
		auto place = palette.get_object_rect(0);

		palette.movePointer({ place.left + 20, place.top + 20 }, true);
		palette.pressButton(MouseButton::Left);
		palette.releaseButton(MouseButton::Left);
		view.movePointer(middle(view), true);
		view.pressButton(MouseButton::Left);
		view.releaseButton(MouseButton::Left);
		auto const* town = dynamic_cast<t_editor_ownable_adv_object const*>(&map_of(session).get_editor_object(view.selected()));

		check(town && town->get_owner() == k_player_blue && map_of(session).is_player_present(k_player_blue),
		      "The object belongs to somebody else.");
		window.set_player(k_player_gray);
	}

	// Undo can bring back a marked area, and shows it.
	void test_area(t_session& session)
	{
		auto& window = session.window;
		auto& view = window.view();
		auto& overview = *view.overview;
		auto& panel = window.contents()->get<Dialog>(IDD_OBSTACLE_TOOL);

		check(window.command(ID_TOOLS_FOREST_MOUNTAIN_TOOL), "No forest tool.");
		check(panel.get<Combo>(IDC_OBSTACLE_BRUSH_SIZE).selected() == 2, "The tools have different brushes.");
		view.movePointer(middle(view), true);
		u32 version = overview.version();

		view.pressButton(MouseButton::Left);
		view.releaseButton(MouseButton::Left);
		check(map_of(session).has_obstacle_area() && overview.version() != version, "The overview does not show the area.");
		check(window.command(ID_TOOLS_SELECTION_TOOL) && !map_of(session).has_obstacle_area(), "The area stayed.");
		check(window.command(ID_EDIT_UNDO) && map_of(session).has_obstacle_area()
		      && window.state(ID_TOOLS_FOREST_MOUNTAIN_TOOL).checked && panel.isVisible(), "The area came back unseen.");
		// Away with the areas of all files.
		auto* first = window.current();

		new_map(session, false);
		check(window.command(ID_TOOLS_ERASER) && !first->map().has_obstacle_area(), "Another file kept its area.");
		check(window.command(ID_FILE_CLOSE), "The map did not close.");
		// The stroke goes on at the edge of the view, and stays around the middle when the size changes.
		auto& options = window.contents()->get<Dialog>(IDD_TERRAIN_TOOL);

		press(options, IDC_SMALL_BRUSH);
		view.movePointer(middle(view), true);
		auto small = *view.brush_position();

		press(options, IDC_LARGE_BRUSH);
		check(*view.brush_position() == small + t_map_point_2d(-1, -1), "The brush lost its middle.");
		view.pressButton(MouseButton::Left);
		view.movePointer({ view.client().width + 90, middle(view).y }, false);
		check(view.brush_position().has_value(), "The stroke ended at the edge.");
		view.releaseButton(MouseButton::Left);
		session.player.then(expect("Save changes to", IDNO));
		check(window.command(ID_FILE_CLOSE), "The map did not close.");
	}

	// What is left of the menus, and the overview.
	void test_rest(t_session& session)
	{
		auto& window = session.window;
		auto& view = window.view();
		auto& area = dynamic_cast<editor::t_work_area&>(*window.contents());

		session.player.then([](Dialog& dialog) {
			check(dialog.find(IDR_MAINFRAME) && !words(dialog).empty(), "The about box is empty.");
			press(dialog, IDOK);
		});
		check(window.command(ID_APP_ABOUT), "There is no about box.");
		session.player.then(expect("campaign_editor_help.chm", IDOK));
		check(window.command(ID_HELP_USING), "There is no help.");
		// The palettes come with a map.
		new_map(session, true);
		check(area.palettes.isVisible() && window.command(ID_VIEW_OBJECT_PALETTES) && !area.palettes.isVisible()
		      && !window.state(ID_VIEW_OBJECT_PALETTES).checked, "The palettes do not go.");
		check(window.command(ID_VIEW_OBJECT_PALETTES) && area.palettes.isVisible(), "The palettes do not come back.");

		// The overview brings what is under the pointer to the middle, also while it is dragged.
		auto& overview = area.overview;
		auto const size = overview.client();
		auto middle_of = [&] {
			auto const state = view.state();
			return t_screen_point(state.position.x + view.client().width / 2, state.position.y + view.client().height / 2);
		};

		overview.movePointer({ size.width / 2, size.height / 2 }, true);
		overview.pressButton(MouseButton::Left);
		auto const center = middle_of();

		overview.movePointer({ size.width / 2 + size.width / 8, size.height / 2 }, true);
		auto const right = middle_of();

		overview.releaseButton(MouseButton::Left);
		overview.movePointer({ size.width / 2, size.height / 2 + size.height / 8 }, true);
		check(right.x > center.x && std::abs(right.y - center.y) <= 1 && middle_of().x == right.x, "The overview does not move the map.");

		// The order of the scenarios.
		auto& document = *window.current();

		document.map().set_map_name("First");
		session.player.then(k_accept);
		check(window.command(ID_CAMPAIGN_NEW_SCENARIO), "No second scenario.");
		window.show_scenario(0);
		check(!window.state(ID_CAMPAIGN_MOVE_SCENARIO_FORWARD).enabled && window.command(ID_CAMPAIGN_MOVE_SCENARIO_BACKWARD)
		      && document.position() == 1 && document.map().get_map_name() == "First"
		      && !window.state(ID_CAMPAIGN_MOVE_SCENARIO_BACKWARD).enabled, "The scenario did not move back.");
		check(window.command(ID_CAMPAIGN_MOVE_SCENARIO_FORWARD) && document.position() == 0
		      && document.map().get_map_name() == "First", "The scenario did not move forward.");

		// The files, one after the other in both directions.
		new_map(session, false);
		auto* second = window.current();

		check(second != &document && window.command(ID_PREV_PANE) && window.current() == &document
		      && window.command(ID_PREV_PANE) && window.current() == second && window.command(ID_NEXT_PANE)
		      && window.current() == &document, "The files do not take turns.");
		while (window.current())
		{
			if (window.current()->modified())
				session.player.then(expect("Save changes to", IDNO));
			check(window.command(ID_FILE_CLOSE), "The file did not close.");
		}
	}

	void test_layout()
	{
		{
			t_session session;
			auto& window = session.window;
			auto& area = dynamic_cast<editor::t_work_area&>(*window.contents());

			check(window.command(ID_VIEW_MINI_MAP) && window.command(ID_VIEW_STATUS_BAR) && window.command(ID_VIEW_TOOLBAR)
			      && window.command(ID_VIEW_TOOL_OPTIONS), "The bars do not go.");
			new_map(session, false);
			choose(area.palettes, 1, 1);
			check(window.onClose(), "The editor did not close.");
		}
		{
			t_session session;
			auto& window = session.window;
			auto& area = dynamic_cast<editor::t_work_area&>(*window.contents());

			check(!area.overview.isVisible() && !window.statusBar().isVisible() && !window.toolbars()[0]->isVisible()
			      && !area.shows_options() && area.shows_palettes(), "The bars came back.");
			check(area.palettes.get<Combo>(1).selected() == 1, "The group of palettes was forgotten.");
		}
	}
}

static editor_test::t_test const test("commands", [] {
	platform::delete_file("campaign_editor.settings");
	platform::delete_file("Data/current.aop");
	{
		t_session session;

		test_start(session);
		test_files(session);
		test_scenarios(session);
		test_pointer(session);
		test_clipboard(session);
		test_search(session);
		test_players(session);
		test_area(session);
		test_rest(session);
		check(session.player.isDone(), "The editor did not show an expected dialog.");
	}
	test_layout();
	platform::delete_file("campaign_editor.settings");
});
