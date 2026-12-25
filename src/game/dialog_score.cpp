#include "precompiled.h"

#include "dialog_score.h"

#include "adventure_map.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer_cache_window.h"
#include "button.h"
#include "button_cache.h"
#include "creature_traits.h"
#include "dialog_high_score.h"
#include "difficulty.h"
#include "external_string.h"
#include "font.h"
#include "format_string.h"
#include "hero.h"
#include "high_scores.h"
#include "interface_help.h"
#include "key_event.h"
#include "player.h"
#include "portrait_size.h"
#include "simple_dialog.h"
#include "standard_fonts.h"
#include "text_edit_window.h"
#include "text_window.h"
#include "town_type.h"

#include <iostream>

#include "va.h"

DATA(0x00987820)
char const* const k_difficulty_icon_names[k_difficulty_count] = { "easy", "normal", "hard", "expert", "impossible" };
DATA(0x00987834)
char const* const k_difficulty_help_names[k_difficulty_count] =
{
	"difficulty_easy", "difficulty_normal", "difficulty_hard", "difficulty_expert", "difficulty_impossible"
};

DATA(0x00aba020)
static t_bitmap_group_cache k_bitmaps("dialog.win");
DATA(0x00aba018)
static t_bitmap_group_cache k_difficulty_icons("icons.difficulty_60");

DATA(0x00aba000)
static t_external_string const k_text_easy("easy.score");
DATA(0x00ab9fe8)
static t_external_string const k_text_normal("normal.score");
DATA(0x00ab9fd0)
static t_external_string const k_text_hard("hard.score");
DATA(0x00ab9fb8)
static t_external_string const k_text_expert("expert.score");
DATA(0x00ab9fa0)
static t_external_string const k_text_impossible("impossible.score");
DATA(0x00ab9f88)
static t_external_string const k_text_town_title("town_title.score");
DATA(0x00ab9f70)
static t_external_string const k_text_hero_title("hero_title.score");
DATA(0x00ab9f58)
static t_external_string const k_text_exploration_title("exploration_title.score");
DATA(0x00ab9f40)
static t_external_string const k_text_artifacts_title("artifacts_title.score");
DATA(0x00ab9f28)
static t_external_string const k_text_quests_title("quests_title.score");
DATA(0x00ab9f10)
static t_external_string const k_text_wealth_title("wealth_title.score");
DATA(0x00ab9ef8)
static t_external_string const k_text_army_size_title("army_size_title.score");
DATA(0x00ab9ee0)
static t_external_string const k_text_battles_won_title("battles_won_title.score");
DATA(0x00ab9ec8)
static t_external_string const k_text_time_title("time_title.score");
DATA(0x00ab9eb0)
static t_external_string const k_text_map_difficulty_title("map_difficulty_title.score");
DATA(0x00ab9e98)
static t_external_string const k_text_player_difficulty_title("player_difficulty_title.score");
DATA(0x00ab9e80)
static t_external_string const k_text_week("week.score");
DATA(0x00ab9e68)
static t_external_string const k_text_battle_won("battle_won.score");
DATA(0x00ab9e50)
static t_external_string const k_text_gold_value("gold_value.score");
DATA(0x00ab9e38)
static t_external_string const k_text_army_value("army_value.score");
DATA(0x00ab9e20)
static t_external_string const k_text_resource_value("resource_value.score");
DATA(0x00ab9e08)
static t_external_string const k_text_quests_completed("quests_completed.score");
DATA(0x00ab9df0)
static t_external_string const k_text_artifacts_collected("artifacts_collected.score");
DATA(0x00ab9dd8)
static t_external_string const k_text_explored("explored.score");
DATA(0x00ab9dc0)
static t_external_string const k_text_towns_owned("towns_owned.score");
DATA(0x00ab9da8)
static t_external_string const k_text_total("total.score");
DATA(0x00ab9d90)
static t_external_string const k_text_rank("rank.score");
DATA(0x00ab9d78)
static t_external_string const k_text_name("name.score");
DATA(0x00ab9d60)
static t_external_string const k_text_cheater("cheater.misc");

