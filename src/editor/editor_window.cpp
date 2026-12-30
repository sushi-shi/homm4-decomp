#include "precompiled.h"

#include "editor_window.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <set>
#include <stdexcept>
#include <utility>

#include "adv_object_menu.h"
#include "adv_object_palette_metagroup_page.h"
#include "adv_object_strings.h"
#include "adv_object_type_properties.h"
#include "campaign_editor_strings.h"
#include "campaign_io.h"
#include "compressed_filter.h"
#include "dialogs/FileDialog.h"
#include "dialogs/WindowPainter.h"
#include "editor_adv_object.h"
#include "editor_adv_object_io.h"
#include "editor_clipboard.h"
#include "editor_layout.h"
#include "editor_player_name.h"
#include "editor_resources/Artwork.h"
#include "expansion_version.h"
#include "expansion_version_visitor.h"
#include "format_string.h"
#include "idle_processor.h"
#include "installed_expansion.h"
#include "objects.h"
#include "obstacle_brush_customize_page.h"
#include "obstacle_paint_brush_list.h"
#include "pending_file.h"
#include "platform/file.h"
#include "prompt_for_file_name.h"
#include "properties.h"
#include "settings.h"

namespace
{
	namespace fs = std::filesystem;
	using namespace dialogs;

	// The words of the original's resources and of MFC.
	char const k_campaign_filter_name[] = "Heroes 4 Campaign Files (*.h4c)";
	char const k_campaign_extension[] = ".h4c";
	char const k_text_extension[] = ".txt";
	char const k_new_document_name[] = "h4cmp";
	char const k_customize_title[] = "Customize";

	// The panes behind the one for the messages: where the mouse stands, and the level that is shown.
	i32 const k_row_pane = 1;
	i32 const k_column_pane = 2;
	i32 const k_level_pane = 3;

	// The original's 150 pixels, for letters a third wider (dialogs/Resources.h).
	i32 const k_tool_bar_box_width = 200;

	// The commands that choose a player.
	i32 const k_player_commands[k_player_color_count] = {
	    ID_PLAYER_RED, ID_PLAYER_BLUE, ID_PLAYER_GREEN, ID_PLAYER_ORANGE, ID_PLAYER_PURPLE, ID_PLAYER_TEAL, ID_PLAYER_GRAY};


	enum : i32
	{
		ID_FILE_MRU_FILE2 = ID_FILE_MRU_FIRST + 1,
		ID_FILE_MRU_FILE3,
		ID_FILE_MRU_FILE4
	};

	i32 const k_recent_commands[editor::k_recent_files] = { ID_FILE_MRU_FIRST, ID_FILE_MRU_FILE2, ID_FILE_MRU_FILE3,
	                                                        ID_FILE_MRU_FILE4 };

	void report(std::string const& text)
	{
		std::cerr << text << '\n';
		messageBox(text, editor::k_window_title, Buttons::OK, Sign::Warning);
	}

	void report(std::exception const& error)
	{
		std::string text = error.what();

		report(text.empty() || text == "std::exception" ? k_failed_to_load_campaign_file_str.get() : text);
	}

	std::vector<u8> read_program()
	{
		std::ifstream stream(platform::file_to_read("campaign_editor.exe"), std::ios::binary);

		return std::vector<u8>(std::istreambuf_iterator<char>(stream), {});
	}

	// The pictures of the toolbar and the program's icon, if the installation has the original editor.
	Image load_artwork(std::vector<u8> const& program, Toolbar& toolbar)
	{
		if (program.empty())
			return {};
		i32 count = std::count_if(toolbar.commands().begin(), toolbar.commands().end(), [](i32 id) { return id != 0; });
		auto result = editorresources::readArtwork(program, IDR_MAINFRAME, count);

		if (auto* artwork = std::get_if<editorresources::Artwork>(&result))
		{
			toolbar.setPictures(std::move(artwork->toolbar));
			if (auto* painter = dynamic_cast<WindowPainter*>(&Desktop::current().painter()))
				painter->setIcon(artwork->icon);
			auto large = std::find_if(artwork->icon.begin(), artwork->icon.end(), [](auto const& icon) { return icon.width == 32; });

			return large == artwork->icon.end() ? Image() : *large;
		}
		std::cerr << std::get<editorresources::Problem>(result).text << " Using text buttons.\n";
		return {};
	}

	std::unique_ptr<t_adv_object_palette_metagroup> load_adv_object_palettes()
	{
		auto result = std::make_unique<t_adv_object_palette_metagroup>();

		editor::load_palettes(*result);
		return result;
	}

	// The menu has one line for the files opened last. Here come the others.
	void add_recent_files(Menu& menu)
	{
		auto& items = menu.items();
		auto first = std::find_if(items.begin(), items.end(), [](auto const& item) { return item.command == ID_FILE_MRU_FIRST; });
		size_t place = first - items.begin();

		for (size_t i = 1; i < editor::k_recent_files; ++i)
		{
			MenuItem item;

			item.command = k_recent_commands[i];
			items.insert(items.begin() + place + i, std::move(item));
		}
	}

	std::string without_tab(std::string text)
	{
		std::erase(text, '\t');
		return text;
	}
}

