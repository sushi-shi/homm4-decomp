#include "precompiled.h"

#include "editor_pictures.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <typeinfo>

#include "campaign_io.h"
#include "dialogs/Layout.h"
#include "document.h"
#include "edit_context.h"
#include "editor_adventure_map.h"
#include "editor_layout.h"
#include "editor_script_action_subtypes.h"
#include "editor_test.h"
#include "editor_town.h"
#include "editor_window.h"
#include "platform/file.h"
#include "platform/window.h"
#include "prompt.h"
#include "scripts.h"
#include "splash_window.h"

namespace
{
	using namespace dialogs;

	struct t_picture
	{
		i32 richness = -1;
		std::string columns; // the rest of its line in index.tsv
	};

	// What the folder has so far, also from the tests before this one.
	struct t_album
	{
		std::filesystem::path folder;
		std::map<std::string, t_picture> pictures;
		std::set<std::string> findings;

		t_album();
		void add(std::string const& file, i32 richness, std::string const& columns);
		void find(std::string const& file, std::string const& finding);
	};

	std::string one_line(std::string text)
	{
		std::replace_if(text.begin(), text.end(), [](char letter) { return letter == '\t' || letter == '\n' || letter == '\r'; }, ' ');
		return text;
	}

	t_album::t_album()
	{
		if (char const* name = std::getenv("HOMM4_EDITOR_PICTURES"))
			folder = name;
		if (folder.empty())
			return;
		std::filesystem::create_directories(folder);
		std::string line;

		for (std::ifstream index(folder / "index.tsv"); std::getline(index, line);)
		{
			auto const first = line.find('\t');
			auto const second = line.find('\t', first + 1);

			if (second != std::string::npos && line.compare(0, first, "file") != 0)
				pictures[line.substr(0, first)] = { std::stoi(line.substr(first + 1, second - first - 1)), line.substr(second + 1) };
		}
		for (std::ifstream list(folder / "findings.tsv"); std::getline(list, line);)
			findings.insert(line);
	}

	void t_album::add(std::string const& file, i32 richness, std::string const& columns)
	{
		pictures[file] = { richness, columns };
		std::ofstream index(folder / "index.tsv");

		index << "file\trichness\ttemplates\tclass\ttitle\topened on\ttest\n";
		for (auto const& [name, picture] : pictures)
			index << name << '\t' << picture.richness << '\t' << picture.columns << '\n';
	}

	void t_album::find(std::string const& file, std::string const& finding)
	{
		if (!findings.insert(file + '\t' + one_line(finding)).second)
			return;
		std::ofstream(folder / "findings.tsv", std::ios::app) << file << '\t' << one_line(finding) << '\n';
		// Between the lines of the test, which tell where it was.
		std::cout << "Found in " << file << ": " << one_line(finding) << '\n';
	}

	t_album& album()
	{
		static t_album all;

		return all;
	}

	// "t_edit_sign_dialog" of a name such as "N6editer12_GLOBAL__N_118t_edit_sign_dialogE".
	std::string class_of(Dialog const& dialog)
	{
		std::string const name = typeid(dialog).name();
		std::string last = name;

		for (std::size_t i = name.starts_with('N') ? 1 : 0; i < name.size() && name[i] >= '0' && name[i] <= '9';)
		{
			std::size_t digits = 0;
			auto const length = static_cast<std::size_t>(std::stoi(name.substr(i), &digits));

			last = name.substr(i + digits, length);
			i += digits + length;
		}
		return last;
	}

	std::string name_of(i32 id)
	{
		for (auto const& shape : editor::layout.dialogs)
			if (shape.id == id)
				return std::to_string(id) + (*shape.name ? std::string("-") + shape.name : "");
		return {};
	}

	// What can stand in the name of a file.
	std::string slug(std::string const& text)
	{
		std::string result;

		for (char letter : text.substr(0, 48))
			if ((letter >= 'a' && letter <= 'z') || (letter >= 'A' && letter <= 'Z') || (letter >= '0' && letter <= '9'))
				result += letter;
			else if (!result.empty() && result.back() != '_')
				result += '_';
		return result;
	}