DATA(0x00ab9cf8)
static t_external_string const k_text_difficulty[k_difficulty_count] =
{
	k_text_easy,
	k_text_normal,
	k_text_hard,
	k_text_expert,
	k_text_impossible
};

VA(0x006f4bf0, 0xea)
t_score_dialog::t_score_dialog(t_window* parent, t_adventure_map const& map, int team)
	: t_bitmap_layer_window(0, t_screen_point(0, 0), 0, true), m_map(&map), m_owner(parent), m_team(team)
{
	initialize();
}

VA(0x006f4e60, 0x25b)
t_text_window* t_score_dialog::add_text(std::string const& text, std::string const& name, int line_count, bool is_font_size,
                                        bool center)
{
	t_screen_rect        rect;
	t_cached_ptr<t_font> font;
	t_text_window*       window;

	t_bitmap_layer const* layer = m_bitmaps->find(name);

	rect = layer->get_rect();
	if (is_font_size)
		font = get_font(line_count);
	else
		font = get_font(rect.height() / line_count);
	window = new t_text_window(font, rect, this, text, t_pixel_24(0, 0, 0), false, false);
	if (center)
		window->set_justification(k_justify_center);
	window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	return window;
}

DATA(0x00ab9ce0)
static t_external_string const k_text_save_problem("high_score_save_problem.misc");

VA(0x006f51d0, 0x2ca)
void t_score_dialog::ok_clicked(t_button* button)
{
	bool                         is_high_score = false;
	bool                         is_standard = !m_map->is_multi_scenario();
	t_counted_ptr<t_high_scores> scores = read_high_scores_file();
	std::string                  name = k_text_cheater;

	if (!m_map->is_cheater())
		name = m_name_window->get_text();
	if (scores->check_high_scores(m_map->get_map_name(), m_scores.days, m_scores.total_score, name, is_standard,
	                              m_scores.rank_creature))
		is_high_score = true;

	t_counted_ptr<t_window> parent = m_owner;

	close(true);
	if (is_high_score)
	{
		if (!write_high_scores_file(scores))
			ok_dialog(k_text_save_problem, true, "", false);

		t_counted_ptr<t_high_score_dialog> dialog;

		dialog = new t_high_score_dialog(parent, *scores, is_standard);
		dialog->run_modal(false);
	}
}

VA(0x006f54a0, 0x2f5)
void t_score_dialog::create_buttons()
{
	t_screen_rect       rect;
	t_help_block const& help = get_help_block("shared");
	t_button*           button;

	rect = m_bitmaps->find("close_button")->get_rect();
	button = new t_button(g_ok_button.get(), rect.top_left(), this, "");
	button->set_click_handler(bound_handler(*this, &t_score_dialog::ok_clicked));
	set_help(button, help, "ok");
	button->add_hotkey(t_key_event(k_key_enter, 0));
}