namespace editor
{
	t_editor_window::t_editor_window()
		: MainWindow(k_window_title, IDR_CAMPAIGN, IDR_MAINFRAME),
		  m_adv_object_palette_metagroup((read_settings(), load_obstacle_brushes(), fill_object_names(), load_adv_object_palettes())),
		  m_area(*this, *m_adv_object_palette_metagroup), m_boxes(*this), m_toolbar(addToolbar(IDR_MAINFRAME))
	{
		label_menu(menu());
		add_recent_files(menu().submenu(0));
		setContents(m_area);

		auto program = read_program();

		m_icon = load_artwork(program, m_toolbar);
		m_area.set_obstacle_pictures(editorresources::readButtonPictures(
			std::move(program), { IDI_FILL_OBSTACLE_AREA, IDB_OBSTACLE_BRUSH_INFO, IDB_PAINT_OBSTACLE_AREA, IDB_ERASE_OBSTACLE_AREA }));
		m_toolbar.setBox(ID_TOOLS_PLAYER, m_boxes.player_box(), k_tool_bar_box_width);
		m_toolbar.setBox(ID_EDIT_FIND_OBJECT_TYPE, m_boxes.find_box(), k_tool_bar_box_width);
		m_toolbar.show();
		statusBar().addPane(80);
		statusBar().addPane(80);
		statusBar().addPane(80);

		i32 const commands[] = { ID_FILE_NEW, ID_FILE_OPEN, ID_FILE_CLOSE, ID_FILE_SAVE, ID_FILE_SAVE_AS, ID_FILE_MRU_FIRST,
		                ID_FILE_MRU_FILE2, ID_FILE_MRU_FILE3, ID_FILE_MRU_FILE4,
		                ID_APP_EXIT, ID_APP_ABOUT, ID_HELP_USING, ID_EDIT_UNDO, ID_EDIT_REDO, ID_VIEW_TILE_GRID,
		                ID_VIEW_PASSABILITY, ID_VIEW_UNDERGROUND, ID_VIEW_ANIMATION, ID_VIEW_TOOLBAR, ID_VIEW_STATUS_BAR,
		                ID_VIEW_MINI_MAP, ID_CAMPAIGN_MAP_PROPERTIES, ID_CAMPAIGN_CAMPAIGN_PROPERTIES, ID_CAMPAIGN_NEW_SCENARIO,
		                ID_CAMPAIGN_REMOVE_SCENARIO, ID_CAMPAIGN_IMPORT_SCENARIO, ID_CAMPAIGN_EXPORT_SCENARIO,
		                ID_CAMPAIGN_MOVE_SCENARIO_FORWARD, ID_CAMPAIGN_MOVE_SCENARIO_BACKWARD, ID_CAMPAIGN_ADD_SECOND_LEVEL,
		                ID_VIEW_TOOL_OPTIONS, ID_VIEW_CUSTOMIZE, ID_TOOLS_ELEVATION_TOOL, ID_TOOLS_TERRAIN_TOOL, ID_TOOLS_ROAD_TOOL,
		                ID_TOOLS_ROCK_TERRAIN_TOOL, ID_TOOLS_FOREST_MOUNTAIN_TOOL,
		                ID_TOOLS_ERASER, ID_EDIT_DELETE, ID_EDIT_PROPERTIES, ID_TOOLS_SELECTION_TOOL, ID_NEXT_PANE, ID_PREV_PANE,
		                ID_EDIT_CUT, ID_EDIT_COPY, ID_EDIT_PASTE, ID_PASTE_OBJECT, ID_VIEW_OBJECT_PALETTES, ID_TOOLS_PLAYER,
		                ID_PLAYER_RED, ID_PLAYER_BLUE, ID_PLAYER_GREEN, ID_PLAYER_ORANGE, ID_PLAYER_PURPLE, ID_PLAYER_TEAL,
		                ID_PLAYER_GRAY,
		                ID_EDIT_FIND_OBJECT_TYPE, ID_EDIT_FIND_SELECTED_TYPE, ID_EDIT_FIND_NEXT, ID_EDIT_FIND_PREVIOUS,
		                ID_FILE_IMPORT_TEXT, ID_FILE_EXPORT_TEXT };

		for (i32 id : commands)
		{
			onCommand(id, [this, id]() {
				try
				{
					perform(id);
				}
				catch (std::exception const& error)
				{
					report(error);
				}
			});
			onStates(id, id, &t_editor_window::update);
		}
		connect_view();
		connect_palettes();
		apply_layout();
		update_lists();
	}

	t_editor_window::~t_editor_window()
	{
		view().attach(nullptr);
	}

	void t_editor_window::connect_view()
	{
		view().indicate = [this] { indicate(); };
		view().edit_object = [this] { command(ID_EDIT_PROPERTIES); };
		view().get_player = [this] { return get_player(); };
		view().clicked = [this](i32 id) {
			m_map_is_active = id != -1;
			indicate();
		};
		view().open_menu = [] { track_adv_object_menu(); };
		view().place_object = [this](std::unique_ptr<t_editor_adv_object> object, t_level_map_point_2d const& pos) {
			m_area.set_tool(ID_TOOLS_SELECTION_TOOL);
			place_object(std::move(object), pos);
			view().focus();
		};
		view().move_object = [this](i32 id, t_level_map_point_2d const& pos) {
			editor::move_object(*m_document, id, pos);
			update_lists();
		};
		view().remove_object = [this](i32 id) {
			view().select(-1);
			delete_object(*m_document, id);
			update_lists();
		};
		view().press_tool = [this] {
			m_map_is_active = false;
			if (m_area.tool() == ID_TOOLS_ELEVATION_TOOL)
			{
				if (auto center = view().vertex_at_pointer())
					m_elevation.emplace(*m_document, *center, view().pointer().y, m_area.elevation());
			}
			else if (auto what = m_area.paint())
				m_stroke.emplace(*m_document, *what, m_area.brush_side());
			paint();
			indicate();
		};
		view().drag_tool = [this] { paint(); };
		view().release_tool = [this] {
			paint();
			m_elevation.reset();
			m_stroke.reset();
			update_lists();
		};
	}

	// Not in the original: after a click on an object of a palette the next click on the map places it.
	void t_editor_window::connect_palettes()
	{
		m_area.palettes.set_window_handler([this](t_adv_object_palette_window& window) {
			window.on_pressed = [this] { view().cancel_drag(); };
			window.on_clicked = [this, &window] {
				auto const* object = window.get_selected_object();

				if (!object || !m_document || !m_document->has_map())
					return;
				if (!t_expansion_version_visitor().is_supported(*object))
				{
					statusBar().setText(0, "This object needs an expansion that is not installed.");
					return;
				}
				auto copy = copy_object(*object);

				set_owner(*copy, m_player);
				m_area.set_tool(ID_TOOLS_SELECTION_TOOL);
				view().hold_object(std::move(copy));
			};
		});
	}

	std::string t_editor_window::title() const
	{
		if (!m_document)
			return k_window_title;
		std::string title = m_document->has_map() ? m_document->map().get_map_name() : std::string();

		if (title.empty() && !m_document->multiple())
			title = dialogs::textOfPath(m_document->name());

		if (m_document->multiple())
			title = m_document->multiple()->get_name() + (title.empty() ? "" : " / ") + title;
		if (m_document->modified())
			title += " *";
		return title + " - " + k_window_title;
	}

