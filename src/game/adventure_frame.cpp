#include "precompiled.h"

#include "adventure_frame.h"
// Evidence: with the header of its listeners read this early dig() has the code of Complete and of
// the Chinese edition. At its place in the alphabet two values change places.
#include "adventure_frame_listener.h"

#include <algorithm>
#include <assert.h>
#include <fstream>
#include <stdio.h>
// The network messages of the debug build are written through a strstreambuf. The game does not use
// it any more, but the place of the constructor of streambuf shows that it still reads the header.
#include <strstream>

#include "adventure_ai.h"
#include "adventure_event_playback_base.h"
#include "adventure_events_playback.h"
#include "adventure_map.h"
#include "adventure_map_window.h"
#include "adventure_path_finder.h"
#include "adventure_sounds.h"
#include "animated_window.h"
#include "animation_cache.h"
#include "army.h"
#include "army_dialog.h"
#include "army_list_window.h"
#include "army_mover.h"
#include "artifact.h"
#include "basic_dialog.h"
#include "bink_window.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "button.h"
#include "button_cache.h"
#include "cached_grail_data_source.h"
#include "caravan.h"
#include "chat_window.h"
#include "cheat_commands.h"
#include "compressed_filter.h"
#include "creature_array_window.h"
#include "creature_detail_display.h"
#include "creature_traits.h"
#include "day_scroll_window.h"
#include "default_artifacts.h"
#include "dialog_booty.h"
#include "dialog_campaign_score.h"
#include "dialog_campaign_selection.h"
#include "dialog_caravan_view.h"
#include "dialog_cheat.h"
#include "dialog_full_army.h"
#include "dialog_kingdom_trade.h"
#include "dialog_marketplace.h"
#include "dialog_necromancy.h"
#include "dialog_save_game.h"
#include "dialog_score.h"
#include "dialog_view_world.h"
#include "diff.h"
#include "direction.h"
#include "drag_creature.h"
#include "dump_entire_map_image.h"
#include "elements_of.h"
#include "enemy_charm_result.h"
#include "enum_operators.h"
#include "expansion_version.h"
#include "external_string.h"
#include "flag_guard.h"
#include "format_string.h"
#include "function_handler.h"
#include "game_application.h"
#include "gateway_base.h"
#include "hero.h"
#include "hero_messages.h"
#include "installed_expansion.h"
#include "interface_help.h"
#include "key_event.h"
#include "keyword_replacer.h"
#include "kingdom_overview_window.h"
#include "main_menu.h"
#include "main_window.h"
#include "map_level.h"
#include "memory_manager.h"
#include "memory_window.h"
#include "menu_commands.h"
#include "mini_map_window.h"
#include "mouse_event.h"
#include "music.h"
#include "network_combat.h"
#include "network_event_playback.h"
#include "network_manager.h"
#include "network_message.h"
#include "obelisk_reward.h"
#include "options.h"
#include "options_dialog.h"
#include "pixel_24.h"
#include "player.h"
#include "player_color.h"
#include "player_info_hider.h"
#include "player_scroll_window.h"
#include "profile.h"
#include "progress_bar_dialog.h"
#include "puzzle_window.h"
#include "quest_log_window.h"
#include "random.h"
#include "replace_keywords.h"
#include "report_combat_results.h"
#include "run_combat.h"
#include "saved_combat.h"
#include "saved_game_header.h"
#include "scenario_info_window.h"
#include "score_computer.h"
#include "screen_resolution.h"
#include "scroll_menu.h"
#include "scrollbar.h"
// Nothing here names a shroud remover.
//
// Evidence: bitset::set and test of the players stand where a function that is no template calls
// them directly, as this header does; here every use goes through operator[].
#include "shroud_removers.h"
#include "simple_dialog.h"
#include "skill_choice_dialog.h"
#include "skill_properties.h"
#include "sound.h"
#include "sound_configurations.h"
#include "spellbook_window.h"
#include "standard_fonts.h"
#include "stationary_adventure_object.h"
#include "streambuf_operators.h"
#include "text_window.h"
#include "thieves_guild_window.h"
#include "town.h"
#include "town_list.h"
#include "town_list_window.h"
#include "town_window.h"
#include "turn_duration_timer.h"
#include "windows_game.h"

#include "debug_message.h"

extern t_animation_cache g_sample_cursor;

// Dead in retail (never read).
DATA_AT(0x00a992a8)
static std::string const k_no_text;

DATA_AT(0x00a992a0)
static t_bitmap_group_cache g_adventure_interface_800("adventure.0800");
DATA_AT(0x00a99298)
static t_bitmap_group_cache g_adventure_interface_1024("adventure.1024");
DATA_AT(0x00a99290)
static t_bitmap_group_cache g_adventure_interface_1280("adventure.1280");
DATA_AT(0x00a99288)
static t_bitmap_group_cache const k_scroll_cursor("cursor.scroll");
DATA_AT(0x00a99278)
static t_button_cache g_system_menu_button("button.system_menu");
DATA_AT(0x00a99268)
static t_button_cache g_game_menu_button("button.game_menu");
DATA_AT(0x00a99258)
static t_button_cache const k_move_army_button("button.move_army");
DATA_AT(0x00a99248)
static t_button_cache const k_next_army_button("button.next_army"); // Dead in retail (never read)
DATA_AT(0x00a99238)
static t_button_cache const k_overview_button("button.overview");
DATA_AT(0x00a99228)
static t_button_cache const k_spell_button("button.spell");
t_button_cache              g_surface_button("button.surface");
t_button_cache              g_underground_button("button.underground");
DATA_AT(0x00a991f8)
static t_button_cache g_end_turn_button("button.end_turn");
DATA_AT(0x00a991e8)
static t_button_cache const k_army_list_button("button.army_list"); // Dead in retail (never read)
DATA_AT(0x00a991d8)
static t_button_cache const k_town_list_button("button.town_list"); // Dead in retail (never read)
DATA_AT(0x00a991c8)
static t_button_cache const k_dig_button("button.dig"); // Dead in retail (never read)
DATA_AT(0x00a991b8)
static t_button_cache const k_find_army_button("button.find_army"); // Dead in retail (never read)
DATA_AT(0x00a991a8)
static t_button_cache const k_quest_log_button("button.quest_log"); // Dead in retail (never read)
// Dead in retail (never read).
DATA_AT(0x00a99198)
static t_button_cache const k_view_puzzle_button("button.view_puzzle");
DATA_AT(0x00a99188)
static t_button_cache const k_caravan_button("button.caravan"); // Dead in retail (never read)
DATA_AT(0x00a99178)
static t_button_cache const k_marketplace_button("button.marketplace");
DATA_AT(0x00a99168)
static t_button_cache const k_next_town_button("button.next_town"); // Dead in retail (never read)
// Dead in retail (never read).
DATA_AT(0x00a99158)
static t_button_cache const k_replay_turn_button("button.replay_turn");
// Dead in retail (never read).
DATA_AT(0x00a99148)
static t_button_cache const k_kingdom_trade_button("button.kingdom_trade");
DATA_AT(0x00a99138)
static t_button_cache const k_view_world_button("button.view_world"); // Dead in retail (never read)
// Dead in retail (never read).
DATA_AT(0x00a99128)
static t_button_cache const k_thieves_guild_button("button.thieves_guild");
DATA_AT(0x00a99110)
extern t_external_string const k_text_save("save.dialog");
DATA_AT(0x00a990f8)
extern t_external_string const k_text_cancel_quit("cancel");
DATA_AT(0x00a990e0)
extern t_external_string const k_text_quit_button("quit");
DATA_AT(0x00a990c8)
static t_external_string const k_text_game_menu("game_menu"); // Dead in retail (never read)
DATA_AT(0x00a990b0)
static t_external_string const k_text_system_menu("system_menu"); // Dead in retail (never read)
// The help texts of six buttons, each named after its button: k_spell_button, k_spell_help.
//
// Evidence: where the programs that were built without a precompiled header have these six
// variables, a name decides the place, and these names give the places; with k_text_ in front
// and the whole key none of the six does.
//
// Dead in retail (never read).
DATA_AT(0x00a99098)
static t_external_string const k_move_army_help("move_army.adventure_frame");
// Dead in retail (never read).
DATA_AT(0x00a99080)
static t_external_string const k_next_army_help("next_army.adventure_frame");
// Dead in retail (never read).
DATA_AT(0x00a99068)
static t_external_string const k_overview_help("overview.adventure_frame");
// Dead in retail (never read).
DATA_AT(0x00a99050)
static t_external_string const k_spell_help("cast_spell.adventure_frame");
// Dead in retail (never read).
DATA_AT(0x00a99038)
static t_external_string const k_surface_help("view_surface.adventure_frame");
// Dead in retail (never read).
DATA_AT(0x00a99020)
static t_external_string const k_underground_help("view_underground.adventure_frame");
DATA_AT(0x00a99008)
static t_external_string const k_text_player_turn("player_turn.adventure_frame");
DATA_AT(0x00a98ff0)
static t_external_string const k_new_month_message("new_month.message");
DATA_AT(0x00a98fd8)
static t_external_string const k_new_month_title("new_month.title");
// Dead in retail (never read).
DATA_AT(0x00a98fc8)
static t_animation_cache g_animated_cursor("sample_animated_cursor");
// The hourglass that turns when the turn ends.
//
// Evidence: the name fits the place of the variable in the programs without a precompiled
// header (3 of 1,024 places), beside g_end_turn_button and end_turn_animation_finished.
DATA_AT(0x00a98fb8)
static t_animation_cache g_end_turn_animation("hourglass.flip");
// Dead in retail (never read).
DATA_AT(0x00a98fa0)
static t_external_string const k_text_army_list("army_list.adventure_frame");
// Dead in retail (never read).
DATA_AT(0x00a98f88)
static t_external_string const k_text_town_list("town_list.adventure_frame");
DATA_AT(0x00a98f70)
static t_external_string const k_text_multiplayer_dropped_player_non_host("multiplayer_dropped_player_non_host");
DATA_AT(0x00a98f58)
static t_external_string const k_text_multiplayer_dropped_player_host("multiplayer_dropped_player_host");
DATA_AT(0x00a98f50)
static t_bitmap_group_cache g_win_lose_window_1024("dialog.win_lose.epilogue_1024");
DATA_AT(0x00a98f48)
static t_bitmap_group_cache g_win_lose_window_1280("dialog.win_lose.epilogue_1280");
DATA_AT(0x00a98f30)
static t_external_string const k_text_movement_left("movement_left.misc");
DATA_AT(0x00a98f18)
static t_external_string const k_player_eliminated("eliminated.adventure_map");

namespace
{
	// The keys of the commands of the adventure map. Each is the first character of a text of the
	// game, so a translation can change it. New scenario, new campaign, load, save, options,
	// quit, restart and the main menu want Alt held; the others are plain keys.
	DATA_AT(0x00a98f00)
	t_external_string const k_hot_key_new_scenario("new_scenario.hot_keys");
	DATA_AT(0x00a98ee8)
	t_external_string const k_hot_key_new_campaign("new_campaign.hot_keys");
	DATA_AT(0x00a98ed0)
	t_external_string const k_hot_key_load_game("load_game.hot_keys");
	DATA_AT(0x00a98eb8)
	t_external_string const k_hot_key_save_game("save_game.hot_keys");
	DATA_AT(0x00a98ea0)
	t_external_string const k_hot_key_quit("quit.hot_keys");
	DATA_AT(0x00a98e88)
	t_external_string const k_hot_key_options("options.hot_keys");
	DATA_AT(0x00a98e70)
	t_external_string const k_hot_key_marketplace("marketplace.hot_keys");
	DATA_AT(0x00a98e58)
	t_external_string const k_hot_key_thieves_guild("thieves_guild.hot_keys");
	DATA_AT(0x00a98e40)
	t_external_string const k_hot_key_kingdom_trade("kingdom_trade.hot_keys");
	DATA_AT(0x00a98e28)
	t_external_string const k_hot_key_dig("dig.hot_keys");
	DATA_AT(0x00a98e10)
	t_external_string const k_hot_key_view_world("view_world.hot_keys");
	DATA_AT(0x00a98df8)
	t_external_string const k_hot_key_replay_turn("replay_turn.hot_keys");
	DATA_AT(0x00a98de0)
	t_external_string const k_hot_key_restart_game("restart_game.hot_keys");
	DATA_AT(0x00a98dc8)
	t_external_string const k_hot_key_scenario_info("scenario_info.hot_keys");
	DATA_AT(0x00a98db0)
	t_external_string const k_hot_key_view_caravan("view_caravan.hot_keys");
	DATA_AT(0x00a98d98)
	t_external_string const k_hot_key_main_menu("main_menu.hot_keys");
	DATA_AT(0x00a98d80)
	t_external_string const k_hot_key_overview("overview.hot_keys");
	DATA_AT(0x00a98d68)
	t_external_string const k_hot_key_under_over("under_over.hot_keys");
	DATA_AT(0x00a98d50)
	t_external_string const k_hot_key_end_turn("end_turn.hot_keys");
	DATA_AT(0x00a98d38)
	t_external_string const k_hot_key_cast_spell("cast_spell.hot_keys");
	DATA_AT(0x00a98d20)
	t_external_string const k_hot_key_wake_army("wake_army.hot_keys");
	DATA_AT(0x00a98d08)
	t_external_string const k_hot_key_sleep_army("sleep_army.hot_keys");
	DATA_AT(0x00a98cf0)
	t_external_string const k_hot_key_puzzle("puzzle.hot_keys");
	DATA_AT(0x00a98cd8)
	t_external_string const k_hot_key_next_hero("next_hero.hot_keys");
	DATA_AT(0x00a98cc0)
	t_external_string const k_hot_key_next_town("next_town.hot_keys");
	DATA_AT(0x00a98ca8)
	t_external_string const k_hot_key_quest_log("quest_log.hot_keys");
	DATA_AT(0x00a98c90)
	t_external_string const k_text_army_wake("army_wake.misc");
	DATA_AT(0x00a98c78)
	t_external_string const k_text_army_sleep("army_sleep.misc");

	DATA_AT(0x00a98c70)
	t_counted_ptr<t_basic_dialog> g_quit_dialog;

	VA(0x004a31c0, 0xa5)
	void set_visible_materials(t_material_display& display, bool only_gold)
	{
		if (only_gold)
		{
			display.set_material_visible(k_gold, true);
			display.set_material_visible(k_wood, false);
			display.set_material_visible(k_ore, false);
			display.set_material_visible(k_crystal, false);
			display.set_material_visible(k_sulfur, false);
			display.set_material_visible(k_mercury, false);
			display.set_material_visible(k_gems, false);
		}
		else
		{
			display.set_material_visible(k_gold, true);
			display.set_material_visible(k_wood, true);
			display.set_material_visible(k_ore, true);
			display.set_material_visible(k_crystal, true);
			display.set_material_visible(k_sulfur, true);
			display.set_material_visible(k_mercury, true);
			display.set_material_visible(k_gems, true);
		}
	}

	DATA_AT(0x00a98c6c)
	t_counted_ptr<t_dialog_cheat> g_cheats_window;

	// Evidence: its place in .bss, in front of the flags of force_end_turn and process_messages.
	DATA_AT(0x00a992c8)
	bool g_enter_down_was_pressed = false;

	VA(0x004a32a0, 0xed)
	int get_local_player_number(t_counted_ptr<t_adventure_map> map)
	{
		unsigned long player_id = get_network_manager()->get_local_player_id();
		int           count = map->get_player_count();
		int           result = k_no_player_number;

		for (int i = 0; i < count; i++)
		{
			if (map->get_player(i).get_network_id() == player_id)
			{
				result = i;
				break;
			}
		}
		return result;
	}

	VA(0x004a3390, 0xbe)
	int get_next_human_player(t_counted_ptr<t_adventure_map> map, int player_number)
	{
		int result = player_number;
		int count = map->get_player_count();

		while (true)
		{
			result = (result + 1) % count;

			t_player const& player = map->get_player(result);

			if (!player.is_eliminated() && !player.is_computer())
				break;
			if (result == player_number)
			{
				result = k_no_player_number;
				break;
			}
		}
		return result;
	}
}

// The mouse scrolls the map when it is no further than this from the border of the window.
int const k_scroll_border = 20;

namespace
{
	struct t_bink_info
	{
		char const* name;
		char const* loop_name;
		bool        loops;
	};
}

t_bink_window& t_win_lose_window::get_bink_window() const
{
	return *m_bink_window;
}

VA(0x004a3450, 0x1ff)
t_win_lose_window::t_win_lose_window(t_window* parent, t_handler handler)
	: t_window(parent->get_client_rect(), k_invisible, parent), m_handler(handler), m_ended(false)
{
	m_bink_window = NULL;
	m_input_handler.reset(new t_override_input);

	t_handler cancel_handler = bound_handler(*this, &t_win_lose_window::cancel);

	m_input_handler->set_input_handler(cancel_handler);
	switch (parent->get_width())
	{
	case k_medium_resolution_width:
		m_bink_pos.x = 112;
		m_bink_pos.y = 84;
		break;
	case k_high_resolution_width:
		m_bink_pos.x = 240;
		m_bink_pos.y = 212;
		break;
	default:
		m_bink_pos.x = 0;
		m_bink_pos.y = 0;
	}
}

VA(0x004a3710, 0x4f)
void t_win_lose_window::cancel()
{
	if (!m_ended)
	{
		m_ended = true;
		m_input_handler.reset();
		m_handler();
	}
}

VA(0x004a3760, 0x51)
void t_win_lose_window::end(t_window* window)
{
	cancel();
}

// Dead in retail (never used): nothing names it, and what it was for is not known. The name is
// ours.
//
// Evidence: it stands in .data directly in front of bink_info_array. It came with the first add-on;
// the debug build and version 1 do not have it, and no version reads it.
DATA_AT(0x00a50f68)
int g_unused_two = 2;

namespace
{
	DATA_AT(0x00a50f70)
	t_bink_info bink_info_array[] = {
		{ "", "lose_game", false },
		{ "", "win_game", false },
	};
}

VA(0x004a37c0, 0x58f)
void t_win_lose_window::init_bink(t_game_over_result result, t_window* parent, t_screen_point point, bool with_first_movie)
{
	std::string name;
	std::string loop_name;

	if (with_first_movie)
		name = bink_info_array[result].name;
	loop_name = bink_info_array[result].loop_name;
	m_bink_window = new t_bink_window(point, name, loop_name, parent, k_full_volume, bink_info_array[result].loops, false, 0);

	t_cached_ptr<t_bitmap_group> bitmaps;
	t_bitmap_layer const*        layer;
	t_window*                    window; // the parent keeps each of them
	t_screen_point               position;
	// Dead in retail (never used): the debug build makes one more object of this size here and
	// stores a byte.
	t_screen_point               offset;
	bool                         has_bitmaps = false;
	t_handler_1<t_window*>       handler = bound_handler(*this, &t_win_lose_window::end);

	m_bink_window->set_end_handler(handler);
	switch (parent->get_width())
	{
	case k_medium_resolution_width:
		bitmaps = g_win_lose_window_1024.get();
		break;
	case k_high_resolution_width:
		bitmaps = g_win_lose_window_1280.get();
		break;
	default:
		return;
	}

	layer = bitmaps->find("top");
	window = new t_bitmap_layer_window(layer, position, this);
	layer = bitmaps->find("left");
	window = new t_bitmap_layer_window(layer, position, this);
	layer = bitmaps->find("bottom");
	window = new t_bitmap_layer_window(layer, position, this);
	layer = bitmaps->find("right");
	window = new t_bitmap_layer_window(layer, position, this);
}

VA(0x004a3dd0, 0x758)
t_adventure_frame::t_adventure_frame(t_adventure_map* map, t_window* parent)
	: t_window(k_opaque, parent), t_idle_processor(0, 50)
{
	m_removed_cheat_menu = false;
	m_enabled_shroud = false;
	m_send_full_update = false;
	m_team_view = k_team_view_nothing;
	m_map = map;
	m_normal_map = NULL;
	m_replay_map = NULL;
	m_can_scroll = true;
	m_selected_army = NULL;
	m_selected_town = NULL;
	m_scroll_step = 25;
	m_mouse_scrolls = false;
	m_keys_scroll = false;
	m_key_scroll_direction = k_direction_count;
	m_mouse_scroll_direction = k_direction_count;
	m_border_distance = 0;
	m_army_window = NULL;
	m_is_replaying = false;
	m_in_combat = false;
	m_path_finder = NULL;
	m_end_turn_animation = g_end_turn_animation.get();
	m_updates_held = false;
	m_pending_update = false;
	m_is_out_of_game.reset();
	if (map->is_network())
	{
		if (show_cheat_menus())
		{
			load_menu_without_cheats();
			set_show_cheat_menus(false);
			m_removed_cheat_menu = true;
		}
		if (!get_enable_shroud())
		{
			set_enable_shroud(true);
			reset_pathfinder();
			m_enabled_shroud = true;
		}
	}
	get_network_manager()->add_message_processor(this);
	move_memory_window_to_front();
	set_resolution(parent->get_width());
	init(parent->get_client_rect());
	m_scroll_cursor.create(k_scroll_cursor.get());
	m_sample_cursor = new t_mouse_window(t_screen_point(0, 0));
	// Chosen for the match, not proven: the debug build keeps the answer of this new in a local
	// of 4 bytes that nothing reads; the name is ours.
	t_animated_window* animation =
		new t_animated_window(g_sample_cursor.get(), t_screen_point(0, 0), k_normal_animation_speed, m_sample_cursor);

	set_cursor(m_sample_cursor);
	suspend_idle_processing();
}

VA(0x004a48d0, 0x6a5)
t_adventure_frame::~t_adventure_frame()
{
	call_listeners(&t_adventure_frame_listener::on_frame_closed);
	if (m_map_window != NULL)
		m_map_window->set_frame(NULL);
	if (g_cheats_window != NULL)
	{
		if (g_cheats_window->is_open())
			g_cheats_window->close();
		g_cheats_window = NULL;
	}
	get_network_manager()->remove_message_processor(this);
	if (m_removed_cheat_menu)
	{
		load_cheat_menu();
		set_show_cheat_menus(true);
		disable_newer_creature_cheats();
	}
	if (m_enabled_shroud)
		set_enable_shroud(false);
}

DATA_AT(0x00a98c58)
static t_external_string const k_text_new_scenario("new_scenario");
DATA_AT(0x00a98c40)
static t_external_string const k_text_new_campaign("new_campaign");
DATA_AT(0x00a98c28)
static t_external_string const k_text_load_game("load_game");
DATA_AT(0x00a98c10)
static t_external_string const k_text_save_game("save_game");
DATA_AT(0x00a98bf8)
static t_external_string const k_text_retire("menu_option_retire");
DATA_AT(0x00a98be0)
static t_external_string const k_text_restart_game("restart_game");
DATA_AT(0x00a98bc8)
static t_external_string const k_text_main_menu("main_menu");
DATA_AT(0x00a98bb0)
static t_external_string const k_text_options("options");
DATA_AT(0x00a98b98)
extern t_external_string const k_text_quit("quit");

// Dead in retail (never called).
void t_adventure_frame::add_to_non_permanent_windows_list(t_counted_ptr<t_window> window)
{
	m_non_permanent_windows.push_back(window);
}

VA(0x004a5910, 0x55)
void t_adventure_frame::materials_cheat()
{
	m_map->add_free_materials();
	update_funds();
}

VA(0x004a5970, 0x17)
void t_adventure_frame::resize_view(t_screen_rect const& rect)
{
	if (m_mini_map_window != NULL)
		m_mini_map_window->resize_view(rect);
}

VA(0x004a5990, 0xd7)
void t_adventure_frame::set_team_view()
{
	assert(m_map != NULL);
	if (get_enable_shroud())
	{
		int player_number = m_map->get_local_player_number();

		if (player_number >= 0 && player_number < m_map->get_player_count())
			set_team_view(m_map->get_player(player_number).get_team());
	}
}

VA(0x004a5a70, 0x54)
void t_adventure_frame::set_team_view(int team)
{
	if (team == m_team_view || (!get_enable_shroud() && team >= 0))
		return;
	if (m_mini_map_window != NULL)
		m_mini_map_window->set_team_view(team);
	if (m_map_window != NULL)
		m_map_window->set_team_view(team);
	m_team_view = team;
}

