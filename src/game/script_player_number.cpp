#include "precompiled.h"

#include "script_player_number.h"

#if HOMM4_FIX_BUGS
#include "adventure_map.h"
#include "army.h"
#include "owned_adv_object.h"
#include "player.h"
#include "script_targeting.h"
#endif

// Retail bug: this is 0 for every player, although the campaign editor calls it "Player ID".
// "Medusa Hunter" in the Nature campaign is a quest for the player who killed the medusas:
// `player(current) == $who_killed_medusas`. The variable is -1 before and 0 after the fight, so the
// quest is done for everybody once somebody has killed them.
#if HOMM4_FIX_BUGS
// The number of a player is that of the color, and -1 stands for nobody. The player is found as
// t_script_material_quantity finds the one whose materials it counts.
static int get_number(t_player const* player)
{
	return player != 0 ? player->get_color() : -1;
}

int t_script_player_number::evaluate(t_expression_context_hero const& context) const
{
	return get_number(select_player_by_target(get_target(), context.adventure_map, 0, context.player, context.other_player));
}

int t_script_player_number::evaluate(t_expression_context_town const& context) const
{
	return get_number(select_player_by_target(get_target(), context.adventure_map, context.object,
	                                          context.army != 0 ? context.army->get_owner() : 0, context.other_player));
}

int t_script_player_number::evaluate(t_expression_context_object const& context) const
{
	return get_number(select_player_by_target(get_target(), context.adventure_map, context.object, 0, 0));
}

int t_script_player_number::evaluate(t_expression_context_army const& context) const
{
	return get_number(select_player_by_target(get_target(), context.adventure_map, 0, context.player, context.other_player));
}

int t_script_player_number::evaluate(t_expression_context_global const& context) const
{
	return get_number(select_player_by_target(get_target(), context.adventure_map, 0, 0, 0));
}
#else
int t_script_player_number::evaluate(t_expression_context_global const& context) const
{
	return 0;
}
#endif
