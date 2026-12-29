#include "stdafx.h"

#include "editor_hero_attribute.h"

#include "campaign_editor_strings.h"

namespace
{
	// Chosen, not proven: that the function in front of get_hero_attribute_name
	// is this one, and its name.
	//
	// Evidence: the last store of the string's copy at 0x0057cea4 is [ecx + ebx], as in the
	// second to fourth get_target_name. In the first function of a unit VC6 writes [ebx +
	// ecx], as in the first get_target_name and in get_artifact_slot_name. So a function that
	// LINK dropped stood here.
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

VA(0x0057cd80, 0x130)
std::string get_hero_attribute_name(t_editor_hero_attribute attribute)
{
	return get_attribute_text(attribute);
}
