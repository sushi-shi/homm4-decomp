#include "precompiled.h"

#include "dialog_magic_university.h"

#include "basic_dialog.h"
#include "creature_icon_window.h"
#include "hero.h"
#include "skill.h"
#include "text_window.h"

#include "va.h"

// The dialog stands above the main window. The width of the parent and the point are not used.
//
// Evidence: the debug build builds a second local of 8 or 12 bytes and calls two functions in
// front of the new dialog, as t_seminary_window::buy_clicked does. With these lines its size and
// the places of all its calls are those of the debug build. The class t_screen_point and width
// are chosen, not proven: a t_map_point_2d or a t_skill, and height, fit all five releases and
// the debug build as well.
VA(0x006c1810, 0x25f)
void display_skill(t_skill const& skill, t_window* parent, std::vector<t_hero*> const& heroes, std::string const& text)
{
	t_screen_rect  rect;
	t_screen_point point;

	parent->get_client_rect().width();

	t_basic_dialog* dialog = new t_basic_dialog(0);

	if (text != "")
		dialog->set_text(text);
	dialog->add_skill(skill, false);
	for (int i = 0; i < heroes.size(); i++)
	{
		t_window*               window = new t_window(t_screen_rect(0, 0, 0, 0), t_window::k_invisible, dialog);
		t_creature_icon_window* icon = new t_creature_icon_window(rect, window, heroes[i], false);

		rect = icon->get_client_rect();
		rect -= t_screen_point(rect.width() / 2, 0);
		icon->move(rect);
		window->set_size_from_children();
		dialog->add_display_window(window, heroes[i]->get_name(false));
	}
	dialog->add_ok_button();
	dialog->open(true);
	dialog->run_modal();
}
