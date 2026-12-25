#include "precompiled.h"

#include "combat_ai_move_action.h"

#include "ai_combat_data_cache.h"
#include "battlefield.h"
#include "combat_ai.h"
#include "combat_creature.h"
#include "combat_path_finder.h"
#include "stationary_combat_object.h"
#include "va.h"

#include <iostream>

void t_combat_ai_move_action::weigh_action(t_combat_ai const& ai)
{
}

VA(0x005e6260, 0x15)
void t_combat_ai_move_action::perform_action()
{
	perform_move(m_battlefield, m_point);
}

// Goes as far as it can. Of the points that are as many turns away from the end as
// that one, it takes the best.
VA(0x005e6280, 0x2b2)
void t_combat_ai_move_action::perform_move(t_battlefield& battlefield, t_map_point_2d point)
{
	t_combat_creature& actor = *battlefield.get_acting_creature();

	if (actor.get_cell_position() == point)
	{
		battlefield.defend();
		return;
	}

	t_combat_path         path;
	t_combat_path_finder& path_finder = actor.get_path_finder(false);

	if (!path_finder.get_path(point, path))
	{
		battlefield.defend();
		return;
	}

	int movement = actor.get_combat_movement();

	if (path[0].cost <= movement)
	{
		battlefield.begin_move(point);
		return;
	}

	t_ai_combat_data_cache& cache = battlefield.get_data_cache();
	t_map_point_2d          best_point;
	t_combat_path_point     path_point;
	bool                    first = true;
	double                  best_weight;
	int                     turns = (path[0].cost + movement - 1) / movement;
	unsigned int            limit = path[0].cost - (turns - 1) * movement;
	int                     i = path.size();

	while (i--)
	{
		path_point = path[i];

		double weight = cache.get_influence_weight(path_point);

		if (path_point.cost < limit)
			continue;
		if (path_point.is_obstacle)
			continue;
		if (path_point.cost > movement)
			break;
		if (!first && weight < best_weight)
			continue;
		first = false;
		best_weight = weight;
		best_point = path_point;
	}
	if (first)
		best_point = point;
	battlefield.begin_move(best_point);
}

static bool has_creatures_in_castle(t_battlefield& battlefield, bool defender);

// For one that cannot do anything from a distance. Returns 0 without a castle, if an enemy is in
// it, or if there is no place to go.
VA(0x005e6540, 0x2ad)
t_counted_ptr<t_abstract_combat_ai_action> generate_hide_in_castle_action(t_combat_creature const& creature)
{
	t_battlefield& battlefield = creature.get_battlefield();

	if (battlefield.get_castle_level() == k_town_image_village)
		return 0;
	if (creature.has_ability(k_ability_ranged) || creature.has_damage_spells())
		return 0;
	if (has_creatures_in_castle(battlefield, !creature.get_controller()))
		return 0;

	t_ai_combat_data_cache& cache = battlefield.get_data_cache(); // Dead in retail (never read)
	t_combat_path_finder&   path_finder = creature.get_path_finder(false);
	t_map_point_2d          point;
	t_map_point_2d          best_point;
	bool                    found = false;
	int                     best_cost;
	int                     movement = creature.get_combat_movement();
	int                     end_row = battlefield.get_castle_row() - battlefield.get_wall_thickness() - creature.get_footprint_size() - 4;

	for (point.row = 0; point.row < end_row; point.row++)
	{
		point.column = battlefield.get_row_start(point.row);

		int end_column = battlefield.get_row_end(point.row);

		for (; point.column < end_column; point.column++)
		{
			t_combat_path_data const& data = path_finder.get_data(point);

			if (!data.is_reached)
				continue;
			if (data.is_obstacle)
				continue;
			if (data.is_tower)
				continue;

			int cost = data.cost;

			if (cost > movement)
				continue;
			if (found && cost >= best_cost)
				continue;
			found = true;
			best_cost = cost;
			best_point = point;
		}
	}
	if (!found)
		return 0;
	return new t_combat_ai_move_action(battlefield, best_point, creature.get_ai_value_per_action() * 0.1, creature.get_creature_id());
}

static bool has_creatures_in_castle(t_battlefield& battlefield, bool defender)
{
	t_combat_creature_list::iterator iter = battlefield.creatures_begin();
	t_combat_creature_list::iterator end = battlefield.creatures_end();

	for (; iter != end; ++iter)
	{
		t_combat_creature* creature = *iter;

		if (creature->get_number() == 0)
			continue;
		if (creature->belongs_to_defender() != defender)
			continue;
		if (battlefield.is_in_castle(creature->get_cell_position()))
			return true;
	}
	return false;
}

