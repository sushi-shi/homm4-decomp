#include "precompiled.h"

#include "new_map_dialog.h"

// Evidence: the debug build has three numbers more in front of k_tile_size, as many as sound.h has
// statics, so it stands in front of the others. What used it here is lost.
#include "sound.h"

#include "adventure_map.h"
#include "bitmap_group_cache.h"
#include "blend_window.h"
#include "button_cache.h"
#include "campaign_file_header.h"
#include "campaign_file_ref.h"
#include "campaign_position_choice_dialog.h"
#include "carryover_data.h"
#include "dialog_campaign.h"
#include "difficulty.h"
#include "directory_changer.h"
#include "expansion_version.h"
#include "external_string.h"
#include "format_string.h"
#include "hero_portrait.h"
#include "installed_expansion.h"
#include "interface_help.h"
#include "key_code.h"
#include "main_menu.h"
#include "main_window.h"
#include "map_header.h"
#include "new_game_details.h"
#include "new_map_options_dialog.h"
#include "player_setup.h"
#include "scenario_info_window.h"
#include "simple_dialog.h"
#include "standard_fonts.h"
#include "string_insensitive_compare.h"
#include "string_vector.h"
#include "windows_game.h"

#include <algorithm>
#include <assert.h>
#include <direct.h>
#include <io.h>
#include <string.h>

DATA_AT(0x00ac0488) extern t_bitmap_group_cache const k_new_map_bitmaps("dialog.new_game");
DATA_AT(0x00ac0480) t_bitmap_group_cache g_difficulty_icons("difficulty_icons");
DATA_AT(0x00ac0478) static t_bitmap_group_cache const k_map_type_icons("icons.map_type");
DATA_AT(0x00ac0460) extern t_external_string const k_text_x2_required_error("x2_required_error");

static int const k_line_count = 10;

namespace
{

class t_subfolder_info : public t_new_map_file_info
{
public:
	t_subfolder_info(std::string const& name)
		: m_name(name)
	{
	}

	virtual std::string const&            get_description() const;
	virtual t_campaign_file_header*       get_file_header_ptr();
	virtual t_campaign_file_header const* get_file_header_ptr() const;
	virtual std::string const&            get_file_name() const;
	virtual std::string const&            get_loss_condition() const;
	virtual std::string const&            get_name() const;
	virtual int                           get_number_of_maps() const;
	virtual std::string const&            get_victory_condition() const;

private:
	std::string m_name;
}; // SIZE(t_subfolder_info, 0x18)

class t_campaign_file_info : public t_new_map_file_info
{
public:
	t_campaign_file_info(std::string const& file_name, t_counted_ptr<t_campaign_file_header> header);

