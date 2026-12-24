#include "precompiled.h"

#include "dialog_combat_options.h"

#include "adventure_frame.h"
#include "basic_dialog.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "button.h"
#include "button_bitmaps.h"
#include "button_cache.h"
#include "combat_window.h"
#include "external_string.h"
#include "font.h"
#include "game_application.h"
#include "interface_help.h"
#include "options.h"
#include "standard_fonts.h"
#include "text_window.h"
#include "toggle_button.h"

#include "va.h"

// These stand in adventure_frame.
extern t_external_string const k_text_cancel;
extern t_external_string const k_text_quit;
extern t_external_string const k_text_quit_title;
extern t_external_string const k_text_save;

DATA(0x00ab8f48)
static t_bitmap_group_cache const k_combat_options_bitmaps("dialog.combat.options");
DATA(0x00ab8f30)
static t_external_string const k_text_combat_options_title("combat_options_title.misc");
DATA(0x00ab8f18)
static t_external_string const k_text_combat_options_new("combat_options_new.misc");
DATA(0x00ab8f00)
static t_external_string const k_text_combat_options_load("combat_options_load.misc");
DATA(0x00ab8ee8)
static t_external_string const k_text_combat_options_save("combat_options_save.misc");
DATA(0x00ab8ed0)
static t_external_string const k_text_combat_options_quit("combat_options_quit.misc");
DATA(0x00ab8eb8)
static t_external_string const k_text_combat_options_show_damage("combat_options_show_damage_numbers.misc");
DATA(0x00ab8ea0)
static t_external_string const k_text_combat_options_show_deaths("combat_options_show_death_numbers.misc");
DATA(0x00ab8e88)
static t_external_string const k_text_combat_options_show_other("combat_options_show_other_numbers.misc");
DATA(0x00ab8e70)
static t_external_string const k_text_combat_options_show_movement_shading("combat_options_show_movement_shading.misc");
DATA(0x00ab8e58)
static t_external_string const k_text_combat_options_show_combat_grid("combat_options_show_combat_grid.misc");

VA(0x006a7fc0, 0xc70)
t_dialog_combat_options::t_dialog_combat_options(t_combat_window* window)
	: t_dialog_options_base(window, k_combat_options_bitmaps.get())
{
	t_handler_1<t_button*> handler;
	t_help_block const&    help = get_help_block("combat_options");

	m_combat_window = window;

	t_screen_rect         rect;
	t_text_window*        title;
	t_bitmap_layer const* layer;
	t_button*             button;

	rect = m_bitmaps->find("title")->get_rect();
	title = new t_text_window(get_font(rect.height()), rect, m_background, k_text_combat_options_title, t_pixel_24(0, 0, 0), false, false);
	title->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	title->set_center_horizontal(true);

	layer = m_bitmaps->find("new_game_button");
	button = new t_button(g_large_button.get(), layer->get_rect().top_left(), m_background, k_text_combat_options_new);
	handler = bound_handler(*this, &t_dialog_combat_options::new_game_clicked);
	button->set_click_handler(handler);
	set_help(button, help, "new");

	layer = m_bitmaps->find("load_game_button");
	button = new t_button(g_large_button.get(), layer->get_rect().top_left(), m_background, k_text_combat_options_load);
	handler = bound_handler(*this, &t_dialog_combat_options::load_game_clicked);
	button->set_click_handler(handler);
	set_help(button, help, "load");

	layer = m_bitmaps->find("save_game_button");
	button = new t_button(g_large_button.get(), layer->get_rect().top_left(), m_background, k_text_combat_options_save);
	handler = bound_handler(*this, &t_dialog_combat_options::save_game_clicked);
	button->set_click_handler(handler);
	set_help(button, help, "save");

	layer = m_bitmaps->find("quit_game_button");
	button = new t_button(g_large_button.get(), layer->get_rect().top_left(), m_background, k_text_combat_options_quit);
	handler = bound_handler(*this, &t_dialog_combat_options::quit_game_clicked);
	button->set_click_handler(handler);
	set_help(button, help, "quit");

	handler = t_handler_1<t_button*>();
	layer = m_bitmaps->find("show_damage_checkbox");
	m_show_damage = add_checkbox("show_damage", handler, get_show_combat_damage(), k_text_combat_options_show_damage);
	m_show_deaths = add_checkbox("show_death", handler, get_show_combat_deaths(), k_text_combat_options_show_deaths);
	m_show_other_text = add_checkbox("show_miscellaneous", handler, get_show_other_combat_text(), k_text_combat_options_show_other);
	m_show_movement_shading = add_checkbox("show_movement_grid", handler, get_show_combat_movement_shading(),
	                                       k_text_combat_options_show_movement_shading, &help);
	m_show_combat_grid = add_checkbox("show_grid", handler, get_show_combat_grid(), k_text_combat_options_show_combat_grid, &help);
}

