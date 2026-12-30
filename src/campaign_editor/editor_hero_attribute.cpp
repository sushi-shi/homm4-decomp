#include "editor_hero_attribute.h"

#include "campaign_editor_strings.h"

namespace
{
	// Ours, not proven: that the function in front of get_hero_attribute_name is
	// this one, and its name.
	t_external_string const& get_attribute_text(t_editor_hero_attribute attribute)
	{
		static t_external_string const* const k_names[k_hero_attribute_count] = {
			&k_hero_attribute_damage_name_str,
			&k_hero_attribute_max_hit_points_name_str,
			&k_hero_attribute_speed_name_str,
			&k_hero_attribute_max_spell_points_name_str,
		};

		return *k_names[attribute];
	}
}

std::string get_hero_attribute_name(t_editor_hero_attribute attribute)
{
	return get_attribute_text(attribute);
}
