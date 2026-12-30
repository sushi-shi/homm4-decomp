// The main window and what fills it. This is the original's t_main_frame with the parts of t_campaign_view and t_campaign_doc
// that ask the player something; a function that comes from there has the name that it has there.
#ifndef EDITOR_WINDOW_H
#define EDITOR_WINDOW_H

#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "adv_object_palette_metagroup_window.h"
#include "dialogs/Dialog.h"
#include "dialogs/MainWindow.h"
#include "document.h"
#include "elevation.h"
#include "map_view.h"
#include "obstacle_tool_options_dialog.h"
#include "paint.h"

namespace editor
{
	inline char const k_window_title[] = "Heroes IV Campaign Editor";

	class t_editor_window;

	class t_work_area : public dialogs::Dialog, private t_obstacle_tool_options_dialog_client
	{
	public:
		t_work_area(t_editor_window& window, t_adv_object_palette_metagroup& metagroup);
		void onSize() override;
		void onCancel() override { view.cancel_drag(); }
		void list_documents(std::vector<std::unique_ptr<t_document>> const& documents, t_document* current);
		void list_scenarios(t_document* document);

		i32 tool() const { return m_tool; }
		void set_tool(i32 command);
		void show_options(bool visible);
		void show_palettes(bool visible);
		void show_overview(bool visible);
		bool shows_palettes() const { return m_show_palettes; }
		bool shows_options() const { return m_show_options; }
		// What the tool paints, if anything.
		std::optional<t_paint> paint();
		void update_obstacles();
		void refresh_brushes();
		void set_obstacle_pictures(std::vector<dialogs::Image> pictures) { m_obstacles.set_pictures(std::move(pictures)); }
		t_elevation_options elevation() const;
		i32 brush_side() const;

		t_map_view& view;
		t_overview& overview;
		t_adv_object_palette_metagroup_window palettes;

	private:
		void change_document();
		void change_scenario();
		void new_campaign();
		void open_campaign();
		dialogs::Dialog* active_options();
		void set_brush_size(i32 size) override;
		void set_obstacle_brush(t_obstacle_paint_brush const* brush) override;
		void set_obstacle_brush_erases(bool erases) override { m_obstacle_brush_erases = erases; }
		bool can_paint_obstacles() override;
		void paint_obstacles() override;

		t_editor_window& m_window;
		t_obstacle_tool_options_dialog m_obstacles;
		t_obstacle_paint_brush const* m_obstacle_brush = nullptr;
		bool m_obstacle_brush_erases = false;
		dialogs::Dialog m_options;
		dialogs::Dialog m_elevation;
		bool m_show_options = true;
		bool m_show_palettes = true;
		i32 m_tool = 0;
		i32 m_brush_size = 1; // the number of the button: 1, 2, 4 or 8 tiles on a side
		t_full_terrain_type m_terrain{ k_terrain_grass, 0 };
		t_road_type m_road = k_road_none;
		t_rock_terrain_type m_rock = k_rock_none;
		std::vector<t_paint> m_choices;
	};

	// The two boxes of the toolbar: whose the new objects are, and the type of object to look for.
	class t_tool_bar_boxes : public dialogs::Dialog
	{
	public:
		explicit t_tool_bar_boxes(t_editor_window& window);

		dialogs::Combo& player_box() const;
		dialogs::Combo& find_box() const;

	private:
		void on_player_box_changed();
		void on_find_object_type_changed();

		t_editor_window& m_window;
	};

	class t_editor_window : public dialogs::MainWindow
	{
	public:
		t_editor_window();
		~t_editor_window() override;

		void open(std::string const& path);
		void show_document(i32 index);
		void show_scenario(i32 position);
		void paint_obstacles(t_obstacle_paint_brush const& brush);
		// Of all campaigns, when the tool for them is put away.
		void erase_obstacle_areas();
		t_document* current() const { return m_document; }
		t_map_view& view() { return m_area.view; }
		t_adv_object_palette_metagroup& get_adv_object_palette_metagroup() { return *m_adv_object_palette_metagroup; }
		t_tool_bar_boxes& boxes() { return m_boxes; }

		t_player_color get_player() const { return m_player; }
		void set_player(t_player_color player);
		std::vector<std::string> const& object_names() const { return m_object_names; }
		// Looks for the first object with the name of this number.
		void set_find_index(i32 index);

		bool hasChanges() const override;
		bool onClose() override;
		void onFileDropped(std::string const& path) override;
		i32 onIdle() override;
		std::string title() const override;
		std::string prompt(i32 command) const override;
		std::string tip(i32 command) const override;

	private:
		enum t_type_search_result
		{
			k_type_is_selected,
			k_type_found,
			k_type_not_found
		};

		void connect_view();
		void connect_palettes();
		void paint();
		void place_object(std::unique_ptr<t_editor_adv_object> object, t_level_map_point_2d const& pos);
		void perform(i32 id);
		void update(i32 id, dialogs::CommandState& state);
		void insert(std::unique_ptr<t_document> document);
		void remember_view();
		void reset_view();
		void update_lists();
		void indicate();
		void new_document();
		bool save_modified(t_document& document);
		void close_document();
		bool save(t_document& document, bool save_as);
		void show_toolbar(bool visible);
		void apply_layout();

		void fill_object_names();
		void load_obstacle_brushes();
		t_type_search_result set_find_type(std::string const& name);
		bool match_object(i32 object_id);
		void check_find_start();
		void find_next();
		void find_previous();
		void find_type();
		void on_find_selected_type();
		void on_customize();
		void DestroyWindow();
		void save_in_page();
		void reset_adv_object_palettes();
		void on_add_second_level();
		void on_player_tool();
		void on_add_scenario();
		void on_import_scenario();
		void on_remove_scenario();
		void on_export_scenario();
		void on_file_export_text();
		void on_file_import_text();
		void on_edit_undo_or_redo(bool undo);
		void OnEditDelete();
		void OnEditCut();
		void OnEditCopy();
		void paste(bool at_mouse);
		// The window with the palette that has the focus, and so gets the commands for objects. Null if it is the map.
		t_adv_object_palette_window* focused_palette() const;

		std::vector<std::unique_ptr<t_document>> m_documents;
		t_document* m_document = nullptr;
		std::map<std::pair<t_document const*, i32>, t_view_state> m_views; // of the scenarios that are not in front
		i32 m_document_count = 0; // since the start, for the titles
		std::vector<std::string> m_object_names;
		std::unique_ptr<t_adv_object_palette_metagroup> m_adv_object_palette_metagroup;
		t_player_color m_player = k_player_gray;
		t_work_area m_area;
		t_tool_bar_boxes m_boxes;
		std::optional<t_stroke> m_stroke;
		std::optional<t_elevation> m_elevation;
		dialogs::Toolbar& m_toolbar;
		dialogs::Image m_icon;
		bool m_animation = true;

		i32 m_find_index = 0;     // of the type that is looked for
		i32 m_find_start_id = -1; // the object that was found last
		std::pair<t_document const*, i32> m_find_map{ nullptr, -1 }; // the map that it is on
		bool m_map_is_active = false; // the last click was on an object of the map
	};
}

#endif
