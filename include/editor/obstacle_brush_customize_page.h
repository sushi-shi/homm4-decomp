// The page of the dialog behind "Customize..." on which the user changes the list of the brushes for obstacles.
#ifndef EDITOR_OBSTACLE_BRUSH_CUSTOMIZE_PAGE_H
#define EDITOR_OBSTACLE_BRUSH_CUSTOMIZE_PAGE_H

#include "dialogs/Dialog.h"
#include "obstacle_paint_brush_list.h"

class t_adv_object_palette_metagroup;

namespace editor
{
	class t_obstacle_brush_customize_page : public dialogs::Page
	{
	public:
		explicit t_obstacle_brush_customize_page(t_adv_object_palette_metagroup& metagroup);

		bool is_modified() const { return m_modified; }

		void onInit() override;
		void onOK() override;

	private:
		void on_add_button_clicked();
		void on_brush_selected();
		void on_change_button_clicked();
		void on_copy_button_clicked();
		void on_delete_button_clicked();
		void on_export_brush_clicked();
		void on_export_brush_text_clicked();
		void on_import_brush_clicked();
		void on_import_brush_text_clicked();
		void on_reset_button_clicked();

		void edit_brush(); // the chosen one
		void fill_brush_list();
		void update_buttons(); // four are for the chosen brush only
		dialogs::List& brush_list() const;

		t_adv_object_palette_metagroup& m_metagroup;
		t_obstacle_paint_brush_list     m_brushes;
		bool                            m_modified;
	};
}

#endif