	virtual std::string const&            get_description() const;
	virtual t_campaign_file_header*       get_file_header_ptr();
	virtual t_campaign_file_header const* get_file_header_ptr() const;
	virtual std::string const&            get_file_name() const;
	virtual std::string const&            get_loss_condition() const;
	virtual std::string const&            get_name() const;
	virtual int                           get_number_of_maps() const;
	virtual std::string const&            get_victory_condition() const;

private:
	std::string                           m_file_name;
	t_counted_ptr<t_campaign_file_header> m_header;
}; // SIZE(t_campaign_file_info, 0x1c)

t_campaign_file_header* t_subfolder_info::get_file_header_ptr()
{
	return NULL;
}

t_campaign_file_header const* t_subfolder_info::get_file_header_ptr() const
{
	return NULL;
}

VA(0x007af9f0, 0x4)
std::string const& t_subfolder_info::get_file_name() const
{
	return m_name;
}

std::string const& t_subfolder_info::get_name() const
{
	return m_name;
}

std::string const& t_subfolder_info::get_description() const
{
	return m_name;
}

int t_subfolder_info::get_number_of_maps() const
{
	return 0;
}

std::string const& t_subfolder_info::get_victory_condition() const
{
	return m_name;
}

std::string const& t_subfolder_info::get_loss_condition() const
{
	return m_name;
}

VA(0x007afa00, 0x98)
t_campaign_file_info::t_campaign_file_info(std::string const& file_name, t_counted_ptr<t_campaign_file_header> header)
	: m_file_name(file_name)
	, m_header(header)
{
	assert(m_header.get() != NULL);
}

t_campaign_file_header* t_campaign_file_info::get_file_header_ptr()
{
	return m_header.get();
}

t_campaign_file_header const* t_campaign_file_info::get_file_header_ptr() const
{
	return m_header.get();
}

std::string const& t_campaign_file_info::get_file_name() const
{
	return m_file_name;
}

VA(0x007afb50, 0x8)
std::string const& t_campaign_file_info::get_name() const
{
	return m_header->get_name();
}

VA(0x007afb60, 0xe)
std::string const& t_campaign_file_info::get_description() const
{
	return m_header->get_map_header(0).description;
}

VA(0x007afb70, 0x8)
int t_campaign_file_info::get_number_of_maps() const
{
	return m_header->get_map_count();
}

VA(0x007afb80, 0xe)
std::string const& t_campaign_file_info::get_victory_condition() const
{
	return m_header->get_map_header(0).victory_condition;
}

VA(0x007afb90, 0xe)
std::string const& t_campaign_file_info::get_loss_condition() const
{
	return m_header->get_map_header(0).loss_condition;
}

t_map_header const& get_map_header(t_new_map_file_info const& info)
{
	t_campaign_file_header const* header = info.get_file_header_ptr();

	assert(header != NULL);
	assert(header->get_map_count() >= 1);
	return header->get_map_header(0);
}

// Folders stand in front.
class t_sort_name
{
public:
	bool operator()(t_counted_ptr<t_new_map_file_info> const& left, t_counted_ptr<t_new_map_file_info> const& right)
	{
		bool left_is_folder = left->is_folder();
		bool right_is_folder = right->is_folder();

		if (left_is_folder && !right_is_folder)
			return true;
		if (right_is_folder && !left_is_folder)
			return false;

		int result = string_insensitive_compare(left->get_name(), right->get_name());

		return result < 0
		       || (result == 0 && string_insensitive_compare(left->get_file_name(), right->get_file_name()) < 0);
	}
};

class t_sort_allies : public t_sort_name
{
public:
	bool operator()(t_counted_ptr<t_new_map_file_info> const& left, t_counted_ptr<t_new_map_file_info> const& right)
	{
		if (left->is_folder() || right->is_folder())
			return t_sort_name::operator()(left, right);

		int left_value = get_map_header(*left).human_team_count;
		int right_value = get_map_header(*right).human_team_count;

		return left_value < right_value || (left_value == right_value && t_sort_name::operator()(left, right));
	}
};

class t_sort_difficulty : public t_sort_name
{
public:
	bool operator()(t_counted_ptr<t_new_map_file_info> const& left, t_counted_ptr<t_new_map_file_info> const& right)
	{
		if (left->is_folder() || right->is_folder())
			return t_sort_name::operator()(left, right);

		t_difficulty left_value = get_map_header(*left).difficulty;
		t_difficulty right_value = get_map_header(*right).difficulty;

		return left_value < right_value || (left_value == right_value && t_sort_name::operator()(left, right));
	}
};

class t_sort_humans : public t_sort_name
{
public:
	bool operator()(t_counted_ptr<t_new_map_file_info> const& left, t_counted_ptr<t_new_map_file_info> const& right)
	{
		if (left->is_folder() || right->is_folder())
			return t_sort_name::operator()(left, right);

		int left_value = get_map_header(*left).human_player_count;
		int right_value = get_map_header(*right).human_player_count;

		return left_value < right_value || (left_value == right_value && t_sort_name::operator()(left, right));
	}
};

class t_sort_players : public t_sort_name
{
public:
	bool operator()(t_counted_ptr<t_new_map_file_info> const& left, t_counted_ptr<t_new_map_file_info> const& right)
	{
		if (left->is_folder() || right->is_folder())
			return t_sort_name::operator()(left, right);

		int left_value = get_map_header(*left).player_count;
		int right_value = get_map_header(*right).player_count;

		return left_value < right_value || (left_value == right_value && t_sort_name::operator()(left, right));
	}
};

class t_sort_size : public t_sort_name
{
public:
	bool operator()(t_counted_ptr<t_new_map_file_info> const& left, t_counted_ptr<t_new_map_file_info> const& right)
	{
		if (left->is_folder() || right->is_folder())
			return t_sort_name::operator()(left, right);

		int left_value = get_map_header(*left).size;
		int right_value = get_map_header(*right).size;

		return left_value < right_value || (left_value == right_value && t_sort_name::operator()(left, right));
	}
};

// The maps for the last addition stand in front.
class t_sort_map_type : public t_sort_name
{
public:
	bool operator()(t_counted_ptr<t_new_map_file_info> const& left, t_counted_ptr<t_new_map_file_info> const& right)
	{
		if (left->is_folder() || right->is_folder())
			return t_sort_name::operator()(left, right);

		t_map_header const& left_header = get_map_header(*left);
		t_map_header const& right_header = get_map_header(*right);
		int                 left_expansion = left_header.expansion;
		int                 right_expansion = right_header.expansion;

		if (left_expansion < right_expansion)
			return false;
		if (left_expansion > right_expansion)
			return true;

		bool left_value = left_header.is_multiplayer;
		bool right_value = right_header.is_multiplayer;

		return left_value < right_value || (left_value == right_value && t_sort_name::operator()(left, right));
	}
};

VA(0x007afba0, 0x599)
t_counted_ptr<t_adventure_map> do_adventure_map_dialogs(t_new_map_dialog* const& dialog)
{
	t_campaign_file_header& header = dialog->get_file_header();
	std::string             file_name = dialog->get_file_name();
	t_string_vector         missing_campaigns; // Dead in retail (never used): the game constructs it

	if (!check_carryin_data(header))
		return NULL;
	if (header.is_multi_scenario())
	{
		t_campaign_file_ref                                  file(file_name);
		t_counted_ptr<t_multi_scenario_campaign_file_header> campaign_header
			= create_multi_scenario_campaign_file_header(file, NULL);

		if (campaign_header.get() == NULL)
		{
			file_open_failure(file);
			return NULL;
		}

		t_counted_ptr<t_multi_scenario_dialog> scenario_dialog
			= new t_multi_scenario_dialog(t_window::get_main_window(), campaign_header, 0, true, NULL);

		if (scenario_dialog->run_modal() == t_multi_scenario_dialog::k_result_cancel)
			return NULL;
		dialog->close();
		paint_windows();

		std::vector<t_player_setup> setups;

		if (campaign_header->get_position_choice().is_enabled())
		{
			if (!do_campaign_position_choice_dialog(campaign_header->get_position_choice(),
			                                        campaign_header->get_map_header(0), setups))
				return NULL;
		}
		else
			create_default_player_setup_vector(campaign_header->get_map_header(0)).swap(setups);
		return read_game_file(t_window::get_main_window(), *campaign_header, file, 0, scenario_dialog->get_difficulty(),
		                      &setups[0], 0, campaign_header->create_carryover_data(), scenario_dialog->guards_can_move(),
		                      false);
	}
	else
	{
		t_counted_ptr<t_new_map_options_dialog> options_dialog;

		options_dialog = new t_new_map_options_dialog(t_window::get_main_window(), header.get_map_header(0));
		if (options_dialog->run_modal() == t_new_map_options_dialog::k_result_cancel)
			return NULL;
		dialog->close();
		paint_windows();

		t_campaign_file_ref file(file_name);

		return read_game_file(t_window::get_main_window(), header, file, 0, options_dialog->get_player_difficulty(),
		                      options_dialog->get_player_setup(), options_dialog->get_turn_duration(),
		                      header.create_carryover_data(), options_dialog->get_guards_move(), false);
	}
}

} // namespace

