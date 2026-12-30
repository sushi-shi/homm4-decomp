#include "precompiled.h"

#include "dialog_file.h"

#include "adventure_map.h"
#include "bitmap_layer_window.h"
#include "blend_window.h"
#include "button_cache.h"
#include "compressed_filter.h"
#include "enum_operators.h"
#include "expansion_version.h"
#include "external_string.h"
#include "interface_help.h"
#include "key_code.h"
#include "new_map_dialog.h"
#include "replace_keywords.h"
#include "scrollbar.h"
#include "simple_dialog.h"
#include "standard_fonts.h"
#include "streambuf_operators.h"
#include "text_window.h"
#include "tile_size.h"
#include "toggle_button.h"
#include "windows_game.h"

#include <algorithm>
#include <fstream>

#include "platform/clock.h"
#include "platform/file.h"
#include <string.h>
#include "platform/runtime.h"

extern t_external_string const k_text_read_failed("file.file_bad");

t_dialog_file::t_dialog_file(t_cached_ptr<t_bitmap_group> bitmaps, t_window* parent) : t_window(k_invisible, parent)
{
	t_screen_rect         rect;
	t_screen_rect         parent_rect = get_parent()->get_client_rect();
	t_bitmap_layer const* layer;
	t_window*             window; // the parent keeps each of them

	m_bitmaps = bitmaps;
	rect = m_bitmaps->get_rect();
	rect -= rect.top_left();
	rect += (parent_rect.size() - rect.size()) / 2;
	init(rect);

	t_screen_point origin(0, 0);

	layer = m_bitmaps->find("top");
	window = new t_bitmap_layer_window(layer, origin, this);
	layer = m_bitmaps->find("left");
	window = new t_bitmap_layer_window(layer, origin, this);
	layer = m_bitmaps->find("bottom");
	window = new t_bitmap_layer_window(layer, origin, this);
	layer = m_bitmaps->find("right");
	window = new t_bitmap_layer_window(layer, origin, this);
	layer = m_bitmaps->find("background");
	m_background = new t_bitmap_layer_window(layer, origin, this);
	m_offset = -layer->get_rect().top_left();
	create_buttons(m_background, m_offset);

	rect = m_bitmaps->find("scrollbar_location")->get_rect() + m_offset;
	m_scrollbar = new t_scrollbar(rect.top_left(), rect.height(), m_background, 0, 1, true);
	m_scrollbar->set_handler(bound_handler(*this, &t_dialog_file::file_scroll));
}

void t_dialog_file::create_title(std::string const& title)
{
	t_screen_rect  rect;
	t_text_window* window;

	rect = m_bitmaps->find("title")->get_rect() + m_offset;
	window = new t_text_window(get_font(rect.height()), rect, m_background, title, t_pixel_24(0, 0, 0));
	window->set_justification(k_justify_center);
	window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
}