	// What shows in a dialog, with the places counted from the dialog's corner.
	struct t_shown
	{
		Control const* control;
		Rect place;
	};

	void collect(Dialog const& dialog, Point corner, std::vector<t_shown>& shown)
	{
		for (auto const* control : dialog.children())
		{
			if (!control->isVisible())
				continue;
			Rect const place{ corner.x + control->rect().x, corner.y + control->rect().y, control->rect().width, control->rect().height };

			shown.push_back({ control, place });
			if (control->kind() == Kind::Panel)
				collect(static_cast<Dialog const&>(*control), { place.x, place.y }, shown);
		}
	}

	i32 richness_of(std::vector<t_shown> const& shown)
	{
		i32 sum = 0;

		for (auto const& [control, place] : shown)
		{
			sum += control->isEnabled() ? 1 : 0;
			if (control->kind() == Kind::Edit || control->kind() == Kind::Text)
				sum += std::min<i32>(4, static_cast<i32>(control->text().size()));
			if (auto const* items = dynamic_cast<ItemControl const*>(control))
				sum += std::min(8, 2 * items->count()) + (items->selected() != -1 ? 2 : 0);
			if (auto const* table = dynamic_cast<Table const*>(control))
				sum += std::min(8, 2 * table->count());
			if (auto const* tree = dynamic_cast<Tree const*>(control))
				sum += std::min(8, 2 * static_cast<i32>(tree->itemsInSight().size()));
			if (auto const* picture = dynamic_cast<Picture const*>(control))
				sum += picture->image().pixels.empty() ? 0 : 4;
			if (auto const* objects = dynamic_cast<editor::t_adv_object_listing_window_base const*>(control))
				sum += std::min(8, 2 * objects->get_num_objects());
		}
		return sum;
	}

	std::string quoted(Control const& control)
	{
		static char const* const kinds[] = { "text", "line", "picture", "group", "button", "check box", "radio button", "edit", "combo",
		                                     "list", "check list", "spin", "tree", "tabs", "table", "slider", "progress", "panel",
		                                     "toolbar", "canvas", "symbol" };

		return std::string(kinds[static_cast<i32>(control.kind())]) + " " + std::to_string(control.id()) + " \""
		       + control.text().substr(0, 60) + "\"";
	}

	// Whether something else may lie on it.
	bool is_ground(Control const& control)
	{
		return control.kind() == Kind::Group || control.kind() == Kind::Panel || control.kind() == Kind::TabStrip;
	}

