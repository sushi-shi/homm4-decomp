// The resources of the game: the icon, the cursor, the two menus, and the commands of the menu bar
// that are no cheats.
#ifndef MENU_COMMANDS_H
#define MENU_COMMANDS_H

#include "fixed_ints.h"

i32 const k_game_icon = 107;
i32 const k_menu_with_cheats = 109;
i32 const k_game_cursor = 132;
i32 const k_menu_without_cheats = 133;

enum t_menu_command : i32
{
	k_menu_quit = 0x69,
	k_menu_load_game = 0x8060,
	k_menu_save_game = 0x8061,
	k_menu_suspend_animation = 0x807c,
	k_menu_resume_animation = 0x807d,
	k_menu_new_game = 0x8081,
	k_menu_dump_entire_map_image = 0x8083,
	k_menu_verify_external_strings = 0x8084
};

#endif
