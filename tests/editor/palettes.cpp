// The palettes: their objects in the main window, and the page and the dialog behind "Customize..." that change them.
#include "precompiled.h"

#include "editor_test.h"

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <thread>

#include "adv_object_palette.h"
#include "adv_object_palette_group.h"
#include "adv_object_palette_metagroup.h"
#include "adv_object_palette_metagroup_page.h"
#include "campaign_editor_strings.h"
#include "dialogs/WindowPainter.h"
#include "edit_adv_object_palette_dialog.h"
#include "editor_sign.h"
#include "editor_town.h"
#include "list_box_editor.h"
#include "objects.h"
#include "platform/file.h"

namespace
{
	using namespace dialogs;
	using editor_test::check;
	using editor_test::t_session;

	Point point_of(editor::t_adv_object_listing_window_base const& window, i32 index)
	{
		auto rect = window.get_object_rect(index);

		return { rect.left + 30, rect.top + 30 };
	}

	void click(Canvas& canvas, Point point, MouseButton button = MouseButton::Left)
	{
		canvas.movePointer(point, true);
		canvas.pressButton(button);
		canvas.releaseButton(button);
	}

	// Both canvases are in the same window. The first has the pointer all the time.
	void drag(Canvas& from, Point start, Canvas const& to, Point end, u32 keys = 0)
	{
		auto corner = [](Control const& control) {
			Point point;

			for (auto const* outer = &control; outer->parent(); outer = outer->parent())
			{
				point.x += outer->rect().x;
				point.y += outer->rect().y;
			}
			return point;
		};
		Point const a = corner(from);
		Point const b = corner(to);
		Point const target{ b.x - a.x + to.client().x - from.client().x + end.x, b.y - a.y + to.client().y - from.client().y + end.y };

		from.movePointer(start, true);
		from.pressButton(MouseButton::Left);
		from.movePointer({ start.x + 6, start.y }, true);
		from.movePointer(target, &from == &to, keys);
		from.releaseButton(MouseButton::Left, keys);
	}

	std::string name_of(t_adv_object_palette const& palette, i32 index)
	{
		return palette.get_object(index).get_name();
	}

	i32 count_objects(t_editor_adventure_map const& map)
	{
		i32 count = 0;

		for (i32 id = map.get_first_object_id(); id != -1; id = map.get_next_object_id(id))
			++count;
		return count;
	}

