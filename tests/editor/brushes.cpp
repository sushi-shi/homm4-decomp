// The brushes for obstacles: the page behind "Customize..." with its files, the dialog for a brush, and the tool that uses
// them.
#include "precompiled.h"

#include "editor_test.h"

#include <filesystem>
#include <fstream>
#include <iterator>

#include "campaign_editor_strings.h"
#include "dialogs/WindowPainter.h"
#include "editor_sign.h"
#include "obstacle_brush_properties_dialog.h"
#include "obstacle_paint_brush_list.h"
#include "platform/file.h"
#include "replace_keywords.h"

namespace
{
	namespace fs = std::filesystem;
	using namespace dialogs;
	using editor_test::check;
	using editor_test::t_session;

	t_obstacle_paint_brush& brush_at(i32 index)
	{
		return *std::next(g_obstacle_paint_brushes.begin(), index);
	}

	std::string text_of(Dialog const& dialog)
	{
		std::string all;

		for (auto* control : dialog.children())
			if (control->kind() == Kind::Text)
				all += control->text();
		std::erase_if(all, [](char c) { return c == ' ' || c == '\n'; });
		return all;
	}

	auto answer(std::string text, i32 id)
	{
		std::erase_if(text, [](char c) { return c == ' ' || c == '\n'; });
		return [=](Dialog& dialog) {
			check(text_of(dialog).find(text) != std::string::npos, "Expected \"" + text + "\" and got \"" + text_of(dialog) + "\".");
			press(dialog, id);
		};
	}

	// Drags the first object of the palettes into the layer.
	void drag_from_palette(editor::t_obstacle_brush_properties_dialog& dialog, u32 keys)
	{
		auto& list = *dialog.get_palettes_window().get_active_window();
		auto& layer = dialog.get_layer_window();
		auto corner = [](Control const& control) {
			Point point;

			for (auto const* outer = &control; outer->parent(); outer = outer->parent())
			{
				point.x += outer->rect().x;
				point.y += outer->rect().y;
			}
			return point;
		};

		list.movePointer({ 30, 30 }, true);
		list.pressButton(MouseButton::Left);
		list.movePointer({ 40, 30 }, true);
		list.movePointer({ corner(layer).x - corner(list).x + 30, corner(layer).y - corner(list).y + 30 }, false, keys);
		list.releaseButton(MouseButton::Left, keys);
	}

	void fill_brush(Dialog& dialog)
	{
		auto& edit = dynamic_cast<editor::t_obstacle_brush_properties_dialog&>(dialog);
		auto& layers = edit.get<Combo>(IDC_OBSTACLE_BRUSH_LAYERS);

		check(layers.count() == 1 && !edit.control(IDC_DELETE_LAYER).isEnabled() && !edit.control(IDC_LAYER_WIDTH).isEnabled()
		      && edit.control(IDC_LAYER_FILL_FACTOR).text() == "100" && !edit.control(IDC_OUTER_EXTENSION).isEnabled(),
		      "A new brush does not have one empty layer.");
		// Without a name it is not accepted.
		press(edit, IDOK);
		type(edit, IDC_OBSTACLE_BRUSH_NAME, "Test brush");
		type(edit, IDC_OBSTACLE_BRUSH_DESCRIPTION, "Two layers\nfor a test.");

		// Two objects in the first layer, copied from the palette.
		i32 const count = edit.get_palettes_window().get_active_window()->get_num_objects();

		drag_from_palette(edit, 0);
		drag_from_palette(edit, 0);
		check(edit.get_layer_window().get_num_objects() == 2 && edit.get_palettes_window().get_active_window()->get_num_objects() == count,
		      "Dragging from the palette did not copy.");
		// The weight, by the menu.
		auto& layer = edit.get_layer_window();
		auto rect = layer.get_object_rect(1);

		layer.movePointer({ rect.left + 30, rect.top + 30 }, true);
		layer.pressButton(MouseButton::Right);
		layer.releaseButton(MouseButton::Right);

		// A second layer behind the first.
		type(edit, IDC_LAYER_FILL_FACTOR, "101");
		press(edit, IDC_ADD_LAYER);
		check(layers.count() == 1, "A layer with a wrong number was taken.");
		type(edit, IDC_LAYER_FILL_FACTOR, "60");
		press(edit, IDC_ADD_LAYER);
		check(layers.count() == 2 && layers.selected() == 1 && edit.control(IDC_LAYER_FILL_FACTOR).text() == "100"
		      && edit.get_layer_window().get_num_objects() == 0 && edit.control(IDC_MOVE_LAYER).isEnabled(), "No second layer.");
		drag_from_palette(edit, 0);
		press(edit, IDC_EXTEND_PAST_OUTER);
		type(edit, IDC_OUTER_EXTENSION, "0");
		choose(edit, IDC_OBSTACLE_BRUSH_LAYERS, 0);
		check(layers.selected() == 1, "The layer was left with a wrong number.");
		type(edit, IDC_OUTER_EXTENSION, "3");
		choose(edit, IDC_OBSTACLE_BRUSH_LAYERS, 0);
		check(layers.selected() == 0 && edit.control(IDC_LAYER_FILL_FACTOR).text() == "60" && edit.control(IDC_LAYER_WIDTH).isEnabled()
		      && edit.get_layer_window().get_num_objects() == 2, "The first layer did not come back.");
		type(edit, IDC_LAYER_WIDTH, "0");
		press(edit, IDOK);
		type(edit, IDC_LAYER_WIDTH, "2");
		// The second layer comes first.
		choose(edit, IDC_OBSTACLE_BRUSH_LAYERS, 1);
		press(edit, IDC_MOVE_LAYER);
		check(layers.selected() == 0 && edit.get_layer_window().get_num_objects() == 1
		      && edit.control(IDC_OUTER_EXTENSION).text() == "3", "The layer did not move.");
		// A third one comes and goes.
		press(edit, IDC_ADD_LAYER);
		check(layers.count() == 3 && layers.selected() == 1, "No third layer.");
		press(edit, IDC_DELETE_LAYER);
		check(layers.count() == 2 && layers.selected() == 1 && edit.get_layer_window().get_num_objects() == 2, "Wrong layer deleted.");
		press(edit, IDOK);
	}