VA(0x004a5ad0, 0x7)
int t_adventure_frame::get_team_view() const
{
	return m_team_view;
}

VA(0x004a5ae0, 0xaaa)
void t_adventure_frame::system_menu(t_button* button)
{
	if (!m_map_window->halt_movement())
		return;
	m_map_window->clear_spell_targeter();

	t_scroll_menu* menu = new t_scroll_menu(this);
	bool           is_single_computer = !get_network_manager()->is_active();

	if (is_single_computer)
	{
		menu->add_item(k_text_new_scenario, bound_handler(*this, &t_adventure_frame::new_scenario));
		menu->add_item(k_text_new_campaign, bound_handler(*this, &t_adventure_frame::new_campaign));
	}
	menu->add_item(k_text_load_game, bound_handler(*this, &t_adventure_frame::load_game));
	menu->add_item(k_text_save_game, bound_handler(*this, &t_adventure_frame::save_handler));
	if (m_map->is_multiplayer())
		menu->add_item(k_text_retire, bound_handler(*this, &t_adventure_frame::retire));
	if (is_single_computer)
		menu->add_item(k_text_restart_game, bound_handler(*this, &t_adventure_frame::restart_game));
	menu->add_item(k_text_options, bound_handler(*this, &t_adventure_frame::options));
	menu->add_item(k_text_main_menu, bound_handler(*this, &t_adventure_frame::main_menu));
	menu->add_item(k_text_quit, bound_handler(*this, &t_adventure_frame::quit));
	if (show_cheat_menus())
	{
		menu->add_item("Free Materials", bound_handler(*this, &t_adventure_frame::materials_cheat));
		menu->add_item("Dump profile times", function_handler(dump_profile_markers));
		menu->add_item("Verify external strings", function_handler(verify_external_strings));
		if (m_selected_army != NULL)
			menu->add_item("Learn All Spells", bound_handler(*this, &t_adventure_frame::learn_spells_cheat));
	}
	menu->open(to_client(button->get_screen_rect()).top_left());
}

VA(0x004a6600, 0x3d)
void t_adventure_frame::reset_pathfinder()
{
	if (m_path_finder.get() != NULL)
		m_path_finder->clear();
	if (m_map.get() != NULL)
		m_map->reset_danger();
}

VA(0x004a6640, 0x8da)
void t_adventure_frame::initialize()
{
	if (get_network_manager()->is_active() && m_chat_processor == NULL)
		m_chat_processor = new t_chat_processor;
	enable_menu_item(k_menu_save_game, true);
	enable_menu_item(k_cheat_unlimited_movement, false);
	enable_menu_item(k_cheat_increase_level, false);
	enable_menu_item(k_cheat_learn_spells, false);
	enable_menu_item(k_cheat_gain_skill, false);

	t_saved_game_header header;

	header.version = get_saved_game_version();
	m_map->set_event_header(header);
	m_team_view = k_team_view_everything;
	m_selected_army = NULL;
	m_selected_town = NULL;

	t_player&       player = m_map->get_local_player();
	t_player const& current_player = m_map->get_current_player(); // Dead in retail (never read)

	m_materials.set_player(&player);
	m_gold.set_player(&player);
	m_town_list->set_map(*m_map);
	m_town_list->set_town_list(player.get_towns(), player.get_team());
	m_army_list->set_army_array(player.get_armies());
	m_path_finder = new t_adventure_path_finder(*m_map);
	set_resolution(get_parent()->get_width());
	if (m_map->get_current_player().is_local())
	{
		if (m_map->is_hotseat() && !m_map->is_network() && !m_map->is_replay_map())
		{
			t_player_info_hider hider(*this);

			ok_dialog(replace_keywords(k_text_player_turn, "%player_name", m_map->get_current_player().get_name()));
		}

		select_first_item();
		update();
		refresh_path();
		if (!m_map->is_replay_map())
		{
			if (m_map->get_turn_duration_index() != 0 && !m_map->get_current_player().is_computer())
				m_turn_duration_timer = new t_turn_duration_timer(this);
			else
				m_turn_duration_timer = NULL;
		}
	}
	else
	{
		t_player&            local_player = m_map->get_local_player();
		t_level_map_point_2d point;

		if (local_player.get_armies()->size() > 0)
			point = local_player.get_armies()->front()->get_position();
		else if (local_player.get_towns()->size() > 0)
			point = local_player.get_towns()->front()->get_position();

		t_screen_point position = m_map->get_screen_point(point);

		m_map_window->set_view_level(point.level);
		m_map_window->center_view(position);
		m_map->clear_selection();
	}
	set_view_level(m_map_window->get_view_level());
}

VA(0x004a6f20, 0x295)
void t_adventure_frame::start_new_game(t_counted_ptr<t_adventure_map> map)
{
	stop_music();
	m_map = map;
	initialize();
	update();
	if (get_network_manager()->is_active())
		net_send_full_update(k_all_network_players, true);
	m_map->get_ai().start_game();
	m_map->process_timed_events(this);
	if (map->is_game_over())
		return;
	update();
}

VA(0x004a71c0, 0x2ee)
void t_adventure_frame::start_network_game(t_counted_ptr<t_adventure_map> map)
{
	stop_music();
	m_map = map;
	initialize();
	update();
	m_map->get_ai().start_game();
	m_playback = new t_network_event_playback(m_map.get(), bound_handler(*this, &t_adventure_frame::network_playback_finished));
	m_playback->start();
	m_army_window->set_allow_drags(false);
	m_is_replaying = true;
	m_playback_is_paused = false;
	show_player_scroll_window();
	update();
}

VA(0x004a74b0, 0x1be)
void t_adventure_frame::new_scenario()
{
	assert(m_map_window);
	replay_turn_finish();
	if (!m_map_window->halt_movement())
		return;
	m_map_window->clear_spell_targeter();
	m_map_window->enable_animation(false);

	t_counted_ptr<t_adventure_map> map = read_new_game(this);

	if (map == NULL)
	{
		m_map_window->enable_animation(show_adventure_animations());
		return;
	}
	start_new_game(map);
}

DATA_AT(0x00a98b58)
extern t_external_string const k_text_new_campaigns[k_expansion_version_count] = {
	t_external_string("storm_new_campaign_original"),
	t_external_string("storm_new_campaign_storm"),
	t_external_string("new_campaign_x2"),
};

// Evidence: the loop has a variable of its own for the menu. With a single t_expansion_version for
// both the compiler makes another dig() behind this function.
VA(0x004a7870, 0x30b)
void t_adventure_frame::new_campaign()
{
	assert(m_map_window);
	replay_turn_finish();
	if (!m_map_window->halt_movement())
		return;
	m_map_window->clear_spell_targeter();

	int version = get_installed_expansion();

	if (version == k_original_game)
	{
		new_expansion_campaign(k_original_game);
		return;
	}

	t_scroll_menu* menu = new t_scroll_menu(this);

	for (; version >= 0; version--)
	{
		t_expansion_version expansion = static_cast<t_expansion_version>(version);

		if (are_campaigns_available(expansion))
			menu->add_item(k_text_new_campaigns[version],
			               add_argument(bound_handler(*this, &t_adventure_frame::new_expansion_campaign), expansion));
	}
	menu->open(get_mouse_position(this));
}

// Retail bug: who closes the choice of the campaign goes on with a map that stands still, until a
// town is opened, a combat ends or the options are confirmed. After a choice the map gets a new
// window, which moves by itself, so the second call belongs behind the block.
//
// Evidence: the debug build has this body in new_campaign, with the call inside the block as here;
// the menu of the campaigns and this function came later.
VA(0x004a7b80, 0xc3)
void t_adventure_frame::new_expansion_campaign(t_expansion_version version)
{
	m_map_window->enable_animation(false);

	t_counted_ptr<t_adventure_map> map;

	if (start_new_campaign(map, version))
	{
		m_map_window->enable_animation(show_adventure_animations());
		start_new_game(map);
	}
}

DATA_AT(0x00a98b40)
static t_external_string const k_text_retire_confirm_no_password("retire_confirm_no_password");
DATA_AT(0x00a98b28)
static t_external_string const k_text_retire_confirm_password("retire_confirm_password");
DATA_AT(0x00a98b10)
static t_external_string const k_text_retire_error_one_human("retire_error_one_human");

// The current player gives up and the computer takes the side over. Refused if no other human
// is left in the game. If the next human plays at another machine, the sides with the network
// id of the one who retires become computer players under the id of that machine and the turn
// is handed over; otherwise the next human takes the seat here, the computer plays the rest of
// the retired side's turn and the turn ends. If no other human plays at this machine, the game
// ends here and goes to the main menu.
VA(0x004a7f80, 0x56d)
void t_adventure_frame::retire()
{
	if (!can_act())
	{
		ok_dialog(get_cannot_act_text());
		return;
	}

	t_player& player = m_map->get_current_player();
	bool      has_other_human = false;
	bool      is_last_local_player = true;

	for (int i = 0; i < m_map->get_player_count(); i++)
	{
		if (i == m_map->get_current_player_number())
			continue;

		t_player const& other = m_map->get_player(i);

		if (other.is_computer() || other.is_eliminated())
			continue;
		has_other_human = true;
		if (other.is_local())
			is_last_local_player = false;
	}
	if (!has_other_human)
	{
		ok_dialog(k_text_retire_error_one_human);
		return;
	}

	std::string text;

	if (player.has_password())
		text = k_text_retire_confirm_password;
	else
		text = k_text_retire_confirm_no_password;
	if (!yes_no_dialog(text))
		return;

	t_counted_ptr<t_window> frame = this;
	t_player_info_hider     hider(*this);

	net_send_player_retired(m_map->get_current_player_number());
	player.set_to_computer();

	int       next_player_number = m_map->get_next_human_player();
	t_player& next_player = m_map->get_player(next_player_number);

	if (!next_player.is_local())
	{
		unsigned long player_id = player.get_network_id();

		for (int i = 0; i < m_map->get_player_count(); i++)
		{
			t_player& other = m_map->get_player(i);

			if (other.get_network_id() == player_id)
			{
				other.set_to_local_computer();
				other.set_network_player_id(next_player.get_network_id());
			}
		}

		net_handoff_turn(next_player.get_network_id(), false);
	}
	else
	{
		request_player(*m_map, &next_player, true);

		t_player& local_player = m_map->get_local_player();

		m_materials.set_player(&local_player);
		m_gold.set_player(&local_player);
		m_town_list->set_town_list(local_player.get_towns(), local_player.get_team());
		m_army_list->set_army_array(local_player.get_armies());
		m_map->get_ai().do_turn(this);
		do_end_turn(false);
	}
	if (is_last_local_player)
	{
		hider.release();
		m_map->set_game_over(true);
		main_menu();
	}
}

DATA_AT(0x00a98af8)
static t_external_string const k_text_confirm_restart("restart_game.misc");

VA(0x004a8600, 0x1c1)
void t_adventure_frame::restart_game()
{
	assert(m_map_window);
	if (!yes_no_dialog(k_text_confirm_restart))
		return;
	replay_turn_finish();
	if (!m_map_window->halt_movement())
		return;
	m_map_window->clear_spell_targeter();
	m_map_window->enable_animation(false);

	t_counted_ptr<t_adventure_map> map = read_restarted_game(this, m_map.get());

	if (map == NULL)
	{
		m_map_window->enable_animation(show_adventure_animations());
		return;
	}
	start_new_game(map);
}

// Retail bug: nobody asks here whether the game is one in the network. The others get this map at
// the end of the turn, also if it is one of other players, and then nobody of them has a turn
// again.
VA(0x004a87d0, 0x1d9)
void t_adventure_frame::load_game()
{
	assert(m_map_window);
	replay_turn_finish();
	if (!m_map_window->halt_movement())
		return;
	m_map_window->clear_spell_targeter();
	m_map_window->enable_animation(false);

	t_counted_ptr<t_adventure_map> map = read_saved_game(this);

	if (map == NULL)
	{
		m_map_window->enable_animation(show_adventure_animations());
		return;
	}

	t_counted_ptr<t_adventure_map> old_map = m_map;

	m_map = map;
	start_saved_game();
}

DATA_AT(0x00a98ae0)
static t_external_string const k_text_saved_game_launch_failed("saved_game_launch_failed.error");

VA(0x004a8ac0, 0x422)
void t_adventure_frame::start_saved_game()
{
	t_counted_ptr<t_window> frame = this;

	stop_music();
	initialize();
	m_day_window->new_day(m_map->get_day());
	if (m_map->get_saved_combat() != NULL)
	{
		if (!m_map->get_saved_combat()->launch(m_map.get(), this))
		{
			m_map->set_game_over(true);
			ok_dialog(k_text_saved_game_launch_failed);
			main_menu();
			return;
		}
	}
	if (m_map->is_game_over())
		return;
	if (!m_map->get_current_player().is_local())
	{
		m_playback = new t_network_event_playback(m_map.get(), bound_handler(*this, &t_adventure_frame::network_playback_finished));
		m_playback->start();
		m_army_window->set_allow_drags(false);
		m_is_replaying = true;
		m_playback_is_paused = false;
		show_player_scroll_window();
		update();
	}
	else
	{
		update();
		if (m_map->get_current_player().is_computer())
			do_end_turn(true);
	}
}

// Retail bug: net_map_delta asks whether the player whose turn it is belongs to the computer, this
// does not. The human who gets the map begins the turn of a computer player.
VA(0x004a8f10, 0x30c)
void t_adventure_frame::net_map_replace(t_counted_ptr<t_network_message> message)
{
	m_pending_messages.clear();
	m_playback = NULL;
	m_is_replaying = false;
	m_army_window->set_allow_drags(true);
	m_map_window->halt_movement();
	m_map_window->enable_animation(false);

	t_counted_ptr<t_adventure_map> map = read_network_game(this, get_network_manager()->get_local_player_id(), *message, m_map_image);

	if (map == NULL)
	{
		m_map_window->enable_animation(show_adventure_animations());
		return;
	}
	set_local_player(get_network_manager()->get_local_player_id(), map);
	m_map = map;
	initialize();
	if (m_map->get_current_player().is_local())
	{
		start_human_turn();
		autosave_game();
	}
	else
		show_player_scroll_window();
}

VA(0x004a9230, 0x54d)
void t_adventure_frame::net_map_delta(t_counted_ptr<t_network_message> message)
{
	t_owned_ptr<t_memory_buffer> new_image(new t_memory_buffer);
	int                          player_id = 0;

	*message >> player_id;

	int player_number = 0;
	int day = 0;

	*message >> player_number;
	*message >> day;
	apply_diff(m_map_image->get_buffer(), *new_image, *message);
	new_image->compact();
	new_image->reset_for_read();
	m_map_image.swap(new_image);
	if (player_id == get_network_manager()->get_local_player_id())
	{
		m_playback = NULL;
		m_is_replaying = false;
		m_army_window->set_allow_drags(true);
		m_map_window->halt_movement();

		t_progress_bar_dialog*         dialog = new t_progress_bar_dialog(this, "");
		t_counted_ptr<t_adventure_map> map;

		try
		{
			map = new t_adventure_map;
			if (!map->read(*m_map_image, dialog->get_handler(), NULL))
				map = NULL;
		}
		catch (...)
		{
			map = NULL;
		}
		dialog->close();
		if (map == NULL)
			return;
		set_local_player(get_network_manager()->get_local_player_id(), map);
		m_map = map;
		initialize();
		if (m_map->get_player(player_number).is_computer())
		{
			m_map->get_ai().do_turn(this);
			do_end_turn(false);
		}
		else
			start_human_turn();
		if (!m_map->is_game_over())
			autosave_game();
	}
	else
	{
		m_map->set_current_player(player_number);
		m_map->set_day(day);
		show_player_scroll_window();
	}
}

VA(0x004a9780, 0x544)
void t_adventure_frame::create_adventure_map_window()
{
	t_screen_rect         rect;
	t_help_block const&   help = get_help_block("adventure_map");
	t_bitmap_layer const* layer;

	layer = m_bitmaps->find("left");
	rect.left = layer->get_rect().right;
	layer = m_bitmaps->find("top");
	rect.top = layer->get_rect().bottom;
	layer = m_bitmaps->find("right");
	rect.right = layer->get_rect().left;
	layer = m_bitmaps->find("bottom");
	rect.bottom = layer->get_rect().top;
	m_map_window = new t_adventure_map_window(rect, this);
	m_map->attach(m_map_window);
	m_map_window->set_team_view(m_team_view);
	m_map_window->set_help_balloon_text("Adventure map");
	m_map_window->move_to_back();
	layer = m_bitmaps->find("mini_map");
	if (layer != NULL)
	{
		rect = layer->get_rect();
		rect -= to_client(m_right_window->get_screen_rect().top_left());
		m_mini_map_window = new t_mini_map_window(*m_map, rect, m_map_window, m_right_window, m_team_view);
		set_help(m_mini_map_window, help, "mini_map");
	}
}

VA(0x004a9cf0, 0x11)
t_adventure_map* t_adventure_frame::get_map() const
{
	return m_map.get();
}

VA(0x004a9d10, 0xc4)
void t_adventure_frame::move_selected_army(t_button* button)
{
	if (m_selected_army.get() != NULL && !get_map_window()->get_object_mover())
	{
		if (get_selected_army() == NULL)
			select_army(m_selected_army.get());
		start_army_moving(m_selected_army.get());
	}
	else
		m_map_window->halt_movement();
}

// Dead in retail (never read).
DATA_AT(0x00a98ac8)
static t_external_string const k_text_end_turn("end_turn.adventure_frame");

VA(0x004a9f10, 0x2e6)
t_button* t_adventure_frame::create_button(char const* name, t_button_cache const& cache, t_screen_point origin)
{
	t_screen_rect rect;
	std::string   layer_name = name;

	layer_name += "_button";

	t_bitmap_layer const* layer = m_bitmaps->find(layer_name);

	if (layer == NULL)
		return NULL;

	t_help_block const& help = get_help_block("adventure_map");

	rect = layer->get_rect();

	t_button* button = new t_button(cache.get(), rect.top_left() - origin, m_right_window, "");

	set_help(button, help, name);
	return button;
}

// The buttons of the right panel. Except for the system menu, each one stands where the frame's
// bitmaps have a layer of its name and is left out if they have none; the game menu button is
// made at "gold_background" and again at "game_menu_button". The surface button starts hidden,
// and the underground button is disabled on a map with one level. The hourglass, hidden at
// first, goes to the place of the end turn button, or of the last layer found if there is none.
VA(0x004aa200, 0x1a9d)
void t_adventure_frame::create_buttons()
{
	t_bitmap_layer const* layer;
	t_button*             button;
	t_screen_rect         rect;
	t_screen_point        origin;
	t_help_block const&   help = get_help_block("adventure_map");

	origin = to_client(m_right_window->get_screen_rect().top_left());
	rect = m_bitmaps->find("system_menu_button")->get_rect();
	button = new t_button(g_system_menu_button.get(), rect.top_left() - origin, m_right_window, "");
	set_help(button, help, "system_menu");
	button->set_click_handler(bound_handler(*this, &t_adventure_frame::system_menu));
	button->add_hotkey(t_key_event(k_hot_key_main_menu.c_str()[0], k_alt_modifier));
	layer = m_bitmaps->find("gold_background");
	if (layer != NULL)
	{
		rect = layer->get_rect();
		button = new t_button(g_game_menu_button.get(), rect.top_left() - origin, m_right_window, "");
		set_help(button, help, "game_menu");
		button->set_click_handler(bound_handler(*this, &t_adventure_frame::game_menu));
	}
	layer = m_bitmaps->find("game_menu_button");
	if (layer != NULL)
	{
		rect = layer->get_rect();
		button = new t_button(g_game_menu_button.get(), rect.top_left() - origin, m_right_window, "");
		set_help(button, help, "game_menu");
		button->set_click_handler(bound_handler(*this, &t_adventure_frame::game_menu));
	}
	layer = m_bitmaps->find("move_army_button");
	if (layer != NULL)
	{
		rect = layer->get_rect();
		m_move_army_button = new t_button(k_move_army_button.get(), rect.top_left() - origin, m_right_window, "");
		set_help(m_move_army_button, help, "move_army");
		m_move_army_button->set_click_handler(bound_handler(*this, &t_adventure_frame::move_selected_army));
	}
	layer = m_bitmaps->find("overview_button");
	if (layer != NULL)
	{
		rect = layer->get_rect();
		m_overview_button = new t_button(k_overview_button.get(), rect.top_left() - origin, m_right_window, "");
		set_help(m_overview_button, help, "kingdom_overview");
		m_overview_button->set_click_handler(bound_handler(*this, &t_adventure_frame::kingdom_overview_click));
		m_overview_button->add_hotkey(t_key_event(k_hot_key_overview.c_str()[0]));
	}

	t_handler_1<t_button*> handler;

	layer = m_bitmaps->find("spell_button");
	if (layer != NULL)
	{
		rect = layer->get_rect();
		m_spell_button = new t_button(k_spell_button.get(), rect.top_left() - origin, m_right_window, "");
		handler = bound_handler(*this, &t_adventure_frame::spellbook_click);
		m_spell_button->set_click_handler(handler);
		set_help(m_spell_button, help, "cast_spell");
		m_spell_button->add_hotkey(t_key_event(k_hot_key_cast_spell.c_str()[0]));
	}
	if (m_bitmaps->find("marketplace_button"))
	{
		m_marketplace_button = create_button("marketplace", k_marketplace_button, origin);
		if (m_marketplace_button)
			m_marketplace_button->set_click_handler(
				discard_argument<t_button*>(bound_handler(*this, &t_adventure_frame::marketplace)));
	}
	layer = m_bitmaps->find("surface_button");
	if (layer != NULL)
	{
		rect = layer->get_rect();
		m_surface_button = new t_button(g_surface_button.get(), rect.top_left() - origin, m_right_window, "");
		set_help(m_surface_button, help, "surface");
		m_surface_button->set_click_handler(bound_handler(*this, &t_adventure_frame::layer_view_click));
		m_surface_button->set_visible(false);
		m_surface_button->add_hotkey(t_key_event(k_hot_key_under_over.c_str()[0]));
	}
	layer = m_bitmaps->find("underground_button");
	if (layer != NULL)
	{
		rect = layer->get_rect();
		m_underground_button = new t_button(g_underground_button.get(), rect.top_left() - origin, m_right_window, "");
		set_help(m_underground_button, help, "underground");
		m_underground_button->set_click_handler(bound_handler(*this, &t_adventure_frame::layer_view_click));
		m_underground_button->add_hotkey(t_key_event(k_hot_key_under_over.c_str()[0]));
		if (m_map->get_num_levels() <= 1)
			m_underground_button->enable(false);
	}
	layer = m_bitmaps->find("end_turn");
	if (layer != NULL)
	{
		rect = layer->get_rect();
		m_end_turn_button = new t_button(g_end_turn_button.get(), rect.top_left() - origin, m_right_window, "");
		set_help(m_end_turn_button, help, "end_turn");
		m_end_turn_button->set_click_handler(bound_handler(*this, &t_adventure_frame::end_turn_click));
		m_end_turn_button->add_hotkey(t_key_event(k_hot_key_end_turn.c_str()[0]));
	}

	t_screen_rect  animation_rect = m_end_turn_animation->front()->get_rect();
	t_screen_point position = rect.top_left() - animation_rect.top_left() - origin;

	m_end_turn_animation_window = new t_animated_window(m_end_turn_animation, position, k_normal_animation_speed, m_right_window);
	m_end_turn_animation_window->set_visible(false);
	m_end_turn_animation_window->enable_animation(false);
	m_end_turn_animation_window->set_range(0, m_end_turn_animation->size(), false);
	m_end_turn_animation_window->set_end_handler(bound_handler(*this, &t_adventure_frame::end_turn_animation_finished));
}

DATA_AT(0x00a98ab0)
static t_external_string const k_text_dig_denied("dig_denied.dialog");
DATA_AT(0x00a98a98)
static t_external_string const k_text_dig_success("dig_success.dialog");
DATA_AT(0x00a98a80)
static t_external_string const k_text_dig_failed("dig_failed.dialog");
DATA_AT(0x00a98a68)
static t_external_string const k_text_dig_on_bridge("dig_on_bridge.dialog");

