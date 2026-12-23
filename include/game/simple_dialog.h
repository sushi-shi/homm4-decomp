#ifndef SIMPLE_DIALOG_H
#define SIMPLE_DIALOG_H

#include "screen_point.h"

#include <string>

class t_window;

// Shows a text until the player accepts it.
void ok_dialog(std::string const& text, bool flag = true, std::string const& title = "", bool other_flag = false);

// Shows a question and returns the answer of the player.
bool yes_no_dialog(std::string const& text, bool flag = false);

// Shows a text for as long as the right mouse button is down.
void show_popup_text(std::string text, t_window const* window);
void show_popup_text(std::string text, t_screen_point point);
void show_popup_text(std::string text, t_window* parent, t_screen_point point);

#endif