DATA_AT(0x00ac0448)
static t_external_string const k_text_map_name("map_name");

// The names of the pictures, for the expansion that a map needs.
DATA_AT(0x00ac0418)
static std::string const k_map_type_names[] = {"original", "expansion", "expansion_2"};
DATA_AT(0x00ac0408)
static std::string const k_multiplayer_suffix = "_multiplayer";

VA(0x007b04b0, 0x1c5)
std::string get_map_type_help_name(t_map_header const& header)
{
	std::string name = "map_type_";

	name += k_map_type_names[header.expansion];
	if (header.is_multiplayer)
		name += k_multiplayer_suffix;
	return name;
}

// Puts a window into the middle of its column.
static void move_column(t_window* window, int x, int width, bool is_centered)
{
	if (x < 0)
		window->set_visible(false);
	else
	{
		t_window*     parent = window->get_parent();
		t_screen_rect rect = parent->to_client(window->get_screen_rect());

		if (is_centered)
			x += (width - rect.width()) / 2;
		rect.right = x + rect.width();
		rect.left = x;
		window->move(rect);
		window->set_visible(true);
	}
}

VA(0x007b0680, 0x242)
void t_new_map_line::set_columns(int name_width, int size_x, int players_x, int humans_x, int allies_x, int difficulty_x,
                                 int map_type_x, int column_width)
{
	t_window*     parent = name->get_parent();
	t_screen_rect rect = parent->to_client(name->get_screen_rect());

	rect.right = rect.left + name_width;
	name->move(rect);
	move_column(size.get(), size_x, column_width, true);
	move_column(players.get(), players_x, column_width, true);
	move_column(humans.get(), humans_x, column_width, true);
	move_column(allies.get(), allies_x, column_width, true);
}

VA(0x007b54c0, 0x12f)
inline t_new_map_item::t_new_map_item(t_new_map_dialog* dialog, t_cached_ptr<t_bitmap_group> map_type_icons)
	: m_map_type_icons(map_type_icons)
	, m_dialog(dialog)
{
}

// One line of the map list: a hidden toggle button of the list's group with every text twice,
// black on the released image and white over a blue wash on the pressed one. The name starts at
// its own x and ends 8 pixels before the right edge; the four number columns are all made at
// the left edge with one width and are put in place later, by the columns of the dialog. The
// icons of map type and difficulty are separate windows of the parent, empty for now, at the
// line's height.
VA(0x007b08d0, 0x1006)
void t_new_map_item::init(t_screen_point point, t_window* parent, t_button_group& group, t_screen_rect rect, int name_x,
                          int index, t_handler_1<int> click_handler, t_handler_1<int> double_click_handler,
                          int column_width)
{
	int                   width = rect.width();
	t_screen_rect         window_rect(0, 0, width, rect.height());
	t_cached_ptr<t_font>  font = get_font(rect.height());
	t_help_block const&   help_block = get_help_block("campaign");

	m_index = index;
	m_click_handler = click_handler;
	m_double_click_handler = double_click_handler;
	m_button = new t_toggle_button(point, parent, true);
	m_button->set_visible(false);
	m_button->set_click_handler(bound_handler(*this, &t_new_map_item::clicked));
	m_button->set_double_click_handler(bound_handler(*this, &t_new_map_item::double_clicked));
	group.add(m_button.get());
	m_highlighted_window = new t_window(window_rect, t_window::k_invisible, m_button.get());
	m_normal_window = new t_window(window_rect, t_window::k_invisible, m_button.get());
	m_button->set_released_image(m_normal_window.get());
	m_button->set_pressed_image(m_highlighted_window.get());

	t_screen_rect name_rect(name_x, 0, width - 8, rect.height());

	t_window* window = new t_blend_window(t_pixel_24(0, 0, 200), k_selection_opacity, window_rect, m_highlighted_window.get());

	t_pixel_24 black(0, 0, 0);
	t_pixel_24 white(255, 255, 255);
	t_pixel_24 gray(200, 200, 200);

	m_normal_line.name = new t_text_window(font, name_rect, m_normal_window.get(), "", black);
	m_normal_line.name->set_drop_shadow(true, gray);
	m_normal_line.name->set_center_vertical();
	set_help(m_normal_line.name.get(), help_block, "scenario_name");
	m_highlighted_line.name = new t_text_window(font, name_rect, m_highlighted_window.get(), "", white);
	m_highlighted_line.name->set_drop_shadow(true, t_pixel_24(0, 0, 0));
	m_highlighted_line.name->set_center_vertical();
	m_highlighted_line.name->set_help_balloon_text(k_text_map_name);
	set_help(m_highlighted_line.name.get(), help_block, "scenario_name");

	t_screen_rect column_rect(0, 0, column_width, rect.height());

	m_normal_line.size = new t_text_window(font, column_rect, m_normal_window.get(), "", black);
	m_normal_line.size->set_drop_shadow(true, gray);
	m_normal_line.size->set_center_vertical();
	m_normal_line.size->set_center_horizontal();
	m_highlighted_line.size = new t_text_window(font, column_rect, m_highlighted_window.get(), "", white);
	m_highlighted_line.size->set_drop_shadow(true, black);
	m_highlighted_line.size->set_center_vertical();
	m_highlighted_line.size->set_center_horizontal();
	m_normal_line.players = new t_text_window(font, column_rect, m_normal_window.get(), "", black);
	m_normal_line.players->set_drop_shadow(true, gray);
	m_normal_line.players->set_center_vertical();
	m_normal_line.players->set_center_horizontal();
	m_highlighted_line.players = new t_text_window(font, column_rect, m_highlighted_window.get(), "", white);
	m_highlighted_line.players->set_drop_shadow(true, black);
	m_highlighted_line.players->set_center_vertical();
	m_highlighted_line.players->set_center_horizontal();
	m_normal_line.humans = new t_text_window(font, column_rect, m_normal_window.get(), "", black);
	m_normal_line.humans->set_drop_shadow(true, gray);
	m_normal_line.humans->set_center_vertical();
	m_normal_line.humans->set_center_horizontal();
	m_highlighted_line.humans = new t_text_window(font, column_rect, m_highlighted_window.get(), "", white);
	m_highlighted_line.humans->set_drop_shadow(true, black);
	m_highlighted_line.humans->set_center_vertical();
	m_highlighted_line.humans->set_center_horizontal();
	m_normal_line.allies = new t_text_window(font, column_rect, m_normal_window.get(), "", black);
	m_normal_line.allies->set_drop_shadow(true, gray);
	m_normal_line.allies->set_center_vertical();
	m_normal_line.allies->set_center_horizontal();
	m_highlighted_line.allies = new t_text_window(font, column_rect, m_highlighted_window.get(), "", white);
	m_highlighted_line.allies->set_drop_shadow(true, black);
	m_highlighted_line.allies->set_center_vertical();
	m_highlighted_line.allies->set_center_horizontal();
	m_map_type_window = new t_bitmap_layer_window(NULL, t_screen_point(0, point.y), parent);
	m_difficulty_window = new t_bitmap_layer_window(NULL, t_screen_point(0, point.y), parent);
}

