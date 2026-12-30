// What each kind of creature can do.
//
// Evidence: the assignment operator (0x006564c0) has the members, and the functions of
// t_creature that return them name most of them. read_traits (0x006555c0) has their columns
// in the table of creatures.
#ifndef CREATURE_TRAITS_H
#define CREATURE_TRAITS_H

#include <bitset>
#include <string>
#include <vector>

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
//
// Evidence: the keywords in get_army_size_name (0x00657d00) in this order.
enum t_article_type
{
	k_article_none,
	k_article_indefinite,
	k_article_definite,
	k_article_type_count
};

int const k_creature_unit = 256; // one creature, where parts of one count

// The ends of the scale of t_creature_traits::level. The names are ours.
int const k_lowest_creature_level = 1;
int const k_highest_creature_level = 4;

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
	int                             level;
	t_town_type                     alignment;
	int                             hit_points;
	int                             damage_low;
	int                             damage_high;
	float                           offense;
	float                           defense;
	int                             combat_movement;
	int                             speed;
	int                             shots;
	int                             spell_points;
	int                             spell_power;
	int                             growth; // in a week
	int                             experience;
	t_material_array                cost;
	std::string                     short_help_text;
	std::string                     help_text;
	t_town_building                 dwelling; // k_building_none if it lives in no town
	int                             portrait; // its number among the portraits
	std::vector<t_creature_ability> ability_list; // the same abilities, for the dialogs
	std::bitset<k_ability_count>    abilities;
	bool                            enabled; // false if it belongs to an addition that is not installed
	int                             expansion; // a t_expansion_version
}; // SIZE(t_creature_traits, 0xe0)

std::string                  get_army_size_name(int count, t_article_type article); // "a few", "several" and so on
std::string                  get_creature_name(t_creature_type type, int count, bool with_article, bool capitalize);
t_cached_ptr<t_bitmap_layer> get_creature_portrait(t_creature_type type, int size);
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
