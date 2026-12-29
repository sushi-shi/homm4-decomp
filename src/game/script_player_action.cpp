#include "precompiled.h"

#include "script_player_action.h"

#include "creature_array.h"
#include "script_targeting.h"

VA(0x008308c0, 0x3c)
void t_script_player_action::execute(t_script_context_hero const& context,
                                     t_counted_ptr<t_script_action_execution_context>& execution) const
{
	t_player* player = select_player_by_target(get_target(), context.adventure_map, NULL, context.player, context.other_player);

	if (player != NULL)
		do_action(context.adventure_map, player, execution);
}

VA(0x00830900, 0x55)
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
	t_player* player = select_player_by_target(get_target(), context.adventure_map, NULL, NULL, NULL);

	if (player != NULL)
		do_action(context.adventure_map, player, execution);
}

VA(0x00830960, 0x3c)
void t_script_player_action::execute(t_script_context_army const& context,
                                     t_counted_ptr<t_script_action_execution_context>& execution) const
{
	t_player* player = select_player_by_target(get_target(), context.adventure_map, NULL, context.player, context.other_player);

	if (player != NULL)
		do_action(context.adventure_map, player, execution);
}

VA(0x008309a0, 0x36)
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
