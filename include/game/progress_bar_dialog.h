// A dialog that shows how far a long task is.
#ifndef PROGRESS_BAR_DIALOG_H
#define PROGRESS_BAR_DIALOG_H

#include "basic_dialog.h"

#include <string>

class t_progress_bar;
class t_progress_handler;

class t_progress_bar_dialog : public t_basic_dialog
{
public:
	t_progress_bar_dialog(t_window* parent, std::string const& text);

	t_progress_handler* get_handler();

private:
	t_progress_bar* m_progress_bar;
}; // SIZE(t_progress_bar_dialog, 0x150)

#endif
