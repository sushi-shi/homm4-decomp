#ifndef EDITOR_HERO_ATTRIBUTE_H
#define EDITOR_HERO_ATTRIBUTE_H

#include <string>

// What a script can change of a hero, for good or for a while.
enum t_editor_hero_attribute
{
	k_hero_attribute_damage,
	k_hero_attribute_max_hit_points,
	k_hero_attribute_speed,
	k_hero_attribute_max_spell_points,
	k_hero_attribute_count
};

std::string get_hero_attribute_name(t_editor_hero_attribute attribute);

#endif
