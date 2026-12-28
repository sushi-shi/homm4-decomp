// The name a script shows for a stack, hero, army or player.
#ifndef EDITOR_SCRIPT_TARGET_NAMES_H
#define EDITOR_SCRIPT_TARGET_NAMES_H

#include <string>

#include "script_target_type.h"

std::string get_target_name(t_script_stack_target target);
std::string get_target_name(t_script_hero_target target);
std::string get_target_name(t_script_army_target target);
std::string get_target_name(t_script_player_target target);

#endif