	std::string t_editor_window::prompt(i32 id) const
	{
		return command_prompt(id);
	}

	std::string t_editor_window::tip(i32 id) const
	{
		if (!m_toolbar.pictures().pixels.empty() || id == ID_TOOLS_PLAYER || id == ID_EDIT_FIND_OBJECT_TYPE)
			return command_tip(id);
		// The words on the buttons, as short as they can be.
		switch (id)
		{
		case ID_TOOLS_SELECTION_TOOL: return "Select";
		case ID_TOOLS_TERRAIN_TOOL: return "Terrain";
		case ID_TOOLS_ROAD_TOOL: return "Road";
		case ID_TOOLS_ROCK_TERRAIN_TOOL: return "Rock";
		case ID_TOOLS_FOREST_MOUNTAIN_TOOL: return "Forest";
		case ID_TOOLS_ELEVATION_TOOL: return "Elevation";
		case ID_EDIT_FIND_PREVIOUS: return "Previous";
		case ID_EDIT_FIND_NEXT: return "Next";
		default: return command_text(id);
		}
	}

	i32 t_editor_window::onIdle()
	{
		return std::min<u32>(t_idle_processor::run(), dialogs::Desktop::kLongestPause);
	}

	void t_editor_window::onFileDropped(std::string const& path)
	{
		try
		{
			if (auto own = dialogs::ownFile(path, get_maps_folder()))
				open(*own);
		}
		catch (std::exception const& error)
		{
			report(error);
		}
	}

	void t_editor_window::open(std::string const& path)
	{
		std::string const absolute = fs::absolute(path).lexically_normal().string();

		for (size_t i = 0; i < m_documents.size(); ++i)
		{
			if (m_documents[i]->path() == absolute && !dialogs::wasReplaced(absolute))
			{
				show_document(i);
				return;
			}
		}
		std::unique_ptr<t_editor_campaign> campaign;

		try
		{
			campaign = editor::open_campaign(absolute);
		}
		catch (t_campaign_file_error const& error)
		{
			report(error.text(dialogs::shownPath(absolute)));
			return;
		}
		insert(std::make_unique<t_document>(std::move(campaign), absolute));
		get_settings().add_recent_file(absolute);
		save_in_page();
	}

	void t_editor_window::insert(std::unique_ptr<t_document> document)
	{
		m_documents.push_back(std::move(document));
		show_document(m_documents.size() - 1);
	}

	void t_editor_window::show_document(i32 index)
	{
		if (index < 0 || size_t(index) >= m_documents.size())
			return;
		remember_view();
		m_document = m_documents[index].get();
		reset_view();
	}

	void t_editor_window::show_scenario(i32 position)
	{
		if (!m_document || position < 0 || position >= m_document->campaign().get_map_count())
			return;
		remember_view();
		m_document->select(position);
		reset_view();
	}

	void t_editor_window::remember_view()
	{
		if (m_document && m_document->has_map())
			m_views[{ m_document, m_document->map_id() }] = view().state();
	}

	// Shows the scenario of the document as it was when it was in front the last time.
	void t_editor_window::reset_view()
	{
		if (m_document && m_document->has_map())
		{
			auto state = m_views.find({ m_document, m_document->map_id() });

			view().attach(&m_document->map(), state == m_views.end() ? std::nullopt : std::optional(state->second));
		}
		else
			view().attach(nullptr);
		update_lists();
	}

	void t_editor_window::update_lists()
	{
		m_area.list_documents(m_documents, m_document);
		m_area.list_scenarios(m_document);
		m_area.update_obstacles();
		indicate();
	}

	void t_editor_window::indicate()
	{
		auto& bar = statusBar();
		std::string row = without_tab(k_row_coordinate_label_str);
		std::string column = without_tab(k_column_coordinate_label_str);
		std::string level = without_tab(k_level_coordinate_label_str);

		bar.setText(0, "Ready");
		if (m_document && m_document->has_map())
		{
			auto const& map = std::as_const(m_document->map());
			i32 id = view().object_at_pointer();

			if (id == -1)
				id = view().selected();
			bar.setText(0, id != -1 ? map.get_editor_object(id).get_name() : map.get_map_name());
			if (auto tile = view().tile_at_pointer())
			{
				row += std::to_string(tile->row + 1);
				column += std::to_string(tile->column + 1);
			}
			level += std::to_string(view().level() + 1);
		}
		bar.setText(k_row_pane, row);
		bar.setText(k_column_pane, column);
		bar.setText(k_level_pane, level);
	}

	bool t_editor_window::hasChanges() const
	{
		return std::any_of(m_documents.begin(), m_documents.end(), [](auto const& doc) { return doc->modified(); });
	}

	// All questions come before the first file is closed.
	bool t_editor_window::onClose()
	{
		for (size_t i = 0; i < m_documents.size(); ++i)
			if (!save_modified(*m_documents[i]))
				return false;
		DestroyWindow();
		while (m_document)
			close_document();
		return true;
	}

	bool t_editor_window::save_modified(t_document& document)
	{
		if (!document.modified())
			return true;
		switch (dialogs::messageBox("Save changes to " + dialogs::textOfPath(document.name()) + "?", k_window_title,
		                            dialogs::Buttons::YesNoCancel, dialogs::Sign::Warning))
		{
		case IDYES: return save(document, false);
		case IDNO: return true;
		default: return false;
		}
	}

	void t_editor_window::close_document()
	{
		view().attach(nullptr);
		std::erase_if(m_views, [this](auto const& entry) { return entry.first.first == m_document; });
		if (m_find_map.first == m_document)
			m_find_map = { nullptr, -1 };
		std::erase_if(m_documents, [this](auto const& doc) { return doc.get() == m_document; });
		m_document = m_documents.empty() ? nullptr : m_documents.back().get();
		reset_view();
	}

	void t_editor_window::new_document()
	{
		auto options = new_map_options(true);

		if (!options)
			return;
		auto [size, levels, multiple] = *options;
		std::unique_ptr<t_editor_campaign> campaign;

		if (multiple)
			campaign = std::make_unique<t_editor_multi_scenario_campaign>(size, levels);
		else
			campaign = std::make_unique<t_editor_single_scenario_campaign>(size, levels);
		insert(std::make_unique<t_document>(std::move(campaign), std::string(),
		                                    k_new_document_name + std::to_string(++m_document_count)));
	}