DATA_AT(0x00a50f88)
static char const* k_dig_holes[] = {
	"cracks-holes.hole01",
	"cracks-holes.hole02",
};

// Retail bug: only bridges are forbidden. A ship can dig, too, and loses the movement of the day.
//
// Retail bug: the list of the armies is not drawn anew and shows the old movement.
VA(0x004ac160, 0x7d0)
void t_adventure_frame::dig()
{
	if (!can_act())
	{
		ok_dialog(get_cannot_act_text(), true, "", true);
		return;
	}

	t_army* army = get_selected_army();

	if (army == NULL)
		return;

	t_adv_map_point position = army->get_position();

	if (position.on_bridge)
	{
		ok_dialog(k_text_dig_on_bridge, false);
		return;
	}

	if (army->get_movement() < army->get_max_movement())
	{
		t_counted_ptr<t_basic_dialog> dialog;

		dialog = new t_basic_dialog(NULL);
		dialog->set_text(k_text_dig_denied);
		dialog->add_ok_button();
		dialog->open();
		dialog->run_modal();
		return;
	}
	army->expend_all_movement();
	refresh_path();

	int                 number = random(2);
	t_adventure_object* hole = new t_stationary_adventure_object(k_dig_holes[number]);
	bool                found = false;

	hole->place(*m_map, position);
	for (t_obelisk_color color = k_obelisk_gold; color < k_obelisk_color_count; enum_incr(color))
	{
		t_level_map_point_2d artifact_position = m_map->get_obelisk_artifact_position(color);

		if (artifact_position == position)
		{
			std::vector<t_counted_ptr<t_obelisk_reward> > rewards = m_map->get_obelisk_reward_list(color);
			t_counted_ptr<t_basic_dialog>                 dialog;

			dialog = new t_basic_dialog(NULL);
			dialog->set_text(k_text_dig_success);
			for (int j = 0; j < rewards.size(); j++)
			{
				rewards[j]->give_reward(army);
				rewards[j]->add_to_basic_dialog(*dialog);
			}
			m_map->set_obelisk_artifact_position(color, t_level_map_point_2d(-1, -1, 0));
			m_map->set_obelisk_completed(color, true);
			dialog->add_ok_button();
			dialog->open();
			dialog->run_modal();
			found = true;
		}
	}
	update_funds();
	get_adventure_sound(k_adventure_sound_dig)->play(get_sound_volume());
	if (!found)
	{
		t_counted_ptr<t_basic_dialog> dialog;

		dialog = new t_basic_dialog(NULL);
		dialog->set_text(k_text_dig_failed);
		dialog->add_ok_button();
		dialog->open();
		dialog->run_modal();
	}
	if (!m_map->is_game_over())
	{
		t_counted_ptr<t_window> frame = this;

		m_map->process_continuous_events(this);
	}
}

// Retail bug: the key comes here also while the button is off, and nothing asks can_cast_spells().
// So a creature without spells gets an empty book.
VA(0x004ac930, 0x27a)
void t_adventure_frame::spellbook_click(t_button* button)
{
	if (!can_act())
	{
		ok_dialog(get_cannot_act_text(), true, "", true);
		return;
	}

	t_creature_array* army = get_selected_creatures();

	if (army == NULL)
		return;

	int slot = get_selected_creature_slot();

	if (slot < 0)
		return;

	t_counted_ptr<t_spellbook_window> window;

	if (!m_map_window->halt_movement())
		return;
	m_map_window->clear_spell_targeter();

	t_cached_grail_data_source grail_data(army->get_grail_data());

	window = new t_spellbook_window(&(*army)[slot], this, this, grail_data, t_spellbook_window::k_open_adventure_spells);
	if (window->run_modal() == t_spellbook_window::k_result_close)
		return;
	cast_adventure_spell(*army, slot, window->get_selected_spell(), NULL);
}

VA(0x004acbb0, 0x2160)
void t_adventure_frame::set_resolution(int resolution)
{
	std::list<t_counted_ptr<t_window> >::iterator i;

	for (i = m_non_permanent_windows.begin(); i != m_non_permanent_windows.end(); i++)
		(*i)->close();
	m_non_permanent_windows.clear();
	if (m_map_window != NULL)
	{
		m_map_window->close();
		m_map_window = NULL;
		if (m_map != NULL)
			m_map->attach(NULL);
	}
	if (m_mini_map_window != NULL)
	{
		m_mini_map_window->close();
		m_mini_map_window = NULL;
	}
	for (i = m_icons.begin(); i != m_icons.end(); i++)
		(*i)->close();

	// The windows that are open now go in front of those that are made here.
	t_window_list           windows;
	t_window_list::iterator child;

	for (child = get_children_begin(); child != get_children_end(); child++)
		windows.push_back(*child);
	switch (resolution)
	{
	case k_low_resolution_width:
		m_bitmaps = g_adventure_interface_800.get();
		break;
	case k_medium_resolution_width:
		m_bitmaps = g_adventure_interface_1024.get();
		break;
	case k_high_resolution_width:
		m_bitmaps = g_adventure_interface_1280.get();
		break;
	}

	t_screen_point        origin(0, 0);
	t_bitmap_layer const* resources_layer;
	t_bitmap_layer const* gold_layer;
	t_bitmap_layer const* right_layer;
	t_bitmap_layer const* layer;
	t_window*             window;

	if (resolution == k_low_resolution_width)
	{
		m_resources_bar = new t_button(origin, this);
		m_resources_bar->set_click_handler(bound_handler(*this, &t_adventure_frame::resources_bar_clicked));
		resources_layer = m_bitmaps->find("resources_background");
		window = new t_bitmap_layer_window(resources_layer, origin, m_resources_bar);
		m_resources_bar->set_released_image(window);
		m_resources_bar->set_visible(false);
		m_non_permanent_windows.push_back(m_resources_bar);
		m_gold_bar = new t_button(origin, this);
		m_gold_bar->set_click_handler(bound_handler(*this, &t_adventure_frame::gold_bar_clicked));
		gold_layer = m_bitmaps->find("gold_background");
		window = new t_bitmap_layer_window(gold_layer, origin, m_gold_bar);
		m_gold_bar->set_released_image(window);
		m_non_permanent_windows.push_back(m_gold_bar);
	}
	window = new t_bitmap_layer_window(m_bitmaps->find("top"), origin, this);
	m_non_permanent_windows.push_back(window);
	window = new t_bitmap_layer_window(m_bitmaps->find("top_border"), origin, this);
	m_non_permanent_windows.push_back(window);
	window = new t_bitmap_layer_window(m_bitmaps->find("left"), origin, this);
	m_non_permanent_windows.push_back(window);
	window = new t_bitmap_layer_window(m_bitmaps->find("left_border"), origin, this);
	m_non_permanent_windows.push_back(window);
	right_layer = m_bitmaps->find("right");
	m_right_window = new t_bitmap_layer_window(right_layer, origin, this);
	m_non_permanent_windows.push_back(m_right_window);
	window = new t_bitmap_layer_window(m_bitmaps->find("right_border"), origin, this);
	m_non_permanent_windows.push_back(window);
	window = new t_bitmap_layer_window(m_bitmaps->find("bottom"), origin, this);
	m_non_permanent_windows.push_back(window);
	window = new t_bitmap_layer_window(m_bitmaps->find("bottom_border"), origin, this);
	m_non_permanent_windows.push_back(window);
	create_adventure_map_window();

	// From here on origin is that of the right window, which is why the icons below are placed
	// with a point of their own.
	//
	// Evidence: the debug build has no second point: its frame is 8 bytes smaller, and the answer
	// of to_client is copied into the local that the head declares. The code of Complete is the
	// same with either, that of the Chinese edition is nearer with this one.
	origin = to_client(m_right_window->get_screen_rect().top_left());
	create_buttons();
	m_creature_details.create(m_bitmaps, m_right_window, origin, m_right_window, origin);

	t_help_block const& help = get_help_block("shared");

	if (resolution == k_high_resolution_width)
	{
		t_window* icon;

		icon = new t_bitmap_layer_window(m_bitmaps->find("health_icon"), t_screen_point(0, 0), this);
		set_help(icon, help, "hit_points");
		m_icons.push_back(icon);
		icon = new t_bitmap_layer_window(m_bitmaps->find("damage_icon"), t_screen_point(0, 0), this);
		set_help(icon, help, "damage");
		m_icons.push_back(icon);
		icon = new t_bitmap_layer_window(m_bitmaps->find("move_icon"), t_screen_point(0, 0), this);
		set_help(icon, help, "movement");
		m_icons.push_back(icon);
		icon = new t_bitmap_layer_window(m_bitmaps->find("mana_icon"), t_screen_point(0, 0), this);
		set_help(icon, help, "spell_points");
		m_icons.push_back(icon);
	}
	if (resolution == k_low_resolution_width)
	{
		set_visible_materials(m_materials, false);
		m_materials.init(m_bitmaps, &m_map->get_local_player(), resources_layer->get_rect().top_left(), m_resources_bar);
		set_visible_materials(m_gold, true);
		m_gold.init(m_bitmaps, &m_map->get_local_player(), gold_layer->get_rect().top_left(), m_gold_bar);
	}
	else
		m_materials.init(m_bitmaps, &m_map->get_local_player(), right_layer->get_rect().top_left(), m_right_window);

	t_screen_rect rect;
	t_screen_rect frame_rect;

	rect = m_bitmaps->find("town_scrollbar")->get_rect();
	m_town_scrollbar = new t_scrollbar(rect.top_left() - origin, rect.height(), m_right_window, 0, 0, true);
	rect = m_bitmaps->find("army_scrollbar")->get_rect();
	m_army_scrollbar = new t_scrollbar(rect.top_left() - origin, rect.height(), m_right_window, 0, 0, true);

	t_player& player = m_map->get_local_player();

	rect = m_bitmaps->find("town_list")->get_rect();
	frame_rect = g_small_town_list_bitmaps.get()->find("frame")->get_rect();
	rect.right = rect.left + frame_rect.width();
	m_town_list = new t_town_list_window(rect - origin, m_right_window, true);
	m_town_list->set_select_handler(add_2nd_argument(bound_handler(*this, &t_adventure_frame::select_town), true));
	m_town_list->set_double_click_handler(bound_handler(*this, &t_adventure_frame::show_town_dialog));
	m_town_list->set_map(*m_map);
	m_town_list->set_town_list(player.get_towns(), player.get_team());
	m_town_list->attach(m_town_scrollbar);
	m_town_scrollbar->set_page_size(rect.height() / frame_rect.height());

	t_screen_point    point;
	t_creature_array* army = NULL;

	if (m_selected_army != NULL)
		army = &m_selected_army->get_creatures();
	layer = m_bitmaps->find("army");
	if (layer != NULL)
	{
		point = layer->get_rect().top_left() - right_layer->get_rect().top_left();
		m_army_window = new t_creature_array_window(point, army, t_creature_array_window::k_layout_columns, 0,
		                                            m_right_window, this, true);
		m_army_window->set_select_handler(bound_handler(*this, &t_adventure_frame::select_creature));
		m_army_window->set_double_click_handler(bound_handler(*this, &t_adventure_frame::creature_double_click));
		m_army_window->set_change_handler(bound_handler(*this, &t_adventure_frame::creature_array_changed));
	}
	m_scroll_position = m_bitmaps->find("day_scroll")->get_rect().top_left() - origin;
	m_day_window = new t_day_scroll_window;
	m_day_window->init(m_scroll_position, m_right_window, m_map->get_day());
	if (m_player_window != NULL)
	{
		m_player_window = NULL;
		show_player_scroll_window();
	}
	if (m_turn_duration_timer != NULL)
	{
		m_turn_duration_timer = NULL;
		m_turn_duration_timer = new t_turn_duration_timer(this);
	}
	// Retail bug: the new list of armies is made only below, so it shows no army as selected.
	select_army(m_selected_army.get());
	m_army_window->select_leader();
	rect = m_bitmaps->find("hero_list")->get_rect();
	frame_rect = g_army_rings.get()->find("army_frame")->get_rect();
	rect.right = rect.left + frame_rect.width();
	m_army_list = new t_army_list_window(rect - origin, m_right_window, false);
	m_army_list->set_select_handler(bound_handler(*this, &t_adventure_frame::select_army));
	m_army_list->set_double_click_handler(bound_handler(*this, &t_adventure_frame::show_army_dialog));
	m_army_list->set_army_array(player.get_armies());
	m_army_list->attach(m_army_scrollbar);
	m_army_scrollbar->set_page_size(rect.height() / frame_rect.height());
	for (child = windows.begin(); child != windows.end(); child++)
		(*child)->move_to_front();
}

VA(0x004af0e0, 0x21)
void t_adventure_frame::resources_bar_clicked(t_button* button)
{
	m_resources_bar->set_visible(false);
	m_gold_bar->set_visible(true);
}

VA(0x004af110, 0x21)
void t_adventure_frame::gold_bar_clicked(t_button* button)
{
	m_resources_bar->set_visible(true);
	m_gold_bar->set_visible(false);
}

VA(0x004af140, 0x23)
void t_adventure_frame::select_creature(t_creature_array_window* window, int index)
{
	m_creature_details.select_creature(window, index);
	update_buttons();
}

VA(0x004af170, 0x87)
void t_adventure_frame::creature_double_click(t_creature_array_window* window, int index)
{
	if (m_selected_army != NULL)
	{
		if (window->get_army() != &m_selected_army->get_creatures())
			return;
		run_army_dialog(m_selected_army, NULL, index, true, t_handler());
	}
}

VA(0x004af200, 0x81)
void t_adventure_frame::creature_array_changed(t_creature_array_window_change_type change)
{
	if (change != k_creature_array_change_dropped && change != k_creature_array_change_added)
		return;
	if (change == k_creature_array_change_dropped)
	{
		t_drag_creature* drag = dynamic_cast<t_drag_creature*>(get_drag_object());

		if (drag != NULL)
		{
			t_creature_stack const* stack = drag->get_data();

			// The rest of the creatures is still at the mouse.
			if (stack != NULL && stack->get_number() > 0)
				return;
		}
	}
	if (m_selected_army != NULL)
		m_selected_army->update_state();
	if (m_selected_town != NULL)
		m_selected_town->update_state();
}

VA(0x004af290, 0x225)
void t_adventure_frame::process_arriving_caravans_move_to_garrisons()
{
	t_adventure_map*        map = get_map();
	t_player&               player = map->get_current_player();
	int                     player_number = map->get_current_player_number();
	t_caravan_set           caravans = player.get_caravans();
	t_caravan_set::iterator i;

	for (i = caravans.begin(); i != caravans.end(); i++)
	{
		assert(!(*i)->empty());
		if (!(*i)->has_arrived())
			continue;

		t_town* town = (*i)->get_destination().get();

		if (town->get_owner_number() == player_number && (*i)->add_caravan_to_army(*town))
		{
			player.remove(i->get());
			map->remove_caravan(*i);
			town->t_creature_array::visit_town(town);
			town->check_bonus_buildings(NULL, NULL, true);
			town->update_state();
		}
	}
}

// Puts the creatures into the army beside the town, which is a new one if there is none yet.
// If no new army can be made, the other caravans to the town wait too; if the army there is
// full, only this one waits.
static bool place_outside_town(t_adventure_map& map, t_caravan* caravan, t_town* town, int player_number,
                               t_counted_ptr<t_army>& army, bool can_create_army, bool& cannot_make_army,
                               std::list<t_counted_ptr<t_army> >& armies)
{
	bool result = false;

	cannot_make_army = false;
	if (army.get() == NULL)
	{
		t_adv_map_point point;

		if (can_create_army && town->find_nearby_space(point, *caravan))
		{
			army = new t_army(caravan);
			army->set_owner(player_number);
			army->place(map, point);
			armies.push_back(army);
			assert(caravan->empty());
			result = true;
		}
		else
		{
			cannot_make_army = true;
			return false;
		}
	}
	if (!result && can_combine(*caravan, *army))
	{
		result = caravan->add_caravan_to_army(*army);
		assert(result);
	}
	return result;
}

// Sets the caravans that have arrived and are still left down as armies beside their towns. In
// one round the caravans to a town share one new army; those that do not fit wait for the next
// round, which starts another army, until all stand there, no place near the town is free or
// the player has the most armies allowed. That limit does not count at a town that is no longer
// the player's. Towns and counts come back in two groups: the player's own and the others.
VA(0x004af740, 0x50b)
void t_adventure_frame::process_arriving_caravans_generate_external_armies(t_town_list& occupied_towns, int& occupied_count,
                                                                           t_town_list& full_towns, int& full_count,
                                                                           std::list<t_counted_ptr<t_army> >& armies)
{
	t_adventure_map* map = get_map();
	int              player_number = map->get_current_player_number();
	t_player&        player = map->get_current_player();
	bool             finished = false;
	bool             has_waiting = true;

	occupied_count = 0;
	full_count = 0;
	while (has_waiting && !finished)
	{
		t_caravan_set           caravans = player.get_caravans();
		t_caravan_set::iterator i;
		t_town*                 town = NULL;
		t_counted_ptr<t_army>   army;
		t_town_list*            towns;
		int*                    count;
		bool                    is_blocked;
		bool                    is_listed;

		has_waiting = false;
		finished = true;
		for (i = caravans.begin(); i != caravans.end(); i++)
		{
			assert(!(*i)->empty());
			if (!(*i)->has_arrived())
				continue;
			if (town != (*i)->get_destination().get())
			{
				army = NULL;
				is_blocked = false;
				is_listed = false;
				town = (*i)->get_destination().get();
				if (town->get_owner_number() == player_number)
				{
					towns = &full_towns;
					count = &full_count;
				}
				else
				{
					towns = &occupied_towns;
					count = &occupied_count;
				}
			}
			if (is_blocked)
				continue;

			bool can_create_army;
			bool cannot_make_army;

			if (town->get_owner_number() == player_number)
				can_create_army = player.can_create_army();
			else
				can_create_army = true;

			if (place_outside_town(*map, i->get(), town, player_number, army, can_create_army, cannot_make_army, armies))
			{
				player.remove(i->get());
				map->remove_caravan(*i);
				(*count)++;
				if (!is_listed)
				{
					if (std::find(towns->begin(), towns->end(), t_counted_ptr<t_town>(town)) == towns->end())
						towns->push_back(town);
					is_listed = true;
				}
				update_army(army.get());
			}
			else
			{
				has_waiting = true;
				if (cannot_make_army)
				{
					is_blocked = true;
					continue;
				}
			}
			finished = false;
		}
	}
}

VA(0x004afc50, 0x2b3)
void t_adventure_frame::process_arriving_caravans_list_waiting_caravans(t_town_list& full_towns, int& full_count,
                                                                        t_town_list& ally_towns, int& ally_count,
                                                                        t_town_list& occupied_towns,
                                                                        int&         occupied_count) const
{
	t_adventure_map const*  map = get_map();
	t_player const&         player = map->get_current_player();
	int                     player_number = map->get_current_player_number();
	t_caravan_set           caravans = player.get_caravans();
	t_caravan_set::iterator i;
	t_town*                 town = NULL;
	t_town_list*            towns;
	int*                    count;
	bool                    is_listed;

	full_count = 0;
	ally_count = 0;
	occupied_count = 0;
	for (i = caravans.begin(); i != caravans.end(); i++)
	{
		assert(!(*i)->empty());
		if (!(*i)->has_arrived())
			continue;
		if (town != (*i)->get_destination().get())
		{
			town = (*i)->get_destination().get();
			is_listed = false;
			if (player_number == town->get_owner_number())
			{
				towns = &full_towns;
				count = &full_count;
			}
			else if (same_team(&player, town->get_owner()))
			{
				towns = &ally_towns;
				count = &ally_count;
			}
			else
			{
				towns = &occupied_towns;
				count = &occupied_count;
			}
		}
		if (!is_listed)
		{
			towns->push_back(town);
			is_listed = true;
		}
		(*count)++;
	}
}

DATA_AT(0x00a98a50)
static t_external_string const k_caravan_arrived_occupied_singular("caravan.arrived_occupied_singular");
DATA_AT(0x00a98a38)
static t_external_string const k_caravan_arrived_occupied_plural_1_town("caravan.arrived_occupied_plural_1_town");
DATA_AT(0x00a98a20)
static t_external_string const k_caravan_arrived_occupied_plural_multiple_towns(
	"caravan.arrived_occupied_plural_multiple_towns");
DATA_AT(0x00a98a08)
static t_external_string const k_caravan_arrival_separator("caravan.arrival_separator");
DATA_AT(0x00a989f0)
static t_external_string const k_caravan_arrived_occupied_by_ally_singular("caravan.arrived_occupied_by_ally_singular");
DATA_AT(0x00a989d8)
static t_external_string const k_caravan_arrived_occupied_by_ally_plural_1_town(
	"caravan.arrived_occupied_by_ally_plural_1_town");
DATA_AT(0x00a989c0)
static t_external_string const k_caravan_arrived_occupied_by_ally_plural_multiple_towns(
	"caravan.arrived_occupied_by_ally_plural_multiple_towns");
DATA_AT(0x00a989a8)
static t_external_string const k_caravan_arrived_full_dropped_singular("caravan.arrived_full_dropped_singular");
DATA_AT(0x00a98990)
static t_external_string const k_caravan_arrived_full_dropped_plural_1_town(
	"caravan.arrived_full_dropped_plural_1_town");
DATA_AT(0x00a98978)
static t_external_string const k_caravan_arrived_full_dropped_plural_multiple_towns(
	"caravan.arrived_full_dropped_plural_multiple_towns");
DATA_AT(0x00a98960)
static t_external_string const k_caravan_arrived_full_singular("caravan.arrived_full_singular");
DATA_AT(0x00a98948)
static t_external_string const k_caravan_arrived_full_plural_1_town("caravan.arrived_full_plural_1_town");
DATA_AT(0x00a98930)
static t_external_string const k_caravan_arrived_full_plural_multiple_towns(
	"caravan.arrived_full_plural_multiple_towns");
DATA_AT(0x00a98918)
static t_external_string const k_caravan_failed_occupied_singular("caravan.failed_occupied_singular");
DATA_AT(0x00a98900)
static t_external_string const k_caravan_failed_occupied_plural_1_town("caravan.failed_occupied_plural_1_town");
DATA_AT(0x00a988e8)
static t_external_string const k_caravan_failed_occupied_plural_multiple_towns(
	"caravan.failed_occupied_plural_multiple_towns");