	void script_new_brush(Script& player)
	{
		player.then(fill_brush);
		player.then(answer(k_brush_not_named_error, IDOK));
		player.thenDesktop([](Desktop& desktop) {
			auto& items = desktop.contextMenu()->items();

			check(items.size() == 3 && items[2].text == k_context_menu_weight_str.get(), "The menu has no weight.");
			desktop.chooseFromContextMenu(ID_CHANGE_WEIGHT);
		});
		player.then([](Dialog& dialog) {
			check(dialog.control(IDC_ENTER_STRING_TEXT).text() == "100", "The first weight is not 100.");
			type(dialog, IDC_ENTER_STRING_TEXT, "250");
			press(dialog, IDOK);
		});
		player.then(answer(k_brush_layer_fill_factor_range_error, IDOK));
		player.then(answer(k_brush_layer_extend_amount_range_error, IDOK));
		player.then(answer(k_brush_layer_depth_range_error, IDOK));
		player.then([](Dialog& dialog) {
			type(dialog, IDC_ENTER_STRING_TEXT, "1");
			press(dialog, IDOK);
		});
	}

	void check_brush(t_obstacle_paint_brush const& brush)
	{
		check(brush.get_name() == "Test brush" && brush.get_description() == "Two layers\nfor a test."
		      && brush.get_layers().size() == 2, "Wrong brush.");
		auto const& first = brush.get_layers().front();
		auto const& second = brush.get_layers().back();

		check(first.get_entries().size() == 1 && first.get_outer_extension() == 3 && first.get_fill_factor() == 100,
		      "Wrong first layer.");
		check(second.get_entries().size() == 2 && second.get_width() == 2 && second.get_fill_factor() == 60
		      && !second.get_outer_extension(), "Wrong second layer.");
		i32 heavy = 0;

		for (auto const& entry : second.get_entries())
			heavy += entry.get_weight() == 250;
		check(heavy == 1, "The weight is gone.");
	}