	void inspect(std::string const& file, Dialog const& window, std::vector<t_shown> const& shown)
	{
		auto& painter = Desktop::current().painter();
		auto find = [&](std::string const& finding) { album().find(file, finding); };

		for (auto const& misfit : misfits(window))
			if (misfit.control->isVisible())
				find("cut: " + quoted(*misfit.control) + ", \"" + misfit.text + "\" needs " + std::to_string(misfit.needed) + " of "
				     + std::to_string(misfit.room));
		if (window.text().empty() || window.text().starts_with('%'))
			find("title \"" + window.text() + "\"");
		for (auto const& [control, place] : shown)
		{
			if (control->text().starts_with('%'))
				find("key: " + quoted(*control));
			if (!contains({ 0, 0, window.rect().width, window.rect().height }, place))
				find("outside: " + quoted(*control));
			if (auto const* button = dynamic_cast<Button const*>(control))
				if (button->kind() == Kind::PushButton && button->text().empty() && button->image().pixels.empty())
					find("no words: " + quoted(*button));
			if (auto const* combo = dynamic_cast<Combo const*>(control))
			{
				if (combo->isEnabled() && combo->count() == 0 && !combo->has(kTyped))
					find("empty: " + quoted(*combo));
				if (painter.textWidth(combo->text()) > combo->rect().width - 18 - kPadding)
					find("cut: " + quoted(*combo));
				for (i32 i = 0; i < combo->count(); ++i)
					if (painter.textWidth(combo->itemText(i)) > combo->rect().width - kPadding - kScrollBar)
					{
						find("cut: an item of combo " + std::to_string(combo->id()) + ", \"" + combo->itemText(i) + "\"");
						break;
					}
			}
			else if (auto const* list = dynamic_cast<List const*>(control))
			{
				i32 const room = (list->has(kColumns) ? list->columnWidth() : list->innerWidth()) - kPadding
				                 - (list->kind() == Kind::CheckList ? static_cast<i32>(kRowHeight) : 0);

				for (i32 i = 0; i < list->count() && list->tabStops().empty() && !list->has(kTallItems); ++i)
					if (painter.textWidth(list->itemText(i)) > room)
					{
						find("cut: an item of " + quoted(*list) + ", \"" + list->itemText(i) + "\"");
						break;
					}
			}
			else if (auto const* table = dynamic_cast<Table const*>(control))
				for (std::size_t column = 0; column < table->columns().size(); ++column)
					for (i32 row = 0; row < table->count(); ++row)
						if (painter.textWidth(table->cell(row, static_cast<i32>(column))) > table->columns()[column].width - 2 * kPadding)
						{
							find("cut: a cell of " + quoted(*table) + ", \"" + table->cell(row, static_cast<i32>(column)) + "\"");
							break;
						}
		}
		for (std::size_t i = 0; i < shown.size(); ++i)
			for (std::size_t j = i + 1; j < shown.size(); ++j)
			{
				auto const& [one, first] = shown[i];
				auto const& [other, second] = shown[j];

				if (is_ground(*one) || is_ground(*other) || one->kind() == Kind::Spin || other->kind() == Kind::Spin)
					continue;
				if (overlap({ first.x + 1, first.y + 1, first.width - 2, first.height - 2 }, second))
					find("in each other's way: " + quoted(*one) + " and " + quoted(*other));
			}
	}

	// The map and its object that the main window shows meanwhile.
	std::string subject_of(Desktop const& desktop)
	{
		auto* window = dynamic_cast<editor::t_editor_window*>(desktop.mainWindow());

		if (!window || !window->current())
			return {};
		std::string text = window->current()->name();

		if (!window->current()->has_map())
			return text;
		text += ", scenario " + std::to_string(window->current()->position() + 1);
		auto const& map = static_cast<t_editor_adventure_map const&>(window->current()->map());
		i32 const id = window->view().selected();

		if (id == -1)
			return text;
		for (i32 there = map.get_first_object_id(); there != -1; there = map.get_next_object_id(there))
			if (there == id)
				return map.get_editor_object(id).get_name() + " of " + text;
		return text;
	}

	void save(WindowPainter& camera, std::string const& file, Dialog const* dialog = nullptr)
	{
		editor_test::check(camera.savePicture((album().folder / file).string(), dialog), "There is no picture " + file + ".");
	}

	void look_at_dialog(WindowPainter& camera, Desktop& desktop, Dialog& dialog)
	{
		auto* sheet = dynamic_cast<Sheet*>(&dialog);
		Dialog const& front = sheet && sheet->activePage() ? *sheet->activePage() : dialog;
		std::vector<t_shown> shown;

		collect(dialog, {}, shown);
		std::string file = name_of(front.id());
		std::string templates = file;

		if (file.empty())
		{
			std::string about = dialog.text();

			for (auto const& [control, place] : shown)
				if (control->kind() == Kind::Text && class_of(front) == "MessageBox")
					about = control->text();
			file = "box-" + class_of(front) + "-" + slug(about);
		}
		for (auto const& [control, place] : shown)
			if (std::string const panel = control->kind() == Kind::Panel && control != &front ? name_of(control->id()) : ""; !panel.empty())
			{
				file += "-" + panel;
				templates += " " + panel;
			}
		// Several pages can have one template, and the schools' dialogs do.
		if (&front != &dialog)
			file += "-" + slug(front.text());
		else if (front.id() == IDD_SCHOOL_PROPERTIES)
			file += "-" + slug(front.text());
		file += ".png";
		inspect(file, dialog, shown);
		i32 const richness = richness_of(shown);

		if (richness <= album().pictures[file].richness)
			return;
		// Dear ImGui has the sizes of the rows and their scrolling after the first picture.
		for (i32 i = 0; i < 4; ++i)
			camera.paint(desktop, false);
		save(camera, file, &dialog);
		std::string of = sheet ? class_of(front) + " in " + class_of(dialog) : class_of(front);

		album().add(file, richness, templates + '\t' + of + '\t' + one_line(dialog.text()) + '\t' + one_line(subject_of(desktop)) + '\t'
		                            + editor_test::running());
	}