VA(0x006f57a0, 0xd89)
void t_score_dialog::create_icons()
{
	t_screen_point               origin(0, 0);
	t_screen_rect                rect;
	t_cached_ptr<t_bitmap_layer> portrait;
	t_bitmap_layer const*        layer;
	t_bitmap_layer_cache_window* window;
	t_window*                    layer_window; // the parent keeps each of them

	layer = m_bitmaps->find("hero_portrait");
	window = new t_bitmap_layer_cache_window(t_cached_ptr<t_bitmap_layer>(), layer->get_rect().top_left(), this, false);
	if (m_scores.strongest_hero != 0)
	{
		portrait = m_scores.strongest_hero->get_portrait(k_small_portrait_size, true);
		window->set_bitmap(portrait, false);
		window->set_help_balloon_text(m_scores.strongest_hero->get_name(false, -1));
	}
	layer = m_bitmaps->find("rank_icon");
	window = new t_bitmap_layer_cache_window(t_cached_ptr<t_bitmap_layer>(), layer->get_rect().top_left(), this, false);
	portrait = get_creature_portrait(m_scores.rank_creature, k_small_portrait_size);
	window->set_bitmap(portrait, false);
	layer = m_bitmaps->find("hero_frame");
	layer_window = new t_bitmap_layer_window(layer, origin, this, true);
	layer = m_bitmaps->find("rank_frame");
	layer_window = new t_bitmap_layer_window(layer, origin, this, true);
	layer = m_bitmaps->find("player_difficulty");
	rect = layer->get_rect();
	layer = m_difficulty_icons->find(k_difficulty_icon_names[m_map->get_player_difficulty()]);
	layer_window = new t_bitmap_layer_window(layer, rect.top_left(), this, true);
	layer = m_bitmaps->find("map_difficulty");
	rect = layer->get_rect();
	layer = m_difficulty_icons->find(k_difficulty_icon_names[m_map->get_map_difficulty()]);
	layer_window = new t_bitmap_layer_window(layer, rect.top_left(), this, true);
	layer = m_bitmaps->find("time");
	layer_window = new t_bitmap_layer_window(layer, origin, this, true);
	layer = m_bitmaps->find("battles_won");
	layer_window = new t_bitmap_layer_window(layer, origin, this, true);
	layer = m_bitmaps->find("army_size");
	layer_window = new t_bitmap_layer_window(layer, origin, this, true);
	layer = m_bitmaps->find("wealth");
	layer_window = new t_bitmap_layer_window(layer, origin, this, true);
	layer = m_bitmaps->find("quests");
	layer_window = new t_bitmap_layer_window(layer, origin, this, true);
	layer = m_bitmaps->find("artifacts");
	layer_window = new t_bitmap_layer_window(layer, origin, this, true);
	layer = m_bitmaps->find("exploration");
	layer_window = new t_bitmap_layer_window(layer, origin, this, true);

	t_town_type alignment = m_scores.human_player->get_alignment();
	std::string town_name;

	town_name = k_town_keyword[alignment];
	town_name += "_town";
	layer = m_bitmaps->find(town_name);
	layer_window = new t_bitmap_layer_window(layer, origin, this, true);
}

