#include "precompiled.h"

#include "dialog_load_game.h"

#include "bitmap_group_cache.h"
#include "button.h"
#include "button_cache.h"
#include "external_string.h"
#include "interface_help.h"
#include "key_code.h"

#include "va.h"

#include <assert.h>

DATA(0x00ab9388)
static t_bitmap_group_cache const k_bitmaps("dialog.load_game");
DATA(0x00ab9370)
static t_external_string const k_text_load_game("load_game.dialog");
DATA(0x00ab9358)
static t_external_string const k_text_load("Load.dialog");

VA(0x006bf890, 0x36e)
t_dialog_load_game::t_dialog_load_game(t_window* parent, bool is_network_game)
	: t_dialog_file(k_bitmaps.get(), parent), m_is_network_game(is_network_game)
{
	t_screen_point      position;
	t_screen_rect       rect; // Dead in retail (never used).
	t_help_block const& help = get_help_block("load_game");

	position = m_bitmaps->find("load_location")->get_rect().top_left() + m_offset;
	m_load_button = new t_button(g_large_button.get(), position, m_background, k_text_load);
	m_load_button->set_click_handler(bound_handler(*this, &t_dialog_load_game::load_click));
	m_load_button->enable(false);
	m_load_button->add_hotkey(t_key_event(k_key_enter, 0));
	set_help(m_load_button, help, "load");
	create_title(k_text_load_game);
	read_directory("games");
}

// Dead in retail (never called).
std::string t_dialog_load_game::get_file_name() const
{
	if (m_selected_file >= m_files.size())
		return "";
	return m_files[m_selected_file].name;
}

VA(0x006bfda0, 0x110)
std::string t_dialog_load_game::get_full_name() const
{
	if (m_selected_file >= m_files.size())
		return "";
	return m_directory + m_files[m_selected_file].name + ".h4s";
}

VA(0x006bfeb0, 0x1b)
t_saved_game_header const& t_dialog_load_game::get_header() const
{
	assert(m_selected_file < m_files.size());
	return m_files[m_selected_file].header;
}

VA(0x006bfed0, 0x2d)
void t_dialog_load_game::select_file(t_file_dialog_data& data)
{
	m_load_button->enable(!data.is_directory);
}

void t_dialog_load_game::finish()
{
	m_modal_result = 1;
	close(true);
}

VA(0x006bff00, 0x8)
void t_dialog_load_game::load_click(t_button* button)
{
	finish();
}
