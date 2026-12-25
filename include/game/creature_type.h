// The kinds of creatures.
//
// Evidence: the values and the names of the constants follow the table of
// keywords in creature_type.cpp.
#ifndef CREATURE_TYPE_H
#define CREATURE_TYPE_H

#include <string>

enum t_creature_type
{
	k_creature_none = -1,
	k_creature_air_elemental,
	k_creature_archangel,
	k_creature_ballista,
	k_creature_bandit,
	k_creature_behemoth,
	k_creature_beholder,
	k_creature_black_dragon,
	k_creature_bone_dragon,
	k_creature_centaur,
	k_creature_cerberus,
	k_creature_champion,
	k_creature_crossbowman,
	k_creature_crusader,
	k_creature_cyclops,
	k_creature_venom_spawn,
	k_creature_archdevil,
	k_creature_dragon_golem,
	k_creature_dwarf,
	k_creature_earth_elemental,
	k_creature_efreet,
	k_creature_elf,
	k_creature_faerie_dragon,
	k_creature_fire_elemental,
	k_creature_gargoyle,
	k_creature_genie,
	k_creature_ghost,
	k_creature_berserker,
	k_creature_gold_golem,
	k_creature_griffin,
	k_creature_halfling,
	k_creature_harpy,
	k_creature_hydra,
	k_creature_ice_demon,
	k_creature_imp,
	k_creature_leprechaun,
	k_creature_mage,
	k_creature_mantis,
	k_creature_medusa,
	k_creature_mermaid,
	k_creature_minotaur,
	k_creature_monk,
	k_creature_mummy,
	k_creature_naga,
	k_creature_nightmare,
	k_creature_nomad,
	k_creature_ogre_mage,
	k_creature_orc,
	k_creature_peasant,
	k_creature_phoenix,
	k_creature_pikeman,
	k_creature_pirate,
	k_creature_satyr,
	k_creature_sea_monster,
	k_creature_skeleton,
	k_creature_squire,
	k_creature_sprite,
	k_creature_thunderbird,
	k_creature_titan,
	k_creature_troglodyte,
	k_creature_troll,
	k_creature_unicorn,
	k_creature_vampire,
	k_creature_water_elemental,
	k_creature_white_tiger,
	k_creature_wolf,
	k_creature_zombie,
	k_creature_waspwort,
	k_creature_goblin_knight,
	k_creature_evil_sorceress,
	k_creature_gargantuan,
	k_creature_dark_champion,
	k_creature_catapult,
	k_creature_frenzied_gnasher,
	k_creature_mega_dragon,
	k_creature_count
};

// k_creature_none if there is no such keyword. Case does not matter.
t_creature_type get_creature(std::string const& keyword);
std::string     get_keyword(t_creature_type type);

#endif