// The cancel button and the rows of the file list. There is one row for every layer of the
// layout whose name begins with "line", in the order of the layers, so the layout decides how
// many files show at once; the name and time fields keep the places they have in "line 01". A
// row is a toggle button of one group: plain text when released, white text on a blue wash when
// it is the selected one.
void t_dialog_file::create_buttons(t_window* parent, t_screen_point offset)
{
	t_screen_point      position;
	t_help_block const& help = get_help_block("shared");
	t_help_block const& menu_help = get_help_block("main_menu");

	position = m_bitmaps->find("cancel_location")->get_rect().top_left() + offset;
	m_cancel_button = new t_button(g_large_button.get(), position, parent, k_text_cancel);
	m_cancel_button->set_click_handler(bound_handler(*this, &t_dialog_file::cancel_click));
	m_cancel_button->add_hotkey(t_key_event(k_key_escape));
	set_help(m_cancel_button, help, "cancel");

	std::string            name;
	t_screen_rect          name_rect;
	t_screen_rect          time_rect;
	t_handler_1<t_button*> handler;
	i32                    i;

	position = m_bitmaps->find("line 01")->get_rect().top_left();
	name_rect = m_bitmaps->find("file_name")->get_rect() - position;
	time_rect = m_bitmaps->find("file_time")->get_rect() - position;
	for (i = 0; i < m_bitmaps->size(); i++)
	{
		t_bitmap_layer const& layer = (*m_bitmaps)[i];

		name = layer.get_name();
		if (platform::strnicmp(name.c_str(), "line", 4) != 0)
			continue;

		t_file_button file_button;
		t_window*     window;
		t_window*     blend_window;
		i32           number;

		position = layer.get_rect().top_left() + offset;
		file_button.button = new t_toggle_button(position, parent, true);

		window = new t_window(name_rect, k_invisible, file_button.button);
		file_button.name = new t_text_window(get_font(name_rect.height()), name_rect, window, "", t_pixel_24(0, 0, 0));
		file_button.name->set_drop_shadow(true, t_pixel_24(200, 200, 200));
		set_help(file_button.name, menu_help, "load_game");
		file_button.time = new t_text_window(get_font(time_rect.height()), time_rect, window, "", t_pixel_24(0, 0, 0));
		file_button.time->set_drop_shadow(true, t_pixel_24(200, 200, 200));
		file_button.time->set_justification(k_justify_center);
		window->set_size_from_children();
		file_button.button->set_released_image(window);

		window = new t_window(name_rect, k_invisible, file_button.button);
		blend_window = new t_blend_window(t_pixel_24(0, 0, 200), k_selection_opacity, name_rect, window);
		file_button.selected_name = new t_text_window(get_font(name_rect.height()), name_rect - name_rect.top_left(),
                                                blend_window, "", t_pixel_24(255, 255, 255));
		file_button.selected_name->set_drop_shadow(true, t_pixel_24(0, 0, 0));
		set_help(file_button.selected_name, menu_help, "load_game");
		blend_window = new t_blend_window(t_pixel_24(0, 0, 200), k_selection_opacity, time_rect, window);
		file_button.selected_time = new t_text_window(get_font(time_rect.height()), time_rect - time_rect.top_left(),
                                                blend_window, "", t_pixel_24(255, 255, 255));
		file_button.selected_time->set_drop_shadow(true, t_pixel_24(0, 0, 0));
		file_button.selected_time->set_justification(k_justify_center);
		window->set_size_from_children();
		file_button.button->set_pressed_image(window);

		number = m_file_buttons.size();
		handler = add_2nd_argument(bound_handler(*this, &t_dialog_file::file_selected), number);
		file_button.button->set_click_handler(handler);
		handler = add_2nd_argument(bound_handler(*this, &t_dialog_file::double_click), number);
		file_button.button->set_double_click_handler(handler);
		m_file_buttons.push_back(file_button);
		m_button_group.add(file_button.button);
	}
}

void t_dialog_file::cancel_click(t_button* button)
{
	m_modal_result = k_result_cancel;
	close();
}

// Retail bug: while the selected file is in sight, each step of the scrollbar releases its button
// and presses it again, and that selects the file anew. So the name that the player has typed for a
// saved game is replaced by the one of the selected file (t_dialog_save_game::select_file).
void t_dialog_file::file_scroll(t_scrollbar* scrollbar, i32 position)
{
	i32 i;
	i32 file;

	i = m_selected_file - m_first_file;
	if (i >= 0 && i < m_file_buttons.size())
		m_file_buttons[i].button->set_pressed(false);
	m_first_file = position;
	for (i = 0, file = position; file < m_files.size() && i < m_file_buttons.size(); i++, file++)
	{
		t_file_button&      file_button = m_file_buttons[i];
		t_file_dialog_data& data = m_files[file];
		std::string         name;
		std::string         time_text;

		name = data.name;
		// Retail bug: this takes the lowest 8 bits of the number as a letter. The text is
		// replaced below in any case.
		time_text = data.time;
		if (data.is_directory)
		{
			if (strcmp(name.c_str(), "..") == 0)
				name = k_text_parent_folder;
			name = "[" + name + "]";
			time_text = "";
		}
		else
		{
			char buffer[40];
			tm   local_time = platform::local_time(data.time);

			strftime(buffer, sizeof(buffer), "%x %I:%M %p", &local_time);
			time_text = buffer;
		}
		file_button.name->set_text(name);
		file_button.time->set_text(time_text);
		file_button.selected_name->set_text(name);
		file_button.selected_time->set_text(time_text);
		file_button.button->set_visible(true);
	}
	while (i < m_file_buttons.size())
	{
		m_file_buttons[i].button->set_visible(false);
		i++;
	}
	i = m_selected_file - m_first_file;
#if HOMM4_FIX_BUGS
	// After a step of the scrollbar the button is pressed again without its handler: the file is
	// selected already, and the name that the player has typed for a saved game stays.
	if (scrollbar != 0 && i >= 0 && i < m_file_buttons.size())
	{
		t_handler_1<t_button*> handler = m_file_buttons[i].button->get_click_handler();

		m_file_buttons[i].button->set_click_handler(0);
		m_file_buttons[i].button->set_pressed(true);
		m_file_buttons[i].button->set_click_handler(handler);
		return;
	}
#endif
	if (i >= 0 && i < m_file_buttons.size())
		m_file_buttons[i].button->set_pressed(true);
}

