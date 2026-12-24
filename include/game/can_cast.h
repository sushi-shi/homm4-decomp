// Whether a creature may cast a spell on another one, and why not.
//
// Evidence: partial, what other units use.
#ifndef CAN_CAST_H
#define CAN_CAST_H

#include "spell.h"

class t_combat_creature;

bool can_affect(t_spell spell, t_combat_creature const& target);
bool can_affect(t_combat_creature const& caster, t_spell spell, t_combat_creature const& target);

#endif