	void look_at_menu(WindowPainter& camera, Desktop& desktop)
	{
		auto const* front = desktop.front();
		auto const& items = desktop.contextMenu()->items();
		std::string const file = "context-" + (front ? class_of(*front) : std::string("main")) + "-"
		                         + slug(captionOf(items.front().text).text) + ".png";

		if (static_cast<i32>(items.size()) <= album().pictures[file].richness)
			return;
		for (i32 i = 0; i < 4; ++i)
			camera.paint(desktop, false);
		save(camera, file);
		album().add(file, static_cast<i32>(items.size()), "\t\t\t" + one_line(subject_of(desktop)) + '\t' + editor_test::running());
	}

	std::unique_ptr<WindowPainter> make_camera()
	{
		if (album().folder.empty())
			return nullptr;
		return openWindow(editor::k_window_title, { 1240, 820 }, roomForDialogs(editor::layout));
	}
}

namespace editor_test
{
	t_filmed_script::t_filmed_script() : m_camera(make_camera())
	{
	}

	t_filmed_script::~t_filmed_script() = default;

	std::vector<Action> t_filmed_script::paint(Desktop& desktop, bool wait)
	{
		look(desktop);
		return Script::paint(desktop, wait);
	}

	i32 t_filmed_script::textWidth(std::string const& text)
	{
		return m_camera ? m_camera->textWidth(text) : Script::textWidth(text);
	}

	void t_filmed_script::look(Desktop& desktop)
	{
		if (!m_camera)
			return;
		if (desktop.contextMenu())
			look_at_menu(*m_camera, desktop);
		else if (desktop.front())
			look_at_dialog(*m_camera, desktop, *desktop.front());
	}
}

// --- The main window ---------------------------------------------------------------------------

namespace
{
	// The program's own painter with a player who does the next step after some pictures.
	class t_live_painter : public Painter
	{
	public:
		explicit t_live_painter(WindowSize const& size)
			: camera(openWindow(editor::k_window_title, size, roomForDialogs(editor::layout)))
		{
		}

		std::vector<Action> paint(Desktop& desktop, bool wait) override
		{
			auto actions = camera->paint(desktop, wait);

			if (wait && ++m_pictures % 5 == 0)
			{
				if (!steps.empty())
				{
					actions.push_back({ desktop.front(), std::move(steps.front()) });
					steps.erase(steps.begin());
				}
				else
					editor_test::check(++m_idle < 40, "A dialog waits, and nobody has a step for it.");
			}
			return actions;
		}
		i32 textWidth(std::string const& text) override { return camera->textWidth(text); }

		std::unique_ptr<WindowPainter> const camera;
		std::vector<std::function<void()>> steps;

	private:
		i32 m_pictures = 0;
		i32 m_idle = 0;
	};

	// The editor as the program shows it, and a player whose keys and pointer come through SDL.
	class t_studio
	{
	public:
		explicit t_studio(WindowSize const& size) : m_painter(size), m_desktop(m_painter, editor::layout), window()
		{
			settle();
		}

