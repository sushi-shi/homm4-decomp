// Finds whom a script is about, and runs the scripts of heroes.
//
// The first army is the garrison of a town, the second the one the script is about; a script of a
// town has no second army, and then the target "army" means the other army, the one at the town.
#ifndef SCRIPT_TARGETING_H
#define SCRIPT_TARGETING_H

#include "hero_scriptable_event.h"
#include "script_context.h"
#include "script_target_type.h"

class t_hero;

t_hero const*           select_hero_by_target(t_script_hero_target target, t_creature_array const* garrison,
                                              t_hero const* hero, t_creature_array const* army,
                                              t_creature_array const* other_army);
t_hero*                 select_hero_by_target(t_script_hero_target target, t_creature_array* garrison, t_hero* hero,
                                              t_creature_array* army, t_creature_array* other_army);
t_player const*         select_player_by_target(t_script_player_target target, t_adventure_map const* map,
                                                t_owned_adv_object const* object, t_player const* player,
                                                t_player const* other_player);
t_player*               select_player_by_target(t_script_player_target target, t_adventure_map* map,
                                                t_owned_adv_object* object, t_player* player, t_player* other_player);
t_creature_array const* select_creature_array_by_target(t_script_stack_target target, t_creature_array const* garrison,
                                                        t_creature_array const* army,
                                                        t_creature_array const* other_army);
t_creature_array*       select_creature_array_by_target(t_script_stack_target target, t_creature_array* garrison,
                                                        t_creature_array* army, t_creature_array* other_army);
t_creature_array const* select_army_by_target(t_script_army_target target, t_creature_array const* garrison,
                                              t_creature_array const* army, t_creature_array const* other_army);
t_creature_array*       select_army_by_target(t_script_army_target target, t_creature_array* garrison,
                                              t_creature_array* army, t_creature_array* other_army);

// Brings an army and what the screen shows of it up to date after a script.
void post_execute_validate(t_creature_array* army);

// Runs a script of all heroes in an army. `losses` holds what both sides lost in a battle.
void execute_hero_script(t_hero_scriptable_event event, t_script_context_hero const& context,
                         t_creature_array const* losses);

#endif
