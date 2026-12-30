#ifndef EDITOR_WINDOW_H
#define EDITOR_WINDOW_H

#include <memory>
#include <string>
#include <vector>

#include "dialogs/Dialog.h"
#include "dialogs/MainWindow.h"
#include "document.h"
#include "map_view.h"
#include "paint.h"
#include "object_palettes.h"
#include "obstacle_paint_brush_list.h"
#include "elevation.h"

namespace editor
{
	inline char const k_window_title[] = "Heroes IV Campaign Editor";

	class t_editor_window;

	class t_work_area : public dialogs::Dialog
	{
	public:
		explicit t_work_area(t_editor_window& window);
		void onSize() override;
		void onCancel() override { view.cancel_drag(); }
		void list_documents(std::vector<std::unique_ptr<t_document>> const& documents, t_document* current);
		void list_scenarios(t_document* document);

		i32 tool() const { return m_tool; }
		void set_tool(i32 command);
		void show_options(bool visible);
		void show_palettes(bool visible);
		bool shows_palettes() const { return m_show_palettes; }
		dialogs::Point from_grid(dialogs::Point point) const;
		bool shows_options() const { return m_show_options; }
		t_paint paint();
		bool has_brushes() const { return m_brushes.size() != 0; }
		void update_obstacles();
		t_elevation_options elevation() const;
		i32 brush_side() const;

		t_map_view& view;
		t_overview& overview;
		t_object_palettes palettes;

	private:
		void change_document();
		void change_scenario();
		void new_campaign();
		void open_campaign();

		t_editor_window& m_window;
		dialogs::Dialog* active_options();
		void init_obstacles();
		t_obstacle_paint_brush const* brush();
		t_obstacle_paint_brush_list m_brushes;
		dialogs::Dialog m_obstacles;
		bool m_erase_obstacles = false;
		dialogs::Dialog m_options;
		dialogs::Dialog m_elevation;
		bool m_show_options = true;
		bool m_show_palettes = true;
		i32 m_tool = 0;
		t_full_terrain_type m_terrain{ k_terrain_grass, 0 };
		t_road_type m_road = k_road_none;
		t_rock_terrain_type m_rock = k_rock_none;
		std::vector<t_paint> m_choices;
	};

	class t_editor_window : public dialogs::MainWindow
	{
	public:
		t_editor_window();
		~t_editor_window() override;

		void open(std::string const& path);
		void show_document(i32 index);
		void show_scenario(i32 position);
		void fill_obstacles(t_obstacle_paint_brush const& brush);
		t_document* current() const { return m_document; }
		t_map_view& view() { return m_area.view; }

		bool hasChanges() const override;
		bool onClose() override;
		void onFileDropped(std::string const& path) override;
		i32 onIdle() override;
		std::string title() const override;
		std::string prompt(i32 command) const override;
		std::string tip(i32 command) const override;

	private:
		void paint();
		void begin_drag(u32 modifiers);
		void finish_drag(bool drop);
		void place_from_palette();
		void copy_selection();
		void find_type();
		void find(bool forward, bool from_start = false);
		void translate(bool write);
		void paste();
		void perform(i32 id);
		void update(i32 id, dialogs::CommandState& state);
		void insert(std::unique_ptr<t_document> document);
		void reset_view(bool keep_view = false);
		void update_lists();
		void indicate();
		void new_document();
		bool close_document();
		bool save(bool save_as);
		void add_scenario();
		void remove_scenario();
		void import_scenario();
		void export_scenario();

		std::vector<std::unique_ptr<t_document>> m_documents;
		t_document* m_document = nullptr;
		t_work_area m_area;
		std::unique_ptr<t_editor_adv_object> m_clipboard;
		std::optional<dialogs::Point> m_drag_start;
		i32 m_moving = -1;
		std::optional<t_stroke> m_stroke;
		std::optional<t_elevation> m_elevation;
		dialogs::Toolbar& m_toolbar;
		dialogs::Image m_icon;
		std::string m_recent;
		std::string m_find;
		bool m_grid = false;
		bool m_passability = false;
		bool m_animation = false;
	};
}

#endif