	void test_page(t_session& session)
	{
		auto& window = session.window;
		auto folder = fs::path(platform::file_to_write("Maps/x")).parent_path();
		auto file = (folder / "Test brush.h4b").string();
		auto texts = (folder / "brushes.txt").string();
		i32 const installed = g_obstacle_paint_brushes.size();

		check(installed > 0, "There are no installed brushes.");
		for (auto const& path : { file, texts })
			fs::remove(path);
		session.player.then([](Dialog& dialog) { press(dialog, IDOK); });
		check(window.command(ID_FILE_NEW) && window.command(ID_TOOLS_FOREST_MOUNTAIN_TOOL), "No tool for the brushes.");

		session.player.then([&](Dialog& dialog) {
			auto& page = editor_test::tab(dialog, IDD_OBSTACLE_BRUSH_CUSTOMIZE_PAGE);
			auto& list = page.get<List>(IDC_OBSTACLE_BRUSHES);

			check(list.count() == installed && list.selected() == 0, "The page does not show the brushes.");
			press(page, IDC_ADD_OBSTACLE_BRUSH);
			check(list.count() == installed + 1 && list.selected() == installed && list.itemText(installed) == "Test brush",
			      "The new brush is not in the list.");
			press(page, IDC_COPY_OBSTACLE_BRUSH);
			check(list.count() == installed + 2 && list.itemText(list.selected())
			      == replace_keywords(k_copied_obstacle_brush_name, "%original_name", "Test brush"), "No copy.");
			press(page, IDC_DELETE_OBSTACLE_BRUSH);
			check(list.count() == installed + 2, "No did not keep the brush.");
			press(page, IDC_DELETE_OBSTACLE_BRUSH);
			check(list.count() == installed + 1 && list.selected() == installed, "The copy is still there.");
			press(page, IDC_EXPORT_OBSTACLE_BRUSH);
			check(fs::exists(file), "The brush was not exported.");
			// The same brush again: cancelled, then as another one, then over the first.
			press(page, IDC_IMPORT_OBSTACLE_BRUSH);
			check(list.count() == installed + 1, "Cancel imported the brush.");
			press(page, IDC_IMPORT_OBSTACLE_BRUSH);
			check(list.count() == installed + 2 && list.selected() == installed + 1, "The brush was not added.");
			press(page, IDC_IMPORT_OBSTACLE_BRUSH);
			check(list.count() == installed + 2 && list.selected() == installed, "The brush did not take the place of the first.");
			press(page, IDC_DELETE_OBSTACLE_BRUSH);
			check(list.count() == installed + 1 && list.selected() == installed, "The brush is still there.");
			// A file of texts is no brush.
			press(page, IDC_EXPORT_OBSTACLE_BRUSH_TEXT);
			check(fs::exists(texts), "The texts were not exported.");
			press(page, IDC_IMPORT_OBSTACLE_BRUSH);
			check(list.count() == installed + 1, "A text was imported as a brush.");
			press(page, IDC_IMPORT_OBSTACLE_BRUSH_TEXT);
			check(list.itemText(installed) == "Der Pinsel", "The texts were not read.");
			press(page, IDC_IMPORT_OBSTACLE_BRUSH_TEXT);
			// Change it back, by a double click.
			choose(page, IDC_OBSTACLE_BRUSHES, installed);
			list.doubleClick();
			check(list.itemText(installed) == "Test brush", "The dialog did not change the name.");
			press(dialog, IDOK);
		});
		script_new_brush(session.player);
		std::string question = replace_keywords(k_delete_obstacle_brush_confirm, "%brush_name",
		                                        replace_keywords(k_copied_obstacle_brush_name, "%original_name", "Test brush"));
		std::string overwrite = replace_keywords(k_obstacle_brush_overwrite_existing, "%brush_name", "Test brush");
		auto type_file = [&](std::string const& path) { session.player.then([path](Dialog& dialog) { typeFile(dialog, path); }); };

		session.player.then(answer(question, IDNO));
		session.player.then(answer(question, IDYES));
		type_file(file);
		for (i32 id : { IDCANCEL, IDNO, IDYES })
		{
			type_file(file);
			session.player.then(answer(overwrite, id));
		}
		session.player.then(answer(replace_keywords(k_delete_obstacle_brush_confirm, "%brush_name", "Test brush"), IDYES));
		type_file(texts);
		type_file(texts);
		session.player.then(answer("Failed to open document.", IDOK));
		session.player.then([&](Dialog& dialog) {
			std::ifstream in(texts, std::ios::binary);
			std::string all(std::istreambuf_iterator<char>(in), {});
			auto name = all.find("Test brush");

			check(name != std::string::npos, "The name of the brush is not among the texts.");
			all.replace(name, 10, "Der Pinsel");
			in.close();
			std::ofstream(texts, std::ios::binary) << all;
			typeFile(dialog, texts);
		});
		type_file(file);
		// Retail bug: a file that cannot be read gets the message for one that cannot be saved.
		session.player.then(answer("Failed to save document.", IDOK));
		session.player.then([](Dialog& dialog) {
			type(dialog, IDC_OBSTACLE_BRUSH_NAME, "Test brush");
			press(dialog, IDOK);
		});
		check(window.command(ID_VIEW_CUSTOMIZE) && session.player.isDone(), "The page did not go to its end.");
		check(g_obstacle_paint_brushes.size() == installed + 1, "The brushes were not taken.");
		check_brush(brush_at(installed));
		check(fs::exists(platform::file_to_write("Data/current.pbg")), "The brushes were not written.");

		// The tool has it, and fills an area with it.
		auto& tool = window.contents()->get<Dialog>(IDD_OBSTACLE_TOOL);
		auto& view = window.view();

		check(tool.get<Combo>(IDC_OBSTACLE_BRUSH).count() == installed + 1, "The tool does not know the new brush.");
		choose(tool, IDC_OBSTACLE_BRUSH, installed);
		session.player.then(answer("Two layers\nfor a test.", IDOK));
		press(tool, IDC_OBSTACLE_BRUSH_INFO);
		choose(tool, IDC_OBSTACLE_BRUSH_SIZE, 3);
		view.movePointer({ view.client().width / 2, view.client().height / 2 }, true);
		view.pressButton(MouseButton::Left);
		view.releaseButton(MouseButton::Left);
		press(tool, IDC_ERASE_OBSTACLE_AREA);
		choose(tool, IDC_OBSTACLE_BRUSH_SIZE, 0);
		auto tile = *view.brush_position();

		check(window.current()->map().is_in_obstacle_area(tile), "The brush left no area.");
		view.pressButton(MouseButton::Left);
		view.releaseButton(MouseButton::Left);
		check(!window.current()->map().is_in_obstacle_area(tile), "The area was not cleared.");
		press(tool, IDC_PAINT_OBSTACLE_AREA);

		// The layers may be too small for the objects. Then the original says so.
		bool warned = false;

		session.player.then([&](Dialog& dialog) {
			warned = true;
			press(dialog, IDOK);
		});
		press(tool, IDC_FILL_OBSTACLE_AREA);
		if (!warned)
			session.player.paint(session.desktop, true);
		check(window.current()->map().has_previous_obstacle_area(), "The area was not filled.");

		// Cancel gives the brushes up.
		session.player.then([&](Dialog& dialog) {
			auto& page = editor_test::tab(dialog, IDD_OBSTACLE_BRUSH_CUSTOMIZE_PAGE);

			press(page, IDC_RESET_OBSTACLE_BRUSHES);
			check(page.get<List>(IDC_OBSTACLE_BRUSHES).count() == installed + 1, "No did not keep the brushes.");
			press(page, IDC_RESET_OBSTACLE_BRUSHES);
			check(page.get<List>(IDC_OBSTACLE_BRUSHES).count() == installed, "Reset did not read the installed brushes.");
			press(dialog, IDCANCEL);
		});
		session.player.then(answer(k_reset_brush_confirm, IDNO));
		session.player.then(answer(k_reset_brush_confirm, IDYES));
		check(window.command(ID_VIEW_CUSTOMIZE) && g_obstacle_paint_brushes.size() == installed + 1, "Cancel changed the brushes.");
		for (auto const& path : { file, texts })
			fs::remove(path);
	}