	void test_window(t_session& session)
	{
		auto& window = session.window;
		auto& area = dynamic_cast<editor::t_work_area&>(*window.contents());
		auto& view = window.view();

		session.player.then([](Dialog& dialog) { press(dialog, IDOK); });
		check(window.command(ID_FILE_NEW), "No new map.");
		auto& map = window.current()->map();
		auto& palette = window.get_adv_object_palette_metagroup().get_group(0).get_palette(0);
		auto& list = *area.palettes.get_active_window();
		i32 const count = palette.get_object_count();

		check(list.get_num_objects() == count && count > 4, "The window does not show the first palette.");

		// Keys and a click choose. The name is beside the pointer.
		click(list, point_of(list, 1));
		view.cancel_drag();
		check(list.get_selection() == 1 && list.hasFocus() && list.tip() == name_of(palette, 1), "A click did not select.");
		session.desktop.pressKey({ Key::Left, 0 });
		check(list.get_selection() == 0, "The left arrow did not work.");
		session.desktop.pressKey({ Key::Down, 0 });
		check(list.get_selection() > 1, "The down arrow did not work.");
		session.desktop.pressKey({ Key::Up, 0 });
		check(list.get_selection() == 0, "The up arrow did not work.");

		// Enter and a double click change the object in the palette. The map and its undo know nothing of it.
		session.player.then([](Dialog& dialog) {
			auto& page = editor_test::tab(dialog, IDD_TOWN_PROPERTIES);

			if (!page.get<Button>(IDC_CUSTOM_TOWN_NAME).check())
				press(page, IDC_CUSTOM_TOWN_NAME);
			type(page, IDC_NAME, "From the palette");
			press(dialog, IDOK);
		});
		session.desktop.pressKey({ Key::Enter, 0 });
		check(dynamic_cast<t_editor_town_base&>(palette.get_object(0)).get_given_name() == "From the palette"
		      && !window.current()->can_undo(), "The object of the palette did not change.");
		bool opened = false;

		session.player.then([&](Dialog& dialog) {
			opened = editor_test::tab(dialog, IDD_TOWN_PROPERTIES).control(IDC_NAME).text() == "From the palette";
			press(dialog, IDCANCEL);
		});
		click(list, point_of(list, 0));
		list.doubleClick();
		list.releaseButton(MouseButton::Left);
		check(opened && !view.holding(), "A double click did not open the object.");

		// The commands of the clipboard belong to the window with the focus.
		auto first = name_of(palette, 0);

		check(window.command(ID_EDIT_COPY) && window.command(ID_EDIT_PASTE) && palette.get_object_count() == count + 1
		      && list.get_selection() == 1 && name_of(palette, 1) == first && count_objects(map) == 0, "Paste missed the palette.");
		check(window.command(ID_EDIT_CUT) && palette.get_object_count() == count && list.get_selection() == -1
		      && !window.state(ID_EDIT_CUT).enabled, "Cut left the object in the palette.");
		check(window.command(ID_PASTE_OBJECT) && palette.get_object_count() == count + 1 && list.get_selection() == count,
		      "Without a selection the object goes to the end.");
		session.desktop.pressKey({ Key::Delete, 0 });
		check(palette.get_object_count() == count, "Delete left the object.");

		// Its menu.
		list.turnWheel(100);
		click(list, point_of(list, 0));
		view.cancel_drag();
		check(window.command(ID_EDIT_COPY) && window.command(ID_EDIT_PASTE), "Could not copy.");
		session.player.thenDesktop([](Desktop& desktop) {
			check(desktop.contextMenu() && desktop.contextMenu()->items().size() == 2, "No menu in the palette.");
			desktop.chooseFromContextMenu(ID_EDIT_DELETE);
		});
		click(list, point_of(list, 1), MouseButton::Right);
		check(palette.get_object_count() == count && name_of(palette, 0) == first, "The menu deleted something else.");

		// To another place in the palette, a copy with Ctrl.
		auto second = name_of(palette, 1);
		auto third = name_of(palette, 2);
		auto const* moved = &palette.get_object(0);

		drag(list, point_of(list, 0), list, point_of(list, 2));
		check(palette.get_object_count() == count && &palette.get_object(2) == moved && name_of(palette, 0) == second
		      && name_of(palette, 1) == third && list.get_selection() == 2, "The object did not move in the palette.");
		drag(list, point_of(list, 2), list, point_of(list, 0), kControl);
		check(palette.get_object_count() == count + 1 && name_of(palette, 0) == first && &palette.get_object(3) == moved
		      && list.get_selection() == 0, "Ctrl did not copy in the palette.");

		// To the map: a copy, and with Shift the object itself.
		Point middle{ view.client().width / 2, view.client().height / 2 };

		drag(list, point_of(list, 0), view, middle);
		i32 id = view.selected();

		check(count_objects(map) == 1 && id != -1 && palette.get_object_count() == count + 1 && view.hasFocus(),
		      "The object did not go to the map.");
		drag(list, point_of(list, 0), view, { middle.x, middle.y - 200 }, kShift);
		check(count_objects(map) == 2 && palette.get_object_count() == count, "Shift left the object in the palette.");
		// From the map: the object itself, and with Ctrl a copy.
		Point handle = [&] {
			for (i32 y = 0; y < view.client().height; y += 8)
				for (i32 x = 0; x < view.client().width; x += 8)
				{
					view.movePointer({ x, y }, true);
					if (view.object_at_pointer() == id)
						return Point{ x, y };
				}
			throw std::runtime_error("The object is not in sight.");
		}();

		drag(view, handle, list, point_of(list, 1), kControl);
		check(count_objects(map) == 2 && palette.get_object_count() == count + 1 && list.get_selection() == 1, "Ctrl did not copy.");
		drag(view, handle, list, point_of(list, 0));
		check(count_objects(map) == 1 && palette.get_object_count() == count + 2 && list.get_selection() == 0,
		      "The object stayed on the map.");
		check(window.command(ID_EDIT_UNDO) && count_objects(map) == 2, "Undo did not bring it back to the map.");
		// Beside both nothing happens.
		drag(view, handle, view, { view.client().width + 40, 10 });
		check(count_objects(map) == 2, "An object was lost beside the map.");

		// An object that is held at the lower edge scrolls the list, a row each third of a second.
		auto corner = [](Control const& control) {
			i32 y = 0;

			for (auto const* outer = &control; outer->parent(); outer = outer->parent())
				y += outer->rect().y;
			return y;
		};
		(void)corner;
		class t_no_drawing final : public Drawing
		{
			void fill(Rect const&, u32) override {}
			void line(Point, Point, u32) override {}
			void picture(Point, u16 const*, i32, i32, i32, u32) override {}
			void text(Rect const&, std::string const&, u32, Turn) override {}
		} nothing;

		list.movePointer(point_of(list, 0), true);
		list.pressButton(MouseButton::Left);
		list.movePointer({ 40, list.client().height - 4 }, true);
		list.onPaint(nothing);
		check(list.scrollBar(Axis::Down).position == 0, "The list scrolled at once.");
		std::this_thread::sleep_for(std::chrono::milliseconds(700));
		list.onPaint(nothing);
		check(list.scrollBar(Axis::Down).position == 2, "The list did not scroll by two rows.");
		session.desktop.pressKey({ Key::Escape, 0 });
		list.releaseButton(MouseButton::Left);
		check(palette.get_object_count() == count + 2, "Escape did not end the drag.");
	}

