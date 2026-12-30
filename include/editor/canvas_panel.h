// The room of a canvas in a dialog. A dialog keeps its own controls as long as it lives, but a panel can go before.
#ifndef EDITOR_CANVAS_PANEL_H
#define EDITOR_CANVAS_PANEL_H

#include <memory>
#include <utility>

#include "dialogs/Dialog.h"

namespace editor
{
	template <class t_canvas>
	class t_canvas_panel : public dialogs::Dialog
	{
	public:
		template <class... t_args>
		explicit t_canvas_panel(t_args&&... args)
			: Dialog(dialogs::kEmptyPanel),
			  canvas(static_cast<t_canvas&>(adopt(std::make_unique<t_canvas>(std::forward<t_args>(args)...))))
		{
			canvas.show();
		}

		void onSize() override
		{
			canvas.setRect({ 0, 0, rect().width, rect().height });
			canvas.on_size();
		}

		t_canvas& canvas;
	};
}

#endif
