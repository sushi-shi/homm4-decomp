// What an artifact does, and to whom.
#ifndef ARTIFACT_EFFECT_TYPE_H
#define ARTIFACT_EFFECT_TYPE_H

// Files have the numbers.
//
// Evidence: the names are ours. They follow the functions of get_artifact_damage_modifier.cpp that
// look for a number (get_artifact_luck looks for 22) and those of default_artifacts.cpp that make
// an effect with it (get_scouting, get_magic_weapon). Number 51, a higher mastery of a skill, is
// known only to the estimate of the computer player: no artifact has it.
//
// The unknown ones stand only in the table of artifact_effect.cpp, which can make an effect of
// every number. No artifact and no class of heroes has one and nothing asks for one. The debug map
// has the numbers and the classes alone (t_combat for 2, 12, 14 and 41), and the campaign editor
// does not have the effects.
enum t_artifact_effect_type
{
	k_artifact_effect_movement,
	k_artifact_effect_aligned_bonus,
	k_artifact_effect_unknown_2,
	k_artifact_effect_block_chance,
	k_artifact_effect_scroll,
	k_artifact_effect_combat_movement,
	k_artifact_effect_recruitment_discount,
	k_artifact_effect_creature_growth,
	k_artifact_effect_creature_attack,
	k_artifact_effect_magic_weapon,
	k_artifact_effect_defense,
	k_artifact_effect_creature_defense,
	k_artifact_effect_unknown_12,
	k_artifact_effect_fragment,
	k_artifact_effect_unknown_14,
	k_artifact_effect_guardian_robe,
	k_artifact_effect_health,
	k_artifact_effect_immunity,
	k_artifact_effect_income,
	k_artifact_effect_unknown_19,
	k_artifact_effect_parchment,
	k_artifact_effect_unknown_21,
	k_artifact_effect_luck,
	k_artifact_effect_magic_resistance,
	k_artifact_effect_unknown_24,
	k_artifact_effect_spell_points,
	k_artifact_effect_spell_point_recovery,
	k_artifact_effect_morale,
	k_artifact_effect_unknown_28,
	k_artifact_effect_unknown_29,
	k_artifact_effect_unknown_30,
	k_artifact_effect_unknown_31,
	k_artifact_effect_unknown_32,
	k_artifact_effect_unknown_33,
	k_artifact_effect_unknown_34,
	k_artifact_effect_unknown_35,
	k_artifact_effect_shackles_of_war,
	k_artifact_effect_unknown_37,
	k_artifact_effect_scouting,
	k_artifact_effect_logbook,
	k_artifact_effect_seamans_hat,
	k_artifact_effect_unknown_41,
	k_artifact_effect_speed,
	k_artifact_effect_spell,
	k_artifact_effect_spell_book,
	k_artifact_effect_spell_power,
	k_artifact_effect_spell_charges,
	k_artifact_effect_spell_cost,
	k_artifact_effect_unknown_48,
	k_artifact_effect_spell_with_attack,
	k_artifact_effect_skill,
	k_artifact_effect_skill_level,
	k_artifact_effect_unknown_52,
	k_artifact_effect_unknown_53,
	k_artifact_effect_terrain,
	k_artifact_effect_weapon,
	k_artifact_effect_ability,
	k_artifact_effect_grail,
	k_artifact_effect_cast_once_in_combat,
	k_artifact_effect_combined,
	k_artifact_effect_type_count
};

// Evidence: t_influence_visitor::check_target (0x005cff30) compares the side and
// get_const_hero with it.
enum t_artifact_target
{
	k_artifact_target_owner, // the hero who wears it
	k_artifact_target_enemy_creatures,
	k_artifact_target_enemy_heroes,
	k_artifact_target_friendly_creatures,
	k_artifact_target_friendly_heroes,
	k_artifact_target_all
};

#endif
