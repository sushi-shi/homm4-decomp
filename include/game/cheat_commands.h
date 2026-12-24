// The menu items of the adventure window that are cheats. The dialog for cheats sends them too.
#ifndef CHEAT_COMMANDS_H
#define CHEAT_COMMANDS_H

// The names are ours, from the texts that the player types.
enum t_cheat_command
{
	k_cheat_free_materials = 0x8004,
	k_cheat_unlimited_movement = 0x8005,
	k_cheat_ring_of_greater_negation = 0x8017,
	k_cheat_increase_level = 0x8019,
	k_cheat_learn_spells = 0x801a,
	k_cheat_crusaders = 0x8020,
	k_cheat_angels = 0x8022,
	k_cheat_champions = 0x8023,
	k_cheat_dwarves = 0x8024,
	k_cheat_magi = 0x8027,
	k_cheat_titans = 0x802b,
	k_cheat_vampires = 0x8034,
	k_cheat_devils = 0x8036,
	k_cheat_minotaur = 0x803f,
	k_cheat_trolls = 0x8040,
	k_cheat_nightmares = 0x8042,
	k_cheat_black_dragons = 0x8043,
	k_cheat_sprites = 0x8047,
	k_cheat_wolves = 0x8048,
	k_cheat_elves = 0x804b,
	k_cheat_unicorn = 0x8051,
	k_cheat_phoenix = 0x8054,
	k_cheat_ogre_magi = 0x805b,
	k_cheat_behemoth = 0x805c,
	k_cheat_sea_monster = 0x805d,
	k_cheat_gain_skill = 0x8062,
	k_cheat_shroud_fow = 0x8077,
	k_cheat_win_combat = 0x8078,
	k_cheat_lose_combat = 0x8079,
	k_cheat_win_scenario = 0x807e,
	k_cheat_lose_scenario = 0x807f,
	k_cheat_auto_play = 0x8080,
	k_cheat_elven_chainmail = 0x8081,
	k_cheat_dagger_of_despair = 0x8082,
	k_cheat_sword_of_the_gods = 0x8083,
	k_cheat_max_morale = 0x8085,
	k_cheat_reveal_puzzle_map = 0x8086,
	k_cheat_tatooed_white_trash = 0x8087,
	k_cheat_build_all_buildings = 0x8088,
	k_cheat_access_cheat_menu = 0x8089,
	k_cheat_max_luck = 0x808a,
	k_cheat_old_man_jack = 0x808b
};

#endif
