#include "precompiled.h"

#include "script_player_action.h"

#include "creature_array.h"
#include "script_targeting.h"

void t_script_player_action::execute(t_script_context_hero const& context,
                                     t_counted_ptr<t_script_action_execution_context>& execution) const
{
	t_player* player = select_player_by_target(get_target(), context.adventure_map, NULL, context.player, context.other_player);

	if (player != NULL)
		do_action(context.adventure_map, player, execution);
}

void t_script_player_action::execute(t_script_context_town const& context,
                                     t_counted_ptr<t_script_action_execution_context>& execution) const
{
	t_player* player = select_player_by_target(get_target(), context.adventure_map, context.object,
                                            context.army != NULL ? context.army->get_owner() : NULL, context.other_player);

	if (player != NULL)
		do_action(context.adventure_map, player, execution);
}

// Retail bug: the owner of the object is nobody here, as in t_script_material_action.
void t_script_player_action::execute(t_script_context_object const& context,
                                     t_counted_ptr<t_script_action_execution_context>& execution) const
{
#if HOMM4_FIX_BUGS
	t_player* player = select_player_by_target(get_target(), context.adventure_map, context.object, 0, 0);
#else
	t_player* player = select_player_by_target(get_target(), context.adventure_map, NULL, NULL, NULL);
#endif

	if (player != NULL)
		do_action(context.adventure_map, player, execution);
}

void t_script_player_action::execute(t_script_context_army const& context,
                                     t_counted_ptr<t_script_action_execution_context>& execution) const
{
	t_player* player = select_player_by_target(get_target(), context.adventure_map, NULL, context.player, context.other_player);

	if (player != NULL)
		do_action(context.adventure_map, player, execution);
}

void t_script_player_action::execute(t_script_context_global const& context,
                                     t_counted_ptr<t_script_action_execution_context>& execution) const
{
	t_player* player = select_player_by_target(get_target(), context.adventure_map, NULL, NULL, NULL);

	if (player != NULL)
		do_action(context.adventure_map, player, execution);
}

void t_script_player_action::do_action(t_adventure_map* map, t_player* player,
                                       t_counted_ptr<t_script_action_execution_context>& execution) const
{
}
