#include "precompiled.h"

#include "scenario_info_window.h"

#include "adventure_frame.h"
#include "adventure_map.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "button.h"
#include "button_cache.h"
#include "difficulty.h"
#include "external_string.h"
#include "font.h"
#include "format_string.h"
#include "interface_help.h"
#include "key_code.h"
#include "player_color.h"
#include "standard_fonts.h"
#include "text_window.h"
#include "tile_size.h"

#include "va.h"

DATA(0x00ac31e8)
t_bitmap_group_cache g_difficulty_60_icons("icons.difficulty_60");
DATA(0x00ac31e0)
t_bitmap_group_cache g_banners_55("icons.flags.55");
DATA(0x00ac31c8)
extern t_external_string const k_text_map_description_title("scene_info_description_title.misc");
DATA(0x00ac31b0)
static t_external_string const k_text_back("scene_info_back.misc");
DATA(0x00ac3198)
static t_external_string const k_text_victory_title("scene_info_victory_title.misc");
DATA(0x00ac3180)
static t_external_string const k_text_loss_title("scene_info_loss_title.misc");
DATA(0x00ac3168)
static t_external_string const k_text_teams("scene_info_teams.misc");
DATA(0x00ac3150)
static t_external_string const k_text_difficulty("scene_info_difficulty.misc");
DATA(0x00ac3138)
static t_external_string const k_text_player_difficulty("scene_info_player_difficulty.misc");
DATA(0x00ac3120)
static t_external_string const k_text_map_difficulty("scene_info_map_difficulty.misc");
DATA(0x00ac3118)
static t_bitmap_group_cache k_scenario_info_bitmaps("dialog.scenario_information");

// Evidence: 99.18%. One inline choice differs: in the second set_help with a difficulty the original calls string::_Eos and
// ours copies it. The original's inline budget is 10 to 59 tuples smaller there. The statements agree call by call with the
// debug build of October 2002, which only lacks the listener. Ruled out by other exact units: a dearer t_abstract_cache::get
// and asserts that leave an __assume.
VA(0x00817a20, 0xfdf)
t_scenario_info_window::t_scenario_info_window(t_adventure_frame* frame, t_adventure_map* map)
	: t_window(k_invisible, frame), t_adventure_frame_listener(frame)
{
	t_screen_rect rect;

	m_bitmaps = k_scenario_info_bitmaps.get();
	m_difficulty_icons = g_difficulty_60_icons.get();

	t_screen_rect parent_rect;

	parent_rect = get_parent()->get_client_rect();
	rect = m_bitmaps->get_rect();
	rect += (parent_rect.size() - rect.size()) / 2;
	init(rect);

	t_screen_point        origin(0, 0);
	t_bitmap_layer const* layer = m_bitmaps->find("background");
	t_window*             window = new t_bitmap_layer_window(layer, origin, this, true);

	set_text("map_name", map->get_map_name(), 0, true);
	set_text("map_description_title", k_text_map_description_title, 0, true);
	set_text("map_description", map->get_map_description(), 18, true);
	set_text("victory_title", k_text_victory_title, 0, true);
	set_text("loss_title", k_text_loss_title, 0, true);
	set_text("difficulty", k_text_difficulty, 0, true);
	set_text("player_difficulty_text", k_text_player_difficulty, 0, true);
	set_text("map_difficulty_text", k_text_map_difficulty, 0, true);
	set_text("teams", k_text_teams, 0, true);

	t_player&      player = map->get_current_player();
	t_text_window* text_window;

	rect = m_bitmaps->find("victory_condition")->get_rect();
	text_window = new t_text_window(get_font(18), rect, this, "", t_pixel_24(0, 0, 0), false, false);
	text_window->set_text(map->get_victory_condition_string(player.get_color()));
	text_window->set_justification(k_justify_center);
	rect = m_bitmaps->find("loss_condition")->get_rect();
	text_window = new t_text_window(get_font(18), rect, this, "", t_pixel_24(0, 0, 0), false, false);
	text_window->set_text(map->get_loss_condition_string(player.get_color()));
	text_window->set_justification(k_justify_center);

	t_help_block const& help = get_help_block("scenario_information");
	t_help_block const& shared_help = get_help_block("shared");
	t_window*           icon;
	t_difficulty        difficulty = map->get_player_difficulty();

	rect = m_bitmaps->find("player_difficulty")->get_rect();
	layer = m_difficulty_icons->find(k_difficulty_icon_names[difficulty]);
	icon = new t_bitmap_layer_window(layer, rect.top_left(), this, true);
	set_help(icon, shared_help, k_difficulty_help_names[difficulty]);
	difficulty = map->get_map_difficulty();
	rect = m_bitmaps->find("map_difficulty")->get_rect();
	layer = m_difficulty_icons->find(k_difficulty_icon_names[difficulty]);
	icon = new t_bitmap_layer_window(layer, rect.top_left(), this, true);
	set_help(icon, shared_help, k_difficulty_help_names[difficulty]);
	rect = m_bitmaps->find("back")->get_rect();

	t_button* button = new t_button(g_large_button.get(), rect.top_left(), window, k_text_back);

	button->set_click_handler(bound_handler(*this, &t_scenario_info_window::back_click));
	set_help(button, help, "close");
	button->add_hotkey(t_key_event(k_key_enter, 0));
	show_team_flags(map);
}

VA(0x00818b20, 0x1f8)
void t_scenario_info_window::set_text(char const* name, std::string text, int font_size, bool centered)
{
	t_screen_rect rect;
	int           height = font_size;

	rect = m_bitmaps->find(name)->get_rect();
	if (height == 0)
		height = rect.height();

	t_text_window* window = new t_text_window(get_font(height), rect, this, text, t_pixel_24(0, 0, 0), false, false);

	if (centered)
		window->set_justification(k_justify_center);
}

VA(0x00818d20, 0x4aa)
void t_scenario_info_window::show_team_flags(t_adventure_map* map)
{
	std::vector<t_counted_ptr<t_player> > const& players = map->get_players();
	t_cached_ptr<t_bitmap_group>                 banners = g_banners_55.get();
	std::string                                  flag_name;
	std::string                                  team_name;
	t_screen_rect                                rect;
	t_help_block const&                          help = get_help_block("scenario_information");
	int                                          i;

	for (i = 0; i < players.size(); i++)
	{
		t_player_color        color = players[i]->get_color();
		t_bitmap_layer const* layer;
		t_window*             window;
		t_window*             icon;
		int                   team;

		flag_name = format_string("flag_%d", i + 1);
		rect = m_bitmaps->find(flag_name)->get_rect();
		window = new t_window(rect, k_invisible, this);
		layer = banners->find(k_player_color_keyword[color]);
		icon = new t_bitmap_layer_window(layer, t_screen_point(0, 0), window, true);
		team = players[i]->get_team();
		team_name = format_string("team_%d", team + 1);
		window = new t_window(rect, k_invisible, this);
		layer = banners->find(team_name);
		icon = new t_bitmap_layer_window(layer, t_screen_point(0, 0), window, true);
		set_help(icon, help, "team_id");
	}
}

void t_scenario_info_window::close_dialog()
{
	if (is_open())
		close(true);
}

VA(0x008191d0, 0xa)
void t_scenario_info_window::back_click(t_button* button)
{
	close(true);
}