void t_dialog_file::file_selected(t_button* button, i32 number)
{
	if (!button->is_pressed())
		return;

	if (number + m_first_file >= m_files.size())
		return;
	m_selected_file = number + m_first_file;
	select_file(m_files[m_selected_file]);
}

// Goes to a folder until the end of the block.
class t_directory_changer
{
public:
	explicit t_directory_changer(char const* path, bool* succeeded = NULL)
	{
		m_old_path = platform::current_folder();

		bool result = platform::change_folder(path);

		if (succeeded != NULL)
			*succeeded = result;
	}
	~t_directory_changer()
	{
		platform::change_folder(m_old_path.c_str());
	}

private:
	std::string m_old_path;
};

void t_dialog_file::double_click(t_button* button, i32 number)
{
	if (number + m_first_file >= m_files.size())
		return;
	m_selected_file = number + m_first_file;

	t_file_dialog_data& data = m_files[m_selected_file];

	if (data.is_directory)
	{
		t_directory_changer changer(m_folder.c_str());

		read_directory(data.name);
	}
	else
		finish();
}

inline bool operator<(t_file_dialog_data const& left, t_file_dialog_data const& right)
{
	if (left.is_directory != right.is_directory)
		return left.is_directory;
	if (left.is_directory)
		return platform::stricmp(left.name.c_str(), right.name.c_str()) < 0;
	return left.time > right.time;
}

// Retail bug: nothing closes the search of the folder (_findclose).
void t_dialog_file::read_directory(std::string const& path)
{
	t_saved_game_header header;
	t_file_dialog_data  data;
	std::filebuf        file;
	t_directory_changer changer(path.c_str());
	platform::t_found_file   find_data;
	platform::t_file_search* handle;

	m_folder = get_current_folder();
	if (m_folder[m_folder.length() - 1] != '\\')
		m_folder += '\\';
	handle = platform::find_first("*.*", find_data);
	m_files.clear();
	if (handle != 0)
	{
		do
		{
			if (find_data.is_folder)
			{
				if (strcmp(find_data.name, ".") == 0)
					continue;
				data.is_directory = true;
				data.name = find_data.name;
				m_files.push_back(data);
				continue;
			}

			char* extension = strrchr(find_data.name, '.');

			if (extension == NULL || platform::stricmp(extension, ".h4s") != 0)
				continue;
			if (file.open(platform::file_to_read(find_data.name).c_str(), std::ios_base::in | std::ios_base::binary) == NULL)
				continue;
			try
			{
				t_inflate_filter stream(file);

				data.is_directory = false;
				data.name = find_data.name;
				data.name = data.name.substr(0, extension - find_data.name);
				data.time = find_data.time_write;
				if (read(stream, header, NULL))
				{
					data.header = header;
					m_files.push_back(data);
				}
			}
			catch (...)
			{
				ok_dialog(replace_keywords(k_text_read_failed, "%file", find_data.name));
			}
			file.close();
		} while (platform::find_next(handle, find_data));
#if HOMM4_FIX_BUGS
		platform::close_find(handle);
#endif
	}
	m_scrollbar->set_limits(0, m_files.size() - m_file_buttons.size());

	m_first_file = 0;
	m_selected_file = 0;
	std::sort(m_files.begin(), m_files.end());
	m_scrollbar->set_position(0);
	file_scroll(NULL, 0);
}

static i32 const k_current_version = 58;
static char const k_signature[] = "H4_SAVE_GAME";