VA(0x007b18e0, 0x26)
void t_new_map_item::clicked(t_button* button)
{
	if (button->is_pressed())
		m_click_handler(m_index);
}

VA(0x007b1910, 0x26)
void t_new_map_item::double_clicked(t_button* button)
{
	if (button->is_pressed())
		m_double_click_handler(m_index);
}

VA(0x007b1940, 0x20b)
void t_new_map_item::set_columns(int name_width, int size_x, int players_x, int humans_x, int allies_x, int difficulty_x,
                                 int map_type_x, int column_width)
{
	// The texts lie on the button, the pictures beside it.
	int offset = -m_button->to_parent(m_button->get_screen_rect().top_left()).x;

	m_normal_line.set_columns(name_width, size_x + offset, players_x + offset, humans_x + offset, allies_x + offset,
	                          difficulty_x + offset, map_type_x + offset, column_width);
	m_highlighted_line.set_columns(name_width, size_x + offset, players_x + offset, humans_x + offset, allies_x + offset,
	                               difficulty_x + offset, map_type_x + offset, column_width);
	// Retail bug: this shows the pictures of the empty lines as well. After a folder with more maps
	// they are those of the maps that stood there.
	move_column(m_difficulty_window.get(), difficulty_x, column_width, true);
	move_column(m_map_type_window.get(), map_type_x, column_width, true);
}

DATA_AT(0x00ac03f0)
extern t_external_string const k_text_parent_folder("parent_folder");

t_bitmap_layer const* t_new_map_item::get_map_type_icon(t_map_header const& header) const
{
	std::string name = k_map_type_names[header.expansion];

	if (header.is_multiplayer)
		name += k_multiplayer_suffix;
	return m_map_type_icons->find(name);
}

VA(0x007b1c60, 0x975)
void t_new_map_item::set(t_new_map_file_info const& info)
{
	t_help_block const& help_block = get_help_block("file_open");
	t_screen_point      difficulty_point;
	t_screen_point      map_type_point;

	difficulty_point = m_difficulty_window->get_screen_rect().top_left();
	difficulty_point.x += m_difficulty_window->get_screen_rect().width() / 2;
	map_type_point = m_map_type_window->get_screen_rect().top_left();
	map_type_point.x += m_map_type_window->get_screen_rect().width() / 2;

	if (info.is_folder())
	{
		std::string const& name = info.get_name();
		std::string        text = "[";

		if (name.compare("..") == 0)
			text += k_text_parent_folder;
		else
			text += name;
		text += "]";
		m_normal_line.name->set_text(text);
		m_highlighted_line.name->set_text(text);
		m_normal_line.size->set_text("");
		m_highlighted_line.size->set_text("");
		m_normal_line.players->set_text("");
		m_highlighted_line.players->set_text("");
		m_normal_line.humans->set_text("");
		m_highlighted_line.humans->set_text("");
		m_normal_line.allies->set_text("");
		m_highlighted_line.allies->set_text("");
		m_difficulty_window->set_bitmap(NULL, false);
		m_map_type_window->set_bitmap(NULL, false);
		m_map_type_window->set_help_balloon_text("");
		m_map_type_window->set_right_click_text("");
	}
	else
	{
		std::string text = info.get_name();

		m_normal_line.name->set_text(text);
		m_highlighted_line.name->set_text(text);

		t_map_header const& header = get_map_header(info);

		if (header.size <= k_small_map_size)
			text = "S";
		else if (header.size <= k_medium_map_size)
			text = "M";
		else if (header.size <= k_large_map_size)
			text = "L";
		else
			text = "XL";
		m_normal_line.size->set_text(text);
		m_highlighted_line.size->set_text(text);
		format_string("%i", header.player_count).swap(text);
		m_normal_line.players->set_text(text);
		m_highlighted_line.players->set_text(text);
		format_string("%i", header.human_player_count).swap(text);
		m_normal_line.humans->set_text(text);
		m_highlighted_line.humans->set_text(text);
		format_string("%i", header.human_team_count).swap(text);
		m_normal_line.allies->set_text(text);
		m_highlighted_line.allies->set_text(text);
		m_difficulty_window->set_bitmap(m_dialog->get_difficulty_icon(header.difficulty), false);
		m_map_type_window->set_bitmap(get_map_type_icon(header), false);
		set_help(m_map_type_window.get(), help_block, get_map_type_help_name(header));
	}

	// The new pictures have the same middle.
	difficulty_point.x -= m_difficulty_window->get_screen_rect().width() / 2;
	difficulty_point = m_difficulty_window->to_parent(difficulty_point);
	m_difficulty_window->move(difficulty_point);
	map_type_point.x -= m_map_type_window->get_screen_rect().width() / 2;
	map_type_point = m_map_type_window->to_parent(map_type_point);
	m_map_type_window->move(map_type_point);
}

