// What the artifacts of a hero change.
#ifndef GET_ARTIFACT_DAMAGE_MODIFIER_H
#define GET_ARTIFACT_DAMAGE_MODIFIER_H

#include <string>
#include <vector>

#include "artifact_effect.h"
#include "creature_ability.h"
#include "skill_type.h"
#include "spell.h"
#include "terrain_type.h"

class t_artifact;
class t_creature_stack;
class t_hero;
class t_material_array;

int get_artifact_creature_attack_bonus(t_hero const& hero);
int get_artifact_creature_defense_bonus(t_hero const& hero, bool ranged);
int get_artifact_luck(t_hero const& hero);
int get_artifact_morale(t_hero const& hero);
int get_artifact_recruitment_discount(t_hero const& hero); // in percent
int get_artifact_speed_modifier(t_hero const& hero, t_artifact_target target);
// Each function adds up what the artifacts give that the hero wears.
bool artifact_gives_ability(t_hero const& hero, t_creature_ability ability);
int  get_artifact_adventure_move_bonus(t_hero const& hero, bool at_sea);
int  get_artifact_armor_value(t_hero const& hero, bool ranged);
int  get_artifact_creature_attack_bonus(t_hero const& hero);
int  get_artifact_creature_defense_bonus(t_hero const& hero, bool ranged);
// The damage of the magic weapons, for each kind of damage and in all.
int  get_artifact_damage(t_hero const& hero, bool ranged, std::vector<int>& damage);
int  get_artifact_damage(t_creature_stack const& stack, bool ranged); // 0 for creatures
int  get_artifact_damage_modifier(t_hero const& hero, bool ranged);
int  get_artifact_health_bonus(t_hero const& hero);
void get_artifact_income(t_hero const& hero, t_material_array& income);
int  get_artifact_luck(t_hero const& hero);
int  get_artifact_magic_resistance(t_hero const& hero); // in percent; two artifacts never give all of it
int  get_artifact_morale(t_hero const& hero);
int  get_artifact_recruitment_discount(t_hero const& hero); // only the best one counts
int  get_artifact_scouting_bonus(t_hero const& hero);
int  get_artifact_skill_modifier(t_hero const& hero, t_skill_type skill);
int  get_artifact_speed_modifier(t_hero const& hero, t_artifact_target target);
int  get_artifact_spell_cost(t_hero const& hero, t_spell spell); // at least 1
int  get_artifact_spell_point_modifier(t_hero const& hero);
int  get_artifact_spell_point_recovery(t_hero const& hero);
int  get_artifact_spell_power_modifier(t_hero const& hero, t_spell spell);
bool has_seamans_hat(t_hero const& hero);
bool has_shackles_of_war(t_hero const& hero, t_artifact const*& artifact);
bool has_terrain_artifact(t_hero const& hero, t_terrain_type terrain);
void set_artifact_spells(t_hero& hero);
// Teaches the hero the spells of the parchment. False if there was none that the hero could learn.
bool use_parchment(t_hero& hero, t_artifact const& artifact, std::string* message);

bool has_seamans_hat(t_hero const& hero);

#endif
