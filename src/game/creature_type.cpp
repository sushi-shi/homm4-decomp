#include "precompiled.h"

#include "creature_type.h"

#include "elements_of.h"
#include "enum_map.h"

namespace
{
	// The keyword of every creature, as the game's tables, the adventure object types and the saved
	// script actions spell it. Looking one up ignores case, and an unknown keyword gives no
	// creature. The order of the rows has no effect; they follow the alphabet except for a few,
	// among them the seven at the end.
	DATA_AT(0x00985570)
	t_char_ptr_pair const k_creature_keywords[] = {
		{ k_creature_air_elemental, "air elemental" },
		{ k_creature_archangel, "archangel" },
		{ k_creature_ballista, "ballista" },
		{ k_creature_bandit, "bandit" },
		{ k_creature_behemoth, "behemoth" },
		{ k_creature_beholder, "beholder" },
		{ k_creature_berserker, "berserker" },
		{ k_creature_black_dragon, "black dragon" },
		{ k_creature_bone_dragon, "bone dragon" },
		{ k_creature_centaur, "centaur" },
		{ k_creature_cerberus, "cerberus" },
		{ k_creature_champion, "champion" },
		{ k_creature_crossbowman, "crossbowman" },
		{ k_creature_crusader, "crusader" },
		{ k_creature_cyclops, "cyclops" },
		{ k_creature_venom_spawn, "venom spawn" },
		{ k_creature_archdevil, "archdevil" },
		{ k_creature_dragon_golem, "dragon golem" },
		{ k_creature_dwarf, "dwarf" },
		{ k_creature_earth_elemental, "earth elemental" },
		{ k_creature_efreet, "efreet" },
		{ k_creature_elf, "elf" },
		{ k_creature_faerie_dragon, "faerie dragon" },
		{ k_creature_fire_elemental, "fire elemental" },
		{ k_creature_gargoyle, "gargoyle" },
		{ k_creature_genie, "genie" },
		{ k_creature_ghost, "ghost" },
		{ k_creature_gold_golem, "gold golem" },
		{ k_creature_griffin, "griffin" },
		{ k_creature_halfling, "halfling" },
		{ k_creature_harpy, "harpy" },
		{ k_creature_hydra, "hydra" },
		{ k_creature_ice_demon, "ice demon" },
		{ k_creature_imp, "imp" },
		{ k_creature_leprechaun, "leprechaun" },
		{ k_creature_mage, "mage" },
		{ k_creature_mantis, "mantis" },
		{ k_creature_medusa, "medusa" },
		{ k_creature_mermaid, "mermaid" },
		{ k_creature_minotaur, "minotaur" },
		{ k_creature_monk, "monk" },
		{ k_creature_mummy, "mummy" },
		{ k_creature_naga, "naga" },
		{ k_creature_nightmare, "nightmare" },
		{ k_creature_nomad, "nomad" },
		{ k_creature_ogre_mage, "ogre mage" },
		{ k_creature_orc, "orc" },
		{ k_creature_peasant, "peasant" },
		{ k_creature_phoenix, "phoenix" },
		{ k_creature_pikeman, "pikeman" },
		{ k_creature_pirate, "pirate" },
		{ k_creature_satyr, "satyr" },
		{ k_creature_sea_monster, "sea monster" },
		{ k_creature_skeleton, "skeleton" },
		{ k_creature_squire, "squire" },
		{ k_creature_sprite, "sprite" },
		{ k_creature_thunderbird, "thunderbird" },
		{ k_creature_titan, "titan" },
		{ k_creature_troglodyte, "troglodyte" },
		{ k_creature_troll, "troll" },
		{ k_creature_unicorn, "unicorn" },
		{ k_creature_vampire, "vampire" },
		{ k_creature_waspwort, "waspwort" },
		{ k_creature_water_elemental, "water elemental" },
		{ k_creature_white_tiger, "white tiger" },
		{ k_creature_wolf, "wolf" },
		{ k_creature_zombie, "zombie" },
		{ k_creature_goblin_knight, "goblin knight" },
		{ k_creature_evil_sorceress, "evil sorceress" },
		{ k_creature_gargantuan, "gargantuan" },
		{ k_creature_dark_champion, "dark champion" },
		{ k_creature_catapult, "catapult" },
		{ k_creature_frenzied_gnasher, "frenzied gnasher" },
		{ k_creature_mega_dragon, "mega dragon" },
	};
	int const k_creature_keyword_count = ELEMENTS_OF(k_creature_keywords);

	DATA_AT(0x00ab5ff8)
	t_enum_map<t_creature_type> k_creature_keyword_map(
		k_creature_keywords, k_creature_keywords + k_creature_keyword_count, k_creature_count, k_creature_none);
}

VA(0x00658270, 0x13a)
t_creature_type get_creature(std::string const& keyword)
{
	return k_creature_keyword_map[keyword];
}

VA(0x006583b0, 0x23)
std::string get_keyword(t_creature_type type)
{
	return k_creature_keyword_map[type];
}
