#include "precompiled.h"

#include "dialog_combat_results.h"

#include <string>

#include "adventure_map.h"
#include "bink_window.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer.h"
#include "bitmap_layer_cache_window.h"
#include "button.h"
#include "button_cache.h"
#include "combat_escape_data.h"
#include "combat_side.h"
#include "creature_array.h"
#include "creature_select_window.h"
#include "external_string.h"
#include "handler.h"
#include "hero_keyword_replacer.h"
#include "interface_help.h"
#include "key_code.h"
#include "portrait_size.h"
#include "replace_keywords.h"
#include "sound_cache.h"
#include "standard_fonts.h"
#include "text_window.h"

namespace
{
enum t_combat_cinematic_result : i32
{
	k_cinematic_unused, // Unused: its row has the film of a captured town once more
	k_cinematic_lose_battle,
	k_cinematic_capture_town,
	k_cinematic_surrender,
	k_cinematic_town_portal,
	k_cinematic_retreat,
	k_cinematic_defend_town,
	k_cinematic_win_battle,
	k_cinematic_both_lost,
	k_cinematic_count
};

struct t_bink_info
{
	char const* name;      // shown once
	char const* loop_name; // and then this
	bool        loops;
};
}

static t_bitmap_group_cache const k_bitmaps("dialog.combat_results");

namespace
{
t_bink_info bink_info_array[k_cinematic_count] = {
	{ "capture_town_intro", "capture_town_loop", true },
	{ "lose_battle_intro", "lose_battle_loop", true },
	{ "capture_town_intro", "capture_town_loop", true },
	{ "", "surrender_loop", true },
	{ "townportal_intro", "townportal_loop", true },
	{ "retreat_intro", "retreat_loop", true },
	{ "defend_town_intro", "defend_town_loop", true },
	{ "win_battle_intro", "win_battle_loop", true },
	{ "lose_battle_intro", "lose_battle_loop", true },
};

void play_combat_results_bink_file(t_combat_cinematic_result result, t_window* window, t_screen_point origin, bool has_intro)
{
	std::string intro_name;
	std::string loop_name;

	if (has_intro)
		intro_name = bink_info_array[result].name;
	loop_name = bink_info_array[result].loop_name;
	// the parent keeps it
	t_bink_window* bink = new t_bink_window(origin, intro_name, loop_name, window, k_full_volume, bink_info_array[result].loops, false, 0);
}
}

static t_external_string const k_the_army("the_army.combat");

t_combat_results_dialog::t_combat_results_dialog(t_window* window, t_creature_array** armies, bool defender,
                                                 t_creature_array* losses, t_combat_result result, bool in_town,
                                                 t_counted_ptr<t_creature_stack> (&leaders)[k_combat_side_count],
                                                 t_combat_escape_data const& escape_data)
	: t_bitmap_layer_window(NULL, t_screen_point(0, 0), NULL)
{
	m_window = window;
	m_result = result;
	m_is_defender = defender;
	m_losses = losses;
	m_in_town = in_town;
	for (i32 i = 0; i < k_combat_side_count; i++)
	{
		m_armies[i] = armies[i];
		m_leaders[i] = leaders[i];
	}
	initialize(escape_data);
}

t_text_window* t_combat_results_dialog::add_text(std::string const& text, std::string const& name, i32 size, bool is_font_height,
                                                 bool center_vertical)
{
	t_screen_rect        rect;
	t_cached_ptr<t_font> font;
	t_text_window*       window;
	t_bitmap_layer*      layer = m_bitmaps->find(name);

	rect = layer->get_rect();
	if (is_font_height)
		font = get_font(size);
	else
		font = get_font(rect.height() / size);
	window = new t_text_window(font, rect, this, text, t_pixel_24(0, 0, 0));
	window->set_justification(k_justify_center);
	if (center_vertical)
		window->set_center_vertical();
	window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	return window;
}

// Never called.
t_text_window* t_combat_results_dialog::add_text_creature_select(std::string const& text, std::string const& name, i32 size,
                                                                 t_screen_point position, bool is_font_height)
{
	t_screen_rect        rect;
	t_cached_ptr<t_font> font;
	t_text_window*       window;
	t_bitmap_layer*      layer = m_bitmaps->find(name);

	rect = layer->get_rect();
	rect.left += position.x;
	rect.top += position.y;
	if (is_font_height)
		font = get_font(size);
	else
		font = get_font(rect.height() / size);
	window = new t_text_window(font, rect, this, text, t_pixel_24(0, 0, 0));
	window->set_justification(k_justify_center);
	window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	return window;
}

void t_combat_results_dialog::ok_clicked(t_button* button)
{
	close();
}

