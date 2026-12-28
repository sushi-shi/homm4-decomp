#include "stdafx.h"

#include "editor_script_target_names.h"

#include "campaign_editor_strings.h"
#include "editor_player_name.h"
#include "external_string.h"

VA(0x005b2db0, 0x130)
std::string get_target_name(t_script_stack_target target)
{
	static t_external_string const* const k_names[k_script_stack_target_count] = {
		&k_script_stack_target_this_str,
		&k_script_stack_target_this_army_str,
		&k_script_stack_target_garrison_str,
		&k_script_stack_target_opposing_army_str,
	};

	return *k_names[target];
}

VA(0x005b2ee0, 0x130)
std::string get_target_name(t_script_hero_target target)
{
	static t_external_string const* const k_names[k_script_hero_target_count] = {
		&k_script_hero_target_this_str,
		&k_script_hero_target_this_army_any_str,
		&k_script_hero_target_garrison_any_str,
		&k_script_hero_target_opposing_army_any_str,
		&k_script_hero_target_this_army_most_powerful_str,
		&k_script_hero_target_garrison_most_powerful_str,
		&k_script_hero_target_opposing_army_most_powerful_str,
		&k_script_hero_target_this_army_least_powerful_str,
		&k_script_hero_target_garrison_least_powerful_str,
		&k_script_hero_target_opposing_army_least_powerful_str,
	};

	return *k_names[target];
}

VA(0x005b3010, 0x130)
std::string get_target_name(t_script_army_target target)
{
	static t_external_string const* const k_names[k_script_army_target_count] = {
		&k_script_army_target_this_str,
		&k_script_army_target_garrison_str,
		&k_script_army_target_opposing_str,
	};

	return *k_names[target];
}

VA(0x005b3140, 0x143)
std::string get_target_name(t_script_player_target target)
{
	static t_external_string const* const k_names[k_script_player_target_first_color] = {
		&k_script_player_target_owner_str,
		&k_script_player_target_current_str,
		&k_script_player_target_opposing_str,
	};

	if (target >= k_script_player_target_first_color)
		return get_editor_player_name(get_player_color(target));
	return *k_names[target];
}