	bool t_editor_window::save(t_document& document, bool save_as)
	{
		std::string path = document.path();

		if (save_as || path.empty() || platform::belongs_to_installation(path))
		{
			std::string name = path.empty() ? document.name() + k_campaign_extension : document.name();

			if (!prompt_for_file_name(name, k_campaign_filter_name, k_campaign_extension, false, path))
				return false;
		}
		try
		{
			document.save(path);
		}
		catch (std::exception const& error)
		{
			std::cerr << error.what() << '\n';
			report(format_string(k_failed_to_save_campaign_file_fmt_str.get(), dialogs::shownPath(path).c_str()));
			return false;
		}
		dialogs::fileWritten(path);
		get_settings().add_recent_file(path);
		save_in_page();
		update_lists();
		return true;
	}

	void t_editor_window::show_toolbar(bool visible)
	{
		m_toolbar.show(visible);
	}

	void t_editor_window::apply_layout()
	{
		auto const& settings = get_settings();

		show_toolbar(settings.toolbar);
		statusBar().show(settings.status_bar);
		m_area.overview.show(settings.overview);
		m_area.show_options(settings.tool_options);
		m_area.show_palettes(settings.palettes);
	}

	void t_editor_window::set_player(t_player_color player)
	{
		m_player = player;
		m_boxes.player_box().select(m_boxes.player_box().itemWith(player));
	}

	void t_editor_window::place_object(std::unique_ptr<t_editor_adv_object> object, t_level_map_point_2d const& pos)
	{
		view().select(editor::place_object(*m_document, std::move(object), pos));
		update_lists();
	}

	void t_editor_window::paint()
	{
		if (m_elevation)
			m_elevation->drag(view().pointer().y);
		auto position = view().brush_position();

		if (m_stroke && position)
			m_stroke->visit(*position);
	}

	void t_editor_window::paint_obstacles(t_obstacle_paint_brush const& brush)
	{
		if (!fill_area(*m_document, brush, m_player))
			dialogs::messageBox(k_failed_to_paint_obstacles_warning, k_window_title, dialogs::Buttons::OK, dialogs::Sign::Warning);
		update_lists();
	}

	void t_editor_window::erase_obstacle_areas()
	{
		for (auto& document : m_documents)
			clear_obstacle_areas(*document);
		// All windows lose their selection with the tool.
		for (auto& [key, state] : m_views)
			state.selected_object_id = -1;
	}

	void t_editor_window::fill_object_names()
	{
		std::set<std::string> names;

		for (i32 number = 0; number < k_adv_object_type_count; ++number)
		{
			auto type = t_adv_object_type(number);
			t_adv_object_type_properties const& properties = get_adv_object_type_properties(type);

			if (!properties.has_subtypes())
			{
				t_qualified_adv_object_type qualified_type(type);

				names.insert(get_name(qualified_type));
			}
			else
				for (i32 major_subtype = 0; properties.get_subtype_count() > major_subtype; major_subtype++)
				{
					t_adv_object_major_subtype_properties const& subtype_properties =
					    properties.get_subtype_properties(major_subtype);

					if (!subtype_properties.has_subtypes())
					{
						t_qualified_adv_object_type qualified_type(type, major_subtype);

						names.insert(get_name(qualified_type));
					}
					else
						for (i32 minor_subtype = 0; subtype_properties.get_subtype_count() > minor_subtype; minor_subtype++)
						{
							t_qualified_adv_object_type qualified_type(type, major_subtype, minor_subtype);

							names.insert(get_name(qualified_type));
						}
				}
		}
		names.erase("");
		m_object_names.assign(names.begin(), names.end());
	}

	void t_editor_window::load_obstacle_brushes()
	{
		load_brushes(g_obstacle_paint_brushes);
	}

	// Makes the type of that name the one that is looked for.
	t_editor_window::t_type_search_result t_editor_window::set_find_type(std::string const& name)
	{
		if (name == m_object_names[m_find_index])
			return k_type_is_selected;

		auto found = std::find(m_object_names.begin(), m_object_names.end(), name);

		if (found != m_object_names.end())
		{
			set_find_index(found - m_object_names.begin());
			return k_type_found;
		}
		return k_type_not_found;
	}

	bool t_editor_window::match_object(i32 object_id)
	{
		t_editor_adventure_map const& adventure_map = m_document->map();

		t_editor_adv_object const& object = adventure_map.get_editor_object(object_id);

		if (object.get_name() == m_object_names[m_find_index])
		{
			view().select(object_id);
			view().center_on_object(object_id);
			m_find_start_id = object_id;
			indicate();
			return true;
		}
		return false;
	}

	// The original has one object for all maps, and goes back to the one before it when that is removed. It also uses the
	// number on a map of another window, which may not have such an object; here the search begins anew then.
	void t_editor_window::check_find_start()
	{
		t_editor_adventure_map const& adventure_map = m_document->map();
		std::pair<t_document const*, i32> const map{ m_document, m_document->map_id() };

		if (m_find_map != map)
			m_find_start_id = -1;
		m_find_map = map;
		if (m_find_start_id == -1)
			return;

		i32 before = -1;
		i32 last = -1;

		for (i32 id = adventure_map.get_first_object_id(); id != -1; id = adventure_map.get_next_object_id(id))
		{
			if (id == m_find_start_id)
				return;
			if (adventure_map.get_editor_object(id).get_name() != m_object_names[m_find_index])
				continue;
			if (id < m_find_start_id)
				before = id;
			last = id;
		}
		m_find_start_id = before != -1 ? before : last;
	}