// Retail bug: no separator stands before the text about the caravans whose creatures had to stay
// outside a full garrison.
VA(0x004b1010, 0x16d6)
void t_adventure_frame::process_arriving_caravans()
{
	t_counted_ptr<t_adventure_map>    map = get_map();
	t_player&                         player = map->get_current_player();
	t_town_list                       occupied_list;
	t_town_list                       dropped_full_list;
	t_town_list                       failed_occupied_list;
	t_town_list                       full_list;
	t_town_list                       ally_list;
	int                               occupied_count;
	int                               dropped_full_count;
	int                               failed_occupied_count;
	int                               full_count;
	int                               ally_count;
	std::list<t_counted_ptr<t_army> > external_armies;

	process_arriving_caravans_move_to_garrisons();
	process_arriving_caravans_generate_external_armies(occupied_list, occupied_count,
	                                                   dropped_full_list, dropped_full_count, external_armies);
	if (player.is_local() && !player.is_computer())
	{
		process_arriving_caravans_list_waiting_caravans(full_list, full_count, ally_list,
		                                                ally_count, failed_occupied_list, failed_occupied_count);

		std::string text;

		if (!occupied_list.empty())
		{
			t_keyword_replacer replacer;

			for (int i = 0; i < occupied_list.size(); i++)
				replacer.add_to_list("%town_list", i + 1, occupied_list[i]->get_name());
			replacer.add_keyword("%count", format_string("%d", occupied_count));
			if (occupied_count == 1)
				text += replacer(k_caravan_arrived_occupied_singular);
			else if (occupied_list.size() == 1)
				text += replacer(k_caravan_arrived_occupied_plural_1_town);
			else
				text += replacer(k_caravan_arrived_occupied_plural_multiple_towns);
		}
		if (!failed_occupied_list.empty())
		{
			if (!text.empty())
				text += k_caravan_arrival_separator;

			t_keyword_replacer replacer;

			for (int i = 0; i < failed_occupied_list.size(); i++)
				replacer.add_to_list("%town_list", i + 1, failed_occupied_list[i]->get_name());
			replacer.add_keyword("%count", format_string("%d", failed_occupied_count));
			if (failed_occupied_count == 1)
				text += replacer(k_caravan_failed_occupied_singular);
			else if (failed_occupied_list.size() == 1)
				text += replacer(k_caravan_failed_occupied_plural_1_town);
			else
				text += replacer(k_caravan_failed_occupied_plural_multiple_towns);
		}
		if (!dropped_full_list.empty())
		{
			t_keyword_replacer replacer;

			for (int i = 0; i < dropped_full_list.size(); i++)
				replacer.add_to_list("%town_list", i + 1, dropped_full_list[i]->get_name());
			replacer.add_keyword("%count", format_string("%d", dropped_full_count));
			if (dropped_full_count == 1)
				text += replacer(k_caravan_arrived_full_dropped_singular);
			else if (dropped_full_list.size() == 1)
				text += replacer(k_caravan_arrived_full_dropped_plural_1_town);
			else
				text += replacer(k_caravan_arrived_full_dropped_plural_multiple_towns);
		}
		if (!full_list.empty())
		{
			if (!text.empty())
				text += k_caravan_arrival_separator;

			t_keyword_replacer replacer;

			for (int i = 0; i < full_list.size(); i++)
				replacer.add_to_list("%town_list", i + 1, full_list[i]->get_name());
			replacer.add_keyword("%count", format_string("%d", full_count));
			if (full_count == 1)
				text += replacer(k_caravan_arrived_full_singular);
			else if (full_list.size() == 1)
				text += replacer(k_caravan_arrived_full_plural_1_town);
			else
				text += replacer(k_caravan_arrived_full_plural_multiple_towns);
		}
		if (!ally_list.empty())
		{
			if (!text.empty())
				text += k_caravan_arrival_separator;

			t_keyword_replacer replacer;

			for (int i = 0; i < ally_list.size(); i++)
				replacer.add_to_list("%town_list", i + 1, ally_list[i]->get_name());
			replacer.add_keyword("%count", format_string("%d", ally_count));
			if (ally_count == 1)
				text += replacer(k_caravan_arrived_occupied_by_ally_singular);
			else if (ally_list.size() == 1)
				text += replacer(k_caravan_arrived_occupied_by_ally_plural_1_town);
			else
				text += replacer(k_caravan_arrived_occupied_by_ally_plural_multiple_towns);
		}
		if (!text.empty())
			ok_dialog(text);
	}

	std::list<t_counted_ptr<t_army> >::iterator i;

	for (i = external_armies.begin(); i != external_armies.end(); i++)
	{
		(*i)->trigger_events();
		if (map->is_game_over())
			return;
	}
}

// When the time of the turn is up. A window that the player has open closes first, and
// the function comes again.
//
// Retail bug: if an enemy attacks just then, end_turn_click() returns without ending the turn, and
// nobody calls this again. The clock is stopped, so the player keeps the turn without a limit.
VA(0x004b26f0, 0x22b)
void t_adventure_frame::force_end_turn()
{
	DATA_AT(0x00a992c9)
	static bool is_running = false;

	if (is_running)
		return;

	t_flag_guard guard(is_running);

	if (m_playback != NULL)
	{
		if (m_playback->can_be_stopped())
			replay_turn_finish();
		else
		{
			m_force_end_turn_callback.start(0, bound_handler(*this, &t_adventure_frame::force_end_turn));
			return;
		}
	}
	if (!close_modal_dialog())
	{
		m_force_end_turn_callback.start(0, bound_handler(*this, &t_adventure_frame::force_end_turn));
		return;
	}

	t_player& player = m_map->get_current_player();

	if (player.is_local() && !player.is_computer())
	{
		t_army_array const* armies = player.get_armies();

		for (int i = 0; i < armies->size(); i++)
			(*armies)[i]->expend_all_movement();
	}
	end_turn_click(NULL);
}

// Retail bug: the button reacts to its key also while it is hidden. While the armies without
// an owner move at the end of the day, the current player is still the last one of the day.
// If that is a human, the key ends the turn once more: the next player begins, and then the
// day ends for a second time.
//
// Retail bug: the music from before the turn comes back in any case, also when
// do_end_turn() has begun that of the next player's first army or town, or that of the main
// menu after the end of the game.
VA(0x004b2930, 0x364)
void t_adventure_frame::end_turn_click(t_button* button)
{
	t_counted_ptr<t_adventure_map> map = m_map;
	t_counted_ptr<t_window>        frame = this;
	t_player&                      player = get_map()->get_current_player();

	if (!player.is_local() || player.is_computer())
		return;
	if (!m_map_window->halt_movement())
		return;
	m_map_window->clear_spell_targeter();
	if (army_movement_reminder() && player.is_local() && !player.is_computer())
	{
		t_army_array const* armies = player.get_armies();
		bool                has_movement = false;

		for (int i = 0; i < armies->size(); i++)
		{
			t_army* army = (*armies)[i].get();

			if (!army->get_sleeping() && army->get_movement() > 0
			    && army->get_movement() >= army->get_next_step_cost())
			{
				has_movement = true;
				break;
			}
		}
		if (has_movement && !yes_no_dialog(k_text_movement_left, false, false))
			return;
	}
	if (m_end_turn_button)
		m_end_turn_button->set_visible(false);
	m_end_turn_animation_window->set_visible(true);
	m_end_turn_animation_window->set_frame(0);
	m_end_turn_animation_window->enable_animation(true);
	close_active_sounds();

	t_sound_cache        music = get_music_playing();
	DATA_AT(0x00a988d8)
	static t_sound_cache end_turn_music("end_turn");

	play_music(end_turn_music);
	do_end_turn(false);
	play_music(music);
}

VA(0x004b2cb0, 0x29)
void t_adventure_frame::set_day(int day)
{
	m_day_window->new_day(day);
}

// Passes the turn on until a human at this machine is to play. The turns of the computer run
// here one after another (caravans, timed events, then its moves), and for a player at another
// machine the turn is handed over and the frame starts to play back what that player does.
// With is_resumed the first round leaves out the end of the previous turn, the change of the
// player and the start of the new turn. The game saves itself at the start of a human's turn,
// and after a computer's turn only in auto play.
VA(0x004b2ce0, 0x4cb)
void t_adventure_frame::do_end_turn(bool is_resumed)
{
	while (!m_map->is_game_over())
	{
		discard_free_memory();
		m_turn_duration_timer = NULL;
		if (!is_resumed)
			m_map->get_current_player().on_end_turn();
		select_army(NULL);
		select_town(NULL, true);
		m_map->clear_path();
		m_map->clear_selection();
		if (!is_resumed)
			m_map->set_next_player(this);
		if (m_map->is_game_over())
			return;

		t_player& player = m_map->get_current_player();

		if (!is_resumed)
			player.on_begin_turn();
		is_resumed = false;
		if (!player.is_local())
		{
			net_handoff_turn(player.get_network_id(), true);

			t_saved_game_header header;

			header.version = get_saved_game_version();
			m_map->set_event_header(header);
			m_playback = new t_network_event_playback(m_map.get(),
			                                          bound_handler(*this, &t_adventure_frame::network_playback_finished));
			m_playback->start();
			m_army_window->set_allow_drags(false);
			m_is_replaying = true;
			m_playback_is_paused = false;
			update();
			return;
		}
		net_send_begin_turn(m_map->get_current_player_number());
		if (player.is_computer())
		{
			process_arriving_caravans();
			m_map->process_timed_events(this);
			update();
			if (!m_map->is_game_over())
				m_map->get_ai().do_turn(this);
			if (get_enable_auto_play())
				autosave_game();
		}
		else
		{
			if (m_map->is_game_over())
				return;
			start_human_turn();
			if (m_map->is_game_over())
				return;
			autosave_game();
			return;
		}
	}
}

VA(0x004b31b0, 0x11c)
void t_adventure_frame::show_player_scroll_window()
{
	if (m_player_window == NULL)
	{
		m_player_window = new t_player_scroll_window;
		m_player_window->init(m_scroll_position, m_right_window, &m_map->get_current_player());
	}
	else
		m_player_window->set_player(&m_map->get_current_player());
}

DATA_AT(0x00a988c0)
static t_external_string const k_victory_pending_plural("victory_pending_plural.adventure_map");
DATA_AT(0x00a988a8)
static t_external_string const k_victory_pending_singular("victory_pending_singular.adventure_map");
DATA_AT(0x00a98890)
static t_external_string const k_defeat_pending_plural("defeat_pending_plural.adventure_map");
DATA_AT(0x00a98878)
static t_external_string const k_defeat_pending_singular("defeat_pending_singular.adventure_map");

// Lets the resources and the lists of towns and armies show the player at this
// computer. The name is ours.
//
// Evidence: the game has it only expanded, in start_human_turn; of all groups of its statements
// only this one, as a function of its own, makes the compiler expand the other calls there as in
// the game. retire has the statements themselves.
void t_adventure_frame::show_local_player()
{
	t_player& player = m_map->get_local_player();

	m_materials.set_player(&player);
	m_gold.set_player(&player);
	m_town_list->set_town_list(player.get_towns(), player.get_team());
	m_army_list->set_army_array(player.get_armies());
}

// Retail bug: the days are counted down after the last player of a day. Who plays before the player
// with all towns has 3, 2 and 1 turns left and reads 2, 1 and 0.
VA(0x004b3710, 0xa96)
void t_adventure_frame::start_human_turn()
{
	m_map->set_turn_time(0);
	if (m_map->is_network())
		get_dialog_sound(k_dialog_sound_recruit)->play(get_sound_volume());
	m_player_window = NULL;

	show_local_player();
	clear_pending_messages();
	if (m_map->get_current_player().is_local())
	{
		if (m_map->is_hotseat() && !m_map->is_network())
		{
			t_player_info_hider hider(*this);

			ok_dialog(replace_keywords(k_text_player_turn, "%player_name", m_map->get_current_player().get_name()));
		}

		select_first_item();
		update();
		refresh_path();
		if (m_map->get_day() != 0 && m_map->get_day() % k_days_in_month == 0)
		{
			std::string text
				= replace_keywords(k_new_month_message, "%creature", get_traits(m_map->get_previous_month_creature()).name);

			ok_dialog(text, true, k_new_month_title);
		}
	}

	int victory_team = m_map->get_winning_team();

	if (victory_team == m_map->get_current_player().get_team())
	{
		int days = m_map->get_victory_timer();

		if (days > 0)
		{
			if (days == 1)
				ok_dialog(k_victory_pending_singular, false);
			else
			{
				std::string text = replace_keywords(k_victory_pending_plural, "%days", format_string("%d", days));

				ok_dialog(text, false);
			}
		}
		else
		{
			game_over(k_game_over_won, m_map->get_winning_team(), true);
			return;
		}
	}
	else if (victory_team != k_no_team)
	{
		int days = m_map->get_victory_timer();

		if (days == 1)
			ok_dialog(k_defeat_pending_singular, false);
		else
		{
			std::string text = replace_keywords(k_defeat_pending_plural, "%days", format_string("%d", days));

			ok_dialog(text, false);
		}
	}
	m_map->process_timed_events(this);
	process_arriving_caravans();
	update();
	if (m_map->get_turn_duration_index() != 0)
		m_turn_duration_timer = new t_turn_duration_timer(this);
}

VA(0x004b41b0, 0x23)
void t_adventure_frame::end_turn_animation_finished(t_window* window)
{
	window->set_visible(false);
	if (m_end_turn_button)
		m_end_turn_button->set_visible(true);
}

VA(0x004b41e0, 0x163)
void t_adventure_frame::start_army_moving(t_army* army)
{
	assert(army != NULL);
	if (army->get_path().size() == 0)
		return;
	if (army->get_movement() < army->get_next_step_cost())
		return;
	army->set_sleeping(false);
	m_map->clear_path();
	m_map->clear_selection();

	t_counted_ptr<t_army_mover> mover = new t_army_mover(m_map_window, army, true, m_path_finder.get());

	m_map_window->run_object_mover(mover, true);
}

VA(0x004b4350, 0x27)
void t_adventure_frame::layer_view_click(t_button* button)
{
	set_view_level(1 - m_map_window->get_view_level());
}

VA(0x004b4380, 0x16)
void t_adventure_frame::on_size_change(t_screen_rect const& rect)
{
	set_resolution(rect.width());
}

// Dead in retail (never read).
//
// Evidence: the debug build has it at this place, without a value. The executable only has room
// for it, so it does not tell whether Complete still had it.
t_text_window* g_text;

DATA_AT(0x00a98860)
t_external_string const k_text_open_failure("open_failure.dialog");
DATA_AT(0x00a98848)
static t_external_string const k_text_saving("saving.dialog");

VA(0x004b45c0, 0x4ee)
bool write_saved_game(t_window* parent, t_adventure_map* map, t_saved_combat* combat)
{
	bool                              result = false;
	t_counted_ptr<t_dialog_save_game> dialog;

	dialog = new t_dialog_save_game(parent);
	if (dialog->run_modal() == t_dialog_save_game::k_result_cancel)
		return false;

	std::string  name = dialog->get_file_name();
	std::filebuf file;
	std::string  message;

	if (file.open(name.c_str(), std::ios::out | std::ios::binary) == NULL)
	{
		message = replace_keywords(k_text_open_failure, "%file_name", name);
		ok_dialog(message);
		return false;
	}
	map->clear_path();
	map->clear_selection();

	t_progress_bar_dialog* progress = new t_progress_bar_dialog(parent, k_text_saving);
	t_progress_handler*    handler = progress->get_handler();
	t_deflate_filter       filter(file);

	t_game_application::set_cursor_visible(false);
	try
	{
		map->write(filter, handler, combat);
		result = true;
	}
	catch (...)
	{
		// Retail bug: the text has the keyword %file_name, so the player reads that word and not
		// the name.
		ok_dialog(replace_keywords(k_text_open_failure, "%file", name));
	}
	progress->close();
	t_game_application::set_cursor_visible(true);
	return result;
}

VA(0x004b4ab0, 0x15b)
bool t_adventure_frame::save_game()
{
	t_counted_ptr<t_saved_combat> combat; // none: only a battle saves one

	if (!can_act())
	{
		ok_dialog(get_cannot_act_text());
		return false;
	}
	if (m_map_window->get_object_mover() != NULL)
		return false;
	m_map_window->clear_spell_targeter();

	bool result = write_saved_game(this, m_map.get(), combat.get());

	refresh_path();
	return result;
}

VA(0x004b4c10, 0x5)
void t_adventure_frame::save_handler()
{
	save_game();
}

DATA_AT(0x00a98830)
static t_external_string const k_text_autosave_failure("auto_save_failed.misc");
DATA_AT(0x00a98818)
static t_external_string const k_text_autosave_this_turn("auto_save_this_turn.misc");
DATA_AT(0x00a98800)
static t_external_string const k_text_autosave_last_turn("auto_save_last_turn.misc");
DATA_AT(0x00a987e8)
static t_external_string const k_text_autosave_title("autosaving.dialog");

// Retail bug: a failed write throws, and nothing catches it here, as write_saved_game() does. A
// full disk ends the game.
VA(0x004b5060, 0x5c8)
void t_adventure_frame::autosave_game()
{
	std::string  directory = "games/";
	std::string  current_turn = directory + k_text_autosave_this_turn.c_str();
	std::string  previous_turn = directory + k_text_autosave_last_turn.c_str();
	std::filebuf file;
	FILE*        test_file;

	test_file = fopen(previous_turn.c_str(), "r");
	if (test_file != NULL)
	{
		fclose(test_file);
		if (::remove(previous_turn.c_str()) != 0)
		{
			ok_dialog(k_text_autosave_failure);
			return;
		}
	}
	test_file = fopen(current_turn.c_str(), "r");
	if (test_file != NULL)
	{
		fclose(test_file);
		if (rename(current_turn.c_str(), previous_turn.c_str()) != 0)
		{
			ok_dialog(k_text_autosave_failure);
			return;
		}
	}
	if (file.open(current_turn.c_str(), std::ios::out | std::ios::binary) == NULL)
	{
		ok_dialog(k_text_autosave_failure);
		return;
	}
	m_map->clear_path();
	m_map->clear_selection();

	t_progress_bar_dialog* progress = new t_progress_bar_dialog(this, k_text_autosave_title);
	t_progress_handler*    handler = progress->get_handler();
	t_deflate_filter       filter(file);

	t_game_application::set_cursor_visible(false);
	m_map->write(filter, handler, NULL);
	progress->close();
	t_game_application::set_cursor_visible(true);
	refresh_path();
}

// Retail bug: another resolution makes a new window for the army, in which creatures can be dragged
// also during the turn of another player.
VA(0x004b5630, 0x327)
void t_adventure_frame::options()
{
	if (m_map_window->get_object_mover() != NULL)
		return;
	m_map_window->clear_spell_targeter();

	t_counted_ptr<t_options_dialog> dialog = new t_options_dialog(this);

	if (dialog->run_modal() == t_options_dialog::k_result_cancel)
		return;
	switch (dialog->get_resolution())
	{
	case k_low_resolution_width:
		::set_resolution(k_low_resolution_width, k_low_resolution_height, true, dialog->get_screen_mode());
		move(t_screen_rect(0, 0, k_low_resolution_width, k_low_resolution_height));
		break;
	case k_medium_resolution_width:
		::set_resolution(k_medium_resolution_width, k_medium_resolution_height, true, dialog->get_screen_mode());
		move(t_screen_rect(0, 0, k_medium_resolution_width, k_medium_resolution_height));
		break;
	case k_high_resolution_width:
		::set_resolution(k_high_resolution_width, k_high_resolution_height, true, dialog->get_screen_mode());
		move(t_screen_rect(0, 0, k_high_resolution_width, k_high_resolution_height));
		break;
	}
	m_map_window->enable_animation(show_adventure_animations());
	if (dialog->sound_volume_changed())
	{
		t_creature_array* army = get_selected_creatures();

		if (army != NULL)
			update_active_sounds(army->get_position(), *m_map);
		else if (m_map_window != NULL)
		{
			t_screen_point       center = m_map_window->get_view_pos() + m_map_window->get_view_size() / 2;
			t_level_map_point_2d position(m_map_window->get_map_point(center), m_map_window->get_view_level());

			update_active_sounds(position, *m_map);
		}
	}
}

VA(0x004b5960, 0x36)
t_creature_array* t_adventure_frame::get_selected_creatures() const
{
	if (m_army_mode)
	{
		if (m_selected_army != NULL)
			return &m_selected_army->get_creatures();
	}
	else if (m_selected_town != NULL)
		return &m_selected_town->get_garrison();
	return NULL;
}

// Evidence: the callers have the next two functions inline, so the linker dropped their own copies.
int t_adventure_frame::get_selected_creature_slot() const
{
	if (get_selected_creatures() == NULL)
		return t_creature_array::k_no_slot;
	return m_army_window->get_selected_slot();
}

t_creature_stack* t_adventure_frame::get_selected_creature() const
{
	t_creature_array* creatures = get_selected_creatures();

	if (creatures == NULL)
		return NULL;

	int slot = m_army_window->get_selected_slot();

	if (slot < 0)
		return NULL;
	return &(*creatures)[slot];
}

// Retail bug: with a town selected it still asks for the army that was selected before. Without one
// the spell button stays off for a hero in the garrison.
VA(0x004b59a0, 0x2d4)
void t_adventure_frame::update_buttons()
{
	if (m_map->get_current_player().is_local() && can_act())
	{
		if (m_selected_army != NULL)
		{
			if (m_move_army_button)
				m_move_army_button->enable(true);

			t_creature_stack* creature = get_selected_creature();

			if (m_spell_button)
				m_spell_button->enable(creature != NULL && creature->can_cast_spells());
		}
		else
		{
			if (m_spell_button)
				m_spell_button->enable(false);
			if (m_move_army_button)
				m_move_army_button->enable(false);
		}
		if (m_end_turn_button)
			m_end_turn_button->enable(!m_map->get_current_player().is_computer());
		if (m_marketplace_button)
			m_marketplace_button->enable(!m_map->get_current_player().is_computer());
	}
	else
	{
		if (m_spell_button)
			m_spell_button->enable(false);
		if (m_move_army_button)
			m_move_army_button->enable(false);
		if (m_end_turn_button)
			m_end_turn_button->enable(false);
		if (m_marketplace_button)
			m_marketplace_button->enable(false);
	}
	if (m_map->get_num_levels() <= 1)
	{
		if (m_surface_button)
			m_surface_button->set_visible(false);
		if (m_underground_button)
		{
			m_underground_button->set_visible(true);
			m_underground_button->enable(false);
		}
	}
	else if (m_map_window->get_view_level() == k_map_level_surface)
	{
		if (m_surface_button)
			m_surface_button->set_visible(false);
		if (m_underground_button)
			m_underground_button->set_visible(true);
	}
	else
	{
		if (m_surface_button)
			m_surface_button->set_visible(true);
		if (m_underground_button)
			m_underground_button->set_visible(false);
	}
}

VA(0x004b5c80, 0x20a)
void t_adventure_frame::update()
{
	if (!is_open())
		return;
	set_team_view();
	update_towns();
	update_army();
	update_armies();
	update_buttons();
	update_funds();
	refresh_path();
}

VA(0x004b5e90, 0x1b)
t_army* t_adventure_frame::get_selected_army() const
{
	if (m_army_mode)
		return m_selected_army.get();
	return NULL;
}

// Retail bug: with a town selected get_selected_army() is NULL, so select_army(NULL) leaves the
// previous army selected. If a hot seat turn ends this way, the next player with a town but no
// army can move that army with the button and the arrow keys.
VA(0x004b5eb0, 0x271)
void t_adventure_frame::select_army(t_army* army)
{
	if (army != NULL && (army->get_owner() == NULL || army->get_owner()->is_computer()))
		army = NULL;
	if (get_selected_army() != army)
	{
		m_selected_army = army;
		if (m_army_list != NULL)
			m_army_list->select_army(army);
		m_map_window->clear_spell_targeter();
		m_path_finder->set_army(army);
		refresh_path();
		m_map_window->update_cursor();
		enable_menu_item(k_cheat_unlimited_movement, army != NULL);
		enable_menu_item(k_cheat_increase_level, army != NULL);
		enable_menu_item(k_cheat_learn_spells, army != NULL);
		enable_menu_item(k_cheat_gain_skill, army != NULL);
	}
	if (army != NULL)
	{
		t_level_map_point_2d position = army->get_position();
		t_screen_point       center = m_map->get_screen_point(position);

		m_map_window->set_view_level(position.level);
		m_map_window->center_view(center);
		m_map->display_selection(army);
		set_music(m_map->get_tile(position).get_terrain());
		set_army_mode(true);

		t_level_map_point_2d const& army_position = m_selected_army->get_creatures().get_position();

		update_active_sounds(army_position, *get_map());
	}
	else
	{
		m_map->clear_selection();
		if (m_army_window != NULL)
			m_army_window->set_army(NULL);
	}
	update_buttons();
}

VA(0x004b6130, 0x206)
void t_adventure_frame::select_town(t_town* town, bool with_music)
{
	if (m_map_window->get_object_mover() != NULL)
		return;
	m_map_window->clear_spell_targeter();
	if (m_selected_town.get() != town)
	{
		m_selected_town = town;
		if (m_town_list != NULL)
			m_town_list->select_town(town);
		m_map_window->update_cursor();
		enable_menu_item(k_cheat_unlimited_movement, false);
		enable_menu_item(k_cheat_increase_level, false);
		enable_menu_item(k_cheat_learn_spells, false);
		enable_menu_item(k_cheat_gain_skill, false);
	}
	if (town != NULL)
	{
		t_level_map_point_2d position = town->get_position();
		t_screen_point       center = get_screen_point(*m_map, *town, position);

		m_map_window->set_view_level(position.level);
		m_map_window->center_view(center);
		if (with_music)
			set_music(town->get_terrain());
		set_army_mode(false);

		t_level_map_point_2d const& town_position = town->get_position();

		update_active_sounds(town_position, *get_map());
	}
	else if (m_army_window != NULL)
		m_army_window->set_army(NULL);
	m_map->clear_selection();
}

