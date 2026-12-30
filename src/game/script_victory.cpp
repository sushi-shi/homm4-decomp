#include "precompiled.h"

#include "script_victory.h"

#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_map_window.h"
#include "player.h"

void t_script_win_game::do_action(t_adventure_map* map, t_player* player,
                                  t_counted_ptr<t_script_action_execution_context>& execution) const
{
	t_adventure_map_window* window = map->get_map_window();

	if (window == NULL)
		return;

	t_adventure_frame* frame = map->get_map_window()->get_frame();

	if (frame != NULL)
	{
		window->halt_movement();
		if (same_team(&map->get_local_player(), player))
			frame->game_over(k_game_over_won, player->get_team(), true);
		else
			frame->game_over(k_game_over_lost, player->get_team(), true);
	}
}

void t_script_lose_game::do_action(t_adventure_map* map, t_player* player,
                                   t_counted_ptr<t_script_action_execution_context>& execution) const
{
	player->force_elimination();

	t_adventure_map_window* window = map->get_map_window();

	if (window == NULL)
		return;

	t_adventure_frame* frame = map->get_map_window()->get_frame();

	if (frame != NULL)
	{
		window->halt_movement();
		frame->evaluate_victory_condition();
	}
}

// Retail bug: the campaign editor says "Disable Standard Victory Condition for %player", but
// there is one switch for the whole map. If a script names red only, blue does not win either
// when all others are defeated.
void t_script_action_disable_std_victory_condition::do_action(t_adventure_map* map, t_player* player,
                                                              t_counted_ptr<t_script_action_execution_context>& execution) const
{
	map->set_standard_victory_condition(false);
}

// Retail bug: this, too, is for all players, whoever the script names.
void t_script_action_enable_std_victory_condition::do_action(t_adventure_map* map, t_player* player,
                                                             t_counted_ptr<t_script_action_execution_context>& execution) const
{
	map->set_standard_victory_condition(true);
}
