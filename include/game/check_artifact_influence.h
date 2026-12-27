// What the artifacts of a hero do in combat for the hero and for the creatures around.
#ifndef CHECK_ARTIFACT_INFLUENCE_H
#define CHECK_ARTIFACT_INFLUENCE_H

#include "fixed_ints.h"

class t_combat_creature;
struct t_creature_influence_bonus;

// Adds to `bonus` what the artifacts of `source` do for `target`, which stands `distance` cells
// away. The distance is stored, but no effect depends on it.
void check_artifact_influence(t_combat_creature const& source, t_combat_creature const& target, i32 distance,
                              t_creature_influence_bonus& bonus);
// What the artifacts of the creature do for itself.
void check_artifacts(t_combat_creature& creature);
// The artifacts that add a spell to each hit.
void check_artifact_spell_attack(t_combat_creature& attacker, t_combat_creature& target, bool ranged);

#endif
