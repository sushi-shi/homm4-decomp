// The dialog for one obstacle brush: its name and description, and its layers, of which it shows one at a time with the
// obstacles in it. Beside them stand the palettes from which the user drags the obstacles.
//
// The dialog changes a copy of the brush. OK writes the copy back.
#ifndef EDITOR_OBSTACLE_BRUSH_PROPERTIES_DIALOG_H
#define EDITOR_OBSTACLE_BRUSH_PROPERTIES_DIALOG_H

#include <memory>
#include <string>

#include "adv_object_palette_metagroup_window.h"
#include "canvas_panel.h"
#include "obstacle_brush_layer_window.h"
#include "obstacle_paint_brush.h"

namespace editor
{
	class t_obstacle_brush_properties_dialog : public dialogs::Dialog
	{
	public:
		t_obstacle_brush_properties_dialog(t_obstacle_paint_brush& brush, t_adv_object_palette_metagroup& metagroup);

		// For the tests.
		t_obstacle_brush_layer_window& get_layer_window() const { return m_layer_window->canvas; }
		t_adv_object_palette_metagroup_window& get_palettes_window() const { return *m_palettes_window; }

	protected:
		void onInit() override;
		void onOK() override;

		void on_layer_selected();
		void on_extend_past_outer_clicked();
		void on_delete_layer_clicked();
		void on_add_layer_clicked();
		void on_move_layer_clicked();

	private:
		void enable_controls();
		void fill_layer_list();
		bool save_layer(); // false if a number is out of its range; the user has seen a message then
		void show_layer();

		std::string m_description;
		std::string m_name;
		std::string m_fill_factor;
		std::string m_width;

		t_obstacle_paint_brush_layer*                                    m_layer; // the one that is shown
		i32                                                              m_layer_index = 0;
		t_adv_object_palette_metagroup&                                  m_metagroup;
		t_obstacle_paint_brush&                                          m_brush;
		t_obstacle_paint_brush                                           m_copy;
		std::unique_ptr<t_adv_object_palette_metagroup_window>           m_palettes_window;
		std::unique_ptr<t_canvas_panel<t_obstacle_brush_layer_window>>   m_layer_window;
	};
}

#endif