VA(0x004b6340, 0x99)
void t_adventure_frame::show_army_dialog(t_army* army)
{
	if (army == NULL)
		return;

	// Dead in retail (never used): the dialog opens without a selection.
	t_creature_stack const* leader = &army->get_creatures().get_leader();
	int                     slot;

	for (slot = 0; slot < t_creature_array::k_size; slot++)
	{
		if (leader == &army->get_creatures()[slot])
			break;
	}
	if (m_map_window->get_object_mover() != NULL)
		return;
	m_map_window->clear_spell_targeter();
	run_army_dialog(army, NULL, t_creature_array::k_no_slot, true, t_handler());
}

VA(0x004b63e0, 0x21e)
void t_adventure_frame::run_army_dialog(t_army* left_army, t_army* right_army, int selected, bool triggers_events,
                                        t_handler handler)
{
	t_counted_ptr<t_adventure_frame> frame = this;
	t_counted_ptr<t_army_dialog>     dialog = new t_army_dialog(left_army, right_army, this, selected);

	dialog->set_enemy_attack_handler(handler);
	dialog->run_modal();
	if (get_map()->is_game_over())
		return;
	update_army();
	update_armies();
	if (triggers_events)
		dialog->trigger_events();
}

// Retail bug: an event that takes an army away moves the following ones up. The next one is then
// left out, and behind the last one the loop does not find the end.
VA(0x004b6600, 0x18e)
void t_adventure_frame::check_for_event_triggers()
{
	t_counted_ptr<t_adventure_map> map = get_map();

	if (map->is_game_over())
		return;

	t_counted_ptr<t_army_array> armies = get_map()->get_local_player().get_armies();

	for (t_army_array::iterator i = armies->begin(); i != armies->end(); i++)
	{
		(*i)->trigger_events();
		if (map->is_game_over())
			return;
	}
}

VA(0x004b6790, 0x225)
void t_adventure_frame::do_town_dialog(t_town* town, t_army* army)
{
	if (town == NULL)
		return;
	if (m_map_window->get_object_mover() != NULL)
		return;
	m_map_window->clear_spell_targeter();
	m_can_scroll = false;

	t_counted_ptr<t_town_window> window = new t_town_window(town, army, this);

	m_map_window->enable_animation(false);
	window->run_modal();
	m_map_window->enable_animation(show_adventure_animations());
	update_towns();
	update_army();
	m_can_scroll = true;

	bool is_computer = false;

	if (army != NULL)
	{
		t_player* owner = army->get_owner();

		is_computer = owner != NULL && owner->is_computer();
	}
	if (m_selected_army.get() != NULL && town != NULL && !is_computer)
	{
		t_level_map_point_2d const& position = m_selected_army->get_creatures().get_position();

		update_active_sounds(position, *get_map());
	}
	window->trigger_temporary_army_events();
}

VA(0x004b69c0, 0xf)
void t_adventure_frame::show_town_dialog(t_town* town)
{
	do_town_dialog(town, NULL);
}

VA(0x004b69d0, 0x41)
void t_adventure_frame::update_army()
{
	if (!is_open())
		return;
	if (m_army_window != NULL)
	{
		m_army_window->update();
		if (m_army_window->get_selected_slot() < 0)
			m_army_window->select_leader();
		else
			m_creature_details.select_creature(m_army_window, m_army_window->get_selected_slot());
	}
}

VA(0x004b6a20, 0x38)
void t_adventure_frame::update_armies()
{
	if (m_army_list != NULL)
		m_army_list->update();
	call_listeners(&t_adventure_frame_listener::on_armies_changed);
}

VA(0x004b6a60, 0x38)
void t_adventure_frame::update_towns()
{
	if (m_town_list != NULL)
		m_town_list->update();
	call_listeners(&t_adventure_frame_listener::on_towns_changed);
}

VA(0x004b6aa0, 0x3f)
void t_adventure_frame::update_funds()
{
	m_materials.update();
	m_gold.update();
	call_listeners(&t_adventure_frame_listener::on_materials_changed);
}

DATA_AT(0x00a987d0)
static t_external_string const k_text_confirm_exit("confirm_exit.adventure_frame");

VA(0x004b6bf0, 0x1a6)
void t_adventure_frame::main_menu()
{
	if (m_map_window->get_object_mover() != NULL)
		return;
	m_map_window->clear_spell_targeter();
	if (!get_map()->is_game_over() && !yes_no_dialog(k_text_confirm_exit))
		return;
	if (get_network_manager() != NULL)
		get_network_manager()->terminate();
	close_active_sounds();

	t_counted_ptr<t_window> parent = get_parent();

	close();
	new t_main_menu(parent);
}

VA(0x004b6da0, 0x12)
void t_adventure_frame::do_quit(t_button* button)
{
	net_drop(NULL);
	t_game_application::exit(EXIT_SUCCESS);
}

VA(0x004b6dc0, 0x32)
void t_adventure_frame::do_save_and_quit(t_button* button)
{
	g_quit_dialog->close();
	if (save_game())
		do_quit(NULL);
}

VA(0x004b6e00, 0x4af)
void t_adventure_frame::quit()
{
	if (m_map_window->get_object_mover() != NULL)
		return;
	m_map_window->clear_spell_targeter();

	t_help_block const& help = get_help_block("adventure_map");

	g_quit_dialog = new t_basic_dialog(NULL);

	t_button* quit_button = new t_button(g_large_button.get(), t_screen_point(0, 0), g_quit_dialog, k_text_quit_button);

	quit_button->set_click_handler(bound_handler(*this, &t_adventure_frame::do_quit));
	set_help(quit_button, help, "quit");
	g_quit_dialog->add_button(quit_button);

	t_button* save_button = new t_button(g_large_button.get(), t_screen_point(0, 0), g_quit_dialog, k_text_save);

	save_button->set_click_handler(bound_handler(*this, &t_adventure_frame::do_save_and_quit));
	set_help(save_button, help, "save_on_quit");
	g_quit_dialog->add_button(save_button);

	t_button* cancel_button = new t_button(g_large_button.get(), t_screen_point(0, 0), g_quit_dialog, k_text_cancel_quit);

	g_quit_dialog->add_close_button(cancel_button, t_basic_dialog::k_result_cancel);
	set_help(cancel_button, help, "cancel_quit");
	g_quit_dialog->set_title(k_text_quit);
	g_quit_dialog->open();
	g_quit_dialog->run_modal();
}

VA(0x004b72b0, 0x78)
void free_experience_cheat(t_creature_array& army, int slot, t_adventure_map const* map, t_window* window)
{
	t_hero* hero = army[slot].get_hero();

	if (hero == NULL)
		return;

	int level = hero->get_level();
	int needed_experience = t_hero::get_experience(level + 1);

	hero->add_experience(needed_experience - hero->get_experience(), map, army.get_owner(), static_cast<t_adventure_frame*>(window));
}

VA(0x004b7330, 0x104)
void t_adventure_frame::free_experience()
{
	if (m_map_window->get_object_mover() != NULL)
		return;
	m_map_window->clear_spell_targeter();
	::free_experience_cheat(m_selected_army->get_creatures(), m_army_window->get_selected_slot(), m_map.get(), this);
}

VA(0x004b86f0, 0xa7)
static std::string get_skill_name(t_skill_type skill)
{
	std::string name = get_name(t_skill(skill, k_mastery_basic));

	return name.substr(6); // without "Basic "
}

VA(0x004b8a20, 0x3cd)
static void execute_learn_skill_cheat(std::pair<t_army*, t_hero*> army_and_hero, t_skill skill)
{
	t_hero*            hero = army_and_hero.second;
	std::string        text;
	std::list<t_skill> skills; // that the hero has still to learn, the last one first
	bool               first = true;

	skills.push_back(skill);
	while (!skills.empty())
	{
		skill = skills.back();
		skills.pop_back();
		if (hero->get_skill(skill.type) >= skill.mastery)
			continue;

		std::vector<t_skill> const& requirements = get_requirements(skill);

		hero->learn_skill(skill, army_and_hero.first->get_owner());
		for (std::vector<t_skill>::const_iterator i = requirements.begin(); i != requirements.end(); i++)
		{
			if (hero->get_skill(i->type) < i->mastery)
				skills.push_back(*i);
		}
		if (!first)
			text = ", " + text;
		text = get_name(skill) + text;
		first = false;
	}
	text = " learned " + text;
	text = hero->get_name(false) + text;
	ok_dialog(text);
	hero->update_class(army_and_hero.first->get_owner());
	army_and_hero.first->update_state();
}

VA(0x004b87a0, 0x280)
static void choose_skill_level_cheat(std::pair<t_army*, t_hero*> army_and_hero, t_skill_type skill, t_window* window)
{
	t_hero*                      hero = army_and_hero.second;
	t_handler_1<t_skill>         level_handler;
	t_handler                    handler;
	t_counted_ptr<t_scroll_menu> menu = new t_scroll_menu(window);
	t_skill_mastery              mastery;

	level_handler = add_1st_argument(function_2_handler(execute_learn_skill_cheat), army_and_hero);
	for (mastery = t_skill_mastery(hero->get_skill(skill) + 1); mastery < k_skill_mastery_count; enum_incr(mastery))
	{
		handler = add_argument(level_handler, t_skill(skill, mastery));
		menu->add_item(get_name(t_skill(skill, mastery)), handler);
	}
	menu->open(get_mouse_position(window));
}

VA(0x004b8430, 0x2b4)
static void choose_skill_type_cheat(std::pair<t_army*, t_hero*> army_and_hero, t_skill_type primary_skill, t_window* window)
{
	t_hero*                      hero = army_and_hero.second;
	t_handler_1<t_skill_type>    type_handler;
	t_handler                    handler;
	t_counted_ptr<t_scroll_menu> menu = new t_scroll_menu(window);
	t_skill_type                 skill;
	int                          count = 0;

	type_handler = add_2nd_argument(add_1st_argument(function_3_handler(choose_skill_level_cheat), army_and_hero), window);
	for (skill = t_skill_type(0); skill < k_skill_type_count; enum_incr(skill))
	{
		if (hero->get_skill(skill) < k_mastery_grandmaster && get_primary_skill(skill) == primary_skill)
		{
			handler = add_argument(type_handler, skill);
			menu->add_item(get_skill_name(skill), handler);
			count++;
		}
	}
	if (count == 1)
		handler();
	else
		menu->open(get_mouse_position(window));
}

// Evidence: the debug map has the name; every caller has it inline, so the
// linker dropped its own copy.
static bool possible_skill_cheat(t_hero* hero, t_skill_type primary_skill)
{
	if (hero->get_skill(primary_skill) == k_mastery_none && hero->get_primary_skill_count() >= k_primary_skill_limit)
		return false;
	for (t_skill_type skill = t_skill_type(0); skill < k_skill_type_count; enum_incr(skill))
	{
		if (hero->get_skill(skill) < k_mastery_grandmaster && get_primary_skill(skill) == primary_skill)
			return true;
	}
	return false;
}

// The cheat that teaches the hero in the slot a skill: a menu of the nine primary skills, then
// of the skills under the chosen one, then of the levels above the hero's. A primary skill is
// left out if all its skills are at grandmaster, or if the hero lacks it and has the most
// primary skills allowed. The first two menus are skipped if they have one entry. The nine
// names here are fixed English and no texts of the game.
VA(0x004b7440, 0xfe8)
void learn_skill_cheat(t_army* army, int slot, t_window* window)
{
	t_hero* hero = (*army)[slot].get_hero();

	if (hero == NULL)
		return;

	t_handler_1<t_skill_type> type_handler;
	t_handler                 handler;

	type_handler = add_2nd_argument(add_1st_argument(function_3_handler(choose_skill_type_cheat), std::make_pair(army, hero)),
	                                window);

	t_counted_ptr<t_scroll_menu> menu = new t_scroll_menu(window);
	int                          count = 0;

	if (possible_skill_cheat(hero, k_skill_tactics))
	{
		handler = add_argument(type_handler, k_skill_tactics);
		menu->add_item("Tactics", handler);
		count++;
	}
	if (possible_skill_cheat(hero, k_skill_toughness))
	{
		handler = add_argument(type_handler, k_skill_toughness);
		menu->add_item("Combat", handler);
		count++;
	}
	if (possible_skill_cheat(hero, k_skill_scouting))
	{
		handler = add_argument(type_handler, k_skill_scouting);
		menu->add_item("Scouting", handler);
		count++;
	}
	if (possible_skill_cheat(hero, k_skill_nobility))
	{
		handler = add_argument(type_handler, k_skill_nobility);
		menu->add_item("Nobility", handler);
		count++;
	}
	if (possible_skill_cheat(hero, k_skill_life))
	{
		handler = add_argument(type_handler, k_skill_life);
		menu->add_item("Life", handler);
		count++;
	}
	if (possible_skill_cheat(hero, k_skill_order))
	{
		handler = add_argument(type_handler, k_skill_order);
		menu->add_item("Order", handler);
		count++;
	}
	if (possible_skill_cheat(hero, k_skill_death))
	{
		handler = add_argument(type_handler, k_skill_death);
		menu->add_item("Death", handler);
		count++;
	}
	if (possible_skill_cheat(hero, k_skill_chaos))
	{
		handler = add_argument(type_handler, k_skill_chaos);
		menu->add_item("Chaos", handler);
		count++;
	}
	if (possible_skill_cheat(hero, k_skill_nature))
	{
		handler = add_argument(type_handler, k_skill_nature);
		menu->add_item("Nature", handler);
		count++;
	}
	if (count == 0)
	{
		ok_dialog(hero->get_name(false) + " can learn no skills");
		return;
	}
	if (count == 1)
		handler();
	else
		menu->open(get_mouse_position(window));
}

// Evidence: the debug map has the name; the only caller has it inline, so the
// linker dropped its own copy.
void t_adventure_frame::cheat_learn_skill()
{
	if (m_map_window->get_object_mover() != NULL)
		return;
	m_map_window->clear_spell_targeter();
	learn_skill_cheat(m_selected_army.get(), m_army_window->get_selected_slot(), this);
}

VA(0x004b8df0, 0x2e)
void learn_spells_cheat(t_creature_array& army, int slot)
{
	t_hero* hero = army[slot].get_hero();

	if (hero == NULL)
		return;
	hero->learn_all_spells_cheat();
	hero->set_spell_points(1000);
}

VA(0x004b8e20, 0x55)
void t_adventure_frame::learn_spells_cheat()
{
	if (m_selected_army == NULL)
		return;
	::learn_spells_cheat(m_selected_army->get_creatures(), m_army_window->get_selected_slot());
}

DATA_AT(0x00a987b8)
static t_external_string const k_text_scenario_information("scenario_information");
DATA_AT(0x00a987a0)
static t_external_string const k_text_kingdom_overview("kingdom_overview");
DATA_AT(0x00a98788)
static t_external_string const k_text_find_hero("find_hero"); // Dead in retail (never read)
DATA_AT(0x00a98770)
static t_external_string const k_text_quests("quests");
DATA_AT(0x00a98758)
t_external_string const k_text_marketplace("marketplace");
DATA_AT(0x00a98740)
static t_external_string const k_text_thieves_guild("thieves_guild");
DATA_AT(0x00a98728)
static t_external_string const k_text_trade("trade");
DATA_AT(0x00a98710)
static t_external_string const k_text_view_world("view_world");
DATA_AT(0x00a986f8)
static t_external_string const k_text_view_puzzle("view_puzzle");
DATA_AT(0x00a986e0)
static t_external_string const k_text_dig_treasure("dig_treasure");
DATA_AT(0x00a986c8)
static t_external_string const k_text_replay_turn("replay_turn");
DATA_AT(0x00a986b0)
static t_external_string const k_text_view_caravans("view_caravans");
// Evidence: the names of these two help texts fit their places in the programs without a
// precompiled header (11 and 5 of 1,024 places), as those of the five behind them do.
DATA_AT(0x00a98698)
static t_external_string const k_text_quest_log_help("view_quests.misc");
DATA_AT(0x00a98680)
static t_external_string const k_text_marketplace_help("trade_resources.misc");
DATA_AT(0x00a98668)
static t_external_string const k_text_thieves_guild_help("thieves_guild_help.misc");
DATA_AT(0x00a98650)
static t_external_string const k_text_trade_help("trade_help.misc");
DATA_AT(0x00a98638)
static t_external_string const k_text_puzzle_help("puzzle_help.misc");
DATA_AT(0x00a98620)
static t_external_string const k_text_dig_help("dig_help.misc");
DATA_AT(0x00a98608)
static t_external_string const k_text_replay_turn_help("replay_turn_help.misc");

VA(0x004ba2b0, 0x7bb)
void t_adventure_frame::game_menu(t_button* button)
{
	if (m_map_window->get_object_mover() != NULL)
		return;
	m_map_window->clear_spell_targeter();

	t_scroll_menu* menu = new t_scroll_menu(this);

	menu->add_item(k_text_scenario_information, bound_handler(*this, &t_adventure_frame::scenario_info));
	menu->add_item(k_text_kingdom_overview, bound_handler(*this, &t_adventure_frame::kingdom_overview));
	menu->add_item(k_text_quests, bound_handler(*this, &t_adventure_frame::quest_log_window), k_text_quest_log_help);
	menu->add_item(k_text_marketplace, bound_handler(*this, &t_adventure_frame::marketplace), k_text_marketplace_help);
	menu->add_item(k_text_thieves_guild, bound_handler(*this, &t_adventure_frame::thieves_guild), k_text_thieves_guild_help);
	menu->add_item(k_text_trade, bound_handler(*this, &t_adventure_frame::kingdom_trade), k_text_trade_help);
	menu->add_item(k_text_view_world, bound_handler(*this, &t_adventure_frame::view_world));
	menu->add_item(k_text_view_puzzle, bound_handler(*this, &t_adventure_frame::puzzle_window), k_text_puzzle_help);
	menu->add_item(k_text_dig_treasure, bound_handler(*this, &t_adventure_frame::dig), k_text_dig_help);
	menu->add_item(k_text_view_caravans, bound_handler(*this, &t_adventure_frame::view_caravan));
	menu->add_item(k_text_replay_turn, bound_handler(*this, &t_adventure_frame::replay_turn), k_text_replay_turn_help);
	if (show_cheat_menus() && m_selected_army != NULL)
	{
		menu->add_item("Unlimited Move", bound_handler(*this, &t_adventure_frame::unlimited_move), "Get Unlimited Movement");

		int slot = m_army_window->get_selected_slot();

		if (slot != t_creature_array::k_no_slot)
		{
			t_hero* hero = m_selected_army->get_creatures()[slot].get_hero();

			if (hero != NULL)
				menu->add_item("Increase Level", bound_handler(*this, &t_adventure_frame::free_experience),
				               "Gain a level of experience");
		}
	}
	menu->open(to_client(button->get_screen_rect()).top_left());
}

VA(0x004baa70, 0x61)
void t_adventure_frame::unlimited_move()
{
	if (m_selected_army == NULL)
		return;
	m_selected_army->change_movement(1000000);
	update_armies();
	refresh_path();
}

VA(0x004baae0, 0x1f1)
bool t_adventure_frame::attach_replay_adventure_map()
{
	if (m_is_replaying == true)
		return true;
	select_army(NULL);
	select_town(NULL, true);
	m_normal_map = m_map;
	m_map = m_replay_map;
	initialize();
	m_is_replaying = true;
	m_playback_is_paused = false;

	t_screen_rect rect(0, 0, 200, 200);
	t_pixel_24    color(0, 0, 0);
	t_pixel_24    shadow_color(200, 200, 200);

	m_replay_text = new t_text_window(get_font(rect.height()), rect, this, k_text_replay_turn, color);
	m_replay_text->set_center_horizontal();
	m_replay_text->set_center_vertical();
	m_replay_text->set_drop_shadow(true, shadow_color);
	return true;
}

VA(0x004bace0, 0xba)
bool t_adventure_frame::attach_normal_adventure_map()
{
	if (!m_is_replaying)
		return true;
	select_army(NULL);
	select_town(NULL, true);
	m_map = m_normal_map;
	m_normal_map = NULL;
	initialize();
	m_is_replaying = false;
	if (m_replay_text != NULL)
	{
		m_replay_text->close();
		m_replay_text = NULL;
	}
	return true;
}

VA(0x004bada0, 0x18a)
t_army* t_adventure_frame::create_army(t_adventure_object* source, t_army* army, t_army* old_army)
{
	if (army == NULL)
		return NULL;
	if (army == old_army)
	{
		if (army->get_creatures().empty())
			return NULL;

		t_adv_map_point point;

		if (!source->find_adjacent_space(point, *army) && !source->find_nearby_space(point, *army))
		{
			assert(false);
			return NULL;
		}
		army = new t_army(old_army);
		army->update_state();
		army->place(*m_map, point);
		update_armies();
		if (!army->is_graveyard() && army->get_owner() != NULL && !army->get_owner()->is_computer())
			select_army(army);
	}
	else if (!update_army(army))
		return NULL;
	return army;
}

VA(0x004baf30, 0x1b1)
void t_adventure_frame::destroy_army(t_counted_ptr<t_army> army)
{
	if (army == m_selected_army)
		select_army(NULL);
	army->destroy();
	m_path_finder->clear();
	update();
}

VA(0x004bb0f0, 0x1c7)
bool t_adventure_frame::update_army(t_army* army)
{
	bool is_empty = army->get_creatures().empty();

	if (!is_empty || army->is_boat())
	{
		army->update_state();
		if (army == m_selected_army.get() && (army->is_graveyard() || is_empty))
			select_army(NULL);
		update();
		return true;
	}
	destroy_army(army);
	return false;
}

VA(0x004bb2c0, 0x263)
void t_adventure_frame::refresh_path()
{
	if (m_selected_army != NULL)
		m_map->display_selection(m_selected_army.get());
	if (m_selected_army == NULL || m_selected_army->get_destination().row < 0 || get_map_window()->get_object_mover() != NULL)
	{
		m_map->clear_path();
		update_buttons();
		return;
	}
	if (!show_move_path())
		return;

	t_adventure_path path;

	if (!m_path_finder->get_path(m_selected_army->get_destination(), path))
	{
		m_selected_army->set_path(path);
		m_map->clear_path();
		update_buttons();
		return;
	}
	m_selected_army->set_path(path);
	m_map->display_path(path, m_selected_army->get_movement());
	update_buttons();
}

VA(0x004bb530, 0x3b0)
void t_adventure_frame::replay_turn()
{
	if (!can_act())
	{
		ok_dialog(get_cannot_act_text(), true, "", true);
		return;
	}
	select_army(NULL);
	select_town(NULL, true);

	t_progress_bar_dialog* dialog = new t_progress_bar_dialog(this, "");
	t_progress_handler*    handler = dialog->get_handler();

	t_game_application::set_cursor_visible(false);
	m_replay_map = m_map->create_replay_map(handler);
	dialog->close();
	t_game_application::set_cursor_visible(true);
	if (m_replay_map != NULL)
	{
		attach_replay_adventure_map();
		m_playback = new t_adventure_event_playback(&*m_map, bound_handler(*this, &t_adventure_frame::replay_turn_finish));
		m_playback->start();
		m_army_window->set_allow_drags(false);
		update();
	}
}

DATA_AT(0x009793f8)
static unsigned long const k_no_sender = 0; // the messages of the connection itself

// The columns of k_creature_cheats.
enum t_creature_cheat_column
{
	k_creature_cheat_command,
	k_creature_cheat_type
};

