// The spells that bring new creatures to the battlefield.
//
// Evidence: partial, only what other spells use.
#ifndef SUMMONING_SPELL_H
#define SUMMONING_SPELL_H

#include "creature_type.h"

class t_combat_creature;

double get_summoning_value(t_combat_creature const& caster, t_combat_creature const& target, t_creature_type type, int number);
// Looks for a free place beside the caster. Returns false if there is none.
bool   place_summoned_creature(t_combat_creature const& caster, t_combat_creature* creature);

#endif
