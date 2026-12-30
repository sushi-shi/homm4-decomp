// The options of the forest and mountain tool: the brush, its size, whether it adds to the area or takes away from it, and
// the button that fills the area with obstacles.
#ifndef EDITOR_OBSTACLE_TOOL_OPTIONS_DIALOG_H
#define EDITOR_OBSTACLE_TOOL_OPTIONS_DIALOG_H

#include <functional>
#include <vector>

#include "dialogs/Dialog.h"

class t_obstacle_paint_brush;

namespace editor
{
	// What the dialog says to the map and asks of it.
	class t_obstacle_tool_options_dialog_client
	{
	public:
		virtual void set_obstacle_brush(t_obstacle_paint_brush const* brush) = 0; // null for none
		virtual void set_obstacle_brush_erases(bool erases) = 0;
		virtual void set_brush_size(i32 size) = 0;
		virtual bool can_paint_obstacles() = 0;
		virtual void paint_obstacles() = 0;

	protected:
		~t_obstacle_tool_options_dialog_client() = default;
	};

	class t_obstacle_tool_options_dialog : public dialogs::Dialog
	{
	public:
		explicit t_obstacle_tool_options_dialog(t_obstacle_tool_options_dialog_client& client);

		// Fill, info, paint and erase. Without them the buttons have words.
		void set_pictures(std::vector<dialogs::Image> pictures);
		void refresh_brushes(); // the list has changed
		void set_brush_size(i32 size);
		void update_fill_button();

	protected:
		void onInit() override;

		void on_brush_selected();
		void on_paint_clicked();
		void on_erase_clicked();
		void on_info_clicked();
		void on_brush_size_selected();
		void on_fill_clicked();

	private:
		void                          fill_brush_box();
		t_obstacle_paint_brush const* get_selected_brush() const;

		t_obstacle_tool_options_dialog_client& m_client;
	};
}

#endif
