// What each kind of creature can do.
#ifndef CREATURE_TRAITS_H
#define CREATURE_TRAITS_H

#include <bitset>
#include <string>
#include <vector>

#include "fixed_ints.h"
#include "cached_ptr.h"
#include "creature_ability.h"
#include "creature_type.h"
#include "material_array.h"
#include "missile_type.h"
#include "spell.h"
#include "town_building.h"
#include "town_type.h"

class t_bitmap_layer;

// The article in front of the name of a crowd: none, "a" or "the".
enum t_article_type : i32
{
	k_article_none,
	k_article_indefinite,
	k_article_definite,
	k_article_type_count
};

i32 const k_creature_unit = 256; // one creature, where parts of one count

// The ends of the scale of t_creature_traits::level.
i32 const k_lowest_creature_level = 1;
i32 const k_highest_creature_level = 4;

struct t_creature_traits
{
	bool has_ability(t_creature_ability ability) const
	{
		return abilities[ability];
	}

	std::string                     name;
	std::string                     plural_name;
	std::string                     name_with_article;
	std::string                     plural_name_with_article;
	i32                             level;
	t_town_type                     alignment;
	i32                             hit_points;
	i32                             damage_low;
	i32                             damage_high;
	float                           offense;
	float                           defense;
	i32                             combat_movement;
	i32                             speed;
	i32                             shots;
	i32                             spell_points;
	i32                             spell_power;
	i32                             growth; // in a week
	i32                             experience;
	t_material_array                cost;
	std::string                     short_help_text;
	std::string                     help_text;
	t_town_building                 dwelling; // k_building_none if it lives in no town
	i32                             portrait; // its number among the portraits
	std::vector<t_creature_ability> ability_list; // the same abilities, for the dialogs
	std::bitset<k_ability_count>    abilities;
	bool                            enabled; // false if it belongs to an addition that is not installed
	i32                             expansion; // a t_expansion_version
};

std::string                  get_army_size_name(i32 count, t_article_type article); // "a few", "several" and so on
std::string                  get_creature_name(t_creature_type type, i32 count, bool with_article, bool capitalize);
t_cached_ptr<t_bitmap_layer> get_creature_portrait(t_creature_type type, i32 size);
t_spell                      get_default_spell(t_creature_type type); // k_spell_none if it casts none
t_missile_type               get_missile_type(t_creature_type type);
t_creature_traits const&     get_traits(t_creature_type type);
bool                         is_ownable(t_creature_type type); // false for those that only a neutral army has
bool                         is_sea_creature(t_creature_type type);
bool                         knows_spell(t_creature_type type, t_spell spell);

inline bool has_ability(t_creature_type type, t_creature_ability ability)
{
	return get_traits(type).has_ability(ability);
}

#endif