// The button calls its handler for this, too: a line that gets highlighted counts as clicked.
void t_new_map_item::set_highlighted(bool highlighted)
{
	m_button->set_pressed(highlighted);
}

void t_new_map_item::set_visible(bool visible)
{
	m_button->set_visible(visible);
	m_difficulty_window->set_visible(visible && m_dialog->showing_difficulty());
	m_map_type_window->set_visible(visible && m_dialog->showing_map_type());
}

DATA_AT(0x00ac03d8) extern t_external_string const k_text_cancel("cancel");
DATA_AT(0x00ac03c0) extern t_external_string const k_text_next("new_map_next.misc");
DATA_AT(0x00ac03a8) extern t_external_string const k_text_play_this_map("play_map"); // Dead in retail (never read)
DATA_AT(0x00ac0390) static t_external_string const k_text_choose_map("choose_map");  // Dead in retail (never read)
DATA_AT(0x00ac0378) extern t_external_string const k_text_cancel_help("cancel");     // Dead in retail (never read)

VA(0x007b2b30, 0x91c)
t_new_map_dialog::t_new_map_dialog(t_window* parent, bool only_select)
	: t_window(k_invisible, parent)
{
	t_screen_rect       parent_rect;
	t_screen_rect       rect;
	t_help_block const& help_block = get_help_block("shared");
	t_help_block const& file_help_block = get_help_block("file_open"); // Dead in retail (never read)

	parent_rect = parent->get_client_rect();
	m_bitmaps = k_new_map_bitmaps.get();
	m_difficulty_icons = g_difficulty_icons.get();
	m_map_type_icons = k_map_type_icons.get();
	m_only_select = only_select;
	m_sort_order = k_sort_order_count;
	rect = m_bitmaps->get_rect();
	rect += t_screen_point((parent_rect.width() - rect.width()) / 2, (parent_rect.height() - rect.height()) / 2);
	rect.right += k_drop_shadow_distance;
	rect.bottom += k_drop_shadow_distance;
	m_background = new t_bitmap_layer_window(m_bitmaps->find("background"), t_screen_point(0, 0), this);
	m_background->set_drop_shadow(true);
	m_column_width = m_bitmaps->find("column_width")->get_width();

	t_button* button = new t_button(g_large_button.get(), find_location("back_button"), m_background.get(),
	                                k_text_cancel);

	button->set_click_handler(bound_handler(*this, &t_new_map_dialog::cancel));
	set_help(button, help_block, "cancel");
	button->add_hotkey(t_key_event(k_key_escape));
	m_begin_button = new t_button(g_large_button.get(), find_location("begin_button"), m_background.get(), k_text_next);
	m_begin_button->set_click_handler(bound_handler(*this, &t_new_map_dialog::begin));
	set_help(m_begin_button.get(), help_block, "next");
	m_begin_button->add_hotkey(t_key_event(k_key_enter));
	create_controls();
	init(rect);
}

t_bitmap_layer const* t_new_map_dialog::get_difficulty_icon(int difficulty) const
{
	return m_difficulty_icons->find(k_difficulty_icon_names[difficulty]);
}

VA(0x007b37a0, 0x12e)
t_screen_point t_new_map_dialog::find_location(std::string const& name) const
{
	t_bitmap_layer const* layer = m_bitmaps->find(name.c_str());

	return m_background->to_client(layer->get_rect().top_left());
}

VA(0x007b38d0, 0x1b7)
t_toggle_button* t_new_map_dialog::create_toggle_button(std::string const& name, t_screen_point origin, t_sort_order order,
                                                        t_window* parent)
{
	t_screen_point point;

	point = m_bitmaps->find(name + "_released")->get_rect().top_left() - origin;

	t_toggle_button* button = new t_toggle_button(point, parent, false);

	set_button_layers(button, m_bitmaps, name);
	button->set_click_handler(add_2nd_argument(bound_handler(*this, &t_new_map_dialog::sort_maps), order));
	m_header_buttons.add(button);
	return button;
}

// Dead in retail (never read): the game constructs them.
static t_screen_point const k_title_margin(8, 4);
static int const            k_title_height = k_title_margin.y + 44;

DATA_AT(0x00ac0358)
static t_external_string const k_text_details("details");
DATA_AT(0x00ac0340)
static t_external_string const k_text_details_help("details_help"); // Dead in retail (never read)

