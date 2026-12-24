// Spells that a magic mirror throws back.
//
// Evidence: partial, what other units use.
#ifndef MAGIC_MIRROR_H
#define MAGIC_MIRROR_H

#include <string>

#include "spell.h"

class t_combat_creature;

// Casts the spell on the target. If the target has a magic mirror, the caster gets it as well. Without a text the
// one of the spell is used.
void cast_and_mirror(t_combat_creature* caster, t_combat_creature* target, t_spell spell, std::string text);

#endif