// The creatures of the cheat menu. Rows of t_cheat_command and t_creature_type: VC6 would put an
// array of structures at a multiple of 8.
DATA_AT(0x009793fc)
static int const k_creature_cheats[][2] = {
	{ k_cheat_peasants, k_creature_peasant },
	{ k_cheat_crossbowmen, k_creature_crossbowman },
	{ k_cheat_squires, k_creature_squire },
	{ k_cheat_ballistae, k_creature_ballista },
	{ k_cheat_pikemen, k_creature_pikeman },
	{ k_cheat_crusaders, k_creature_crusader },
	{ k_cheat_monks, k_creature_monk },
	{ k_cheat_angels, k_creature_archangel },
	{ k_cheat_champions, k_creature_champion },
	{ k_cheat_dwarves, k_creature_dwarf },
	{ k_cheat_halflings, k_creature_halfling },
	{ k_cheat_golems, k_creature_gold_golem },
	{ k_cheat_magi, k_creature_mage },
	{ k_cheat_genies, k_creature_genie },
	{ k_cheat_nagas, k_creature_naga },
	{ k_cheat_dragon_golems, k_creature_dragon_golem },
	{ k_cheat_titans, k_creature_titan },
	{ k_cheat_imps, k_creature_imp },
	{ k_cheat_skeletons, k_creature_skeleton },
	{ k_cheat_zombies, k_creature_zombie },
	{ k_cheat_cerberi, k_creature_cerberus },
	{ k_cheat_gargoyles, k_creature_gargoyle },
	{ k_cheat_ghosts, k_creature_ghost },
	{ k_cheat_mummies, k_creature_mummy },
	{ k_cheat_ice_demons, k_creature_ice_demon },
	{ k_cheat_vampires, k_creature_vampire },
	{ k_cheat_venom_spawn, k_creature_venom_spawn },
	{ k_cheat_devils, k_creature_archdevil },
	{ k_cheat_bone_dragons, k_creature_bone_dragon },
	{ k_cheat_bandits, k_creature_bandit },
	{ k_cheat_orcs, k_creature_orc },
	{ k_cheat_pirates, k_creature_pirate },
	{ k_cheat_troglodytes, k_creature_troglodyte },
	{ k_cheat_beholders, k_creature_beholder },
	{ k_cheat_medusae, k_creature_medusa },
	{ k_cheat_minotaur, k_creature_minotaur },
	{ k_cheat_trolls, k_creature_troll },
	{ k_cheat_efreeti, k_creature_efreet },
	{ k_cheat_nightmares, k_creature_nightmare },
	{ k_cheat_black_dragons, k_creature_black_dragon },
	{ k_cheat_hydras, k_creature_hydra },
	{ k_cheat_leprechauns, k_creature_leprechaun },
	{ k_cheat_sprites, k_creature_sprite },
	{ k_cheat_wolves, k_creature_wolf },
	{ k_cheat_air_elementals, k_creature_air_elemental },
	{ k_cheat_earth_elementals, k_creature_earth_elemental },
	{ k_cheat_elves, k_creature_elf },
	{ k_cheat_fire_elementals, k_creature_fire_elemental },
	{ k_cheat_satyrs, k_creature_satyr },
	{ k_cheat_water_elementals, k_creature_water_elemental },
	{ k_cheat_white_tigers, k_creature_white_tiger },
	{ k_cheat_griffins, k_creature_griffin },
	{ k_cheat_unicorn, k_creature_unicorn },
	{ k_cheat_faerie_dragons, k_creature_faerie_dragon },
	{ k_cheat_mantises, k_creature_mantis },
	{ k_cheat_phoenix, k_creature_phoenix },
	{ k_cheat_berserkers, k_creature_berserker },
	{ k_cheat_centaurs, k_creature_centaur },
	{ k_cheat_harpies, k_creature_harpy },
	{ k_cheat_mermaids, k_creature_mermaid },
	{ k_cheat_nomads, k_creature_nomad },
	{ k_cheat_cyclopes, k_creature_cyclops },
	{ k_cheat_ogre_magi, k_creature_ogre_mage },
	{ k_cheat_behemoth, k_creature_behemoth },
	{ k_cheat_sea_monster, k_creature_sea_monster },
	{ k_cheat_thunderbirds, k_creature_thunderbird },
	{ k_cheat_waspworts, k_creature_waspwort },
	{ k_cheat_goblin_knights, k_creature_goblin_knight },
	{ k_cheat_catapults, k_creature_catapult },
	{ k_cheat_evil_sorceresses, k_creature_evil_sorceress },
	{ k_cheat_dark_champions, k_creature_dark_champion },
	{ k_cheat_mega_dragons, k_creature_mega_dragon },
	{ k_cheat_gargantuans, k_creature_gargantuan },
	{ k_cheat_frenzied_gnashers, k_creature_frenzied_gnasher },
};

unsigned int const k_creature_cheat_count = ELEMENTS_OF(k_creature_cheats);

VA(0x004bb8e0, 0x231)
void t_adventure_frame::replay_turn_finish()
{
	// Evidence: the last test has no `!= NULL`. new_campaign copies this body, and with one it is
	// another function in Complete, the Chinese edition and 2.2. If the test of m_replay_map has
	// none instead, five callers are.
	if (m_is_replaying && m_replay_map != NULL && dynamic_cast<t_adventure_event_playback*>(m_playback.get()))
	{
		m_playback->stop();
		attach_normal_adventure_map();
		m_replay_map = NULL;
		m_playback = NULL;
		m_army_window->set_allow_drags(true);
		update();
	}
}

// Evidence: the debug map has the name; the only caller has it inline, so the
// linker dropped its own copy. The registers of the caller ask for the reference to the traits. The
// debug build does not have the test of the expansion.
bool create_creature_cheat(int command, t_creature_array& army)
{
	for (int i = 0; i < k_creature_cheat_count; i++)
	{
		if (k_creature_cheats[i][k_creature_cheat_command] == command)
		{
			t_creature_type          type = static_cast<t_creature_type>(k_creature_cheats[i][k_creature_cheat_type]);
			t_creature_traits const& traits = get_traits(type);

			if (traits.expansion <= get_installed_expansion())
				army.add(type, 20);
			return true;
		}
	}
	return false;
}

// Evidence: key_down tests m_playback once more before both calls.
void t_adventure_frame::pause_playback()
{
	if (m_playback != NULL)
	{
		m_playback->pause();
		m_playback_is_paused = true;
	}
}

void t_adventure_frame::resume_playback()
{
	if (m_playback != NULL)
	{
		m_playback->resume();
		m_playback_is_paused = false;
	}
}

VA(0x004bbb20, 0xe2)
std::string t_adventure_frame::get_cannot_act_text() const
{
	if (m_playback != NULL)
		return m_playback->get_cannot_act_text();
	return "";
}

// Evidence: the registers of the destructor, which has it inline, ask for the reference to the
// traits.
VA(0x004bbc10, 0x3d)
void disable_newer_creature_cheats()
{
	for (int i = 0; i < k_creature_cheat_count; i++)
	{
		t_creature_type          type = static_cast<t_creature_type>(k_creature_cheats[i][k_creature_cheat_type]);
		t_creature_traits const& traits = get_traits(type);

		if (traits.expansion > get_installed_expansion())
			enable_menu_item(k_creature_cheats[i][k_creature_cheat_command], false);
	}
}

// Turns a command of the cheat menu into the artifact that it gives, in its default form. The
// adventure map and the army dialogs both ask here. False if the command is none of these.
VA(0x004bbc50, 0x19c1)
bool create_artifact_cheat(int command, t_artifact& artifact)
{
	switch (command)
	{
	case k_cheat_leather_armor:
		artifact = get_default_artifact(k_artifact_leather_armor);
		return true;
	case k_cheat_chainmail:
		artifact = get_default_artifact(k_artifact_chainmail);
		return true;
	case k_cheat_elven_chainmail:
		artifact = get_default_artifact(k_artifact_elven_chainmail);
		return true;
	case k_cheat_plate_mail:
		artifact = get_default_artifact(k_artifact_plate_mail);
		return true;
	case k_cheat_shield:
		artifact = get_default_artifact(k_artifact_shield);
		return true;
	case k_cheat_crossbow:
		artifact = get_default_artifact(k_artifact_crossbow);
		return true;
	case k_cheat_longbow:
		artifact = get_default_artifact(k_artifact_longbow);
		return true;
	case k_cheat_mages_staff:
		artifact = get_default_artifact(k_artifact_mages_staff);
		return true;
	case k_cheat_axe:
		artifact = get_default_artifact(k_artifact_axe);
		return true;
	case k_cheat_longsword:
		artifact = get_default_artifact(k_artifact_longsword);
		return true;
	case k_cheat_greatsword:
		artifact = get_default_artifact(k_artifact_greatsword);
		return true;
	case k_cheat_telescope:
		artifact = get_default_artifact(k_artifact_telescope);
		return true;
	case k_cheat_shield_of_light:
		artifact = get_default_artifact(k_artifact_shield_of_light);
		return true;
	case k_cheat_leprechauns_ring:
		artifact = get_default_artifact(k_artifact_leprechauns_ring);
		return true;
	case k_cheat_poison_ring:
		artifact = get_default_artifact(k_artifact_poison_ring);
		return true;
	case k_cheat_lesser_ring_of_vulnerability:
		artifact = get_default_artifact(k_artifact_lesser_ring_of_vulnerability);
		return true;
	case k_cheat_ring_of_greater_negation:
		artifact = get_default_artifact(k_artifact_greater_ring_of_vulnerability);
		return true;
	case k_cheat_equestrians_gloves:
		artifact = get_default_artifact(k_artifact_equestrians_gloves);
		return true;
	case k_cheat_binding_liquid:
		artifact = get_default_artifact(k_artifact_binding_liquid);
		return true;
	case k_cheat_cloud_of_despair:
		artifact = get_default_artifact(k_artifact_cloud_of_despair);
		return true;
	case k_cheat_holy_water:
		artifact = get_default_artifact(k_artifact_holy_water);
		return true;
	case k_cheat_kreegan_fire:
		artifact = get_default_artifact(k_artifact_kreegan_fire);
		return true;
	case k_cheat_potion_of_cold:
		artifact = get_default_artifact(k_artifact_potion_of_cold);
		return true;
	case k_cheat_potion_of_endurance:
		artifact = get_default_artifact(k_artifact_potion_of_endurance);
		return true;
	case k_cheat_potion_of_fire_resistance:
		artifact = get_default_artifact(k_artifact_potion_of_fire_resistance);
		return true;
	case k_cheat_potion_of_healing:
		artifact = get_default_artifact(k_artifact_potion_of_healing);
		return true;
	case k_cheat_potion_of_health:
		artifact = get_default_artifact(k_artifact_potion_of_health);
		return true;
	case k_cheat_potion_of_luck:
		artifact = get_default_artifact(k_artifact_potion_of_luck);
		return true;
	case k_cheat_potion_of_mana:
		artifact = get_default_artifact(k_artifact_potion_of_mana);
		return true;
	case k_cheat_potion_of_mirth:
		artifact = get_default_artifact(k_artifact_potion_of_mirth);
		return true;
	case k_cheat_potion_of_precognition:
		artifact = get_default_artifact(k_artifact_potion_of_precognition);
		return true;
	case k_cheat_potion_of_quickness:
		artifact = get_default_artifact(k_artifact_potion_of_quickness);
		return true;
	case k_cheat_potion_of_restoration:
		artifact = get_default_artifact(k_artifact_potion_of_restoration);
		return true;
	case k_cheat_vial_of_blinding_smoke:
		artifact = get_default_artifact(k_artifact_vial_of_blinding_smoke);
		return true;
	case k_cheat_potion_of_strength:
		artifact = get_default_artifact(k_artifact_potion_of_strength);
		return true;
	case k_cheat_vial_of_acid:
		artifact = get_default_artifact(k_artifact_vial_of_acid);
		return true;
	case k_cheat_vial_of_choking_gas:
		artifact = get_default_artifact(k_artifact_vial_of_choking_gas);
		return true;
	case k_cheat_vial_of_poison:
		artifact = get_default_artifact(k_artifact_vial_of_poison);
		return true;
	case k_cheat_dagger_of_despair:
		artifact = get_default_artifact(k_artifact_tynans_dagger_of_despair);
		return true;
	case k_cheat_sword_of_the_gods:
		artifact = get_default_artifact(k_artifact_sword_of_the_gods);
		return true;
	}
	return false;
}

// Evidence: is_network is a local. With the call in the condition the function costs 5 tuples less,
// and Complete and the Chinese edition both refuse it. A const local would do as well. The debug
// build has one switch and no test of the network, and it ends the turn of the auto play before
// it checks the menu item.
VA(0x004bd620, 0x903)
bool t_adventure_frame::menu_click(int item)
{
	if (!is_visible())
		return false;
	if (m_map_window->get_object_mover() != NULL)
		return false;
	switch (item)
	{
	case k_menu_quit:
		quit();
		return true;
	case k_menu_load_game:
		load_game();
		return true;
	case k_menu_save_game:
		save_game();
		return true;
	case k_menu_new_game:
		new_scenario();
		return true;
	}

	bool is_network = m_map->is_network();

	if (!is_network)
	{
		switch (item)
		{
		case k_cheat_unlimited_movement:
			if (m_selected_army != NULL)
				unlimited_move();
			return true;
		case k_cheat_increase_level:
			if (m_selected_army != NULL)
				free_experience();
			return true;
		case k_cheat_gain_skill:
			if (m_selected_army != NULL)
				cheat_learn_skill();
			return true;
		case k_cheat_learn_spells:
			learn_spells_cheat();
			return true;
		case k_cheat_free_materials:
			m_map->add_free_materials();
			update_funds();
			return true;
		case k_menu_suspend_animation:
			set_show_adventure_animations(false);
			m_map_window->enable_animation(false);
			return true;
		case k_menu_resume_animation:
			set_show_adventure_animations(true);
			m_map_window->enable_animation(true);
			return true;
		case k_cheat_auto_play:
			set_enable_auto_play(!get_enable_auto_play());
			toggle_players_as_ai(get_enable_auto_play());
			if (get_enable_auto_play())
				m_map->stop_event_record();
			else
				m_map->start_event_record();
			check_menu_item(k_cheat_auto_play, get_enable_auto_play());
			if (get_enable_auto_play())
				end_turn_click(NULL);
			return true;
		case k_cheat_shroud_fow:
			set_enable_shroud(!get_enable_shroud());
			if (m_map.get() != NULL)
			{
				if (get_enable_shroud())
					set_team_view();
				else
					set_team_view(k_team_view_everything);
				reset_pathfinder();
			}
			check_menu_item(k_cheat_shroud_fow, get_enable_shroud());
			return true;
		case k_cheat_win_scenario:
		case k_cheat_lose_scenario:
			{
				t_counted_ptr<t_adventure_frame> frame = this; // the end of the game closes the window

				game_over(item == k_cheat_win_scenario ? k_game_over_won : k_game_over_lost, m_map->get_local_player().get_team(),
				          true);
			}
			return true;
		// Typed as codes, the next three only mark the player as a cheater; they do nothing else.
		case k_cheat_max_luck:
			return true;
		case k_cheat_max_morale:
			return true;
		case k_cheat_reveal_puzzle_map:
			return true;
		case k_menu_dump_entire_map_image:
			dump_entire_map_image(*m_map, m_map_window->get_view_level());
			return true;
		case k_menu_verify_external_strings:
			verify_external_strings();
			return true;
		default:
		{
			t_artifact artifact;

			if (m_selected_army != NULL && create_artifact_cheat(item, artifact))
			{
				m_selected_army->get_creatures().add(artifact);
				return true;
			}
			if (m_selected_army != NULL && create_creature_cheat(item, m_selected_army->get_creatures()))
			{
				update();
				return true;
			}
		}
		}
	}
	return t_window::menu_click(item);
}

// Evidence: folded with t_network_setup::get_difficulty.
t_adventure_map_window* t_adventure_frame::get_map_window() const
{
	return m_map_window;
}

VA(0x004bdf30, 0x11e)
void t_adventure_frame::set_army_mode(bool army_mode)
{
	// Dead in retail (never used).
	//
	// Evidence: the debug build calls the constructor of a local of 4 bytes here and never uses it.
	// To which list the iterator belonged is ours.
	std::list<t_counted_ptr<t_army> >::iterator i;

	m_army_mode = army_mode;
	if (army_mode)
	{
		m_town_list->select_town(NULL);
		if (m_army_window != NULL)
		{
			if (m_selected_army == NULL)
				m_army_window->set_army(NULL);
			else
			{
				m_army_window->set_army(&m_selected_army->get_creatures());
				m_creature_details.set_boat(m_selected_army->is_boat());
				m_map->display_selection(m_selected_army.get());
			}
		}
	}
	else
	{
		m_army_list->select_army(NULL);
		if (m_army_window != NULL)
		{
			if (m_selected_town == NULL)
				m_army_window->set_army(NULL);
			else
			{
				m_army_window->set_army(&m_selected_town->get_garrison());
				m_creature_details.set_boat(false);
			}
		}
		m_map->clear_selection();
	}
}

VA(0x004be050, 0xd)
void t_adventure_frame::set_in_combat(bool in_combat)
{
	m_in_combat = in_combat;
}

VA(0x004be060, 0xeb)
t_direction t_adventure_frame::get_scroll_direction(t_screen_point const& point, int& border_distance) const
{
	int distance;

	border_distance = point.x;
	if (border_distance <= k_scroll_border)
	{
		if (point.y <= k_scroll_border)
		{
			if (border_distance > point.y)
				border_distance = point.y;
			return k_direction_northwest;
		}
		distance = get_client_rect().bottom - point.y;
		if (border_distance > distance)
			border_distance = distance;
		if (distance <= k_scroll_border)
			return k_direction_southwest;
		return k_direction_west;
	}
	border_distance = get_client_rect().right - point.x;
	if (border_distance <= k_scroll_border)
	{
		if (point.y <= k_scroll_border)
		{
			if (point.y < border_distance)
				border_distance = point.y;
			return k_direction_northeast;
		}
		distance = get_client_rect().bottom - point.y;
		if (border_distance > distance)
			border_distance = distance;
		if (distance <= k_scroll_border)
			return k_direction_southeast;
		return k_direction_east;
	}
	border_distance = point.y;
	if (border_distance <= k_scroll_border)
		return k_direction_north;
	border_distance = get_client_rect().bottom - point.y;
	if (border_distance <= k_scroll_border)
		return k_direction_south;
	return k_direction_count;
}

VA(0x004be150, 0x96)
void t_adventure_frame::mouse_move(t_mouse_event const& event)
{
	if (m_mouse_scrolls || m_keys_scroll || !m_can_scroll)
		return;
	if (get_mouse_position(this) != event.point)
		return;
	m_mouse_scroll_direction = get_scroll_direction(event.point, m_border_distance);
	if (m_mouse_scroll_direction == k_direction_count)
		return;
	m_mouse_scrolls = true;
	if (!is_active())
		resume_idle_processing();
	on_idle();
}

VA(0x004be1f0, 0x4c)
void t_adventure_frame::on_close()
{
	m_chat_window = NULL;
	call_listeners(&t_adventure_frame_listener::on_frame_closed);
}

VA(0x004be240, 0x19a)
void t_adventure_frame::on_idle()
{
	if ((!m_mouse_scrolls && !m_keys_scroll) || !m_can_scroll)
	{
		suspend_idle_processing();
		set_cursor(m_sample_cursor);
		return;
	}

	int         border_distance = m_border_distance;
	t_direction direction = m_key_scroll_direction;

	if (m_mouse_scrolls && !m_keys_scroll)
	{
		t_screen_point point = get_mouse_position(this);

		direction = get_scroll_direction(point, border_distance);
		if (!is_point_in_rect(point, get_client_rect()) || direction == k_direction_count)
		{
			m_mouse_scrolls = false;
			set_cursor(m_sample_cursor);
			suspend_idle_processing();
			return;
		}
	}
	if (direction != k_direction_count)
	{
		int step = m_scroll_step;

		m_scroll_cursor.set_frame(get_direction_name(direction));
		set_cursor(m_scroll_cursor.window);

		// The directions of the map are turned by an eighth against those of the screen.
		direction = clockwise(direction, 1);

		t_map_point_2d offset = get_direction_offset(direction);
		t_screen_point delta;
		t_screen_point position = m_map_window->get_view_pos();

		// Almost at the border.
		if (border_distance < 5)
			step *= 4;
		delta.x = offset.column * step;
		delta.y = offset.row * step;
		m_map_window->move_view(position + delta);
		m_key_scroll_direction = get_key_direction();
	}
	else
		m_keys_scroll = false;
}

// Evidence: the debug map has the name; every caller has it inline, so the
// linker dropped its own copy.
void t_adventure_frame::keyboard_scroll(t_direction direction)
{
	m_keys_scroll = true;
	m_key_scroll_direction = direction;
	if (!is_active())
		resume_idle_processing();
}

// Evidence: the debug map has the name; every caller has it inline, so the
// linker dropped its own copy.
void t_adventure_frame::select_first_item()
{
	t_player& player = m_map->get_local_player();

	if (player.get_armies()->size() > 0)
		select_army(player.get_armies()->front());
	else if (player.get_towns()->size() > 0)
		select_town(player.get_towns()->front(), true);
	else
	{
		select_army(NULL);
		select_town(NULL, true);
	}
}

// With a town selected the army that was selected before moves, and the town stays selected.
// move_selected_army() selects the army first.
VA(0x004be3e0, 0x27f)
void t_adventure_frame::keyboard_move_army(t_direction direction)
{
	if (m_selected_army.get() != NULL && !get_map_window()->get_object_mover())
	{
		t_adv_map_point position = m_selected_army->get_position();
		t_adv_map_point point = position + get_direction_offset(direction);

		if (get_map()->is_valid(point))
		{
			t_adventure_path        path;
			t_adventure_map*        map = get_map();
			t_adventure_tile const& tile = (*map)[point]; // Dead in retail (never read)

			if (map->is_ramp_open(position, direction))
				point.on_bridge = !point.on_bridge;
			get_path_finder()->get_path(point, path);
			if (path.size() == 1)
			{
				m_selected_army->set_path(path);
				if (m_selected_army->get_destination() == point)
					start_army_moving(m_selected_army.get());
			}
		}
	}
	else
		m_map_window->halt_movement();
}

VA(0x004be660, 0x149)
bool t_adventure_frame::key_up(t_key_event event)
{
	if (event.check_key_event(k_key_enter))
	{
		if (g_enter_down_was_pressed)
			move_selected_army(NULL);
		g_enter_down_was_pressed = false;
		return true;
	}
	return false;
}