// The difficulty before version 29 and the byte before version 51 are read and replaced at once.
bool read(std::streambuf& stream, t_saved_game_header& header, t_progress_handler* handler)
{
	char           signature[sizeof(k_signature)];
	i32            count;
	t_player_color color;

	read(stream, signature, sizeof(signature));
	if (memcmp(signature, k_signature, sizeof(signature)) != 0)
		return false;
	header.version = get<i32>(stream);
	if (header.version < k_oldest_saved_game_version || header.version > k_current_version)
		return false;
	if (header.version >= k_saved_game_version_with_expansion)
		header.expansion = get<i32>(stream);
	else
		header.expansion = k_original_game;
	header.random_seed = get<i32>(stream);
	if (header.version >= k_saved_game_version_with_campaign)
	{
		if (!header.campaign.read(stream))
			return false;
		header.scenario_number = get<u16>(stream);
	}
	else
	{
		std::string file_name;

		if (!read_string16(stream, file_name))
			return false;
		header.campaign = file_name;
		header.scenario_number = 0;
	}
	if (header.version >= k_saved_game_version_with_multi_scenario)
		header.is_multi_scenario = get<u8>(stream) != 0;
	else
		header.is_multi_scenario = false;
	if (!read_string16(stream, header.map_name))
		return false;
	header.size = get<u16>(stream);
	header.level_count = get<u8>(stream);
	header.terrain_random_seed = get<i32>(stream);
	header.map_difficulty = static_cast<t_difficulty>(get<u8>(stream));
	if (!read_string16(stream, header.description))
		return false;
	if (header.version < k_saved_game_version_with_difficulty)
		header.player_difficulty = k_difficulty_novice;
	else if (header.version < k_saved_game_version_with_valid_difficulty)
	{
		header.player_difficulty = static_cast<t_difficulty>(get<u8>(stream));
		header.player_difficulty = k_difficulty_novice;
	}
	else
		header.player_difficulty = static_cast<t_difficulty>(get<u8>(stream));
	if (header.version < k_saved_game_version_with_turn_limit)
		header.turn_duration = 0;
	else if (header.version < k_saved_game_version_with_turn_duration)
	{
		header.turn_duration = get<u8>(stream);
		header.turn_duration = 0;
	}
	else
		header.turn_duration = get<u32>(stream);
	if (header.version < k_saved_game_version_with_guards_can_move)
		header.guards_can_move = true;
	else
		header.guards_can_move = get<u8>(stream) != 0;
	if (header.version < k_saved_game_version_with_players)
	{
		header.is_network_game = false;
		for (color = k_player_red; color < k_max_players; enum_incr(color))
			header.is_present[color] = false;
		for (color = k_player_red; color < k_max_players; enum_incr(color))
			header.can_be_human[color] = false;
		for (color = k_player_red; color < k_max_players; enum_incr(color))
			header.is_eliminated[color] = false;
	}
	else
	{
		header.is_network_game = get<bool>(stream);
		count = get<t_player_color>(stream);
		for (color = k_player_red; color < count; enum_incr(color))
			header.is_present[color] = get<bool>(stream);
		for (color = k_player_red; color < count; enum_incr(color))
			header.can_be_human[color] = get<bool>(stream);
		for (color = k_player_red; color < count; enum_incr(color))
			header.is_eliminated[color] = get<bool>(stream);
	}
	if (header.version < k_saved_game_version_with_teams)
	{
		for (color = k_player_red; color < k_max_players; enum_incr(color))
			header.alignments[color] = k_town_none;
		for (color = k_player_red; color < k_max_players; enum_incr(color))
			header.teams[color] = 1;
	}
	else
	{
		for (color = k_player_red; color < count; enum_incr(color))
			header.alignments[color] = get<t_town_type>(stream);
		for (color = k_player_red; color < count; enum_incr(color))
			header.teams[color] = get<i32>(stream);

		std::string loss_condition;
		std::string victory_condition;

		if (!read_string16(stream, loss_condition))
			return false;
		if (!read_string16(stream, victory_condition))
			return false;
		header.loss_condition = loss_condition;
		header.victory_condition = victory_condition;
	}
	if (header.version < k_saved_game_version_with_password)
		header.is_password_protected = false;
	else
		header.is_password_protected = get<bool>(stream);
	return true;
}

bool write(std::streambuf& stream, t_saved_game_header const& header)
{
	t_player_color color;

	write(stream, k_signature, sizeof(k_signature));
	put(stream, k_current_version);
	put<i32>(stream, header.expansion);
	put(stream, header.random_seed);
	if (!header.campaign.write(stream))
		return false;
	put<u16>(stream, header.scenario_number);
	put<u8>(stream, header.is_multi_scenario);
	write_string16(stream, header.map_name);
	put<u16>(stream, header.size);
	put<u8>(stream, header.level_count);
	put(stream, header.terrain_random_seed);
	put<u8>(stream, header.map_difficulty);
	write_string16(stream, header.description);
	put<u8>(stream, header.player_difficulty);
	put<u32>(stream, header.turn_duration);
	put<u8>(stream, header.guards_can_move);
	put(stream, header.is_network_game);
	put(stream, k_max_players);
	for (color = k_player_red; color < k_max_players; enum_incr(color))
		put(stream, header.is_present[color]);
	for (color = k_player_red; color < k_max_players; enum_incr(color))
		put(stream, header.can_be_human[color]);
	for (color = k_player_red; color < k_max_players; enum_incr(color))
		put(stream, header.is_eliminated[color]);
	for (color = k_player_red; color < k_max_players; enum_incr(color))
		put(stream, header.alignments[color]);
	for (color = k_player_red; color < k_max_players; enum_incr(color))
		put(stream, header.teams[color]);
	write_string16(stream, header.loss_condition);
	write_string16(stream, header.victory_condition);
	put(stream, header.is_password_protected);
	return true;
}

i32 get_saved_game_version()
{
	return k_current_version;
}
