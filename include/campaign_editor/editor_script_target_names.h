// The name a script shows for a stack, hero, army or player.
#ifndef EDITOR_SCRIPT_TARGET_NAMES_H
#define EDITOR_SCRIPT_TARGET_NAMES_H

#include <string>

#include "script_target_type.h"

std::string get_target_name(t_script_stack_target target);
std::string get_target_name(t_script_hero_target target);
std::string get_target_name(t_script_army_target target);
std::string get_target_name(t_script_player_target target);

template <class t_target>
struct t_script_target_count;

template <>
struct t_script_target_count<t_script_army_target>
{
	enum
	{
		k_count = k_script_army_target_count
	};
};

template <>
struct t_script_target_count<t_script_hero_target>
{
	enum
	{
		k_count = k_script_hero_target_count
	};
};

template <>
struct t_script_target_count<t_script_player_target>
{
	enum
	{
		k_count = k_script_player_target_count
	};
};

template <>
struct t_script_target_count<t_script_stack_target>
{
	enum
	{
		k_count = k_script_stack_target_count
	};
};

#endif
