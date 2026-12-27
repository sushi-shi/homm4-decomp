// The sounds of combat.
#ifndef COMBAT_SOUNDS_H
#define COMBAT_SOUNDS_H

#include "fixed_ints.h"
#include "cached_ptr.h"
#include "spell.h"

class t_creature_stack;
class t_sound;

enum t_adv_actor_action_id : i32;
enum t_combat_actor_action_id : i32;

t_cached_ptr<t_sound> get_combat_sound(t_creature_stack const& stack, t_combat_actor_action_id action);
t_cached_ptr<t_sound> get_combat_sound(t_creature_stack const& stack, t_adv_actor_action_id action);
t_cached_ptr<t_sound> get_combat_sound(t_spell spell);

#endif
