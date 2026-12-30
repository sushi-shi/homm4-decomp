#include "precompiled.h"

#include "bitmap_group_cache.h"
#include "button.h"
#include "button_cache.h"
// Ours, not proven: the place of this line among the others.
#include "dialog_save_game.h"
#include "external_string.h"
#include "interface_help.h"
#include "replace_keywords.h"
#include "simple_dialog.h"
#include "standard_fonts.h"
#include "text_edit_window.h"
#include "platform/file.h"

#include <fstream>

static t_bitmap_group_cache const k_bitmaps("dialog.save_game");
static t_external_string const k_text_save_game("Save_Game.dialog");
static t_external_string const k_text_save("Save.dialog");
// What cannot stand in the name of a file.
static std::string const k_forbidden_characters("<>*?.:|/\"'\\");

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

std::string t_dialog_save_game::get_file_name() const
{
	return m_folder + m_edit_window->get_text() + ".h4s";
}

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

static t_external_string const k_text_overwrite("overwrite.dialog");

void t_dialog_save_game::finish()
{
	if (!m_save_button->is_enabled())
		return;

	std::filebuf file;
	std::string  text = m_edit_window->get_text();
	std::string  file_name = get_file_name();

	if (file.open(platform::file_to_read(file_name.c_str()).c_str(), std::ios_base::in | std::ios_base::binary))
	{
		std::string question;

		question = replace_keywords(k_text_overwrite, "%file_name", text);
		if (!yes_no_dialog(question))
			return;
	}
	m_modal_result = k_result_ok;
	close();
}