VA(0x007b3ce0, 0x17d1)
void t_new_map_dialog::create_controls()
{
	t_screen_point        origin = -m_background->get_screen_rect().top_left();
	t_screen_point        point;
	t_help_block const&   help_block = get_help_block("file_open");
	t_bitmap_layer const* layer = m_bitmaps->find("choose_file_grid");

	m_grid = new t_bitmap_layer_window(layer, origin, m_background.get());
	m_line_rect = m_bitmaps->find("line_width")->get_rect() - layer->get_rect().top_left();
	point = m_bitmaps->find("map_title")->get_rect().top_left() - layer->get_rect().top_left();
	// Retail bug: nothing else writes it. So each folder is sorted by the type of the map again,
	// while the button that the player has pressed stays pressed.
	m_sort_order = k_sort_map_type;
	// Retail bug: this button stays pressed, unlike those of the other columns, so a second click
	// does not turn the order round.
	m_name_button = new t_toggle_button(point, m_grid.get(), true);

	t_text_window* title = new t_text_window(get_font(40), t_screen_rect(0, 0, layer->get_width() - 8, 44),
	                                         m_name_button.get(), k_text_map_name, t_pixel_24(0, 0, 0));

	title->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	title->set_center_vertical();
	m_name_button->set_released_image(title);

	// Dead in retail (never read): the debug build has the two calls here.
	t_screen_point title_origin = layer->get_rect().top_left();

	m_name_button->set_click_handler(add_2nd_argument(bound_handler(*this, &t_new_map_dialog::sort_maps), k_sort_name));
	m_header_buttons.add(m_name_button.get());
	m_show_size = true;
	m_show_difficulty = true;
	m_show_players = true;
	m_show_humans = false;
	m_show_allies = false;
	m_show_map_type = true;

	t_screen_point position;
	int            i = 0;
	std::string    name;

	point = layer->get_rect().top_left();
	m_items.reserve(k_line_count);
	while (i < k_line_count)
	{
		name = format_string("map_%d", i + 1);
		position = m_bitmaps->find(name)->get_rect().top_left() - point;

		int name_x = position.x - m_line_rect.left;

		position.x = m_line_rect.left;
		m_items.push_back(t_new_map_item(this, m_map_type_icons));
		m_items[i].init(position, m_grid.get(), m_file_buttons, m_line_rect, name_x, i,
		                bound_handler(*this, &t_new_map_dialog::file_clicked),
		                bound_handler(*this, &t_new_map_dialog::file_double_clicked), m_column_width);
		i++;
	}

	t_bitmap_layer const* line_layer = m_bitmaps->find("vertical_line");
	int                   line_width = line_layer->get_width();

	position.x = m_grid->get_width() - line_width * 2 - m_column_width;
	position.y = line_layer->get_rect().top - layer->get_rect().top;
	position -= line_layer->get_rect().top_left();
	for (int column = 0; column < 7; column++)
	{
		m_vertical_lines.push_back(new t_bitmap_layer_window(line_layer, position, m_grid.get()));
		position.x -= m_column_width + line_width;
	}

	line_layer = m_bitmaps->find("scrollbar");

	t_screen_rect rect = m_background->to_client(line_layer->get_rect());

	m_scrollbar = new t_scrollbar(rect.top_left(), rect.height(), m_background.get(), 0, 0, true);
	m_scrollbar->set_handler(bound_handler(*this, &t_new_map_dialog::file_scroll));
	m_scrollbar->set_page_size(m_items.size());

	t_screen_point button_origin = layer->get_rect().top_left();

	m_size_button = create_toggle_button("size", button_origin, k_sort_size, m_grid.get());
	set_help(m_size_button.get(), help_block, "size");
	m_difficulty_button = create_toggle_button("difficulty", button_origin, k_sort_difficulty, m_grid.get());
	set_help(m_difficulty_button.get(), help_block, "difficulty");
	m_players_button = create_toggle_button("players", button_origin, k_sort_players, m_grid.get());
	set_help(m_players_button.get(), help_block, "players");
	m_humans_button = create_toggle_button("humans", button_origin, k_sort_humans, m_grid.get());
	set_help(m_humans_button.get(), help_block, "human players");
	m_allies_button = create_toggle_button("allies", button_origin, k_sort_allies, m_grid.get());
	set_help(m_allies_button.get(), help_block, "allied");
	m_map_type_button = create_toggle_button("map_type", button_origin, k_sort_map_type, m_grid.get());
	set_help(m_map_type_button.get(), help_block, "map_type");
	// the parent keeps it
	t_window* window = new t_bitmap_layer_window(m_bitmaps->find("description_box"), origin, m_background.get());
	rect = m_bitmaps->find("description")->get_rect() + origin;
	m_description_window = new t_text_window(get_font(16), rect, m_background.get(), "", t_pixel_24(0, 0, 0));
	m_description_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));

	t_button* button = new t_button(g_large_button.get(), find_location("details_button"), m_background.get(), k_text_details);

	button->set_click_handler(bound_handler(*this, &t_new_map_dialog::scenario_details));
	set_help(button, help_block, "details");
	read_directory("maps");
	set_columns();
}