// For one that shoots or casts spells. Returns 0 if there is no free tower.
VA(0x005e67f0, 0x2ca)
t_counted_ptr<t_abstract_combat_ai_action> generate_move_to_tower_action(t_combat_creature const& creature)
{
	t_battlefield& battlefield = creature.get_battlefield();

	if (battlefield.get_castle_level() != k_town_image_castle)
		return 0;
	if (creature.is_in_tower())
		return 0;
	if (!creature.has_ability(k_ability_ranged) && !creature.has_damage_spells())
		return 0;

	t_stationary_combat_object_list::iterator iter = battlefield.castle_begin();
	t_stationary_combat_object_list::iterator end = battlefield.castle_end();
	t_combat_path_finder&                     path_finder = creature.get_path_finder(false);
	t_map_point_2d                            point;
	t_map_point_2d                            best_point;
	bool                                      found = false;
	int                                       best_cost;
	int                                       half_size = creature.get_footprint_size() / 2;

	for (; iter != end; ++iter)
	{
		t_stationary_combat_object* object = *iter;

		if (object->get_obstacle_type() != k_obstacle_castle_tower)
			continue;
		point = object->get_footprint_center();
		point >>= 4;
		point.row -= half_size;
		point.column -= half_size;

		t_combat_path_data const& data = path_finder.get_data(point);

		if (!data.is_reached)
			continue;
		if (data.is_obstacle)
			continue;

		int cost = data.cost;

		if (found && cost >= best_cost)
			continue;
		found = true;
		best_cost = cost;
		best_point = point;
	}
	if (!found)
		return 0;

	double damage = (creature.get_damage_low() + creature.get_damage_high()) * 0.25;
	double weight = creature.get_damage_increase_ai_value(damage);

	weight += creature.get_defense_increase_ai_value(0.5, true) + creature.get_defense_increase_ai_value(0.5, false);
	return new t_combat_ai_move_action(battlefield, best_point, weight, creature.get_creature_id());
}

// For one that shoots or casts spells. Returns 0 if there is an enemy in the
// castle or no place to go.
VA(0x005e6ac0, 0x2ea)
t_counted_ptr<t_abstract_combat_ai_action> generate_move_to_wall_action(t_combat_creature const& creature)
{
	t_battlefield& battlefield = creature.get_battlefield();

	if (battlefield.get_castle_level() == k_town_image_village)
		return 0;
	if (!creature.has_ability(k_ability_ranged) && !creature.has_damage_spells())
		return 0;
	if (has_creatures_in_castle(battlefield, !creature.get_controller()))
		return 0;

	t_ai_combat_data_cache& cache = battlefield.get_data_cache(); // Dead in retail (never read)
	t_combat_path_finder&   path_finder = creature.get_path_finder(false);
	t_map_point_2d          point;
	t_map_point_2d          best_point;
	bool                    found = false;
	int                     best_cost;
	int                     movement = creature.get_combat_movement(); // Dead in retail (never read)
	int                     end_row = battlefield.get_castle_row() - battlefield.get_wall_thickness() - creature.get_footprint_size();

	for (point.row = creature.get_cell_position().row + 1; point.row < end_row; point.row++)
	{
		point.column = battlefield.get_row_start(point.row);

		int end_column = battlefield.get_row_end(point.row);

		for (; point.column < end_column; point.column++)
		{
			t_combat_path_data const& data = path_finder.get_data(point);

			if (!data.is_reached)
				continue;
			if (data.is_obstacle)
				continue;
			if (data.is_tower)
				continue;

			int cost = data.cost;

			if (found)
			{
				if (point.row < best_point.row)
					continue;
				if (point.row == best_point.row && cost >= best_cost)
					continue;
			}
			found = true;
			best_cost = cost;
			best_point = point;
		}
	}
	if (!found)
		return 0;
	return new t_combat_ai_move_action(battlefield, best_point, creature.get_ai_value_per_action() * 0.1, creature.get_creature_id());
}

VA(0x005e6db0, 0x16e)
void generate_move_actions(t_combat_ai& ai)
{
	t_combat_creature&                         actor = ai.get_actor();
	t_counted_ptr<t_abstract_combat_ai_action> action;

	action = generate_hide_in_castle_action(actor);
	if (action != 0)
		ai.consider_action(action);
	action = generate_move_to_tower_action(actor);
	if (action != 0)
		ai.consider_action(action);
	action = generate_move_to_wall_action(actor);
	if (action != 0)
		ai.consider_action(action);
}