VA(0x006f6530, 0x1572)
void t_score_dialog::create_text()
{
	std::string    text;
	t_screen_point origin(0, 0); // Dead in retail (never used): the build of 2002 constructs it
	t_screen_rect  rect;

	add_text(k_text_town_title, "town_title", 1, false, true);
	add_text(k_text_hero_title, "hero_title", 1, false, true);
	add_text(k_text_exploration_title, "exploration_title", 1, false, true);
	add_text(k_text_artifacts_title, "artifacts_title", 1, false, true);
	add_text(k_text_quests_title, "quests_title", 1, false, true);
	add_text(k_text_wealth_title, "wealth_title", 1, false, true);
	add_text(k_text_army_size_title, "army_size_title", 1, false, true);
	add_text(k_text_battles_won_title, "battles_won_title", 1, false, true);
	add_text(k_text_time_title, "time_title", 1, false, true);
	add_text(k_text_map_difficulty_title, "map_difficulty_title", 1, false, true);
	add_text(k_text_player_difficulty_title, "player_difficulty_title", 1, false, true);

	t_map_size   map_size = m_map->get_map_size_type(); // Dead in retail (never read)
	t_difficulty map_difficulty = m_map->get_map_difficulty();
	t_difficulty player_difficulty = m_map->get_player_difficulty();

	text = format_string("%s\n%i%%", k_text_difficulty[player_difficulty].c_str(), m_scores.player_difficulty_percent);
	add_text(text, "player_difficulty_text", 2, false, true);
	text = format_string("%s\n%i%%", k_text_difficulty[map_difficulty].c_str(), m_scores.map_difficulty_percent);
	add_text(text, "map_difficulty_text", 2, false, true);

	text = format_string("%s %i\n%i", k_text_week.c_str(), m_map->get_day() / 7 + 1, m_scores.time_score);
	add_text(text, "time_text", 2, false, true);
	text = format_string("%s %i\n%i", k_text_battle_won.c_str(), m_scores.battles_won, m_scores.battle_score);
	add_text(text, "battles_won_text", 2, false, true);
	text = format_string("%s %i\n%i", k_text_army_value.c_str(), m_scores.total_army_value, m_scores.army_score);
	add_text(text, "army_size_text", 2, false, true);
	text = format_string("%s %i\n%i", k_text_gold_value.c_str(), m_scores.resource_value, m_scores.wealth_score);
	add_text(text, "wealth_text", 2, false, true);
	text = format_string("%s %i\n%i", k_text_quests_completed.c_str(), m_scores.quests_completed, m_scores.quest_score);
	add_text(text, "quests_text", 2, false, true);
	text = format_string("%s %i\n%i", k_text_artifacts_collected.c_str(), m_scores.artifact_count, m_scores.artifact_score);
	add_text(text, "artifacts_text", 2, false, true);

	int percent = m_scores.explored_fraction * 100.0f;

	text = format_string("%i %s\n%i", percent, k_text_explored.c_str(), m_scores.exploration_score);
	add_text(text, "exploration_text", 2, false, true);
	text = format_string("%s\n%i", m_scores.hero_name.c_str(), m_scores.hero_score);
	add_text(text, "hero_text", 2, false, true);
	text = format_string("%s %i\n%i", k_text_towns_owned.c_str(), m_scores.town_count, m_scores.town_score);
	add_text(text, "town_text", 2, false, true);
	text = format_string("%s: %i", k_text_total.c_str(), m_scores.total_score);
	add_text(text, "score", 1, false, false);
	m_scores.rank_name = get_creature_name(m_scores.rank_creature, 1, false, true);
	text = format_string("%s: %s", k_text_rank.c_str(), m_scores.rank_name.c_str());
	add_text(text, "rank", 1, false, false);
	text = format_string("%s:", k_text_name.c_str());
	add_text(text, "name", 1, false, false);
	if (m_map->is_cheater())
	{
		text = format_string("%s", k_text_cheater.c_str());
		add_text(text, "player", 1, false, false);
	}
	else
	{
		t_handler_1<t_text_edit_window*> handler;

		rect = m_bitmaps->find("player")->get_rect();

		int left = 0;

		if (text.size() > 0)
			left = m_bitmaps->find("name")->get_rect().left + get_font(rect.height())->get_width(text.c_str());
		rect.left = left;
		m_name_window = new t_text_edit_window(get_font(rect.height()), rect, this, m_scores.human_player->get_name(),
		                                       t_pixel_24(0, 0, 0));
		m_name_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
		handler = bound_handler(*this, &t_score_dialog::name_change);
		m_name_window->set_change_handler(handler);
		handler = bound_handler(*this, &t_score_dialog::name_finished);
		m_name_window->set_end_edit_handler(handler);
	}
}

DATA(0x00ab9cc8)
static t_external_string const k_text_title("title.score");

VA(0x006f7bc0, 0x346)
void t_score_dialog::initialize()
{
	calculate_scores(*m_map, m_team, m_scores);
	m_bitmaps = k_bitmaps.get();
	m_difficulty_icons = k_difficulty_icons.get();

	t_screen_point        origin(0, 0); // Dead in retail (never used): the build of 2002 constructs it
	t_bitmap_layer const* layer = m_bitmaps->find("background");
	t_screen_rect         rect = layer->get_rect();

	set_bitmap(layer, false);
	rect += t_screen_point((m_parent->get_screen_rect().width() - rect.width()) / 2,
	                       (m_parent->get_screen_rect().height() - rect.height()) / 2);
	move(rect, true);
	set_drop_shadow(true);
	layer = m_bitmaps->find("title");
	rect = layer->get_rect();

	t_text_window* title = new t_text_window(get_font(rect.height()), rect, this, k_text_title, t_pixel_24(0, 0, 0), false,
	                                         false);

	title->set_justification(k_justify_center);
	title->set_center_vertical(true);
	title->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	create_text();
	create_icons();
	create_buttons();
}

void t_score_dialog::name_change(t_text_edit_window* window)
{
}

void t_score_dialog::name_finished(t_text_edit_window* window)
{
}