VA(0x007b58a0, 0x69d)
void t_new_map_dialog::read_directory(std::string const& path)
{
	long        handle;
	char const* extension;

	{
		t_directory_changer changer(path.c_str());

		m_folder = get_current_folder();
		if (m_folder[m_folder.size() - 1] != '\\')
			m_folder += '\\';

		std::vector<t_counted_ptr<t_new_map_file_info> > files;
		_finddata_t                                      data;

		// The search is never closed.
		handle = _findfirst("*.*", &data);
		if (handle != -1)
		{
			do
			{
				if (data.attrib & _A_SUBDIR)
				{
					if (strcmp(data.name, ".") == 0)
						continue;
					files.push_back(new t_subfolder_info(data.name));
				}
				else
				{
					extension = strrchr(data.name, '.');
					if (extension == NULL || stricmp(extension, ".h4c") != 0)
						continue;

					// Retail bug: a map that breaks off inside its header throws a
					// t_streambuf_read_failure here, and nothing catches it.
					t_counted_ptr<t_campaign_file_header> header = create_campaign_file_header(std::string(data.name), NULL);

					if (header.get() != NULL)
						files.push_back(new t_campaign_file_info(data.name, header));
				}
			} while (_findnext(handle, &data) == 0);
		}
		m_folder_entries.swap(files);
	}
	m_scrollbar->set_limits(0, m_folder_entries.size() - m_items.size());
	m_top_line = 0;
	m_selected_item = 0;
	set_top_line(0);
	m_scrollbar->set_position(m_top_line);
	m_items[0].set_highlighted(true);
	m_last_sort_order = k_sort_order_count;
	sort_maps(NULL, m_sort_order);
	for (int i = 0; i < m_folder_entries.size(); i++)
	{
		if (!m_folder_entries[i]->is_folder())
		{
			if (i >= m_items.size())
			{
				set_top_line(i - m_items.size() + 1);
				m_scrollbar->set_position(m_top_line);
				m_items[m_items.size() - 1].set_highlighted(true);
			}
			else
				m_items[i].set_highlighted(true);
			m_selected_item = i;
			break;
		}
	}
}

// Lays out the columns of the map list from the right edge leftwards: map type, allies, humans,
// players, difficulty, size, each as wide as one column plus a dividing line, and only those
// that are switched on. A column that is off gets an x of -100, which hides its heading and its
// texts. The name takes all that is left, and a dividing line shows only if it does not lie
// left of the first column.
//
//     0                 x                                         m_line_rect.right
//     |                 |                                                         |
//     | name            | size | difficulty | players | humans | allies | map type |
//
// Each `|` between two columns is a dividing line, and the columns right of the name all have the
// width m_column_width.
VA(0x007b60b0, 0x4d2)
void t_new_map_dialog::set_columns()
{
	int line_width = m_vertical_lines.front()->get_width();
	int x = m_line_rect.right;
	int size_x = -100;
	int difficulty_x = -100;
	int players_x = -100;
	int humans_x = -100;
	int allies_x = -100;
	int map_type_x = -100;

	if (m_show_map_type)
	{
		x -= m_column_width + line_width;
		map_type_x = x + line_width;
	}
	if (m_show_allies)
	{
		x -= m_column_width + line_width;
		allies_x = x + line_width;
	}
	if (m_show_humans)
	{
		x -= m_column_width + line_width;
		humans_x = x + line_width;
	}
	if (m_show_players)
	{
		x -= m_column_width + line_width;
		players_x = x + line_width;
	}
	if (m_show_difficulty)
	{
		x -= m_column_width + line_width;
		difficulty_x = x + line_width;
	}
	if (m_show_size)
	{
		x -= m_column_width + line_width;
		size_x = x + line_width;
	}
	move_column(m_size_button.get(), size_x, m_column_width, true);
	move_column(m_difficulty_button.get(), difficulty_x, m_column_width, true);
	move_column(m_players_button.get(), players_x, m_column_width, true);
	move_column(m_humans_button.get(), humans_x, m_column_width, true);
	move_column(m_allies_button.get(), allies_x, m_column_width, true);
	move_column(m_map_type_button.get(), map_type_x, m_column_width, true);

	t_screen_rect rect = m_grid->to_client(m_name_button->get_screen_rect());

	rect.right = rect.left + x;
	m_name_button->move(rect);
	for (int i = 0; i < m_items.size(); i++)
		m_items[i].set_columns(x, size_x, players_x, humans_x, allies_x, difficulty_x, map_type_x, m_column_width);

	t_window_list::iterator line;

	for (line = m_vertical_lines.begin(); line != m_vertical_lines.end(); line++)
	{
		t_window* window = line->get();
		int       left = m_grid->to_client(window->get_screen_rect()).left;

		(*line)->set_visible(x - line_width <= left);
	}
}

VA(0x007b6590, 0x1fb)
void t_new_map_dialog::set_top_line(int line)
{
	int i = m_selected_item - m_top_line;

	if (i >= 0 && i < m_items.size())
		m_items[i].set_highlighted(false);
	m_top_line = line;
	i = 0;
	for (int index = line; index < m_folder_entries.size() && i < m_items.size(); index++, i++)
	{
		m_items[i].set(*m_folder_entries[index]);
		m_items[i].set_visible(true);
	}
	while (i < m_items.size())
	{
		m_items[i].set_visible(false);
		i++;
	}
	i = m_selected_item - m_top_line;
	if (i >= 0 && i < m_items.size())
		m_items[i].set_highlighted(true);
}

void t_new_map_dialog::file_scroll(t_scrollbar* scrollbar, int position)
{
	set_top_line(position);
}

VA(0x007b67a0, 0xce)
void t_new_map_dialog::set_highlight(int line)
{
	int old_selected = m_selected_item;

	m_selected_item = m_top_line + line;
	// Retail bug: read_directory selects the first line before it presses it, and this
	// finds no change. If "maps" holds only folders, the button to go on stays enabled for
	// "..", and begin crashes.
	if (m_selected_item == old_selected)
		return;
	if (m_selected_item < 0 || m_selected_item >= m_folder_entries.size())
	{
		m_begin_button->enable(false);
		return;
	}
	if (m_folder_entries[m_selected_item]->is_folder())
		m_begin_button->enable(false);
	else
	{
		t_map_header const& header = get_map_header(*m_folder_entries[m_selected_item]); // Dead in retail (never used)

		m_begin_button->enable(true);
	}
}

