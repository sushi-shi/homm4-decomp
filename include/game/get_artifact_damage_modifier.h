// What the artifacts of a hero change. This header has only the functions that the units matched so far use.
#ifndef GET_ARTIFACT_DAMAGE_MODIFIER_H
#define GET_ARTIFACT_DAMAGE_MODIFIER_H

#include "artifact_effect.h"

class t_hero;

int get_artifact_creature_attack_bonus(t_hero const& hero);
int get_artifact_creature_defense_bonus(t_hero const& hero, bool ranged);
int get_artifact_luck(t_hero const& hero);
int get_artifact_morale(t_hero const& hero);
int get_artifact_recruitment_discount(t_hero const& hero); // in percent
int get_artifact_speed_modifier(t_hero const& hero, t_artifact_target target);

bool has_seamans_hat(t_hero const& hero);

#endif