	void test_page(t_session& session)
	{
		auto& window = session.window;
		auto& metagroup = window.get_adv_object_palette_metagroup();
		i32 const groups = metagroup.get_group_count();

		session.player.then([](Dialog& dialog) {
			check(dialog.text() == "Customize", "Wrong title.");
			auto& page = dynamic_cast<editor::t_adv_object_palette_metagroup_page&>(editor_test::tab(dialog, IDD_OBJECT_PALETTES));

			press(page.groups(), editor::k_list_box_new);
			press(page.palettes(), editor::k_list_box_new);
			page.palettes().get<List>(editor::k_list_box).doubleClick();
			press(page.palettes(), editor::k_list_box_new);
			press(page.palettes(), editor::k_list_box_up);
			check(page.palettes().get<List>(editor::k_list_box).itemText(0) == "Second", "Up did not move the palette.");
			drag(page.palettes(), editor::k_list_box, 0, 1);
			page.palettes().get<List>(editor::k_list_box).focus();
			dialog.pressKey({ Key::Up, kAlt });
			auto& list = page.groups().get<List>(editor::k_list_box);

			drag(page.groups(), editor::k_list_box, list.count() - 1, 0);
			check(page.palettes().get<List>(editor::k_list_box).itemText(1) == "First", "The palettes of the group are gone.");
			press(dialog, IDOK);
		});
		session.player.then([](Dialog& dialog) {
			check(dialog.id() == IDD_ENTER_STRING && !dialog.control(IDOK).isEnabled(), "A group can have no name.");
			type(dialog, IDC_ENTER_STRING_TEXT, "Mine");
			press(dialog, IDOK);
		});
		session.player.then([](Dialog& dialog) {
			type(dialog, IDC_ENTER_STRING_TEXT, "First");
			press(dialog, IDOK);
		});
		session.player.then([](Dialog& dialog) {
			auto& edit = dynamic_cast<editor::t_edit_adv_object_palette_dialog&>(dialog);
			auto& models = edit.get<Table>(IDC_ADV_OBJECT_MODELS);
			auto& list = edit.get_window();

			check(models.count() > 2'000 && list.get_num_objects() == 0, "Wrong lists in the dialog for a palette.");
			// A double click adds the model at the end, and it can be dragged there.
			for (i32 row = 0; row < models.count(); ++row)
				if (models.cell(row, 0).find("sign") != std::string::npos || models.cell(row, 0).find("Sign") != std::string::npos)
				{
					models.select(row);
					break;
				}
			check(models.selected() != -1, "There is no sign among the models.");
			models.doubleClick();
			check(list.get_num_objects() == 1 && list.get_selection() == 0, "The model was not added.");
			models.select(0);
			models.dragOut(0);
			list.movePointer({ 20, 20 }, true);
			list.releaseButton(MouseButton::Left);
			check(list.get_num_objects() == 2 && list.get_selection() == 0, "The model was not dropped.");
			// An actor is an army.
			list.focus();
			dialog.pressKey({ Key::Delete, 0 });
			check(list.get_num_objects() == 1, "Delete did not work in the dialog.");
			press(dialog, IDCLOSE);
		});
		session.player.then([](Dialog& dialog) {
			type(dialog, IDC_ENTER_STRING_TEXT, "Second");
			press(dialog, IDOK);
		});
		check(window.command(ID_VIEW_CUSTOMIZE), "Customize is not there.");
		auto& mine = metagroup.get_group(0);

		check(metagroup.get_group_count() == groups + 1 && mine.get_name() == "Mine" && mine.get_palette_count() == 2
		      && mine.get_palette(0).get_name() == "Second" && mine.get_palette(1).get_name() == "First"
		      && mine.get_palette(1).get_object_count() == 1, "The new group is not as it was made.");
		// The main window shows it.
		auto& area = dynamic_cast<editor::t_work_area&>(*window.contents());
		auto& boxes = area.palettes.get<Combo>(1);

		check(boxes.count() == groups + 1 && boxes.itemText(0) == "Mine", "The main window did not hear of the group.");
		area.palettes.select_group(0);
		for (auto* child : area.palettes.children())
			if (child->kind() == Kind::Panel && child->isVisible())
			{
				auto& bars = static_cast<Dialog&>(*child).get<Combo>(1);

				check(bars.count() == 2 && bars.itemText(0) == "Second" && bars.itemText(1) == "First", "Wrong palettes.");
				choose(static_cast<Dialog&>(*child), 1, 1);
			}
		check(area.palettes.get_active_window() && area.palettes.get_active_window()->get_num_objects() == 1,
		      "The main window does not show the palette.");

		// Cancel keeps what the page has done, as in the original. Reset reads the installed palettes.
		session.player.then([groups](Dialog& dialog) {
			auto& page = dynamic_cast<editor::t_adv_object_palette_metagroup_page&>(editor_test::tab(dialog, IDD_OBJECT_PALETTES));
			auto& list = page.groups().get<List>(editor::k_list_box);

			check(list.selected() == 0 && page.palettes().get<List>(editor::k_list_box).count() == 2, "Wrong lists.");
			list.focus();
			dialog.pressKey({ Key::Down, kAlt });
			press(page.groups(), editor::k_list_box_up);
			choose(page.palettes(), editor::k_list_box, 0);
			press(page.palettes(), editor::k_list_box_delete);
			check(page.palettes().get<List>(editor::k_list_box).count() == 1, "The palette did not go.");
			press(page.groups(), editor::k_list_box_delete);
			check(list.count() == groups && list.selected() == 0
			      && page.palettes().get<List>(editor::k_list_box).count() > 1, "The next group did not come in its place.");
			press(dialog, IDCANCEL);
		});
		check(window.command(ID_VIEW_CUSTOMIZE) && metagroup.get_group_count() == groups, "The group did not go.");
		check(area.palettes.get_active_window() == nullptr && boxes.selected() == -1, "Another group came in front.");
		// The last group goes, and all palettes with it.
		session.player.then([groups](Dialog& dialog) {
			auto& page = dynamic_cast<editor::t_adv_object_palette_metagroup_page&>(editor_test::tab(dialog, IDD_OBJECT_PALETTES));

			for (i32 i = 0; i < groups; ++i)
				press(page.groups(), editor::k_list_box_delete);
			check(!page.palettes().isVisible(), "There are palettes without a group.");
			press(page, IDC_RESET_PALETTES);
			check(page.palettes().isVisible() && page.groups().get<List>(editor::k_list_box).count() > 0, "Reset did not work.");
			press(dialog, IDOK);
		});
		check(window.command(ID_VIEW_CUSTOMIZE) && metagroup.get_group_count() == groups && boxes.selected() == 0,
		      "The installed palettes did not come back.");
	}

	// The palettes are written when the editor goes, and read when it comes again.
	void test_file()
	{
		std::string name;

		{
			t_session session;
			auto& palette = session.window.get_adv_object_palette_metagroup().get_group(0).get_palette(0);

			palette.move(1, 0);
			name = palette.get_object(0).get_name();
			dynamic_cast<t_editor_town_base&>(palette.get_object(0)).set_given_name("Written");
			check(session.window.onClose() && std::ifstream(platform::file_to_write("Data/current.aop")).good(),
			      "The palettes were not written.");
		}
		{
			t_session session;
			auto& palette = session.window.get_adv_object_palette_metagroup().get_group(0).get_palette(0);

			check(palette.get_object(0).get_name() == name
			      && dynamic_cast<t_editor_town_base&>(palette.get_object(0)).get_given_name() == "Written",
			      "The palettes did not come back.");
		}
		platform::delete_file("Data/current.aop");
	}

	void draw_dialogs()
	{
		auto painter = openWindow(editor::k_window_title, { 1240, 820 }, roomForDialogs(editor::layout));
		Desktop desktop(*painter, editor::layout);
		editor::t_editor_window window;
		auto& metagroup = window.get_adv_object_palette_metagroup();
		editor::t_edit_adv_object_palette_dialog dialog(metagroup.get_group(0).get_palette(1));

		dialog.open();
		for (i32 i = 0; i < 3; ++i)
			desktop.refresh();
		check(painter->savePicture(platform::file_to_write("editor-palette.png"), &dialog), "Could not draw the dialog.");
		dialog.close(IDCLOSE);
		Sheet sheet("Customize");
		editor::t_adv_object_palette_metagroup_page page(metagroup, [] {});

		sheet.addPage(page);
		sheet.open();
		for (i32 i = 0; i < 3; ++i)
			desktop.refresh();
		check(painter->savePicture(platform::file_to_write("editor-palettes.png"), &sheet), "Could not draw the page.");
	}
}

static editor_test::t_test const test("palettes", [] {
	platform::delete_file("campaign_editor.settings");
	platform::delete_file("Data/current.aop");
	{
		t_session session;

		test_window(session);
		test_page(session);
		check(session.player.isDone(), "The editor did not show an expected dialog.");
	}
	test_file();
	draw_dialogs();
});