VA(0x004be7b0, 0xed5)
bool t_adventure_frame::key_down(t_key_event event)
{
	if (event.check_key_event(g_chat_key))
	{
		if (m_chat_processor != NULL)
		{
			if (m_chat_window == NULL)
				m_chat_window = new t_chat_window(this, m_chat_processor);
			else
			{
				m_chat_window->close();
				m_chat_window = NULL;
			}
		}
		return true;
	}
	if (t_window::key_down(event))
		return true;
	if (m_is_replaying)
	{
		if (m_playback->can_be_paused() && event.check_key_event(' '))
		{
			if (m_playback_is_paused)
				resume_playback();
			else
				pause_playback();
			return true;
		}
		if (m_playback->can_be_stopped())
		{
			replay_turn_finish();
			return true;
		}
		return false;
	}
	if (!t_game_application::is_cursor_visible())
		return false;
	if (event.check_key_event(k_key_enter))
		g_enter_down_was_pressed = true;
	if (event.check_key_event(k_hot_key_overview.c_str()[0]))
	{
		kingdom_overview_click(NULL);
		return true;
	}
	if (event.check_key_event(k_hot_key_cast_spell.c_str()[0]))
	{
		spellbook_click(NULL);
		return true;
	}
	if (event.check_key_event(k_hot_key_under_over.c_str()[0]))
	{
		layer_view_click(NULL);
		return true;
	}
	if (event.check_key_event(k_hot_key_end_turn.c_str()[0]))
	{
		end_turn_click(NULL);
		return true;
	}
	if (event.check_key_event(k_key_f1))
	{
		// Nothing: the frame does not use the key.
	}
	else if (event.check_key_event(k_key_f4))
	{
		toggle_fullscreen();
		return true;
	}
	else if (event.check_key_event(k_hot_key_new_scenario.c_str()[0], k_alt_modifier))
	{
		if (!get_network_manager()->is_active())
			new_scenario();
		return true;
	}
	else if (event.check_key_event(k_hot_key_new_campaign.c_str()[0], k_alt_modifier))
	{
		if (!get_network_manager()->is_active())
			new_campaign();
		return true;
	}
	else if (event.check_key_event(k_hot_key_load_game.c_str()[0], k_alt_modifier))
	{
		load_game();
		return true;
	}
	else if (event.check_key_event(k_hot_key_save_game.c_str()[0], k_alt_modifier))
	{
		save_game();
		return true;
	}
	else if (event.check_key_event(k_hot_key_options.c_str()[0], k_alt_modifier))
	{
		options();
		return true;
	}
	else if (event.check_key_event(k_hot_key_quit.c_str()[0], k_alt_modifier))
	{
		quit();
		return true;
	}
	else if (event.check_key_event(k_key_escape))
	{
		select_army(NULL);
		select_town(NULL, true);
		m_map->clear_path();
		m_map->clear_selection();
		return true;
	}
	else if (event.check_key_event(k_hot_key_marketplace.c_str()[0]))
	{
		marketplace();
		return true;
	}
	else if (event.check_key_event(k_hot_key_thieves_guild.c_str()[0]))
	{
		thieves_guild();
		return true;
	}
	else if (event.check_key_event(k_hot_key_kingdom_trade.c_str()[0]))
	{
		kingdom_trade();
		return true;
	}
	else if (event.check_key_event(k_hot_key_dig.c_str()[0]))
	{
		dig();
		return true;
	}
	else if (event.check_key_event(k_hot_key_view_world.c_str()[0]))
	{
		view_world();
		return true;
	}
	else if (event.check_key_event(k_hot_key_replay_turn.c_str()[0]))
	{
		replay_turn();
		return true;
	}
	else if (event.check_key_event(k_hot_key_restart_game.c_str()[0], k_alt_modifier))
	{
		if (!get_network_manager()->is_active())
			restart_game();
		return true;
	}
	else if (event.check_key_event(k_hot_key_scenario_info.c_str()[0]))
	{
		scenario_info();
		return true;
	}
	else if (event.check_key_event(k_hot_key_view_caravan.c_str()[0]))
	{
		view_caravan();
		return true;
	}
	else if (event.check_key_event(k_hot_key_wake_army.c_str()[0]))
	{
		sleep_selected_army(false);
		return true;
	}
	else if (event.check_key_event(k_hot_key_sleep_army.c_str()[0]))
	{
		sleep_selected_army(true);
		return true;
	}
	else if (event.check_key_event(k_hot_key_puzzle.c_str()[0]))
	{
		puzzle_window();
		return true;
	}
	else if (event.check_key_event(k_hot_key_next_hero.c_str()[0]))
	{
		if (m_army_list)
			m_army_list->move_selection_over_sleepers(1, true);
		return true;
	}
	else if (event.check_key_event(k_hot_key_next_town.c_str()[0]))
	{
		if (m_town_list != NULL)
			m_town_list->move_selection_and_select(1, true);
		return true;
	}
	else if (event.check_key_event(k_hot_key_quest_log.c_str()[0]))
	{
		quest_log_window();
		return true;
	}
	else if (event.check_key_event(k_key_home))
	{
		center_view_on_selected_creature();
		return true;
	}
	else if (event.code == k_key_left || event.code == k_key_up || event.code == k_key_down || event.code == k_key_right
	    || event.code == k_keypad_1 || event.code == k_keypad_2 || event.code == k_keypad_3 || event.code == k_keypad_4
	    || event.code == k_keypad_6 || event.code == k_keypad_7 || event.code == k_keypad_8 || event.code == k_keypad_9)
	{
		t_direction direction = get_key_direction();

		if (event.control_key)
			keyboard_scroll(direction);
		else
			keyboard_move_army(direction);
		return true;
	}
	// Dead in retail (never reached): the key has been looked for above.
	else if (event.check_key_event(k_key_home))
		return true;
	else if (event.check_key_event(k_key_tab))
	{
		if (g_cheats_window != NULL && g_cheats_window->is_open())
			g_cheats_window->close();
		if (m_map->is_network())
			return true;
		g_cheats_window = NULL;
		g_cheats_window = new t_dialog_cheat(this, get_map());
		return true;
	}
	return false;
}

VA(0x004bf690, 0x2e)
bool t_adventure_frame::key_press(char character)
{
	switch (character)
	{
	case '`':
		if (memory_window_is_open())
			close_memory_window();
		else
			show_memory_window();
		return true;
	}
	return t_window::key_press(character);
}

DATA_AT(0x00a985f0)
static t_external_string const k_text_kingdom_trade_title("title.kingdom_trade");
DATA_AT(0x00a985d8)
static t_external_string const k_text_kingdom_trade_intro("description.kingdom_trade");
DATA_AT(0x00a985c0)
static t_external_string const k_text_kingdom_trade_no_allies("kingdom_trade_no_allies.misc");

VA(0x004bf9f0, 0x320)
void t_adventure_frame::kingdom_trade()
{
	if (!can_act())
	{
		ok_dialog(get_cannot_act_text(), true, "", true);
		return;
	}

	bool found = false;

	for (int i = 0; i < m_map->get_player_count(); i++)
	{
		t_player& player = *m_map->get_players()[i];

		if (is_ally(&m_map->get_local_player(), &player))
		{
			found = true;
			break;
		}
	}
	if (found)
	{
		t_counted_ptr<t_dialog_kingdom_trade> dialog = new t_dialog_kingdom_trade(this);

		dialog->init_dialog(k_text_kingdom_trade_title, k_text_kingdom_trade_intro);
		dialog->run_modal();
		update_funds();
		return;
	}
	ok_dialog(k_text_kingdom_trade_no_allies);
}

DATA_AT(0x00a985a8)
static t_external_string const k_text_marketplace_title("market_place.misc");
DATA_AT(0x00a98590)
static t_external_string const k_text_marketplace_intro("market_place_intro.misc");

VA(0x004bff30, 0x1e4)
void t_adventure_frame::marketplace()
{
	if (!can_act())
	{
		ok_dialog(get_cannot_act_text(), true, "", true);
		return;
	}
	if (m_map_window->get_object_mover() != NULL)
		return;

	t_counted_ptr<t_dialog_marketplace> dialog = new t_dialog_marketplace(this, this);

	dialog->init_dialog(this, k_text_marketplace_title, k_text_marketplace_intro, 3);
	dialog->run_modal();
	update_funds();
}

VA(0x004c0120, 0xaa)
void t_adventure_frame::scenario_info()
{
	t_counted_ptr<t_scenario_info_window> window = new t_scenario_info_window(this, m_map.get());

	window->run_modal();
}

VA(0x004c01d0, 0x8)
void t_adventure_frame::kingdom_overview_click(t_button* button)
{
	kingdom_overview();
}

VA(0x004c01e0, 0xcb)
void t_adventure_frame::kingdom_overview()
{
	t_counted_ptr<t_kingdom_overview_window> window = new t_kingdom_overview_window(this, this, &m_map->get_local_player());

	window->run_modal();
}

VA(0x004c02b0, 0xaa)
void t_adventure_frame::thieves_guild()
{
	t_counted_ptr<t_thieves_guild_window> window = new t_thieves_guild_window(this, *m_map);

	window->run_modal();
}

// Dead in retail (never called): the menu asks for the window itself.
void t_adventure_frame::quest_log_click(t_button* button)
{
	quest_log_window();
}

VA(0x004c0360, 0x8e)
void t_adventure_frame::quest_log_window()
{
	t_counted_ptr<t_quest_log_window> window = new t_quest_log_window(this, this);

	window->run_modal();
}

DATA_AT(0x00a98578)
static t_external_string const k_text_no_obelisks_visited("no_obelisks_visited.dialog");

// Dead in retail (never called): the menu asks for the window itself.
void t_adventure_frame::puzzle_window_click(t_button* button)
{
	puzzle_window();
}

VA(0x004c0500, 0x225)
void t_adventure_frame::puzzle_window()
{
	bool      visited = false;
	t_player* player = &m_map->get_local_player();

	for (t_obelisk_color color = k_obelisk_gold; color < k_obelisk_color_count; enum_incr(color))
	{
		if (m_map->get_required_obelisks(color) > 0 && player->get_obelisk_count(color) > 0)
			visited = true;
	}
	if (!visited)
	{
		ok_dialog(k_text_no_obelisks_visited, false);
		return;
	}

	t_counted_ptr<t_puzzle_window> window = new t_puzzle_window(this, this, &m_map->get_local_player(), k_no_obelisk_color);

	window->run_modal();
}

VA(0x004c0730, 0xb9)
void t_adventure_frame::view_caravan()
{
	t_counted_ptr<t_dialog_caravan_view> dialog = new t_dialog_caravan_view(this, this, *m_map);

	if (dialog->init_dialog(NULL))
		dialog->run_modal();
}

VA(0x004c07f0, 0x126)
void t_adventure_frame::view_world()
{
	t_screen_point center = m_map_window->get_view_pos() + m_map_window->get_view_size() / 2;
	int            level = m_map_window->get_view_level();
	int            team = m_map_window->get_team_view();

	t_counted_ptr<t_view_world_dialog> dialog = new t_view_world_dialog(this, *m_map, center, level, team);

	dialog->run_modal();
}

VA(0x004c0920, 0x524)
bool t_adventure_frame::process_message(t_counted_ptr<t_network_message> message)
{
	t_network_message_type type = message->get_type();

	switch (type)
	{
	case k_message_chat:
		if (type == k_message_chat && m_chat_window == NULL)
			get_dialog_sound(k_dialog_sound_cyclops_melee)->play(get_sound_volume());
		return false;
	case k_message_quick_combat_question:
		send_quick_combat_response(message.get());
		return true;
	case k_message_map_replaced:
		net_map_replace(message);
		break;
	case k_message_player_left:
	{
		std::pair<t_message_map::iterator, bool> result =
		    m_pending_messages.insert(t_message_map::value_type(k_no_sender, t_message_list()));

		result.first->second.push_back(message);
		return true;
	}
	case k_message_map_changed:
	{
		int count = m_map->get_player_count();
		int i;

		for (i = 0; i < count; i++)
		{
			if (m_map->get_player(i).get_network_id() == message->get_sender_id())
				break;
		}

		// Retail bug: the number that is found here should name the list below, but nobody uses
		// it. If a player retires and the others have read that before the map comes, the sender
		// is no player any more. Then the map waits in a list that nobody reads, and so does the
		// game.
		unsigned long player_id = message->get_sender_id();

		if (i == count)
			player_id = m_map->get_current_player().get_network_id();

		std::pair<t_message_map::iterator, bool> result =
		    m_pending_messages.insert(t_message_map::value_type(message->get_sender_id(), t_message_list()));

		result.first->second.push_back(message);
		return true;
	}
	case k_message_game_over:
	{
		int count = m_map->get_player_count();

		for (int i = 0; i < count; i++)
			m_is_out_of_game[i] = true;
	}
	// The message is kept as well, like those that follow.
	case k_message_disconnected:
	case k_message_begin_turn:
	case k_message_player_retired:
	case k_message_player_eliminated:
	case k_message_adventure_event:
	case k_message_hold_updates:
	case k_message_choose_skill:
	case k_message_max_level_reached:
	case k_message_new_class:
	case k_message_learned_spells:
	case k_message_full_army:
	case k_message_town_lost:
	case k_message_caravans_killed:
	case k_message_player_funds:
	case k_message_enemy_charm_result:
	case k_message_combat_start:
	case k_message_combat_report:
	case k_message_necromancy_results:
	case k_message_booty:
	case k_message_prisoners:
	case k_message_gateway_battle:
	{
		std::pair<t_message_map::iterator, bool> result =
		    m_pending_messages.insert(t_message_map::value_type(message->get_sender_id(), t_message_list()));

		result.first->second.push_back(message);
		return true;
	}
	}
	return false;
}

// Evidence: process_queued_messages calls net_drop although it has room for a copy, so it
// reaches it through a function that it has inline. The debug map has the names and parameters
// of this one and of the next.
bool t_adventure_frame::net_async_disconnected(long reason)
{
	DEBUG_MESSAGE("net_async_disconnected\n");
	net_drop(NULL);
	return true;
}

bool t_adventure_frame::net_async_drop_player(unsigned long player_id)
{
	if (player_id == get_network_manager()->get_local_player_id())
		net_connection_lost();
	else
		net_drop_player(player_id);
	return true;
}

VA(0x004c0eb0, 0x8a8)
void t_adventure_frame::process_queued_messages(unsigned long player_id)
{
	t_message_map::iterator position = m_pending_messages.find(player_id);

	if (position == m_pending_messages.end() || position->second.empty())
		return;

	t_message_list& messages = position->second;

	while (!messages.empty() && !m_map->is_game_over())
	{
		t_counted_ptr<t_network_message> message = messages.front();

		message->reset_for_read();

		t_network_message_type type = message->get_type();

		// These can open a dialog or change the map under one.
		switch (type)
		{
		case k_message_player_left:
		case k_message_map_changed:
		case k_message_game_over:
		case k_message_player_eliminated:
		case k_message_choose_skill:
		case k_message_max_level_reached:
		case k_message_new_class:
		case k_message_learned_spells:
		case k_message_full_army:
		case k_message_town_lost:
		case k_message_caravans_killed:
		case k_message_enemy_charm_result:
		case k_message_combat_start:
		case k_message_combat_report:
		case k_message_necromancy_results:
		case k_message_booty:
		case k_message_prisoners:
		case k_message_gateway_battle:
			if (!close_modal_dialog())
			{
				void (t_adventure_frame::*function)() = &t_adventure_frame::process_queued_messages;

				m_process_messages_callback.start(0, bound_handler(*this, function));
				return;
			}
			break;
		}
		messages.pop_front();
		switch (type)
		{
		case k_message_player_eliminated:
			net_player_eliminated(message);
			break;
		case k_message_disconnected:
			net_async_disconnected(get<int>(*message));
			break;
		case k_message_player_left:
			net_async_drop_player(get<unsigned long>(*message));
			break;
		case k_message_game_over:
			net_game_over(message);
			break;
		case k_message_map_changed:
			net_map_delta(message);
			break;
		case k_message_player_retired:
			net_player_retired(message.get());
			break;
		case k_message_hold_updates:
			net_hold_updates(message.get());
			break;
		case k_message_choose_skill:
			receive_skill_choice(message.get(), this, m_map.get());
			break;
		case k_message_max_level_reached:
			receive_max_level_reached(message.get(), this);
			break;
		case k_message_new_class:
			receive_new_class(*message);
			break;
		case k_message_learned_spells:
			receive_learned_spells(this, *message);
			break;
		case k_message_full_army:
			receive_full_army(this, m_map.get(), message.get());
			break;
		case k_message_town_lost:
			receive_town_lost(message.get());
			break;
		case k_message_caravans_killed:
			receive_killed_caravans(message.get());
			break;
		case k_message_combat_start:
			receive_combat_start(this, *message);
			break;
		case k_message_enemy_charm_result:
			receive_enemy_charm_result(message, this);
			break;
		case k_message_combat_report:
			receive_combat_report(this, m_map.get(), *message);
			break;
		case k_message_necromancy_results:
			receive_necromancy_results(this, m_map.get(), *message);
			break;
		case k_message_booty:
			receive_booty(this, m_map.get(), message.get());
			break;
		case k_message_prisoners:
			receive_prisoner_message(this, message.get());
			break;
		case k_message_gateway_battle:
			receive_gateway_battle(this, message.get());
			break;
		case k_message_player_funds:
			receive_player_funds(this, message.get());
			break;
		case k_message_adventure_event:
			net_adventure_event(message);
			return;
		case k_message_begin_turn:
		{
			int player_number = get<int>(*message);
			int day = get<int>(*message);

			if (!m_map->get_player(player_number).is_local())
			{
				m_map->set_current_player(player_number);
				set_day(day);
				m_map->set_day(day);
				show_player_scroll_window();
			}
			break;
		}
		}
	}
}

// Retail bug: that a player has left comes before what the same player sent earlier. Who ends the
// turn and leaves while the others still watch it loses that turn: they go back to the map before
// it, and the computer plays it again.
VA(0x004c1760, 0x120)
void t_adventure_frame::process_queued_messages()
{
	t_counted_ptr<t_adventure_frame> frame = this; // a message can close the window

	DATA_AT(0x00a992ca)
	static bool is_running = false;

	if (is_running)
		return;

	t_flag_guard  guard(is_running);
	unsigned long player_id;

	process_queued_messages(k_no_sender);
	do
	{
		player_id = m_map->get_current_player().get_network_id();
		process_queued_messages(player_id);
	} while (!m_map->is_game_over() && player_id != m_map->get_current_player().get_network_id());
}

// The message comes twice. The first one says at once which team has won, and the second brings the
// map as well, whole or as what has changed in m_map_image:
//
//      +---+------+
//      | 1 | team |
//      +---+------+---+------+---------+
//      | 0 | team | 1 | size | the map |
//      +---+------+---+------+---------+
//      | 0 | team | 0 | the changes    |
//      +---+------+---+----------------+
VA(0x004c1880, 0x4ef)
void t_adventure_frame::net_game_over(t_counted_ptr<t_network_message> message)
{
	bool is_result_only = false; // the map follows with a second message

	*message >> is_result_only;

	int team;

	*message >> team;

	t_player*                                    player = NULL; // of this computer
	unsigned long                                player_id = get_network_manager()->get_local_player_id();
	std::vector<t_counted_ptr<t_player> > const& players = m_map->get_players();

	for (int i = 0; i < players.size(); i++)
	{
		t_player& candidate = m_map->get_player(i);

		if (candidate.get_network_id() == player_id && !candidate.is_computer() && !candidate.is_eliminated())
		{
			player = &candidate;
			break;
		}
	}
	if (!is_result_only)
	{
		if (get<unsigned char>(*message) == true)
		{
			t_owned_ptr<t_memory_buffer> image;

			m_map = read_network_game(this, player_id, *message, image);
		}
		else
		{
			t_owned_ptr<t_memory_buffer> image(new t_memory_buffer);

			apply_diff(m_map_image->get_buffer(), *image, *message);
			image->compact();
			image->reset_for_read();

			t_counted_ptr<t_adventure_map> map;
			t_progress_bar_dialog*         dialog = new t_progress_bar_dialog(this, "");

			try
			{
				map = new t_adventure_map;
				if (!map->read(*image, dialog->get_handler(), NULL))
					map = NULL;
			}
			catch (...)
			{
				map = NULL;
			}
			dialog->close();
			if (map == NULL)
				return;
			set_local_player(get_network_manager()->get_local_player_id(), map);
			m_map = map;
		}

		t_game_over_result result = player != NULL && player->get_team() == team ? k_game_over_won : k_game_over_lost;

		m_map->set_game_over(false);
		game_over(result, team, false);
		return;
	}
	if (player != NULL && player->get_team() != team)
		game_over(k_game_over_lost, team, false);
}

VA(0x004c1d70, 0x23)
void t_adventure_frame::message_processed()
{
	if (m_playback == NULL || !m_playback->is_playing())
		process_queued_messages();
}

VA(0x004c1da0, 0x5)
void t_adventure_frame::network_playback_finished()
{
	process_queued_messages();
}

VA(0x004c1db0, 0xd5)
void t_adventure_frame::net_adventure_event(t_counted_ptr<t_network_message> message)
{
	m_map->read_replay_events(*message);

	if (m_playback != NULL)
	{
		t_network_event_playback* playback = dynamic_cast<t_network_event_playback*>(m_playback.get());

		if (playback != NULL)
			playback->add_event(m_map->get_events_list().back());
	}
}

VA(0x004c1e90, 0x1d1)
void t_adventure_frame::restore_map_image()
{
	t_owned_ptr<t_memory_buffer> image;
	t_memory_buffer              buffer;
	int                          size = m_map_image->size();

	buffer << size;
	write(buffer, m_map_image->get_buffer(), size);
	buffer.compact();
	buffer.reset_for_read();
	m_map = read_network_game(this, get_network_manager()->get_local_player_id(), buffer, image);
	m_map->get_ai().start_game();
}

// Retail bug: in the turn of another player the game stands still after this. end_turn_click does
// nothing for a computer player, and the current one has just become one; net_drop_player calls
// do_end_turn(true).
VA(0x004c2070, 0x363)
void t_adventure_frame::net_connection_lost()
{
	t_player& current_player = m_map->get_current_player();

	if (m_is_out_of_game[m_map->get_current_player_number()])
		return;

	unsigned long player_id = get_network_manager()->get_local_player_id();

	if (current_player.is_local())
	{
		ok_dialog(k_text_multiplayer_dropped_player_non_host);

		std::vector<t_counted_ptr<t_player> > const& players = m_map->get_players();
		int                                          count = players.size();

		for (int i = 0; i < count; i++)
		{
			if (players[i]->get_network_id() != player_id)
			{
				players[i]->set_to_local_computer();
				players[i]->set_network_player_id(player_id);
			}
		}
	}
	else
	{
		ok_dialog(k_text_multiplayer_dropped_player_host);
		m_playback = NULL;
		m_is_replaying = false;
		m_army_window->set_allow_drags(true);
		get_network_manager()->terminate();
		restore_map_image();

		std::vector<t_counted_ptr<t_player> > const& players = m_map->get_players();
		int                                          count = players.size();

		for (int i = 0; i < count; i++)
		{
			if (!players[i]->is_computer() && !players[i]->is_local())
			{
				players[i]->set_to_local_computer();
				players[i]->set_network_player_id(player_id);
			}
		}
		end_turn_click(NULL);
	}
}

// Evidence: the search tests in two steps. With `&&` only SP5 gives the code of the game; with
// two ifs, or with `continue` for the computer, the compiler of the Chinese edition does, too.
//
// Retail bug: get_local_player_number gives the first player of this computer, and that can be one
// of the computer's or one who is out of the game. If it stands before the human in the list, the
// next human is the wrong one, nobody takes over the turn, and the game stands still.
VA(0x004c23e0, 0x6a8)
void t_adventure_frame::net_drop_player(unsigned long player_id)
{
	std::vector<t_counted_ptr<t_player> > const& players = m_map->get_players();
	int                                          count = players.size();
	bool                                         found = false;
	int                                          i;
	int                                          j;

	for (i = 0; i < count; i++)
	{
		if (!players[i]->is_computer())
		{
			if (players[i]->get_network_id() == player_id)
			{
				found = true;
				break;
			}
		}
	}
	if (!found)
		return;
	if (m_is_out_of_game[i])
		return;
	m_is_out_of_game[i] = true;

	t_player& current_player = m_map->get_current_player();

	// Dead in retail (never used):
	unsigned long this_id = get_network_manager()->get_local_player_id();

	if (current_player.is_local())
	{
		ok_dialog(k_text_multiplayer_dropped_player_non_host);

		int next = get_next_human_player(m_map, i);

		if (next == k_no_player_number)
			return;
		for (j = 0; j < count; j++)
		{
			if (players[j]->get_network_id() == player_id)
			{
				players[j]->set_to_local_computer();
				players[j]->set_network_player_id(players[next]->get_network_id());
			}
		}
		return;
	}
	else if (player_id != current_player.get_network_id())
	{
		int next = get_next_human_player(m_map, i);

		if (next == k_no_player_number)
			return;
		for (j = 0; j < count; j++)
		{
			if (players[j]->get_network_id() == player_id)
			{
				players[j]->set_to_local_computer();
				players[j]->set_network_player_id(players[next]->get_network_id());
			}
		}
		ok_dialog(k_text_multiplayer_dropped_player_non_host);
		return;
	}
	else
	{
		int local_player_number = get_local_player_number(m_map);

		if (local_player_number == k_no_player_number)
			return;

		int next = get_next_human_player(m_map, local_player_number);

		if (next == k_no_player_number)
			return;

		unsigned long local_id = get_network_manager()->get_local_player_id();

		if (m_map->get_player(next).get_network_id() == player_id)
		{
			// This computer goes on with the turn that the other one did not finish.
			ok_dialog(k_text_multiplayer_dropped_player_host);
			restore_map_image();

			std::vector<t_counted_ptr<t_player> > const& new_players = m_map->get_players();
			int                                          new_count = new_players.size();

			t_player& new_current_player = m_map->get_current_player(); // Dead in retail (never read)

			for (j = 0; j < new_count; j++)
			{
				t_player& player = *new_players[j];

				// Dead in retail (redundant): the second half, which the Mac version still has.
				if (player.get_network_id() == player_id || (player.is_computer() && player.get_network_id() == player_id))
				{
					player.set_to_local_computer();
					player.set_network_player_id(local_id);
				}
			}
			m_send_full_update = true;
			m_playback = NULL;
			m_is_replaying = false;
			m_army_window->set_allow_drags(true);
			initialize();
			do_end_turn(true);
			return;
		}
		else
		{
			ok_dialog(k_text_multiplayer_dropped_player_non_host);
			return;
		}
	}
}