VA(0x006a8d90, 0x72)
void t_dialog_combat_options::new_game_clicked(t_button* button)
{
	t_counted_ptr<t_dialog_combat_options> keep_alive = this;

	ok_clicked(button);
	m_combat_window->new_game();
}

VA(0x006a8e10, 0x72)
void t_dialog_combat_options::load_game_clicked(t_button* button)
{
	t_counted_ptr<t_dialog_combat_options> keep_alive = this;

	ok_clicked(button);
	m_combat_window->load_game();
}

VA(0x006a8e90, 0x16a)
void t_dialog_combat_options::save_and_quit_clicked(t_basic_dialog* dialog, t_button* button)
{
	t_counted_ptr<t_dialog_combat_options> keep_alive = this;

	dialog->close(true);
	ok_clicked(button);
	if (m_combat_window->save_game())
	{
		if (m_combat_window != 0 && m_combat_window->get_context() != 0
		    && m_combat_window->get_context()->get_adventure_frame() != 0)
			m_combat_window->get_context()->get_adventure_frame()->do_quit(button);
		else
			t_game_application::exit(0);
	}
}

VA(0x006a9000, 0x157)
void t_dialog_combat_options::quit_clicked(t_basic_dialog* dialog, t_button* button)
{
	t_counted_ptr<t_dialog_combat_options> keep_alive = this;

	dialog->close(true);
	ok_clicked(button);
	if (m_combat_window != 0 && m_combat_window->get_context() != 0
	    && m_combat_window->get_context()->get_adventure_frame() != 0)
		m_combat_window->get_context()->get_adventure_frame()->do_quit(button);
	else
		t_game_application::exit(0);
}

VA(0x006a9160, 0x4ef)
void t_dialog_combat_options::quit_game_clicked(t_button* button)
{
	t_counted_ptr<t_dialog_combat_options> keep_alive = this;
	t_help_block const&                    help = get_help_block("combat_options");
	t_basic_dialog*                        dialog = new t_basic_dialog(0);
	t_handler_1<t_button*>                 handler;
	t_button*                              dialog_button;

	dialog_button = new t_button(g_large_button.get(), t_screen_point(0, 0), dialog, k_text_quit);
	handler = add_1st_argument(bound_handler(*this, &t_dialog_combat_options::quit_clicked), dialog);
	dialog_button->set_click_handler(handler);
	set_help(dialog_button, help, "quit_dialog_quit");
	dialog->add_button(dialog_button);

	dialog_button = new t_button(g_large_button.get(), t_screen_point(0, 0), dialog, k_text_save);
	handler = add_1st_argument(bound_handler(*this, &t_dialog_combat_options::save_and_quit_clicked), dialog);
	dialog_button->set_click_handler(handler);
	set_help(dialog_button, help, "quit_dialog_save_and_quit");
	dialog->add_button(dialog_button);

	dialog_button = new t_button(g_large_button.get(), t_screen_point(0, 0), dialog, k_text_cancel);
	dialog->add_close_button(dialog_button, 0);
	set_help(dialog_button, help, "quit_dialog_cancel");

	dialog->set_title(k_text_quit_title);
	dialog->open(false);
	dialog->run_modal(false);
}

VA(0x006a9650, 0x72)
void t_dialog_combat_options::save_game_clicked(t_button* button)
{
	t_counted_ptr<t_dialog_combat_options> keep_alive = this;

	ok_clicked(button);
	m_combat_window->save_game();
}

VA(0x006a96d0, 0x70)
void t_dialog_combat_options::ok_clicked(t_button* button)
{
	set_show_combat_damage(m_show_damage->is_pressed());
	set_show_combat_deaths(m_show_deaths->is_pressed());
	set_show_other_combat_text(m_show_other_text->is_pressed());
	set_show_combat_movement_shading(m_show_movement_shading->is_pressed());
	set_show_combat_grid(m_show_combat_grid->is_pressed());
	t_dialog_options_base::ok_clicked(button);
}
