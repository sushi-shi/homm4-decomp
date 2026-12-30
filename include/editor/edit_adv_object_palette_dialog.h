// The dialog for the contents of a palette of objects: the palette, and beside it a list with the models of all objects,
// from which the user drags what the palette is to have.
#ifndef EDITOR_EDIT_ADV_OBJECT_PALETTE_DIALOG_H
#define EDITOR_EDIT_ADV_OBJECT_PALETTE_DIALOG_H

#include <memory>

#include "adv_object_palette_window.h"
#include "canvas_panel.h"

class t_adv_object_palette;

namespace editor
{
	class t_edit_adv_object_palette_dialog : public dialogs::Dialog
	{
	public:
		explicit t_edit_adv_object_palette_dialog(t_adv_object_palette& palette);

		t_adv_object_palette_window& get_window() const { return m_window->canvas; }

	protected:
		void onInit() override;

		void on_close_button_clicked();
		void on_begin_drag(i32 item);
		void on_model_double_clicked();

	private:
		t_adv_object_palette&                                        m_palette;
		std::unique_ptr<t_canvas_panel<t_adv_object_palette_window>> m_window;
	};
}

#endif
