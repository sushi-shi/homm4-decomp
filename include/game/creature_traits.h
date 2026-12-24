// What each kind of creature can do.
//
// Evidence: the assignment operator (0x006564C0) has the members, the functions of t_creature that return them name them.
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
#include "town_type.h"

class t_bitmap_layer;

// The article in front of the name of a crowd. The names are ours.
enum t_article_type
{
	k_article_none,
	k_article_indefinite,
	k_article_definite
};

struct t_creature_traits
{
	bool has_ability(t_creature_ability ability) const
	{
		return abilities[ability];
	}

	std::string                 name;
	std::string                 plural_name;
	std::string                 unknown_name_20; // the pair that get_creature_name gives for its third argument
	std::string                 unknown_name_30;
	int                         level; // 1 to 4
	t_town_type                 alignment;
	int                         hit_points;
	int                         damage_low;
	int                         damage_high;
	float                       offense;
	float                       defense;
	int                         combat_movement;
	int                         speed;
	int                         shots;
	int                         spell_points;
	int                         spell_power;
	int                         growth; // in a week
	int                         experience;
	t_material_array            cost;
	std::string                 unknown_text_94;
	std::string                 help_text;
	int                         unknown_b4[2];
	std::vector<t_spell>        spells; // a guess: only the size of an element is known
	std::bitset<k_ability_count> abilities;
	int                         unknown_d8[2];
};

std::string                  get_army_size_name(int count, t_article_type article); // "a few", "several" and so on
std::string                  get_creature_name(t_creature_type type, int count, bool unknown, bool capitalize);
t_cached_ptr<t_bitmap_layer> get_creature_portrait(t_creature_type type, int size);
t_missile_type               get_missile_type(t_creature_type type);
t_creature_traits const&     get_traits(t_creature_type type);
bool                         knows_spell(t_creature_type type, t_spell spell);

inline bool has_ability(t_creature_type type, t_creature_ability ability)
{
	return get_traits(type).has_ability(ability);
}

#endif
