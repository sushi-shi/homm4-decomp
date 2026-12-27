// What scrolls and parchments cost, by the level of their spell.
#ifndef SPELL_ARTIFACT_COST_H
#define SPELL_ARTIFACT_COST_H

#include "fixed_ints.h"
#include "artifact_type.h"

i32 get_spell_artifact_cost(t_artifact_type artifact, i32 spell_level); // of any artifact

#endif
