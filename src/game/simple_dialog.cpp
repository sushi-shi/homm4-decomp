#include "precompiled.h"

#include "simple_dialog.h"

#include "basic_dialog.h"
#include "counted_ptr.h"
#include "popup_window.h"
#include "windows_game.h"

#include "va.h"

#include <ctype.h>

VA(0x00844b80, 0x15b)
void ok_dialog(std::string const& text, t_screen_point point, std::string const& title, bool has_default_result)
{
	point = t_window::get_main_window()->to_client(point);

	t_counted_ptr<t_basic_dialog> dialog = new t_basic_dialog(0);

	dialog->add_ok_button();
	dialog->set_text(text, k_justify_center);
	dialog->set_title(title);
	if (has_default_result)
		dialog->set_default_result(1);
	else
		dialog->clear_default_result();
	dialog->open(point, dialog->get_parent()->get_client_rect(), true, k_align_bottom, false);
	dialog->run_modal(false);
}

VA(0x00844ce0, 0x65)
void ok_dialog(std::string const& text, bool centered, std::string const& title, bool has_default_result)
{
	t_screen_point point;

	if (centered)
	{
		t_screen_rect rect = t_window::get_main_window()->get_screen_rect();

		point.x = (rect.left + rect.right) / 2;
		point.y = (rect.top + rect.bottom) / 2;
	}
	else
		point = get_mouse_screen_position();
	ok_dialog(text, point, title, has_default_result);
}

VA(0x00844d50, 0x165)
bool yes_no_dialog(std::string const& text, t_screen_point point, bool has_default_result, bool default_result)
{
	point = t_window::get_main_window()->to_client(point);

	t_counted_ptr<t_basic_dialog> dialog = new t_basic_dialog(0);

	dialog->add_cancel_button();
	dialog->set_text(text, k_justify_center);
	dialog->add_ok_button();
	if (has_default_result)
		dialog->set_default_result(default_result);
	else
		dialog->clear_default_result();
	dialog->open(point, dialog->get_parent()->get_client_rect(), true, k_align_bottom, false);
	return dialog->run_modal(false) != 0;
}

VA(0x00844ec0, 0x71)
bool yes_no_dialog(std::string const& text, bool centered)
{
	t_screen_point point;

	if (centered)
	{
		t_screen_rect rect = t_window::get_main_window()->get_screen_rect();

		point.x = (rect.left + rect.right) / 2;
		point.y = (rect.top + rect.bottom) / 2;
	}
	else
		point = get_mouse_screen_position();
	return yes_no_dialog(text, point, false, false);
}

VA(0x00844f40, 0x1f)
bool yes_no_dialog(std::string const& text, t_screen_point point, bool default_result)
{
	return yes_no_dialog(text, point, true, default_result);
}

VA(0x00844f60, 0x62)
bool yes_no_dialog(std::string const& text, bool centered, bool default_result)
{
	t_screen_point point;

	if (centered)
	{
		t_screen_rect rect = t_window::get_main_window()->get_screen_rect();

		point.x = (rect.left + rect.right) / 2;
		point.y = (rect.top + rect.bottom) / 2;
	}
	else
		point = get_mouse_screen_position();
	return yes_no_dialog(text, point, true, default_result);
}

VA(0x00844fd0, 0x225)
void show_popup_text(std::string text, t_window* window, t_screen_point point)
{
	t_window* main_window = t_window::get_main_window();
	
	point = main_window->to_client(point);

	t_popup_window* popup = new t_popup_window(point, main_window);

	popup->set_cursor(window->get_cursor(false), true);

	t_basic_dialog* dialog = new t_basic_dialog(popup);

	if (!text.empty())
		text[0] = toupper(text[0]);
	dialog->set_text(text, k_justify_center);
	dialog->open(t_screen_point(0, 0), main_window->get_client_rect() - point, true, k_align_top, false);
	popup->fit_to_parent_rect();
}

VA(0x00845200, 0x88)
void show_popup_text(std::string text, t_screen_point point)
{
	t_window* window = t_window::get_main_window();

	show_popup_text(text, window, point);
}

VA(0x00845290, 0xa1)
void show_popup_text(std::string text, t_window const* window)
{
	t_screen_rect  rect = window->get_screen_rect();
	t_screen_point point((rect.left + rect.right) / 2, rect.bottom);

	show_popup_text(text, point);
}