		// Until the steps are done and the picture follows them.
		void settle()
		{
			while (!m_painter.steps.empty())
				m_desktop.frame();
			for (i32 i = 0; i < 5; ++i)
				m_desktop.frame();
		}
		void then(std::function<void()> step) { m_painter.steps.push_back(std::move(step)); }
		void take(std::string const& name)
		{
			std::string const file = "main-" + name + ".png";

			save(*m_painter.camera, file);
			album().add(file, 0, "\tt_editor_window\t" + one_line(window.title()) + '\t' + one_line(subject_of(m_desktop)) + '\t'
			                         + editor_test::running());
		}
		// Words beside the pointer come after a while.
		void take_soon(std::string const& name)
		{
			for (i32 i = 0; i < (name.starts_with("tip") ? 6 : 1); ++i)
				then([] {});
			then([this, name] { take(name); });
		}
		void press_key(SDL_Keycode key, SDL_Scancode code, SDL_Keymod modifiers = SDL_KMOD_NONE)
		{
			for (bool const down : { true, false })
				then([=] {
					SDL_Event event{};

					event.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
					event.key.windowID = system_window();
					event.key.key = key;
					event.key.scancode = code;
					event.key.mod = modifiers;
					event.key.down = down;
					SDL_PushEvent(&event);
				});
		}
		void type(char const* text)
		{
			then([text] {
				SDL_Event event{};

				event.type = SDL_EVENT_TEXT_INPUT;
				event.text.windowID = system_window();
				event.text.text = text;
				SDL_PushEvent(&event);
			});
		}
		void open_menu(char letter)
		{
			press_key(static_cast<SDL_Keycode>(letter - 'A' + 'a'), static_cast<SDL_Scancode>(SDL_SCANCODE_A + (letter - 'A')), SDL_KMOD_LALT);
		}
		void escape() { press_key(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE); }
		// The place is found when it is its turn: the control may not be there yet.
		void point(std::function<Rect()> place)
		{
			then([place = std::move(place)] {
				Rect const at = place();
				SDL_Event event{};

				event.type = SDL_EVENT_MOUSE_MOTION;
				event.motion.windowID = system_window();
				event.motion.x = static_cast<float>(at.x + at.width / 2);
				event.motion.y = static_cast<float>(at.y + at.height / 2);
				SDL_PushEvent(&event);
			});
		}
		void click(std::function<Rect()> const& place)
		{
			point(place);
			for (bool const down : { true, false })
				then([place, down] {
					Rect const at = place();
					SDL_Event event{};

					event.type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
					event.button.windowID = system_window();
					event.button.button = SDL_BUTTON_LEFT;
					event.button.down = down;
					event.button.clicks = 1;
					event.button.x = static_cast<float>(at.x + at.width / 2);
					event.button.y = static_cast<float>(at.y + at.height / 2);
					SDL_PushEvent(&event);
				});
		}
		Rect place_of(Control const& control) const { return m_painter.camera->placeOf(control); }
		// Of a command on the toolbar.
		Rect place_of(Toolbar const& toolbar, i32 command) const
		{
			auto const& commands = toolbar.commands();
			auto const index = static_cast<std::size_t>(std::find(commands.begin(), commands.end(), command) - commands.begin());
			Rect const bar = place_of(toolbar);
			Rect const button = toolbar.places(window.contents()->rect().width - 8).at(index);

			return { bar.x + button.x, bar.y + button.y, button.width, button.height };
		}
		Desktop& desktop() { return m_desktop; }

	private:
		static SDL_WindowID system_window()
		{
			i32 count = 0;
			SDL_Window** all = SDL_GetWindows(&count);
			SDL_WindowID const id = count > 0 ? SDL_GetWindowID(all[0]) : 0;

			SDL_free(all);
			return id;
		}

		t_live_painter m_painter;
		Desktop m_desktop;

	public:
		editor::t_editor_window window;
	};

	// The installed map that comes first in the alphabet.
	std::string first_map()
	{
		std::string first;

		for (auto const& entry : std::filesystem::recursive_directory_iterator(platform::installed_maps()))
			if (entry.path().extension() == ".h4c" && (first.empty() || entry.path().string() < first))
				first = entry.path().string();
		editor_test::check(!first.empty(), "There is no installed map to draw.");
		return first;
	}

