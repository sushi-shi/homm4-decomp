// The dialogs that only show a text: a message, a question, and what the right mouse button shows.
#ifndef SIMPLE_DIALOG_H
#define SIMPLE_DIALOG_H

#include "screen_point.h"

#include <string>

class t_window;

// Shows a text until the player accepts it. The dialog opens in the middle of the
// main window or at the mouse.
void ok_dialog(std::string const& text, t_screen_point point, std::string const& title = "",
               bool has_default_result = false);
void ok_dialog(std::string const& text, bool centered = true, std::string const& title = "",
               bool has_default_result = false);

// Shows a question and returns the answer of the player.
bool yes_no_dialog(std::string const& text, t_screen_point point, bool has_default_result, bool default_result);
bool yes_no_dialog(std::string const& text, bool centered = false);
bool yes_no_dialog(std::string const& text, t_screen_point point, bool default_result);
bool yes_no_dialog(std::string const& text, bool centered, bool default_result);

// Shows a text for as long as the right mouse button is down.
void show_popup_text(std::string text, t_window* window, t_screen_point point);
void show_popup_text(std::string text, t_screen_point point);
void show_popup_text(std::string text, t_window const* window);

#endif
