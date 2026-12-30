#include "precompiled.h"

#include "bitmap_group_cache.h"
#include "button.h"
#include "button_cache.h"
// Chosen for the match, not proven: the place of this line among the others.
#include "dialog_save_game.h"
#include "external_string.h"
#include "interface_help.h"
#include "replace_keywords.h"
#include "simple_dialog.h"
#include "standard_fonts.h"
#include "text_edit_window.h"

#include <fstream>

DATA_AT(0x00ab9cb0)
static t_bitmap_group_cache const k_bitmaps("dialog.save_game");
DATA_AT(0x00ab9c98)
static t_external_string const k_text_save_game("Save_Game.dialog");
DATA_AT(0x00ab9c80)
static t_external_string const k_text_save("Save.dialog");
// What cannot stand in the name of a file.
DATA_AT(0x00ab9c70)
static std::string const k_forbidden_characters("<>*?.:|/\"'\\");

VA(0x006ee9c0, 0x606)
t_dialog_save_game::t_dialog_save_game(t_window* parent) : t_dialog_file(k_bitmaps.get(), parent)
{
	t_screen_point      position;
	t_screen_rect       rect;
	t_help_block const& help = get_help_block("system_menu");

	position = m_bitmaps->find("save_location")->get_rect().top_left() + m_offset;
	m_save_button = new t_button(g_large_button.get(), position, m_background, k_text_save);
	m_save_button->set_click_handler(bound_handler(*this, &t_dialog_save_game::save_click));
	m_save_button->enable(false);
	set_help(m_save_button, help, "save_game");
	create_title(k_text_save_game);

	t_handler_1<t_text_edit_window*> handler;

	rect = m_bitmaps->find("edit_box")->get_rect() + m_offset;
	m_edit_window = new t_text_edit_window(get_font(rect.height()), rect, m_background, "", t_pixel_24(0, 0, 0));
	m_edit_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	handler = bound_handler(*this, &t_dialog_save_game::name_change);
	m_edit_window->set_change_handler(handler);
	handler = bound_handler(*this, &t_dialog_save_game::name_finished);
	m_edit_window->set_end_edit_handler(handler);
	read_directory("games");
	m_edit_window->begin_edit();
}

VA(0x006ef190, 0xcb)
std::string t_dialog_save_game::get_file_name() const
{
	return m_folder + m_edit_window->get_text() + ".h4s";
}

VA(0x006ef260, 0x133)
void t_dialog_save_game::select_file(t_file_dialog_data& data)
{
	if (!data.is_directory)
	{
		m_edit_window->set_text(data.name);
		m_save_button->enable(true);
	}
	else
	{
		m_edit_window->set_text("");
		m_save_button->enable(false);
	}
}

VA(0x006ef3a0, 0x1ac)
void t_dialog_save_game::name_change(t_text_edit_window* window)
{
	bool        enabled = false;
	std::string text = m_edit_window->get_text();

	if (!text.empty() && text.find_first_of(k_forbidden_characters) == std::string::npos && text[0] != ' '
	    && get_file_name().length() <= 255)
		enabled = true;
	m_save_button->enable(enabled);
}

void t_dialog_save_game::name_finished(t_text_edit_window* window)
{
	finish();
}

void t_dialog_save_game::save_click(t_button* button)
{
	finish();
}

DATA_AT(0x00ab9c58)
static t_external_string const k_text_overwrite("overwrite.dialog");

VA(0x006ef660, 0x34f)
void t_dialog_save_game::finish()
{
	if (!m_save_button->is_enabled())
		return;

	std::filebuf file;
	std::string  text = m_edit_window->get_text();
	std::string  file_name = get_file_name();

	if (file.open(file_name.c_str(), std::ios_base::in | std::ios_base::binary))
	{
		std::string question;

		question = replace_keywords(k_text_overwrite, "%file_name", text);
		if (!yes_no_dialog(question))
			return;
	}
	m_modal_result = k_result_ok;
	close();
}
