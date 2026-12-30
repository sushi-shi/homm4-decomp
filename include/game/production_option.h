// Creatures that a player could buy, as the computer players compare them.
#ifndef PRODUCTION_OPTION_H
#define PRODUCTION_OPTION_H

#include <vector>

#include "creature_type.h"
#include "material_array.h"
#include "town_building.h"

class t_hero;
class t_player;

struct t_production_option
{
	t_material_array const* building_cost; // NULL if the building stands
	t_town_building         building;
	t_material_array        cost; // of one creature
	int                     count;
	t_hero*                 hero;  // that is for hire, or NULL
	int                     value; // of one creature
	int                     total_value;
	t_creature_type         type; // k_creature_none for a hero
}; // SIZE(t_production_option, 0x38)

// The options with the least value first.
class t_production_value_order
{
public:
	bool operator()(t_production_option& left, t_production_option& right)
	{
		return left.total_value < right.total_value;
	}
};

// Finds the option of one kind of creature.
class t_find_production_type
{
public:
	t_find_production_type(t_creature_type type)
		: m_type(type)
	{
	}

	bool operator()(t_production_option& option)
	{
		return option.type == m_type;
	}

private:
	t_creature_type m_type;
};

void get_production_options(t_player* player, std::vector<t_production_option>& options, int count);

#endif
