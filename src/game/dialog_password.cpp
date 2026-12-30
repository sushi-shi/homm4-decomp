#include "precompiled.h"

#include "dialog_password.h"

#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "button.h"
#include "button_cache.h"
#include "external_string.h"
#include "handler.h"
#include "interface_help.h"
#include "replace_keywords.h"
#include "standard_fonts.h"
#include "text_window.h"

DATA_AT(0x00ab9c20)
static t_external_string const k_text_new_password("new_password_instructions");
DATA_AT(0x00ab9c08)
static t_external_string const k_text_enter_password("enter_password_instructions");
DATA_AT(0x00ab9c00)
static t_bitmap_group_cache const k_bitmaps("dialog.password");

VA(0x006ed2f0, 0xd22)
t_dialog_password::t_dialog_password(bool is_new, t_player_color color, t_window* parent)
	: t_window(k_invisible, parent)
{
	t_screen_point      offset(0, 0);
	t_screen_rect       rect;
	t_help_block const& help = get_help_block("password");
	t_help_block const& shared_help = get_help_block("shared");

	m_bitmaps = k_bitmaps.get();

	t_bitmap_layer const*  layer = m_bitmaps->find("background");
	t_bitmap_layer_window* background = new t_bitmap_layer_window(layer, offset, this);
	std::string            text;

	if (is_new)
		text = k_text_new_password;
	else
		text = replace_keywords(k_text_enter_password, "%player_color", get_player_color_name(color));
	rect = m_bitmaps->find("text")->get_rect();

	t_text_window* text_window = new t_text_window(get_font(16), rect, background, text, t_pixel_24(0, 0, 0));

	text_window->set_center_horizontal();
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	rect = m_bitmaps->find("password.text")->get_rect();
	m_password_edit = new t_text_edit_window(get_font(16), rect, background, "", t_pixel_24(0, 0, 0));
	m_password_edit->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	set_help(m_password_edit, help, "password");

	t_button* button;

	layer = m_bitmaps->find("ok_button");
	button = new t_button(g_ok_button.get(), layer->get_rect().top_left(), background, "");
	button->set_click_handler(discard_argument<t_button*>(bound_handler(*this, &t_dialog_password::ok_clicked)));
	button->add_hotkey(t_key_event(k_key_enter));
	set_help(button, shared_help, "ok");
	layer = m_bitmaps->find("cancel_button");
	button = new t_button(g_cancel_button.get(), layer->get_rect().top_left(), background, "");
	button->set_click_handler(discard_argument<t_button*>(bound_handler(*this, &t_dialog_password::cancel_clicked)));
	button->add_hotkey(t_key_event(k_key_escape));
	if (is_new)
		set_help(button, help, "cancel_new");
	else
		set_help(button, help, "cancel_existing");
	rect = m_bitmaps->get_rect();
	rect += (get_parent()->get_client_rect().size() - rect.size()) / 2;
	init(rect);
}

VA(0x006ee040, 0xf1)
t_dialog_password::~t_dialog_password()
{
}

VA(0x006ee140, 0x175)
void t_dialog_password::ok_clicked()
{
	m_password = m_password_edit->get_text();
	m_modal_result = k_result_ok;
	close();
}

// Evidence: folded with t_dialog_coliseum::cancel_clicked, an ordinary function, so this one is no
// inline function. The Mac version has it at this place (0x62f580).
void t_dialog_password::cancel_clicked()
{
	m_modal_result = k_result_cancel;
	close();
}

VA(0x006ee2c0, 0x11)
void t_dialog_password::close_with_result(int result)
{
	m_modal_result = result;
	close();
}