VA(0x007b6870, 0x1b1)
void t_new_map_dialog::file_clicked(int line)
{
	int index = m_top_line + line;

	if (index >= m_folder_entries.size())
		return;
	set_highlight(line);
	if (m_folder_entries[index]->is_folder())
		return;

	std::string text;

	text = k_text_map_description_title.get() + ":\n";
	text += m_folder_entries[index]->get_description();
	m_description_window->set_text(text);
}

// What run_modal() returns; the names are ours.
enum
{
	k_result_cancel,
	k_result_begin
};

VA(0x007b6a30, 0x345)
void t_new_map_dialog::file_double_clicked(int line)
{
	int index = m_top_line + line;

	if (index >= m_folder_entries.size())
		return;
	if (m_folder_entries[index]->is_folder())
	{
		std::string old_folder = get_current_folder();

		chdir(m_folder.c_str());
		read_directory(m_folder_entries[index]->get_name());
		chdir(old_folder.c_str());
		return;
	}

	int expansion = get_map_header(*m_folder_entries[m_selected_item]).expansion;

	if (expansion > get_installed_expansion())
	{
		if (expansion == k_gathering_storm)
			ok_dialog(k_text_gathering_storm_required_error);
		else
			ok_dialog(k_text_x2_required_error);
		return;
	}
	set_visible(false);
	if (!m_only_select)
	{
		if ((m_adventure_map = do_adventure_map_dialogs(this)) == NULL)
		{
			set_visible(true);
			return;
		}
	}
	m_modal_result = k_result_begin;
	close();
}

VA(0x007b6d80, 0x2a9)
void t_new_map_dialog::begin(t_button* button)
{
	int expansion = get_map_header(*m_folder_entries[m_selected_item]).expansion;

	if (expansion > get_installed_expansion())
	{
		if (expansion == k_gathering_storm)
			ok_dialog(k_text_gathering_storm_required_error);
		else
			ok_dialog(k_text_x2_required_error);
		return;
	}
	set_visible(false);
	if (!m_only_select)
	{
		if ((m_adventure_map = do_adventure_map_dialogs(this)) == NULL)
		{
			set_visible(true);
			return;
		}
	}
	m_modal_result = k_result_begin;
	close();
}

VA(0x007b7030, 0x11)
void t_new_map_dialog::cancel(t_button* button)
{
	m_modal_result = k_result_cancel;
	close();
}

VA(0x007b7050, 0x149)
void t_new_map_dialog::scenario_details(t_button* button)
{
	t_counted_ptr<t_new_game_details_dialog> dialog
		= new t_new_game_details_dialog(m_show_size, m_show_difficulty, m_show_players, m_show_humans, m_show_allies,
	                                    m_show_map_type, get_parent());

	if (dialog->run_modal() == t_new_game_details_dialog::k_result_cancel)
		return;
	m_show_size = dialog->size_checked();
	m_show_difficulty = dialog->difficulty_checked();
	m_show_players = dialog->players_checked();
	m_show_humans = dialog->humans_checked();
	m_show_allies = dialog->allies_checked();
	m_show_map_type = dialog->number_of_maps_checked();
	set_columns();
}

// Sorts the list by one column. A second click on the same column turns the whole list round,
// folders and all, and a third sorts it upwards again. The selected map, or without one the
// map in the top line, is looked for again by the name of its file, and the list is scrolled
// so that it stands in the line where it stood, as far as the end of the list allows.
VA(0x007b71a0, 0x2f4)
void t_new_map_dialog::sort_maps(t_button* button, t_sort_order order)
{
	t_counted_ptr<t_new_map_file_info> selected;

	if (m_selected_item >= 0)
		selected = m_folder_entries[m_selected_item];
	else
		selected = m_folder_entries[m_top_line];
	switch (order)
	{
	case k_sort_allies:
		std::sort(m_folder_entries.begin(), m_folder_entries.end(), t_sort_allies());
		break;
	case k_sort_difficulty:
		std::sort(m_folder_entries.begin(), m_folder_entries.end(), t_sort_difficulty());
		break;
	case k_sort_humans:
		std::sort(m_folder_entries.begin(), m_folder_entries.end(), t_sort_humans());
		break;
	case k_sort_name:
		std::sort(m_folder_entries.begin(), m_folder_entries.end(), t_sort_name());
		break;
	case k_sort_players:
		std::sort(m_folder_entries.begin(), m_folder_entries.end(), t_sort_players());
		break;
	case k_sort_size:
		std::sort(m_folder_entries.begin(), m_folder_entries.end(), t_sort_size());
		break;
	case k_sort_map_type:
		std::sort(m_folder_entries.begin(), m_folder_entries.end(), t_sort_map_type());
		break;
	}
	if (m_last_sort_order == order)
	{
		std::reverse(m_folder_entries.begin(), m_folder_entries.end());
		m_last_sort_order = k_sort_order_count;
	}
	else
		m_last_sort_order = order;

	std::string const& name = selected->get_file_name();
	int                count = m_folder_entries.size();
	int                i;

	for (i = 0; i < count && string_insensitive_compare(name, m_folder_entries[i]->get_file_name()) != 0; i++)
		;
	if (m_selected_item >= 0)
	{
		m_top_line += i - m_selected_item;
		m_selected_item = i;
	}
	else
		m_top_line = i;
	if (m_top_line + m_items.size() > count)
		m_top_line = count - m_items.size();
	if (m_top_line < 0)
		m_top_line = 0;
	set_top_line(m_top_line);
	m_scrollbar->set_position(m_top_line);
}
