// What the artifacts of a hero change. This header has only the functions that the units matched so far use.
#ifndef GET_ARTIFACT_DAMAGE_MODIFIER_H
#define GET_ARTIFACT_DAMAGE_MODIFIER_H

#include "artifact_effect.h"

class t_hero;
class t_material_array;
enum t_creature_ability;
enum t_skill_type;
enum t_spell;
enum t_terrain_type;

bool artifact_gives_ability(t_hero const& hero, t_creature_ability ability);
int  get_artifact_adventure_move_bonus(t_hero const& hero, bool at_sea); // in percent
int  get_artifact_armor_value(t_hero const& hero, bool ranged);
int  get_artifact_creature_attack_bonus(t_hero const& hero);
int  get_artifact_creature_defense_bonus(t_hero const& hero, bool ranged);
int  get_artifact_damage_modifier(t_hero const& hero, bool ranged);
int  get_artifact_health_bonus(t_hero const& hero); // in percent
void get_artifact_income(t_hero const& hero, t_material_array& result);
int  get_artifact_luck(t_hero const& hero);
int  get_artifact_magic_resistance(t_hero const& hero);
int  get_artifact_morale(t_hero const& hero);
int  get_artifact_recruitment_discount(t_hero const& hero); // in percent
int  get_artifact_scouting_bonus(t_hero const& hero);
int  get_artifact_skill_modifier(t_hero const& hero, t_skill_type skill);
int  get_artifact_speed_modifier(t_hero const& hero, t_artifact_target target);
int  get_artifact_spell_cost(t_hero const& hero, t_spell spell);
int  get_artifact_spell_point_modifier(t_hero const& hero);
int  get_artifact_spell_point_recovery(t_hero const& hero);
int  get_artifact_spell_power_modifier(t_hero const& hero, t_spell spell);
void set_artifact_spells(t_hero& hero);

bool has_seamans_hat(t_hero const& hero);
bool has_terrain_artifact(t_hero const& hero, t_terrain_type terrain);

#endif