	void draw_menus(t_studio& studio)
	{
		for (auto const& item : studio.window.menu().items())
		{
			studio.open_menu(static_cast<char>(mnemonicOf(item.text)));
			studio.take_soon("menu-" + slug(captionOf(item.text).text));
			studio.escape();
			studio.settle();
		}
	}

	void draw_tools(t_studio& studio)
	{
		auto& window = studio.window;
		std::pair<i32, char const*> const tools[] = {
			{ ID_TOOLS_TERRAIN_TOOL, "terrain" }, { ID_TOOLS_ELEVATION_TOOL, "elevation" }, { ID_TOOLS_ROAD_TOOL, "road" },
			{ ID_TOOLS_ROCK_TERRAIN_TOOL, "rock" }, { ID_TOOLS_ERASER, "eraser" }, { ID_TOOLS_FOREST_MOUNTAIN_TOOL, "forest" },
			{ ID_TOOLS_SELECTION_TOOL, "selection" },
		};

		for (auto const& [command, tool] : tools)
		{
			editor_test::check(window.command(command), std::string("There is no tool ") + tool);
			studio.point([&] { return studio.place_of(window.view()); });
			studio.take_soon(std::string("tool-") + tool);
			studio.settle();
		}
		for (auto const& [command, view] : { std::pair{ ID_VIEW_TILE_GRID, "grid" }, std::pair{ ID_VIEW_PASSABILITY, "passability" } })
		{
			window.command(command);
			studio.take_soon(std::string("view-") + view);
			studio.settle();
			window.command(command);
		}
	}

	void draw_palettes(t_studio& studio)
	{
		auto& window = studio.window;
		auto& area = dynamic_cast<editor::t_work_area&>(*window.contents());
		auto& groups = area.palettes.get<Combo>(1);

		studio.click([&] { return studio.place_of(groups); });
		studio.take_soon("palettes");
		studio.escape();
		studio.settle();
		for (i32 i = 0; i < groups.count(); ++i)
		{
			choose(area.palettes, 1, i);
			studio.take_soon("palettes-" + slug(groups.itemText(i)));
			studio.settle();
		}
		choose(area.palettes, 1, 0);
		// An object that the pointer carries from the palette.
		auto first = [&] {
			Rect const grid = studio.place_of(*area.palettes.get_active_window());

			return Rect{ grid.x + 10, grid.y + 10, 20, 20 };
		};

		studio.point(first);
		studio.take_soon("tip-palette");
		studio.click(first);
		studio.point([&] { return studio.place_of(window.view()); });
		studio.take_soon("placing");
		studio.then([&] { window.view().cancel_drag(); });
		studio.settle();
	}

	void draw_toolbar(t_studio& studio)
	{
		for (auto const& toolbar : studio.window.toolbars())
		{
			studio.point([&] { return studio.place_of(*toolbar, ID_VIEW_PASSABILITY); });
			studio.take_soon("tip-toolbar");
			for (i32 command : { ID_EDIT_FIND_OBJECT_TYPE, ID_TOOLS_PLAYER })
			{
				auto const& box = *toolbar->box(command);
				i32 const room = studio.place_of(*toolbar, command).width - 3 * kPadding - kScrollBar;

				for (i32 i = 0; i < box.count(); ++i)
					if (studio.desktop().painter().textWidth(box.itemText(i)) > room)
						album().find("main-box-" + std::to_string(command) + ".png", "cut: an item, \"" + box.itemText(i) + "\"");
				studio.click([&, command] { return studio.place_of(*toolbar, command); });
				studio.take_soon("box-" + std::to_string(command));
				studio.escape();
			}
			studio.settle();
		}
	}