void t_combat_results_dialog::create_buttons()
{
	t_screen_rect       rect;
	t_help_block const& help = get_help_block("shared");
	t_button*           button;

	rect = m_bitmaps->find("ok_button")->get_rect();
	button = new t_button(g_ok_button.get(), rect.top_left(), this, "");
	button->set_click_handler(bound_handler(*this, &t_combat_results_dialog::ok_clicked));
	set_help(button, help, "ok");
	button->add_hotkey(t_key_event(k_key_enter));
}

static void set_creature(t_bitmap_layer_cache_window* window, t_abstract_creature const* creature, i32 size, bool as_living)
{
	t_cached_ptr<t_bitmap_layer> portrait;

	portrait = creature->get_portrait(size, as_living);
	window->set_bitmap(portrait, false);
	window->set_help_balloon_text(creature->get_name(false));
}

void t_combat_results_dialog::create_icons()
{
	t_screen_point               origin(0, 0);
	t_screen_rect                rect;
	t_bitmap_layer*              layer;
	t_window*                    window; // the parent keeps each of them
	t_bitmap_layer_cache_window* portrait;
	t_creature_select_window*    creatures;
	bool                         winner = false;
	i32                          i;

	if (defender_won(m_result))
		winner = true;
	layer = m_bitmaps->find("winner_portrait");
	portrait = new t_bitmap_layer_cache_window(t_cached_ptr<t_bitmap_layer>(), layer->get_rect().top_left(), this, false);
	if (m_leaders[winner] != NULL)
		set_creature(portrait, m_leaders[winner], k_large_portrait_size, true);
	layer = m_bitmaps->find("loser_portrait");
	portrait = new t_bitmap_layer_cache_window(t_cached_ptr<t_bitmap_layer>(), layer->get_rect().top_left(), this, false);
	if (m_leaders[!winner] != NULL)
		set_creature(portrait, m_leaders[!winner], k_large_portrait_size, true);
	layer = m_bitmaps->find("winner_frame");
	window = new t_bitmap_layer_window(layer, origin, this);
	layer = m_bitmaps->find("loser_frame");
	window = new t_bitmap_layer_window(layer, origin, this);
	layer = m_bitmaps->find("winner_rings");
	rect = layer->get_rect();
	origin.x = rect.left;
	origin.y = rect.top;
	creatures = new t_creature_select_window(origin, false, this);
	for (i = 0; i < t_creature_array::k_size; i++)
	{
		if (m_losses[winner][i].get_number() != 0)
			creatures->add(&m_losses[winner][i], true, true);
	}
	layer = m_bitmaps->find("loser_rings");
	rect = layer->get_rect();
	origin.x = rect.left;
	origin.y = rect.top;
	creatures = new t_creature_select_window(origin, false, this);
	for (i = 0; i < t_creature_array::k_size; i++)
	{
		if (m_losses[!winner][i].get_number() != 0)
			creatures->add(&m_losses[!winner][i], true, true);
	}
	layer = m_bitmaps->find("cut_scene_frame");
	origin.x = origin.y = 0;
	window = new t_bitmap_layer_window(layer, origin, this);
}

// Unused: the sounds.
static t_sound_cache k_win_sound("combat.win");
static t_sound_cache k_lose_sound("combat.lose");
static t_external_string const k_enemy_surrenders("enemy_surrenders.combat");
static t_external_string const k_enemy_retreats("enemy_retreats.combat");
static t_external_string const k_enemy_captures_town("enemy_captures_town.combat"); // Unused
static t_external_string const k_enemy_heroes_gate("enemy_heroes_gate.combat");
static t_external_string const k_player_won_battle("player_won_battle.combat");
static t_external_string const k_player_surrenders("player_surrenders.combat");
static t_external_string const k_player_retreats("player_retreats.combat");
static t_external_string const k_one_hero_retreats("one_hero_retreats.combat");
static t_external_string const k_player_loses_battle("player_loses_battle.combat");
static t_external_string const k_player_heroes_gate("player_heroes_gate.combat");
static t_external_string const k_both_died("both_died.combat");
static t_external_string const k_victorious("victorious.combat");
static t_external_string const k_defeated("defeated.combat");
static t_external_string const k_creatures_lost_victor("creatures_lost_victor.combat");
static t_external_string const k_creatures_lost_loser("creatures_lost_loser.combat");

static std::string format_hero_list(t_creature_array const& army, std::string const& single, std::string const& several)
{
	i32                     count = 0;
	t_hero_keyword_replacer replacer;

	for (i32 i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero const* hero = army[i].get_hero();

		if (hero == NULL)
			continue;
		count++;
		replacer.add_hero(hero);
	}
	if (count == 0)
		return replace_keywords(single, "%hero_name", k_the_army);
	if (count == 1)
		return replacer(single);
	return replacer(several);
}

