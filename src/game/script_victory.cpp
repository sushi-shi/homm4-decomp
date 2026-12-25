#include "precompiled.h"

#include "script_victory.h"

#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_map_window.h"
#include "player.h"
#include "va.h"

VA(0x00837990, 0x98)
void t_script_win_game::do_action(t_adventure_map* map, t_player* player,
                                  t_counted_ptr<t_script_action_execution_context>& execution) const
{
	t_adventure_map_window* window = map->get_map_window();

	if (window == 0)
		return;

	t_adventure_frame* frame = map->get_map_window()->get_frame();

	if (frame == 0)
		return;
	window->halt_movement();
	if (same_team(&map->get_local_player(), player))
		frame->game_over(k_game_over_won, player->get_team(), true);
	else
		frame->game_over(k_game_over_lost, player->get_team(), true);
}

VA(0x00837a30, 0x40)
void t_script_lose_game::do_action(t_adventure_map* map, t_player* player,
                                   t_counted_ptr<t_script_action_execution_context>& execution) const
{
	player->force_elimination();

	t_adventure_map_window* window = map->get_map_window();

	if (window == 0)
		return;

	t_adventure_frame* frame = map->get_map_window()->get_frame();

	if (frame == 0)
		return;
	window->halt_movement();
	frame->evaluate_victory_condition();
}

VA(0x00837a70, 0xe)
void t_script_action_disable_std_victory_condition::do_action(t_adventure_map* map, t_player* player,
                                                              t_counted_ptr<t_script_action_execution_context>& execution) const
{
	map->set_standard_victory_condition(false);
}

VA(0x00837a80, 0xe)
void t_script_action_enable_std_victory_condition::do_action(t_adventure_map* map, t_player* player,
                                                             t_counted_ptr<t_script_action_execution_context>& execution) const
{
	map->set_standard_victory_condition(true);
}
