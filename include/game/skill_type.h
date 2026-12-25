// The skills of a hero and how well the hero masters them.
//
// Evidence: the tables of keywords at 0x00994500 and 0x00994620 have a name for each number. The
// names of the constants are ours, after the keywords.
#ifndef SKILL_TYPE_H
#define SKILL_TYPE_H

// The first nine are the primary skills; each of the others belongs to one of them, three to each.
enum t_skill_type
{
	k_skill_none = -1,
	k_skill_tactics,
	k_skill_toughness, // the game shows it as Combat
	k_skill_scouting,
	k_skill_nobility,
	k_skill_life,
	k_skill_order,
	k_skill_death,
	k_skill_chaos,
	k_skill_nature,
	k_primary_skill_count,

	k_skill_offense = k_primary_skill_count,
	k_skill_defense,
	k_skill_leadership,
	k_skill_combat, // the game shows it as Melee
	k_skill_archery,
	k_skill_resistance,
	k_skill_pathfinding,
	k_skill_seamanship,
	k_skill_stealth,
	k_skill_estates,
	k_skill_mining,
	k_skill_diplomacy,
	k_skill_healing,
	k_skill_spirit,
	k_skill_resurrection,
	k_skill_enchantment,
	k_skill_mind, // the game shows it as Wizardry
	k_skill_charm,
	k_skill_black, // the game shows it as Occultism
	k_skill_demonology,
	k_skill_necromancy,
	k_skill_conjuration,
	k_skill_pyromancy,
	k_skill_sorcery,
	k_skill_herbalism,
	k_skill_meditation,
	k_skill_summoning,
	k_skill_type_count
};

enum t_skill_mastery
{
	k_mastery_none = -1,
	k_mastery_basic,
	k_mastery_advanced,
	k_mastery_expert,
	k_mastery_master,
	k_mastery_grandmaster,
	k_skill_mastery_count
};

#endif
