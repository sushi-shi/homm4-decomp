// What a parchment and a scroll cost, by the level of the spell on it.
//
// Evidence: the constructor of the costs of an artifact (0x005486E0) calls get_spell_artifact_cost with the level of its spell.
#ifndef SPELL_ARTIFACT_COST_H
#define SPELL_ARTIFACT_COST_H

#include "artifact_type.h"

int get_spell_artifact_cost(t_artifact_type artifact, int spell_level);

#endif
