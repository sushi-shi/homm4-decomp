#include "stdafx.h"

#include "editor_hero_attribute.h"

#include "campaign_editor_strings.h"

VA(0x0057cd80, 0x130)
std::string get_hero_attribute_name(t_editor_hero_attribute attribute)
{
	static t_external_string const* const k_names[k_hero_attribute_count] = {
		&k_hero_attribute_damage_name_str,
		&k_hero_attribute_max_hit_points_name_str,
		&k_hero_attribute_speed_name_str,
		&k_hero_attribute_max_spell_points_name_str,
	};

	return *k_names[attribute];
}