VA(0x004c2a90, 0x1ab)
void t_adventure_frame::net_send_begin_turn(int player_number)
{
	if (m_map->is_network())
	{
		t_counted_ptr<t_network_message> message = new t_network_message(k_message_begin_turn);

		*message << player_number;
		*message << m_map->get_day();
		get_network_manager()->send(k_all_network_players, message);
	}
}

// FLAGGED FOR CLEANUP (accepted for 100%): the block around the size, its lines and the picture of
// the map. That the size has a scope of its own is proven; what made the scope is not known.
//
// Evidence: the size shares its place in the frame with a value of an earlier statement, which a
// variable of the outer scope never does. The same three steps stand in restore_map_image() and
// nearly so in game_over(), but they are no helper: the constructor of t_streambuf_write_failure is
// expanded, which costs 54, and in a helper with the three steps only 20 are left for it. Seven
// forms of one were tried, the nearest gives 97.52. A macro with braces of its own fits as well.
VA(0x004c2c40, 0x2ed)
void t_adventure_frame::net_send_full_update(unsigned long player_id, bool returns_at_once)
{
	m_map->clear_path();
	m_map->clear_selection();
	t_game_application::set_cursor_visible(false);

	t_progress_bar_dialog*           dialog = new t_progress_bar_dialog(this, "");
	t_progress_handler*              handler = dialog->get_handler();
	t_counted_ptr<t_network_message> message = new t_network_message(k_message_map_replaced);

	m_map_image.reset(new t_memory_buffer);
	m_map->write(*m_map_image, handler, NULL);

	{
		int size = m_map_image->size();

		*message << size;
		write(*message, m_map_image->get_buffer(), size);
	}

	bool is_sent = get_network_manager()->send(player_id, message, false, returns_at_once);

	if (!is_sent)
		return;
	dialog->close();
	t_game_application::set_cursor_visible(true);
}

// Retail bug: if the message cannot be sent, the window stays open and the cursor hidden. The same
// in net_send_full_update and game_over.
VA(0x004c2f30, 0x39c)
void t_adventure_frame::net_send_delta_update(unsigned long player_id, bool returns_at_once)
{
	m_map->clear_path();
	m_map->clear_selection();
	t_game_application::set_cursor_visible(false);

	t_progress_bar_dialog*       dialog = new t_progress_bar_dialog(this, "");
	t_progress_handler*          handler = dialog->get_handler();
	t_owned_ptr<t_memory_buffer> image(new t_memory_buffer);

	m_map->write(*image, handler, NULL);

	t_counted_ptr<t_network_message> message = new t_network_message(k_message_map_changed);

	*message << player_id;
	*message << m_map->get_current_player_number();
	*message << m_map->get_day();
	create_diff(*m_map_image, *image, *message);
	m_map_image.swap(image);

	bool is_sent = get_network_manager()->send(k_all_network_players, message, false, returns_at_once);

	if (!is_sent)
		return;
	else
	{
		dialog->close();
		t_game_application::set_cursor_visible(true);
	}
}

// Evidence: the debug map has the name, there with the number alone; both callers have it inline,
// so the linker dropped its own copy.
void t_adventure_frame::net_handoff_turn(unsigned long player_id, bool returns_at_once)
{
	show_player_scroll_window();
	if (m_send_full_update)
	{
		m_send_full_update = false;
		net_send_full_update(k_all_network_players, returns_at_once);
	}
	else
		net_send_delta_update(player_id, returns_at_once);
}

VA(0x004c32d0, 0x18b)
void t_adventure_frame::net_drop(char const* text)
{
	t_counted_ptr<t_network_manager> manager = get_network_manager();

	manager->terminate();
	manager->remove_message_processor(this);
	if (text != NULL)
		ok_dialog(text, false);
}

VA(0x004c3460, 0x150)
void t_adventure_frame::net_send_player_retired(int player_number)
{
	if (m_map->is_network())
	{
		t_counted_ptr<t_network_message> message = new t_network_message(k_message_player_retired);

		put<unsigned char>(*message, player_number);
		get_network_manager()->send(k_all_network_players, message);
	}
}

DATA_AT(0x00a98560)
static t_external_string const k_text_player_retired_message("player_retired_message");

VA(0x004c36c0, 0x38a)
void t_adventure_frame::net_player_retired(t_network_message* message)
{
	int       player_number = get<unsigned char>(*message);
	t_player& player = m_map->get_player(player_number);

	if (player.is_local())
		return;

	int           next_player_number = m_map->get_next_human_player();
	t_player&     next_player = m_map->get_player(next_player_number);
	unsigned long player_id = player.get_network_id();

	for (int i = 0; i < m_map->get_player_count(); i++)
	{
		t_player& other = m_map->get_player(i);

		if (other.get_network_id() == player_id)
		{
			other.set_to_local_computer();
			other.set_network_player_id(next_player.get_network_id());
		}
	}
	m_is_out_of_game[player_number] = true;

	std::string text = replace_keywords(k_text_player_retired_message, "%name", player.get_name(), "%color",
	                                    get_player_color_name(player.get_color()));

	ok_dialog(text);
}

VA(0x004c3a50, 0x331)
void t_adventure_frame::net_player_eliminated(t_counted_ptr<t_network_message> message)
{
	int       player_number = get<unsigned char>(*message);
	t_player& player = m_map->get_player(player_number);

	m_is_out_of_game[player_number] = true;

	// Retail bug: the name that the player has in the network is looked up, but the text
	// gets the one of the map.
	std::string name;

	if (!get_network_manager()->get_player_name(player.get_network_id(), name))
		name = player.get_name();

	std::string text = replace_keywords(k_player_eliminated, "%name", player.get_name(), "%color",
	                                    get_player_color_name(player.get_color()));

	ok_dialog(text);
}

// Dead in retail (never called).
t_mini_map_window* t_adventure_frame::get_mini_map_window()
{
	return m_mini_map_window;
}

VA(0x004c3d90, 0x10c)
void t_adventure_frame::set_view_level(int level)
{
	if (m_map->get_num_levels() <= 1)
	{
		if (m_underground_button)
		{
			m_underground_button->enable(false);
			m_underground_button->set_visible(true);
		}
		if (m_surface_button)
			m_surface_button->set_visible(false);
		return;
	}
	if (level == k_map_level_underground)
	{
		if (m_surface_button)
		{
			m_surface_button->enable(true);
			m_surface_button->set_visible(true);
		}
		if (m_underground_button)
			m_underground_button->set_visible(false);
	}
	else
	{
		if (m_underground_button)
		{
			m_underground_button->enable(true);
			m_underground_button->set_visible(true);
		}
		if (m_surface_button)
			m_surface_button->set_visible(false);
	}
	get_map_window()->set_view_level(level);
	m_mini_map_window->set_view_level(level);
}

DATA_AT(0x00a98548)
static t_external_string const k_default_name("default_name.adventure_map");
DATA_AT(0x00a98530)
static t_external_string const k_red_color("red.adventure_map");
DATA_AT(0x00a98518)
static t_external_string const k_green_color("green.adventure_map");
DATA_AT(0x00a98500)
static t_external_string const k_blue_color("blue.adventure_map");
DATA_AT(0x00a984e8)
static t_external_string const k_orange_color("orange.adventure_map");
DATA_AT(0x00a984d0)
static t_external_string const k_purple_color("purple.adventure_map");
DATA_AT(0x00a984b8)
static t_external_string const k_teal_color("teal.adventure_map");
DATA_AT(0x00a984a0)
static t_external_string const k_gray_color("gray.adventure_map");
DATA_AT(0x00a98488)
static t_external_string const k_and("and.combat");
DATA_AT(0x00a98470)
static t_external_string const k_victory_initiated("victory_initiated.adventure_map");
DATA_AT(0x00a98458)
static t_external_string const k_victory_terminated("victory_terminated.adventure_map");

// Evidence: one i serves both loops over the players. With an i of its own in each, Complete and
// the Chinese edition get other code. Where i stands among the locals, and that j stands beside it,
// is chosen, not proven: a j in each loop would do, too. At the top they agree with the debug
// build, which has room for a variable there that its text does not use.
VA(0x004c4a50, 0xdfc)
void t_adventure_frame::evaluate_victory_condition()
{
	int         i;
	int         j;
	int         live_count = 0;
	bool        has_text = false;
	bool        only_computers = true;
	std::string text;

	if (!is_open() || m_map->is_game_over())
		return;
	if (get_enable_auto_play())
	{
		int team = k_no_team;
		int winner = 0;
		int count = m_map->get_player_count();

		for (i = 0; i < count; i++)
		{
			t_player& player = m_map->get_player(i);

			bool is_out = player.is_eliminated();

			if (!is_out)
			{
				if (player.has_lost())
					player.eliminate();
				else
				{
					live_count++;
					winner = i;
					if (team == k_no_team)
						team = player.get_team();
					else if (team != player.get_team())
						return;
				}
			}
		}
		if (live_count == 0)
			game_over(k_game_over_lost, k_no_team, true);
		else
		{
			team = m_map->get_player(winner).get_team();
			game_over(k_game_over_won, team, true);
		}
		return;
	}
	else
	{
		int  count = m_map->get_player_count();
		int  text_count = 0;
		int  team = k_no_team; // of the last player that still plays
		bool turn_ends = false;

		for (i = 0; i < count; i++)
		{
			t_player& player = m_map->get_player(i);

			bool is_out = player.is_eliminated() || player.has_lost();

			if (!is_out)
			{
				live_count++;
				team = player.get_team();
				if (!player.is_computer())
					only_computers = false;
			}
			if (is_out && !player.is_eliminated())
			{
				player.eliminate();

				std::string message = k_player_eliminated;
				std::string name = k_default_name;
				std::string color;

				switch (player.get_color())
				{
				case k_player_red:
					color = k_red_color;
					break;
				case k_player_green:
					color = k_green_color;
					break;
				case k_player_blue:
					color = k_blue_color;
					break;
				case k_player_orange:
					color = k_orange_color;
					break;
				case k_player_purple:
					color = k_purple_color;
					break;
				case k_player_teal:
					color = k_teal_color;
					break;
				case k_player_gray:
					color = k_gray_color;
					break;
				}
				message = replace_keywords(message, "%name", name, "%color", color);
				if (text_count++ > 0)
				{
					text += k_and;
					text += '\n';
				}
				text += message;
				has_text = true;
				if (m_map->is_multiplayer())
				{
					t_counted_ptr<t_network_message> network_message = new t_network_message(k_message_player_eliminated);
					int                              player_number = m_map->get_player_number(player.get_color());

					put<unsigned char>(*network_message, player_number);
					get_network_manager()->send(k_all_network_players, network_message);
					m_is_out_of_game[player_number] = true;
					if (!player.is_computer())
					{
						// The computer of the next human player runs from now on what
						// this computer ran.
						if (player.is_local())
						{
							unsigned long player_id = player.get_network_id();
							int           next_player_number = m_map->get_next_human_player();
							t_player&     next_player = m_map->get_player(next_player_number);

							if (!next_player.is_local())
							{
								for (j = 0; j < m_map->get_player_count(); j++)
								{
									t_player& other = m_map->get_player(j);

									if (other.get_network_id() == player_id)
										other.set_network_player_id(next_player.get_network_id());
								}
								turn_ends = true;
							}
						}
						else
						{
							int           previous = player_number;
							unsigned long player_id = player.get_network_id();

							do
							{
								previous--;
								if (previous < 0)
									previous = m_map->get_player_count() - 1;

								t_player& previous_player = m_map->get_player(previous);

								if (!previous_player.is_eliminated() && !previous_player.is_computer())
								{
									for (j = 0; j < m_map->get_player_count(); j++)
									{
										t_player& other = m_map->get_player(j);

										if (other.get_network_id() == player_id)
											other.set_network_player_id(previous_player.get_network_id());
									}
								}
							} while (previous != player_number);
						}
					}
				}
			}
		}
		if (has_text && !get_enable_auto_play())
		{
			t_counted_ptr<t_basic_dialog> dialog;

			dialog = new t_basic_dialog(NULL);
			dialog->set_text(text);
			dialog->add_ok_button();
			dialog->open();
			dialog->run_modal();
		}
		if (only_computers)
			game_over(k_game_over_lost, k_no_team, true);
		else if (!m_map->get_standard_victory_condition())
		{
			if (turn_ends && !m_map->is_game_over())
				do_end_turn(false);
			return;
		}
		else
		{
			if (!m_map->get_current_player().is_computer())
			{
				if (live_count == 1)
				{
					// Retail bug: with several humans at one computer the player whose turn it is
					// may be the one who has just lost the last army. The game then ends with that
					// team as the winner.
					if (!m_map->is_network())
						game_over(k_game_over_won, m_map->get_current_player().get_team(), true);
					else
						game_over(m_map->get_current_player().get_team() == team ? k_game_over_won : k_game_over_lost, team, true);
					return;
				}
				else
				{
					// Who has all towns wins some days later.
					int owner = m_map->which_team_owns_all_towns();

					if (owner != k_no_team)
					{
						if (m_map->get_winning_team() == k_no_team)
						{
							ok_dialog(k_victory_initiated, false);
							m_map->set_winning_team(owner);
						}
					}
					else if (m_map->get_winning_team() != k_no_team)
					{
						// Retail bug: the text is for the team that had all towns ("Your opponent
						// has taken steps to undermine your victory"). Here the one who took a town
						// back reads it, and the other is told nothing. Below, for a computer
						// player, the team is asked.
						ok_dialog(k_victory_terminated, false);
						m_map->set_winning_team(k_no_team);
					}
				}
			}
			else if (m_map->get_winning_team() != k_no_team)
			{
				int owner = m_map->which_team_owns_all_towns();

				if (owner == k_no_team)
				{
					if (m_map->get_local_player().get_team() == m_map->get_winning_team())
						ok_dialog(k_victory_terminated, false);
					m_map->set_winning_team(k_no_team);
				}
			}
			if (turn_ends && !m_map->is_game_over())
				do_end_turn(false);
		}
	}
}

VA(0x004c5850, 0x436)
void t_adventure_frame::do_end_game_dialogs()
{
	m_win_lose_window->get_bink_window().get_bink_wrapper()->pause();
	if (m_game_over_result == k_game_over_won)
	{
		if (!m_map->is_multi_scenario())
		{
			t_counted_ptr<t_score_dialog> dialog;

			dialog = new t_score_dialog(get_main_window(), *m_map, m_winning_team);
			dialog->run_modal();
		}
		else
		{
			t_final_scores scores;

			calculate_scores(*m_map, m_winning_team, scores);
			m_map->store_map_score(scores.total_score, scores.days);

			t_window*                      window = get_main_window();
			bool                           campaign_is_won;
			t_counted_ptr<t_adventure_map> new_game = read_next_scenario(window, *m_map, &campaign_is_won);

			if (new_game.get() != NULL)
			{
				m_win_lose_window->close();

				t_counted_ptr<t_adventure_frame> frame = new t_adventure_frame(new_game.get(), window);

				frame->start_new_game(new_game);
				return;
			}
			if (campaign_is_won)
			{
				t_counted_ptr<t_dialog_campaign_score> dialog;

				dialog = new t_dialog_campaign_score(m_map.get(), scores.human_player->get_name(), get_main_window());
				dialog->run_modal();
			}
		}
	}
	m_win_lose_window->close();
	main_menu();
}

VA(0x004c5d00, 0xec)
void t_adventure_frame::play_win_lose_cinematic()
{
	t_counted_ptr<t_adventure_frame> frame = this;

	close();
	m_win_lose_window = new t_win_lose_window(get_main_window(), bound_handler(*this, &t_adventure_frame::do_end_game_dialogs));

	t_win_lose_window* window = m_win_lose_window;

	stop_music();
	window->init_bink(m_game_over_result, window, window->get_bink_pos(), true);
	window->run_modal(true);
}

// Evidence: the first message of game_over is gone before the second one is made; the debug build
// has no helper that sends it, and one of that size would not be expanded.
VA(0x004c5df0, 0x705)
void t_adventure_frame::game_over(t_game_over_result result, int team, bool notifies_others)
{
	if (m_map->is_game_over() && notifies_others)
		return;
	m_game_over_result = result;
	m_winning_team = team;
	close_active_sounds();
	if (m_map->is_network() && notifies_others)
	{
		int count = m_map->get_player_count();

		for (int i = 0; i < count; i++)
			m_is_out_of_game[i] = true;
		if (m_map->get_current_player().is_local())
		{
			t_progress_bar_dialog* dialog = new t_progress_bar_dialog(this, "");
			t_progress_handler*    handler = dialog->get_handler();

			// The others hear at once that the game is over; the map follows.
			{
				t_counted_ptr<t_network_message> message = new t_network_message(k_message_game_over);

				put<unsigned char>(*message, true);
				*message << team;
				get_network_manager()->send(k_all_network_players, message);
			}

			t_counted_ptr<t_network_message> message = new t_network_message(k_message_game_over);

			put<unsigned char>(*message, false);
			*message << team;
			if (m_send_full_update)
			{
				put<unsigned char>(*message, true);

				t_memory_buffer buffer;

				m_map->write(buffer, handler, NULL);
				*message << buffer.size();
				write(*message, buffer.get_buffer(), buffer.size());
			}
			else
			{
				put<unsigned char>(*message, false);

				t_owned_ptr<t_memory_buffer> image(new t_memory_buffer);

				m_map->write(*image, handler, NULL);
				create_diff(*m_map_image, *image, *message);

				bool is_sent = get_network_manager()->send(k_all_network_players, message);

				if (!is_sent)
					return;
			}
			// Retail bug: a changed map goes twice.
			get_network_manager()->send(k_all_network_players, message);
		}
	}
	m_map->set_game_over(true);
	play_win_lose_cinematic();
}

// What a player was before the computer took over all of them.
struct t_saved_player
{
	bool          is_computer;
	bool          is_local;
	unsigned long network_id;
};

DATA_AT(0x00a98420)
static t_saved_player s_saved_players[k_player_color_count];

VA(0x004c6500, 0x11c)
void t_adventure_frame::toggle_players_as_ai(bool enabled)
{
	std::vector<t_counted_ptr<t_player> > const& players = m_map->get_players();
	int                                          i;
	t_player*                                    player;

	if (enabled)
	{
		for (i = 0; i < players.size(); i++)
		{
			player = &get_map()->get_player(i);

			s_saved_players[i].is_computer = player->is_computer();
			s_saved_players[i].is_local = player->is_local();
			s_saved_players[i].network_id = player->get_network_id();
			player->set_local_flag(true);
			player->set_computer(true);
		}
	}
	else
	{
		for (i = 0; i < players.size(); i++)
		{
			player = &get_map()->get_player(i);

			t_saved_player& saved = s_saved_players[i];

			player->set_to_player(saved.is_computer, saved.is_local, saved.network_id);
		}
	}
}

// Evidence: the debug map has the name; every caller has it inline, so the
// linker dropped its own copy.
void t_adventure_frame::sleep_selected_army(bool sleeping)
{
	t_army* army = get_selected_army();

	if (army != NULL)
	{
		army->set_sleeping(sleeping);
		if (sleeping)
			ok_dialog(k_text_army_sleep, false);
		else
			ok_dialog(k_text_army_wake, false);
	}
}

// Evidence: the debug map has the name; every caller has it inline, so the
// linker dropped its own copy.
void t_adventure_frame::center_view_on_selected_creature()
{
	t_creature_array* creatures = get_selected_creatures();

	if (creatures != NULL)
	{
		t_adventure_object* object = creatures->get_adventure_object();

		if (object != NULL)
		{
			t_adv_map_point point;

			if (object->get_trigger_cell(point))
				get_map_window()->center_view(point);
		}
	}
}

VA(0x004c6620, 0x9d)
void t_adventure_frame::hide_player_info()
{
	set_team_view(k_team_view_nothing);
	set_view_level(k_map_level_surface);
	assert(m_map_window != NULL);
	m_map_window->move_view(t_screen_point(0, 0));
	m_materials.set_visible(false);
	m_gold.set_visible(false);
	m_town_list->set_visible(false);
	m_army_list->set_visible(false);
}

VA(0x004c66c0, 0x39)
void t_adventure_frame::show_player_info()
{
	m_materials.set_visible(true);
	m_gold.set_visible(true);
	m_town_list->set_visible(true);
	m_army_list->set_visible(true);
}

VA(0x004c6700, 0x20)
t_counted_ptr<t_turn_duration_timer> t_adventure_frame::get_turn_duration_timer() const
{
	return m_turn_duration_timer;
}

VA(0x004c6720, 0x27)
int t_adventure_frame::get_displayed_player_number() const
{
	if (m_playback == NULL)
		return m_map->get_current_player_number();
	return m_playback->get_player_number();
}

VA(0x004c6750, 0x70)
int t_adventure_frame::get_displayed_day() const
{
	int day = m_map->get_day();
	int player_number = get_displayed_player_number();

	// The players behind the current one had their last turn the day before.
	if (player_number == k_no_player_number || player_number > m_map->get_current_player_number())
		day--;
	return day;
}

VA(0x004c67c0, 0x19)
void t_adventure_frame::swap_map_image(t_owned_ptr<t_memory_buffer>& image)
{
	m_map_image.swap(image);
}

VA(0x004c67e0, 0x20)
t_counted_ptr<t_chat_processor> t_adventure_frame::get_chat_processor() const
{
	return m_chat_processor;
}

VA(0x004c6800, 0x55)
void t_adventure_frame::add_listener(t_adventure_frame_listener* listener)
{
	m_listeners.push_back(listener);
}

VA(0x004c6860, 0x4b)
void t_adventure_frame::remove_listener(t_adventure_frame_listener* listener)
{
	for (t_listener_list::iterator i = m_listeners.begin(); i != m_listeners.end(); i++)
	{
		if (*i == listener)
		{
			m_listeners.erase(i);
			return;
		}
	}
}

VA(0x004c68b0, 0x2e)
void t_adventure_frame::call_listeners(void (t_adventure_frame_listener::*function)())
{
	t_listener_list::iterator i;
	t_listener_list::iterator next;

	// A listener may remove itself.
	for (i = m_listeners.begin(); i != m_listeners.end(); i = next)
	{
		next = i;
		next++;
		((*i)->*function)();
	}
}

// Retail bug: the windows of the options and for saving are neither listeners nor plain dialogs.
// They stay open, and the end of the turn waits for them.
VA(0x004c68e0, 0x7f)
bool t_adventure_frame::close_modal_dialog()
{
	if (m_in_combat)
		return false;

	t_window* window = get_modal_window();

	if (window == get_main_window() || window == this)
		return true;

	t_adventure_frame_listener* listener = dynamic_cast<t_adventure_frame_listener*>(window);

	if (listener != NULL)
	{
		if (listener->get_frame() == this)
			listener->close_dialog();
	}
	else
	{
		t_basic_dialog* dialog = dynamic_cast<t_basic_dialog*>(window);

		if (dialog != NULL)
			dialog->close_with_default_result();
	}
	return false;
}

VA(0x004c6960, 0x23c)
void t_adventure_frame::update_after_event()
{
	if (m_updates_held)
	{
		m_pending_update = true;
		return;
	}
	update();
}

VA(0x004c6ba0, 0x25b)
void t_adventure_frame::hold_updates(bool held)
{
	if (held == m_updates_held)
		return;
	m_updates_held = held;
	if (!held && m_pending_update)
	{
		m_pending_update = false;
		update();
	}
}

VA(0x004c6e00, 0x148)
void t_adventure_frame::net_send_hold_updates(bool held)
{
	if (m_map->is_network())
	{
		t_counted_ptr<t_network_message> message = new t_network_message(k_message_hold_updates);

		put<bool>(*message, held);
		get_network_manager()->send(k_all_network_players, message);
	}
}

// Evidence: the Mac version has it here, as the last function of the file;
// process_queued_messages has it inline.
void t_adventure_frame::net_hold_updates(t_network_message* message)
{
	bool held = get<bool>(*message);

	hold_updates(held);
}