	// They come back with the next start, and without any the tool says so.
	void test_file(i32 installed)
	{
		{
			t_session session;

			check(g_obstacle_paint_brushes.size() == installed + 1, "The brushes did not come back.");
			check_brush(brush_at(installed));
			session.player.then([](Dialog& dialog) { press(dialog, IDOK); });
			check(session.window.command(ID_FILE_NEW) && session.window.command(ID_TOOLS_FOREST_MOUNTAIN_TOOL), "No tool.");
		}
		{
			t_session session;
			t_obstacle_paint_brush_list none;

			g_obstacle_paint_brushes.swap(none);
			auto& area = dynamic_cast<editor::t_work_area&>(*session.window.contents());

			area.refresh_brushes();
			session.player.then([](Dialog& dialog) { press(dialog, IDOK); });
			check(session.window.command(ID_FILE_NEW) && session.window.command(ID_TOOLS_FOREST_MOUNTAIN_TOOL),
			      "Without brushes there is no tool.");
			auto& tool = area.get<Dialog>(IDD_OBSTACLE_TOOL);
			auto& view = session.window.view();

			check(tool.get<Combo>(IDC_OBSTACLE_BRUSH).text() == k_no_obstacle_brushes_str.get()
			      && !tool.control(IDC_PAINT_OBSTACLE_AREA).isEnabled(), "The tool does not say that there are no brushes.");
			view.movePointer({ view.client().width / 2, view.client().height / 2 }, true);
			view.pressButton(MouseButton::Left);
			view.releaseButton(MouseButton::Left);
			check(!session.window.current()->can_undo(), "The tool marked an area without a brush.");
		}
		platform::delete_file("Data/current.pbg");
	}

	void draw_dialog()
	{
		auto painter = openWindow(editor::k_window_title, { 1240, 820 }, roomForDialogs(editor::layout));
		Desktop desktop(*painter, editor::layout);
		editor::t_editor_window window;
		editor::t_obstacle_brush_properties_dialog dialog(g_obstacle_paint_brushes.front(), window.get_adv_object_palette_metagroup());

		dialog.open();
		for (i32 i = 0; i < 3; ++i)
			desktop.refresh();
		check(painter->savePicture(platform::file_to_write("editor-brush.png"), &dialog), "Could not draw the dialog.");
	}
}

static editor_test::t_test const test("brushes", [] {
	for (char const* file : { "campaign_editor.settings", "Data/current.pbg" })
		fs::remove(platform::file_to_write(file));
	i32 installed;

	{
		t_session session;

		installed = g_obstacle_paint_brushes.size();
		test_page(session);
	}
	test_file(installed);
	draw_dialog();
});