	void t_editor_window::find_next()
	{
		if (get_installed_expansion() < k_winds_of_war || !m_document || !m_document->has_map())
			return;

		t_editor_adventure_map const& adventure_map = m_document->map();

		if (adventure_map.get_first_object_id() == -1)
			return;
		check_find_start();

		bool found = false;

		if (m_find_start_id == -1)
		{
			m_find_start_id = adventure_map.get_first_object_id();
			found = match_object(m_find_start_id);
		}
		if (!found && adventure_map.get_last_object_id() != m_find_start_id)
		{
			i32 object_id = adventure_map.get_next_object_id(m_find_start_id);

			while (adventure_map.get_last_object_id() != object_id)
			{
				found = match_object(object_id);
				if (found)
					break;
				object_id = adventure_map.get_next_object_id(object_id);
			}
			if (!found)
				found = match_object(object_id);
		}
		if (!found)
		{
			i32 object_id = adventure_map.get_first_object_id();

			while (object_id != m_find_start_id)
			{
				found = match_object(object_id);
				if (found)
					break;
				object_id = adventure_map.get_next_object_id(object_id);
			}
			if (!found && !match_object(m_find_start_id))
				m_find_start_id = -1;
		}
	}

	void t_editor_window::set_find_index(i32 index)
	{
		if (get_installed_expansion() < k_winds_of_war)
			return;

		m_boxes.find_box().select(index);
		m_find_index = index;
		m_find_start_id = -1;
		find_next();
	}

	// Retail bug: a search that begins anew goes past the last object of the map, even if it is of the type.
	void t_editor_window::find_previous()
	{
		if (get_installed_expansion() < k_winds_of_war || !m_document || !m_document->has_map())
			return;

		t_editor_adventure_map const& adventure_map = m_document->map();
		bool                          found = false;

		if (adventure_map.get_first_object_id() == -1)
			return;
		check_find_start();
		if (m_find_start_id == -1)
		{
			m_find_start_id = adventure_map.get_last_object_id();
			found = match_object(m_find_start_id);
		}
		if (adventure_map.get_first_object_id() != m_find_start_id)
		{
			i32 object_id = adventure_map.get_prev_object_id(m_find_start_id);

			while (adventure_map.get_first_object_id() != object_id)
			{
				found = match_object(object_id);
				if (found)
					break;
				object_id = adventure_map.get_prev_object_id(object_id);
			}
			if (!found)
				found = match_object(object_id);
		}
		if (!found)
		{
			i32 object_id = adventure_map.get_last_object_id();

			while (object_id != m_find_start_id)
			{
				found = match_object(object_id);
				if (found)
					break;
				object_id = adventure_map.get_prev_object_id(object_id);
			}
			if (!found && !match_object(m_find_start_id))
				m_find_start_id = -1;
		}
	}