// Retail bug: the text for an enemy who surrenders is that for one who retreats,
// and nothing reads k_enemy_surrenders.
void t_combat_results_dialog::create_text(t_combat_escape_data const& escape_data)
{
	std::string               text;
	std::string               victor_text;
	t_screen_point            position(0, 0);
	t_screen_rect             rect;
	t_bitmap_layer*           layer = NULL;
	bool                      won;
	t_combat_cinematic_result cinematic;
	// Ours, not proven.
	i32                       i;

	layer = m_bitmaps->find("cut_scene");
	rect = layer->get_rect();
	position.x = rect.left;
	position.y = rect.top;
	if (!m_is_defender)
		won = attacker_won(m_result);
	else
		won = defender_won(m_result);

	std::string town_name;

	victor_text = k_victorious;
	switch (m_result)
	{
		case k_combat_result_attacker_retreated:
		case k_combat_result_defender_retreated:
			if (won)
			{
				text = k_enemy_retreats;
				cinematic = k_cinematic_win_battle;
			}
			else
			{
				text = format_hero_list(*m_armies[m_is_defender], k_one_hero_retreats, k_player_retreats);
				town_name = escape_data.town_names[k_town_for_retreat + m_is_defender];
				text = replace_keywords(text, "%town_name", town_name);
				cinematic = k_cinematic_retreat;
			}
			break;

		case k_combat_result_attacker_used_town_gate:
		case k_combat_result_defender_used_town_gate:
			if (won)
			{
				text = k_enemy_heroes_gate;
				cinematic = k_cinematic_win_battle;
			}
			else
			{
				text = format_hero_list(*m_armies[m_is_defender], k_player_heroes_gate, k_player_heroes_gate);
				town_name = escape_data.town_names[k_town_for_gate + m_is_defender];
				text = replace_keywords(text, "%town_name", town_name);
				cinematic = k_cinematic_town_portal;
			}
			break;

		case k_combat_result_attacker_surrendered:
		case k_combat_result_defender_surrendered:
			if (won)
			{
#if HOMM4_FIX_BUGS
				text = k_enemy_surrenders;
#else
				text = k_enemy_retreats;
#endif
				cinematic = k_cinematic_win_battle;
			}
			else
			{
				town_name = escape_data.town_names[k_town_for_surrender + m_is_defender];
				text = replace_keywords(k_player_surrenders, "%town_name", town_name);
				cinematic = k_cinematic_surrender;
			}
			break;

		case k_combat_result_attacker_defeated:
		case k_combat_result_defender_defeated:
			if (won)
			{
				text = k_player_won_battle;
				cinematic = k_cinematic_win_battle;
			}
			else
			{
				text = k_player_loses_battle;
				cinematic = k_cinematic_lose_battle;
			}
			break;

		case k_combat_result_both_lost:
			text = k_both_died;
			victor_text = k_defeated;
			cinematic = k_cinematic_both_lost;
			break;

		default:
			assert(false);
			return;
	}
	if (m_in_town)
	{
		// The film shows what becomes of the town, not of the player: a beaten attacker sees the
		// defense, too, and so do both if nobody is left.
		if (attacker_won(m_result))
			cinematic = k_cinematic_capture_town;
		else
			cinematic = k_cinematic_defend_town;
	}
	add_text(text, "combat_results_text", 20, true, true);
	add_text(victor_text, "victor", 1, false, false);
	add_text(k_defeated, "defeated", 1, false, false);
	add_text(k_creatures_lost_victor, "victor_losses", 1, false, false);
	add_text(k_creatures_lost_loser, "defeated_losses", 1, false, false);
	play_combat_results_bink_file(cinematic, this, position, true);
}

static t_external_string const k_combat_results_title("combat_results_title.combat");

void t_combat_results_dialog::initialize(t_combat_escape_data const& escape_data)
{
	m_bitmaps = k_bitmaps.get();
	m_creature_bitmaps = k_creature_select_bitmaps.get();

	t_screen_point  origin(0, 0);
	t_bitmap_layer* layer = m_bitmaps->find("background");
	t_screen_rect   rect = layer->get_rect();

	set_bitmap(layer, false);
	rect += t_screen_point((get_parent()->get_width() - rect.width()) / 2, (get_parent()->get_height() - rect.height()) / 2);
	move(rect);
	set_drop_shadow(true);

	std::string text;

	layer = m_bitmaps->find("title");
	rect = layer->get_rect();
	m_title = new t_text_window(get_font(rect.height()), rect, this, k_combat_results_title, t_pixel_24(0, 0, 0));
	m_title->set_center_horizontal();
	m_title->set_center_vertical();
	m_title->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	create_text(escape_data);
	create_icons();
	create_buttons();
}