	// The menu of an object, and a dialog with its longest list open.
	void draw_over_the_map(t_studio& studio)
	{
		auto& window = studio.window;
		auto const& map = static_cast<t_editor_adventure_map const&>(window.current()->map());

		for (i32 id = map.get_first_object_id(); id != -1; id = map.get_next_object_id(id))
			if (dynamic_cast<t_editor_town_base const*>(&map.get_editor_object(id)))
			{
				window.view().select(id);
				window.view().center_on_object(id);
				break;
			}
		studio.point([&] { return studio.place_of(window.view()); });
		studio.take_soon("selected");
		studio.settle();
		studio.take_soon("object-menu");
		studio.then([&] { studio.desktop().chooseFromContextMenu(0); });
		window.view().open_menu();
		studio.settle();

		std::unique_ptr<t_editor_script_action> action = std::make_unique<t_editor_script_simple_action<k_script_no_op>>();
		editor::t_edit_context const context(*window.current());

		studio.click([&] {
			return studio.place_of(studio.desktop().front()->get<Dialog>(IDD_SCRIPT_ACTION_PANE).get<Combo>(IDC_ACTION_TYPE));
		});
		studio.take_soon("dialog-open-list");
		studio.escape();
		studio.then([&] { studio.desktop().front()->cancel(); });
		editor::edit_action(action, k_script_context_global, context);
		studio.settle();
	}
}

void editor_test::check_keys()
{
	t_studio studio({ 1240, 820 });
	std::string text = "Gem";
	auto shown = [&studio] { return studio.desktop().front()->control(IDC_ENTER_STRING_TEXT).text(); };

	studio.press_key(SDLK_END, SDL_SCANCODE_END);
	studio.type("s");
	studio.then([&] { check(shown() == "Gems", "The edit has \"" + shown() + "\" after a letter."); });
	// To the button behind it.
	studio.press_key(SDLK_TAB, SDL_SCANCODE_TAB);
	studio.type("x");
	studio.then([&] {
		check(!studio.desktop().front()->control(IDC_ENTER_STRING_TEXT).hasFocus(), "The Tab key stays in the edit.");
		check(shown() == "Gems", "An edit without the focus takes letters: \"" + shown() + "\".");
		press(*studio.desktop().front(), IDOK);
	});
	check(editor::enter_text(text, "Title", "Label", false) && text == "Gems", "The text was not taken.");

	// An edit with its number at the right end. The click goes beside the number.
	Dialog radius(IDD_OBELISK_MARKER_PROPERTIES);
	auto& number = radius.get<Edit>(IDC_OBELISK_MARKER_RADIUS);

	number.setText("7");
	studio.then([&] { radius.control(IDOK).focus(); });
	studio.click([&] {
		Rect const place = studio.place_of(number);

		return Rect{ place.x, place.y, 20, place.height };
	});
	studio.press_key(SDLK_END, SDL_SCANCODE_END);
	for (char const* digit : { "1", "a", "2" })
		studio.type(digit);
	studio.then([&] {
		check(number.hasFocus() && number.text() == "712", "The number is \"" + number.text() + "\" after two digits.");
		radius.close(IDOK);
	});
	radius.run();
}

void editor_test::draw_main_window()
{
	if (album().folder.empty())
		return;
	{
		t_filmed_script program;
		Desktop desktop(program, editor::layout);
		editor::t_splash_window const splash(desktop);
	}
	{
		t_studio studio({ 1240, 820 });

		studio.take("empty");
		studio.window.open(first_map());
		studio.settle();
		studio.take("map");
		draw_menus(studio);
		draw_tools(studio);
		draw_palettes(studio);
		draw_toolbar(studio);
		draw_over_the_map(studio);
		check(!studio.window.hasChanges(), "The pictures changed an installed map.");
	}
	// The smallest window that a player can make, and a campaign.
	t_studio studio({ 100, 100 });
	auto accept = [&](i32 choice) {
		studio.then([&studio, choice] {
			press(*studio.desktop().front(), choice);
			press(*studio.desktop().front(), IDOK);
		});
	};

	studio.window.open(first_map());
	studio.settle();
	studio.take("smallest");
	accept(IDC_NEW_CAMPAIGN_MULTI_SCENARIO);
	studio.window.command(ID_FILE_NEW);
	accept(IDC_NEW_MAP_TWO_LEVEL);
	studio.window.command(ID_CAMPAIGN_NEW_SCENARIO);
	studio.window.command(ID_VIEW_UNDERGROUND);
	studio.settle();
	studio.take("campaign");
}