	// Not in the original: the menu asks for the type too, for a player without the toolbar.
	void t_editor_window::find_type()
	{
		enum : i32 { k_types = 1'200 };
		static dialogs::ControlTemplate const controls[] = {
			{ dialogs::Kind::List, k_types, { 7, 7, 164, 151 }, dialogs::kTabStop, "" },
			{ dialogs::Kind::PushButton, IDOK, { 64, 164, 50, 14 }, dialogs::kDefault, "&Find" },
			{ dialogs::Kind::PushButton, IDCANCEL, { 121, 164, 50, 14 }, 0, "Cancel" }
		};
		static dialogs::DialogTemplate const shape = { 0, "Find Object Type", 178, 185, 0, "Find Object Type", controls };
		dialogs::Dialog dialog(shape);
		auto& types = dialog.get<dialogs::List>(k_types);

		for (auto const& name : m_object_names)
			types.add(name);
		types.select(m_find_index);
		dialog.on(dialogs::Event::DoubleClick, k_types, [&dialog](i32, i32) {
			dialog.close(IDOK);
			return true;
		});
		if (dialog.run() == IDOK)
			set_find_index(types.selected());
	}

	// Retail bug: an object of a palette is not looked for, because no palette says that it is active, and an object of the
	// map only if it has been clicked.
	void t_editor_window::on_find_selected_type()
	{
		if (get_installed_expansion() < k_winds_of_war || !m_document || !m_document->has_map())
			return;
		if (!m_map_is_active)
			return;

		i32 object_id = view().selected();

		if (object_id == -1)
			return;

		t_editor_adventure_map const& adventure_map = m_document->map();

		if (set_find_type(adventure_map.get_editor_object(object_id).get_name()) == k_type_is_selected)
			find_next();
	}

	// The original's sheet begins with two pages of the toolkit for the buttons of the toolbar.
	void t_editor_window::on_customize()
	{
		dialogs::Sheet sheet(k_customize_title);
		t_adv_object_palette_metagroup_page palettes_page(*m_adv_object_palette_metagroup, [this] { reset_adv_object_palettes(); });

		sheet.addPage(palettes_page);

		t_obstacle_brush_customize_page brushes_page(*m_adv_object_palette_metagroup);

		if (get_installed_expansion() >= k_winds_of_war)
			sheet.addPage(brushes_page);
		if (sheet.run() == IDOK)
		{
			if (brushes_page.is_modified())
				m_area.refresh_brushes();
		}
		save_in_page();
	}

	// A page of a browser can go at any time, so there the palettes and the settings are written in between.
	void t_editor_window::save_in_page()
	{
		if (dialogs::Desktop::current().painter().isInPage())
			DestroyWindow();
	}

	// What is written when the main window goes: the palettes and the layout.
	void t_editor_window::DestroyWindow()
	{
		try
		{
			write_player_file("Data/current.aop",
			                  [this](std::filebuf& file) { return m_adv_object_palette_metagroup->write(file); });
		}
		catch (std::exception const& error)
		{
			std::cerr << error.what() << '\n';
		}

		auto& settings = get_settings();

		settings.toolbar = m_toolbar.isVisible();
		settings.status_bar = statusBar().isVisible();
		settings.overview = m_area.overview.isVisible();
		settings.tool_options = m_area.shows_options();
		settings.palettes = m_area.shows_palettes();
		if (auto* painter = dynamic_cast<dialogs::WindowPainter*>(&dialogs::Desktop::current().painter()))
			settings.window = painter->size();
		write_settings();
	}

	void t_editor_window::reset_adv_object_palettes()
	{
		std::filebuf file;

		if (file.open(platform::file_to_read("Data/default.aop"), std::ios::in | std::ios::binary) != nullptr)
			m_adv_object_palette_metagroup->read(file);
	}

	void t_editor_window::on_add_second_level()
	{
		if (get_installed_expansion() < k_winds_of_war || !m_document || !m_document->has_map())
			return;

		t_editor_adventure_map const& adventure_map = m_document->map();

		switch (adventure_map.get_num_levels())
		{
		case 1:
			switch (dialogs::messageBox(k_query_create_second_level_str, k_caption_create_second_level_str,
			                            dialogs::Buttons::OKCancel))
			{
			case IDOK:
				remember_view();
				view().attach(nullptr);
				m_document->set_num_levels(2);
				reset_view();
				break;
			}
			break;
		case 2:
			switch (dialogs::messageBox(k_query_destroy_second_level_str, k_caption_destroy_second_level_str,
			                            dialogs::Buttons::OKCancel))
			{
			case IDOK:
				if (view().level() == 1)
					view().set_level(0);
				if (view().selected() != -1 && adventure_map.get_object_pos(view().selected()).level == 1)
					view().select(-1);
				remember_view();
				view().attach(nullptr);
				m_document->set_num_levels(1);
				reset_view();
				break;
			}
			break;
		}
	}

	void t_editor_window::on_player_tool()
	{
		dialogs::Menu menu{ dialogs::Rows<dialogs::MenuItemTemplate>() };

		append_menu(menu, k_player_commands[k_player_gray], k_gray_player_name_str);
		for (i32 player = k_player_red; player < k_max_players; ++player)
			append_menu(menu, k_player_commands[player], get_editor_player_name(t_player_color(player)));
		dialogs::runContextMenu(menu);
	}

	void t_editor_window::on_add_scenario()
	{
		if (auto options = new_map_options(false))
		{
			remember_view();
			m_document->add(t_editor_adventure_map(options->size, options->levels));
			reset_view();
		}
	}

	void t_editor_window::on_import_scenario()
	{
		std::string path;

		if (!prompt_for_file_name(std::string(), k_campaign_filter_name, k_campaign_extension, true, path, "Import Scenario"))
			return;
		std::unique_ptr<t_editor_single_scenario_campaign> campaign;

		try
		{
			campaign = open_scenario(path);
		}
		catch (t_campaign_file_error const& error)
		{
			report(error.text(dialogs::shownPath(path)));
			return;
		}
		remember_view();
		m_document->add(campaign->get_map());
		reset_view();
	}

	// The original asks nothing here. Undo brings the scenario back.
	void t_editor_window::on_remove_scenario()
	{
		view().attach(nullptr);
		m_views.erase({ m_document, m_document->map_id() });
		m_document->remove();
		reset_view();
	}

	void t_editor_window::on_export_scenario()
	{
		auto const& map = m_document->map();
		std::string name;
		std::string path;

		if (map.is_map_name_set())
			name = map.get_map_name() + k_campaign_extension;
		if (!prompt_for_file_name(name, k_campaign_filter_name, k_campaign_extension, false, path, "Export Scenario"))
			return;
		t_editor_single_scenario_campaign campaign(map);

		try
		{
			save_campaign(path, campaign);
		}
		catch (std::exception const& error)
		{
			std::cerr << error.what() << '\n';
			report(format_string(k_failed_to_save_campaign_file_fmt_str.get(), dialogs::shownPath(path).c_str()));
			return;
		}
		dialogs::fileWritten(path);
	}

	void t_editor_window::on_file_export_text()
	{
		std::string path;

		if (!prompt_for_file_name(fs::path(m_document->name()).stem().string() + k_text_extension, k_text_file_filter_name_str,
		                          k_text_extension, false, path))
			return;
		m_document->export_text(path);
		dialogs::fileWritten(path);
	}

	void t_editor_window::on_file_import_text()
	{
		std::string path;

		if (!prompt_for_file_name(fs::path(m_document->name()).stem().string() + k_text_extension, k_text_file_filter_name_str,
		                          k_text_extension, true, path))
			return;
		remember_view();
		view().attach(nullptr);
		try
		{
			m_document->import_text(path);
		}
		catch (...)
		{
			reset_view();
			throw;
		}
		reset_view();
	}

	void t_editor_window::on_edit_undo_or_redo(bool undo)
	{
		remember_view();
		view().attach(nullptr);
		if (undo)
			m_document->undo();
		else
			m_document->redo();
		for (auto& [key, state] : m_views)
			if (key.first == m_document)
				state.selected_object_id = -1;
		reset_view();

		auto& campaign = m_document->campaign();

		for (i32 i = 0; i < campaign.get_map_count(); ++i)
			if (campaign.get_map(campaign.get_map_id(i)).has_obstacle_area())
			{
				m_area.set_tool(ID_TOOLS_FOREST_MOUNTAIN_TOOL);
				break;
			}
		update_lists();
	}

	void t_editor_window::OnEditDelete()
	{
		i32 object = view().selected();

		if (object != -1)
		{
			view().select(-1);
			delete_object(*m_document, object);
			update_lists();
		}
	}

	void t_editor_window::OnEditCut()
	{
		if (copy_to_clipboard(std::as_const(m_document->map()).get_editor_object(view().selected())))
			OnEditDelete();
	}

	void t_editor_window::OnEditCopy()
	{
		copy_to_clipboard(std::as_const(m_document->map()).get_editor_object(view().selected()));
	}

	// Pastes at the mouse or, if that is not on the map, beside the selected object or in the middle of
	// the window.
	//
	// Retail bug: an object whose model has another type now comes back as a new one of that type, without its own settings,
	// and nothing says so. In a palette there is a question.
	void t_editor_window::paste(bool at_mouse)
	{
		auto object = paste_from_clipboard(k_adv_object_source_paste_test);

		if (object == nullptr)
			return;

		bool is_visible;
		auto pos = view().paste_position(at_mouse, is_visible);

		m_area.set_tool(ID_TOOLS_SELECTION_TOOL);
		if (pos.level != view().level())
			view().set_level(pos.level);
		place_object(std::move(object), pos);
		view().focus();
		if (!is_visible)
			view().center_on_object(view().selected());
	}

	t_adv_object_palette_window* t_editor_window::focused_palette() const
	{
		auto* window = m_area.palettes.isVisible() ? m_area.palettes.get_active_window() : nullptr;

		return window && window->hasFocus() ? window : nullptr;
	}

	void t_editor_window::perform(i32 id)
	{
		auto* palette = focused_palette();

		switch (id)
		{
		case ID_FILE_NEW: new_document(); break;
		case ID_FILE_EXPORT_TEXT: on_file_export_text(); break;
		case ID_FILE_IMPORT_TEXT:
			try
			{
				on_file_import_text();
			}
			catch (std::exception const& error)
			{
				report(error);
			}
			break;
		case ID_EDIT_FIND_OBJECT_TYPE: find_type(); break;
		case ID_EDIT_FIND_SELECTED_TYPE: on_find_selected_type(); break;
		case ID_EDIT_FIND_NEXT: find_next(); break;
		case ID_EDIT_FIND_PREVIOUS: find_previous(); break;
		case ID_FILE_OPEN:
		{
			std::string path;

			if (prompt_for_file_name(std::string(), k_campaign_filter_name, k_campaign_extension, true, path))
				open(path);
			break;
		}
		case ID_FILE_MRU_FIRST:
		case ID_FILE_MRU_FILE2:
		case ID_FILE_MRU_FILE3:
		case ID_FILE_MRU_FILE4:
		{
			std::string path = get_settings().recent_files.at(id - ID_FILE_MRU_FIRST);

			// As MFC does it, a file that cannot be opened leaves the menu.
			if (!fs::exists(path))
				std::erase(get_settings().recent_files, path);
			open(path);
			break;
		}
		case ID_FILE_CLOSE:
			if (save_modified(*m_document))
				close_document();
			break;
		case ID_FILE_SAVE:
		case ID_FILE_SAVE_AS: save(*m_document, id == ID_FILE_SAVE_AS); break;
		case ID_APP_EXIT:
			if (onClose())
				close();
			break;
		case ID_APP_ABOUT:
		{
			dialogs::Dialog about(IDD_ABOUTBOX);

			translate_dialog(about);
			if (m_icon.pixels.empty())
				about.control(IDR_MAINFRAME).show(false);
			else
				about.get<dialogs::Picture>(IDR_MAINFRAME).setImage(m_icon);
			about.run();
			break;
		}
		case ID_HELP_USING:
			dialogs::messageBox("Open a Heroes IV .h4c map, or create a scenario or campaign.\n\n"
			                    "Drag the overview to move, or use the right mouse button on the map. "
			                    "Use the wheel to scroll and Shift+wheel to move sideways.\n\n"
			                    "Use Map Properties to edit the scenario. Save As writes a separate copy of an installed map.\n\n"
			                    "The original's help is campaign_editor_help.chm in the folder of the game.",
			                    k_window_title);
			break;
		case ID_EDIT_UNDO:
		case ID_EDIT_REDO: on_edit_undo_or_redo(id == ID_EDIT_UNDO); break;
		case ID_VIEW_UNDERGROUND:
			view().set_level(1 - view().level());
			indicate();
			break;
		case ID_VIEW_TILE_GRID: view().show_grid(!view().shows_grid()); break;
		case ID_VIEW_PASSABILITY: view().show_passability(!view().shows_passability()); break;
		case ID_VIEW_ANIMATION: view().animate(m_animation = !m_animation); break;
		case ID_VIEW_TOOLBAR: show_toolbar(!m_toolbar.isVisible()); break;
		case ID_VIEW_STATUS_BAR: statusBar().show(!statusBar().isVisible()); break;
		case ID_VIEW_MINI_MAP: m_area.show_overview(!m_area.overview.isVisible()); break;
		case ID_VIEW_TOOL_OPTIONS: m_area.show_options(!m_area.shows_options()); break;
		case ID_VIEW_OBJECT_PALETTES: m_area.show_palettes(!m_area.shows_palettes()); break;
		case ID_VIEW_CUSTOMIZE: on_customize(); break;
		case ID_TOOLS_PLAYER: on_player_tool(); break;
		case ID_PLAYER_RED:
		case ID_PLAYER_BLUE:
		case ID_PLAYER_GREEN:
		case ID_PLAYER_ORANGE:
		case ID_PLAYER_PURPLE:
		case ID_PLAYER_TEAL:
		case ID_PLAYER_GRAY:
			set_player(t_player_color(std::find(std::begin(k_player_commands), std::end(k_player_commands), id)
			                          - std::begin(k_player_commands)));
			break;
		case ID_EDIT_CUT:
			if (palette)
				palette->OnEditCut();
			else
				OnEditCut();
			break;
		case ID_EDIT_COPY:
			if (palette)
				palette->OnEditCopy();
			else
				OnEditCopy();
			break;
		case ID_EDIT_PASTE:
			if (palette)
				palette->OnEditPaste();
			else
				paste(false);
			break;
		case ID_PASTE_OBJECT:
			if (palette)
				palette->OnPasteObject();
			else
				paste(true);
			break;
		case ID_EDIT_DELETE:
			if (palette)
				palette->OnEditDelete();
			else
				OnEditDelete();
			break;
		case ID_EDIT_PROPERTIES:
			if (palette)
				palette->OnEditProperties();
			else
			{
				edit_object_properties(*m_document, view().selected());
				update_lists();
			}
			break;
		case ID_CAMPAIGN_NEW_SCENARIO: on_add_scenario(); break;
		case ID_CAMPAIGN_REMOVE_SCENARIO: on_remove_scenario(); break;
		case ID_CAMPAIGN_IMPORT_SCENARIO: on_import_scenario(); break;
		case ID_CAMPAIGN_EXPORT_SCENARIO: on_export_scenario(); break;
		case ID_CAMPAIGN_MOVE_SCENARIO_FORWARD:
		case ID_CAMPAIGN_MOVE_SCENARIO_BACKWARD:
			m_document->move(id == ID_CAMPAIGN_MOVE_SCENARIO_FORWARD ? -1 : 1);
			update_lists();
			break;
		case ID_CAMPAIGN_ADD_SECOND_LEVEL: on_add_second_level(); break;
		case ID_CAMPAIGN_CAMPAIGN_PROPERTIES:
			edit_campaign_properties(*m_document);
			update_lists();
			break;
		case ID_CAMPAIGN_MAP_PROPERTIES:
			edit_map_properties(*m_document);
			update_lists();
			break;
		case ID_TOOLS_FOREST_MOUNTAIN_TOOL:
		case ID_TOOLS_ELEVATION_TOOL:
		case ID_TOOLS_TERRAIN_TOOL:
		case ID_TOOLS_ROAD_TOOL:
		case ID_TOOLS_ROCK_TERRAIN_TOOL:
		case ID_TOOLS_ERASER:
		case ID_TOOLS_SELECTION_TOOL:
			m_area.set_tool(id);
			update_lists();
			break;
		case ID_NEXT_PANE:
		case ID_PREV_PANE:
		{
			auto it = std::find_if(m_documents.begin(), m_documents.end(), [this](auto const& p) { return p.get() == m_document; });
			i32 index = it - m_documents.begin();
			i32 count = m_documents.size();

			show_document((index + (id == ID_NEXT_PANE ? 1 : -1) + count) % count);
			break;
		}
		}
	}

	void t_editor_window::update(i32 id, dialogs::CommandState& state)
	{
		auto* doc = m_document;
		auto* campaign = doc ? doc->multiple() : nullptr;
		bool has_map = doc && doc->has_map();
		bool has_x2 = get_installed_expansion() >= k_winds_of_war;
		auto* palette = focused_palette();

		switch (id)
		{
		case ID_FILE_NEW:
		case ID_FILE_OPEN:
		case ID_APP_EXIT:
		case ID_APP_ABOUT:
		case ID_VIEW_CUSTOMIZE:
		case ID_TOOLS_PLAYER:
		case ID_HELP_USING: break;
		case ID_FILE_MRU_FIRST:
		case ID_FILE_MRU_FILE2:
		case ID_FILE_MRU_FILE3:
		case ID_FILE_MRU_FILE4:
		{
			auto const& files = get_settings().recent_files;
			size_t place = id - ID_FILE_MRU_FIRST;

			state.enabled = place < files.size();
			state.hidden = !state.enabled && place > 0;
			if (state.enabled)
				state.text = "&" + std::to_string(place + 1) + " " + dialogs::textOfPath(fs::path(files[place]).filename().string());
			break;
		}
		case ID_PLAYER_RED:
		case ID_PLAYER_BLUE:
		case ID_PLAYER_GREEN:
		case ID_PLAYER_ORANGE:
		case ID_PLAYER_PURPLE:
		case ID_PLAYER_TEAL:
		case ID_PLAYER_GRAY:
			state.isChoice = true;
			state.checked = k_player_commands[m_player] == id;
			break;
		case ID_EDIT_FIND_OBJECT_TYPE:
		case ID_EDIT_FIND_SELECTED_TYPE:
		case ID_EDIT_FIND_PREVIOUS:
		case ID_EDIT_FIND_NEXT: state.enabled = has_map && has_x2; break;
		case ID_EDIT_UNDO: state.enabled = doc && doc->can_undo(); break;
		case ID_EDIT_REDO: state.enabled = doc && doc->can_redo(); break;
		case ID_VIEW_UNDERGROUND:
			state.enabled = has_map && doc->map().get_num_levels() > 1;
			state.checked = has_map && view().level() != 0;
			break;
		case ID_VIEW_TILE_GRID:
			state.enabled = has_map;
			state.checked = has_map && view().shows_grid();
			break;
		case ID_VIEW_PASSABILITY:
			state.enabled = has_map;
			state.checked = has_map && view().shows_passability();
			break;
		case ID_VIEW_ANIMATION: state.checked = m_animation; break;
		case ID_VIEW_TOOLBAR: state.checked = m_toolbar.isVisible(); break;
		case ID_VIEW_STATUS_BAR: state.checked = statusBar().isVisible(); break;
		case ID_VIEW_MINI_MAP: state.checked = m_area.overview.isVisible(); break;
		case ID_CAMPAIGN_ADD_SECOND_LEVEL:
			state.enabled = has_map && has_x2;
			if (state.enabled)
				state.text = doc->map().get_num_levels() == 1 ? k_caption_create_second_level_str : k_caption_destroy_second_level_str;
			break;
		case ID_CAMPAIGN_MOVE_SCENARIO_FORWARD: state.enabled = campaign && has_map && doc->position() > 0; break;
		case ID_CAMPAIGN_MOVE_SCENARIO_BACKWARD:
			state.enabled = campaign && has_map && doc->position() + 1 < campaign->get_map_count();
			break;
		case ID_CAMPAIGN_REMOVE_SCENARIO:
		case ID_CAMPAIGN_EXPORT_SCENARIO: state.enabled = campaign && has_map; break;
		case ID_CAMPAIGN_NEW_SCENARIO:
		case ID_CAMPAIGN_IMPORT_SCENARIO:
		case ID_CAMPAIGN_CAMPAIGN_PROPERTIES: state.enabled = campaign != nullptr; break;
		case ID_CAMPAIGN_MAP_PROPERTIES: state.enabled = has_map; break;
		case ID_VIEW_OBJECT_PALETTES: state.checked = m_area.shows_palettes(); break;
		case ID_EDIT_PASTE:
		case ID_PASTE_OBJECT: state.enabled = (palette || has_map) && can_paste_from_clipboard(); break;
		case ID_EDIT_CUT:
		case ID_EDIT_COPY:
			state.enabled = supports_object_clipboard()
			             && (palette ? palette->get_selection() != -1 : has_map && view().selected() != -1);
			break;
		case ID_EDIT_PROPERTIES:
		case ID_EDIT_DELETE: state.enabled = palette ? palette->get_selection() != -1 : has_map && view().selected() != -1; break;
		case ID_VIEW_TOOL_OPTIONS: state.checked = m_area.shows_options(); break;
		case ID_TOOLS_FOREST_MOUNTAIN_TOOL:
		case ID_TOOLS_ELEVATION_TOOL:
		case ID_TOOLS_TERRAIN_TOOL:
		case ID_TOOLS_ROAD_TOOL:
		case ID_TOOLS_ROCK_TERRAIN_TOOL:
		case ID_TOOLS_ERASER:
		case ID_TOOLS_SELECTION_TOOL:
			state.enabled = id != ID_TOOLS_FOREST_MOUNTAIN_TOOL || has_x2;
			state.isChoice = true;
			state.checked = m_area.tool() == id;
			break;
		case ID_NEXT_PANE:
		case ID_PREV_PANE: state.enabled = m_documents.size() > 1; break;
		default: state.enabled = doc != nullptr; break;
		}
	}
}
