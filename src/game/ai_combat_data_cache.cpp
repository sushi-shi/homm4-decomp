#include "precompiled.h"

#include <algorithm>
#include <list>

#include "elements_of.h"
#include "enum_operators.h"

#include "ai_combat_data_cache.h"

#include "abstract_grail_data_source.h"
#include "angle.h"
#include "attackable_object.h"
#include "battlefield.h"
#include "can_cast.h"
#include "circle_calculator.h"
#include "combat_ai.h"
#include "combat_context.h"
#include "combat_creature.h"
#include "combat_footprint.h"
#include "combat_path_finder.h"
#include "combat_window.h"
#include "fire_ring.h"
#include "minimum_maximum.h"
#include "simulated_combat.h"
#include "threat_footprint.h"
#include "va.h"

namespace
{
	struct t_simulated_creature_index
	{
		t_counted_ptr<t_combat_creature>           creature;
		t_counted_ptr<t_simulated_combat_creature> simulated_creature;
	};
}

typedef std::list<t_simulated_creature_index> t_simulated_creature_list;

static t_spell const  k_area_effect_spells[] = { k_spell_fireball, k_spell_inferno, k_spell_fire_ring };
static unsigned const k_area_effect_spell_count = ELEMENTS_OF(k_area_effect_spells);

VA(0x0050b1b0, 0x1b9)
t_ai_combat_data_cache::t_ai_combat_data_cache()
	: m_approximate_battle_length(-1)
{
	m_influence_map_is_valid = false;
	for (int i = 0; i < 2; i++)
	{
		m_unknown_144[i] = -1;
		m_unknown_13c[i] = -1;
		m_losses_without_spells[i] = -1;
	}
	m_battlefield = 0;
}

VA(0x0050bb60, 0x56)
void t_ai_combat_data_cache::initialize(t_battlefield& battlefield)
{
	m_battlefield = &battlefield;
	clear_paths();
}

VA(0x0050bbc0, 0x4f)
void t_ai_combat_data_cache::clear_paths()
{
	m_attack_angles.clear();
	memset(m_retaliation_weight_reductions_are_valid, 0, sizeof(m_retaliation_weight_reductions_are_valid));

	t_combat_creature_list::iterator iter = m_battlefield->creatures_begin();
	t_combat_creature_list::iterator end = m_battlefield->creatures_end();

	for (; iter != end; ++iter)
		(*iter)->clear_ai_variables();
}

VA(0x0050bc10, 0x1f6)
void t_ai_combat_data_cache::new_action()
{
	m_approximate_battle_length = -1;
	m_unknown_10c.clear();
	m_unknown_11c.clear();
	m_unknown_12c.clear();
	m_unknown_1a8.clear();
	m_unknown_1f0.clear();
	m_creature_interferes_with.clear();
	m_influence_map_is_valid = false;
	m_interferes_with_creature.clear();
	for (int i = 0; i < 2; i++)
	{
		m_unknown_144[i] = -1;
		m_unknown_13c[i] = -1;
		m_total_combat_values[i] = -1.0;
		m_unknown_0f8[i] = -1.0;
		m_losses_without_spells[i] = -1;
		for (int shape = 0; shape < k_num_area_effect_shapes; shape++)
			m_area_effect_points[shape][i].clear();
	}
}

VA(0x0050be10, 0xe6)
t_attack_angle_list const& t_ai_combat_data_cache::get_attack_angles(t_combat_creature const& creature,
                                                                     t_attackable_object const& target, bool ignores_targets)
{
	t_attacker_defender_key key;

	key.attacker = &creature;
	key.defender = &target;
	key.ignores_targets = ignores_targets;

	t_attack_angle_map::value_type                entry(key, t_attack_angle_list());
	std::pair<t_attack_angle_map::iterator, bool> insertion(m_attack_angles.insert(entry));

	if (insertion.second)
		generate_attack_angles(creature, target, creature.get_path_finder(ignores_targets), insertion.first->second);
	return insertion.first->second;
}

static int predict_combat(t_battlefield& battlefield, bool attacker_casts_spells, bool defender_casts_spells,
                          t_simulated_creature_list& creatures);

VA(0x0050bf30, 0x111)
void t_ai_combat_data_cache::calculate_approximate_battle_length()
{
	t_simulated_creature_list creatures;

	m_approximate_battle_length = predict_combat(*m_battlefield, true, true, creatures);

	t_simulated_creature_list::iterator iter = creatures.begin();
	t_simulated_creature_list::iterator end = creatures.end();

	for (; iter != end; ++iter)
	{
		t_simulated_creature_index&  index = *iter;
		t_combat_creature&           creature = *index.creature;
		t_combat_creature_ai_data&   data = creature.get_ai_data();
		t_simulated_combat_creature& simulated_creature = *index.simulated_creature;

		data.approximate_first_casualty_time = simulated_creature.get_first_casualty_time();
		data.approximate_lifespan = simulated_creature.get_lifespan();
		data.approximate_losses = simulated_creature.get_original_number() - simulated_creature.get_number();
	}
}

// Returns the turns that the combat takes.
VA(0x0050c050, 0x22b)
static int predict_combat(t_battlefield& battlefield, bool attacker_casts_spells, bool defender_casts_spells,
                          t_simulated_creature_list& creatures)
{
	t_combat_window*                 window = battlefield.get_combat_window();
	t_combat_context const&          context = *window->get_context();
	t_simulated_combat               combat(battlefield.get_armies(), battlefield.get_players(), context.get_town(),
	                                        context.get_location(), battlefield.is_sea_battle(), battlefield.get_grail_data(false),
	                                        battlefield.get_magic_dampener_bonus(false), battlefield.get_grail_data(true),
	                                        battlefield.get_magic_dampener_bonus(true), battlefield.get_escape_data());
	t_simulated_creature_index       data;
	t_combat_creature_list::iterator iter = battlefield.creatures_begin();
	t_combat_creature_list::iterator end = battlefield.creatures_end();

	for (; iter != end; ++iter)
	{
		if ((*iter)->get_number() == 0)
			continue;
		data.creature = *iter;
		data.simulated_creature = new t_simulated_combat_creature(*data.creature);
		creatures.push_back(data);
		combat.add(data.simulated_creature);
	}
	combat.enable_spellcasting(false, attacker_casts_spells);
	combat.enable_spellcasting(true, defender_casts_spells);
	combat.run();
	return combat.get_turns();
}

// The dead of both sides count, so the answer is yes as soon as anybody dies who was not summoned.
VA(0x0050c310, 0x13a)
bool t_ai_combat_data_cache::spellcasting_is_worthwhile(bool defender)
{
	if (m_losses_without_spells[defender] < 0)
	{
		t_simulated_creature_list creatures;

		predict_combat(*m_battlefield, defender, !defender, creatures);

		t_simulated_creature_list::iterator iter = creatures.begin();
		t_simulated_creature_list::iterator end = creatures.end();

		m_losses_without_spells[defender] = 0;
		for (; iter != end; ++iter)
		{
			t_simulated_creature_index&  index = *iter;
			t_combat_creature&           creature = *index.creature;
			t_simulated_combat_creature& simulated_creature = *index.simulated_creature;

			if (!creature.is_summoned())
				m_losses_without_spells[defender] += simulated_creature.get_original_number() - simulated_creature.get_number();
		}
	}
	return m_losses_without_spells[defender] > 0;
}

VA(0x0050c450, 0x2a)
int t_ai_combat_data_cache::get_approximate_lifespan(t_combat_creature const& creature)
{
	if (m_approximate_battle_length == -1)
		calculate_approximate_battle_length();
	return creature.get_ai_data().approximate_lifespan;
}

VA(0x0050c480, 0x2a)
int t_ai_combat_data_cache::get_approximate_losses(t_combat_creature const& creature)
{
	if (m_approximate_battle_length == -1)
		calculate_approximate_battle_length();
	return creature.get_ai_data().approximate_losses;
}

VA(0x0050c4b0, 0x2a)
int t_ai_combat_data_cache::get_approximate_first_casualty_time(t_combat_creature const& creature)
{
	if (m_approximate_battle_length < 0)
		calculate_approximate_battle_length();
	return creature.get_ai_data().approximate_first_casualty_time;
}

static void trim(t_attack_angle_list& angles, int movement);

// Finds the places from which the creature can strike the target, sorted by the direction in which
// it looks there. All cells around each object of the target are tried, for a gate has several.
//
// The distance is that of the centers, in sixteenths of a cell, and half a cell is given away: a
// creature of 3 cells that reaches 2 may stand 2 * 16 + 24 + 8 + 24 = 88 from another of 3 cells.
// For one on a tower the size of the tower counts.
//
// Evidence: the debug build constructs a fifth point behind is_gate() and has 8 bytes more for
// locals than one point needs there.
VA(0x0050c4e0, 0x781)
void t_ai_combat_data_cache::generate_attack_angles(t_combat_creature const& creature, t_attackable_object const& target,
                                                    t_combat_path_finder& path_finder, t_attack_angle_list& result)
{
	result.clear();
	if (creature.is_active(k_spell_song_of_peace))
		return;
	if (target.is_active(k_spell_sanctuary))
		return;

	t_battlefield&                 battlefield = *m_battlefield;
	int                            range = creature.get_attack_range();
	t_combat_object_list           objects(target.get_objects());
	t_attack_angle                 angle;
	t_map_point_2d                 vector;
	t_map_point_2d                 offset;
	t_map_point_2d                 point;
	t_map_point_2d                 half;
	t_combat_object_list::iterator iter;
	int                            distance;
	int                            stop;
	int                            half_object_size;
	int                            maximum_distance;

	if (target.is_gate())
		range = 0;

	t_map_point_2d start; // Dead in retail (never used)
	int            start_row = -creature.get_footprint_size();
	int            start_column = start_row;

	int half_size = creature.get_half_footprint_size();

	half.row = half_size;
	half.column = half_size;
	for (iter = objects.begin(); iter != objects.end(); ++iter)
	{
		t_abstract_combat_object& object = **iter;
		t_map_point_2d            position = object.get_cell_position();
		t_map_point_2d            center(object.get_footprint_center());

		stop = object.get_footprint_size() + range * 2 + 1;
		half_object_size = object.get_half_footprint_size();
		maximum_distance = range * 16 + half_size + 8 + half_object_size;

		if (target.is_in_tower())
		{
			t_battlefield_cell&         cell = battlefield.get_cell(center >> 4);
			t_stationary_combat_object* tower = cell.get_obstacle(k_obstacle_castle_tower);

			assert(tower != 0);
			assert(tower->get_obstacle_type() == k_obstacle_castle_tower);
			stop += tower->get_footprint_size() - object.get_footprint_size();
			maximum_distance += tower->get_half_footprint_size() - half_object_size;
		}
		if (creature.is_in_tower())
		{
			point = creature.get_footprint_center();

			t_stationary_combat_object* tower = creature.get_tower();

			assert(tower->can_be_destroyed());
			assert(tower->get_obstacle_type() == k_obstacle_castle_tower);
			vector = center - point;
			distance = vector.row * vector.row + vector.column * vector.column;
			distance = sqrt(double(distance)) + 0.5;
			distance -= tower->get_half_footprint_size() - half_size;
			if (distance <= maximum_distance)
			{
				angle.position = creature.get_cell_position();
				angle.angle = get_angle(vector);
				angle.distance = distance;
				angle.path_cost = 0;
				result.push_back(angle);
			}
		}

		position.row -= range;
		position.column -= range;
		for (offset.row = start_row; offset.row < stop; offset.row++)
		{
			for (offset.column = start_column; offset.column < stop; offset.column++)
			{
				point = position + offset;
				if (!battlefield.is_valid(point))
					continue;

				t_combat_path_data const& data = path_finder.get_data(point);

				if (!data.is_reached || data.is_obstacle)
					continue;
				vector = (point << 4) + half;
				vector = center - vector;
				distance = vector.row * vector.row + vector.column * vector.column;
				distance = sqrt(double(distance)) + 0.5;
				if (distance > maximum_distance)
					continue;
				angle.position = point;
				angle.angle = get_angle(vector);
				angle.distance = distance;
				angle.path_cost = data.cost;
				result.push_back(angle);
			}
		}
	}
	std::sort(result.begin(), result.end());
	trim(result, creature.get_combat_movement());
}

// Keeps the angles that need the fewest turns, and no two that are nearly the same: of two that
// differ by less than 12 degrees the one farther from the target stays.
static void trim(t_attack_angle_list& angles, int movement)
{
	if (angles.size() < 2)
		return;

	int best_time = 100;
	int i;

	for (i = angles.size() - 1; i >= 0; i--)
	{
		t_attack_angle& angle = angles[i];
		int             time = (angle.path_cost - 1) / movement;

		if (time < best_time)
			best_time = time;
	}
	for (i = angles.size() - 1; i >= 0; i--)
	{
		t_attack_angle& angle = angles[i];
		int             time = (angle.path_cost - 1) / movement;

		if (time > best_time)
			angles.erase(angles.begin() + i);
	}
	for (i = angles.size() - 1; i >= 0; i--)
	{
		int next = (i + 1) % angles.size();

		if (i == next)
			continue;

		t_attack_angle& angle = angles[i];
		t_attack_angle& next_angle = angles[next];

		double          difference = get_difference(angle.angle, next_angle.angle);

		if (difference >= 12.0)
			continue;
		if (angle.distance < next_angle.distance)
			angles.erase(angles.begin() + i);
		else
			angles.erase(angles.begin() + next);
	}
}

VA(0x0050cc90, 0x40)
bool operator<(t_attack_angle const& left, t_attack_angle const& right)
{
	if (left.angle < right.angle)
		return true;
	if (left.angle > right.angle)
		return false;
	if (left.position.row < right.position.row)
		return true;
	if (left.position.row > right.position.row)
		return false;
	return left.position.column < right.position.column;
}

VA(0x0050ccd0, 0x13a)
t_combat_creature_list const& t_ai_combat_data_cache::get_creature_interferes_with_list(t_combat_creature const& creature)
{
	t_interference_map::value_type                entry(&creature, t_combat_creature_list());
	std::pair<t_interference_map::iterator, bool> insertion(m_creature_interferes_with.insert(entry));

	if (insertion.second)
		creature.get_interfere_with_list(insertion.first->second);
	return insertion.first->second;
}

VA(0x0050ce70, 0x133)
t_combat_creature_list const& t_ai_combat_data_cache::get_interferes_with_creature_list(t_combat_creature const& creature)
{
	t_interference_map::value_type                entry(&creature, t_combat_creature_list());
	std::pair<t_interference_map::iterator, bool> insertion(m_interferes_with_creature.insert(entry));

	if (insertion.second)
		creature.get_interfered_by_list(insertion.first->second);
	return insertion.first->second;
}

namespace
{
	void add_creatures_for_point(t_battlefield& battlefield, t_map_point_2d center, int radius, bool is_fire,
	                             t_area_effect_point& result)
	{
		t_combat_creature_list           targets = battlefield.get_area_targets(center, radius, is_fire);
		t_combat_creature_list::iterator iter;
		t_combat_creature_list::iterator end = targets.end();

		for (iter = targets.begin(); iter != end; iter++)
			result.add_creature(*iter);
	}

	// Runs over the cells at whose centers a circle can touch a creature.
	class t_circle_point_generator
	{
	public:
		t_circle_point_generator(t_battlefield& battlefield, t_combat_creature const& creature, int radius)
			: m_battlefield(battlefield),
			  m_calculator(creature.get_footprint_center() >> 3, creature.get_footprint_size() * 2 - 3,
			               (creature.get_footprint_size() + radius) * 2 + 4)
		{
		}

		bool get_next_point(t_map_point_2d& point)
		{
			do
			{
				do
				{
					if (!m_calculator.get_next_point(point))
						return false;
				} while ((point.row & 1) || (point.column & 1));
				point >>= 1;
			} while (!m_battlefield.is_valid(point));
			return true;
		}

	private:
		t_battlefield&    m_battlefield;
		t_ring_calculator m_calculator; // in halves of a cell
	};
}

// Finds all cells at which an attack of the shape hits somebody. Those that hit the same creatures
// become one entry with a list of cells. The cells of the creatures come first, then those around.
VA(0x0050d100, 0xae4)
void t_ai_combat_data_cache::generate_base_area_effect_point_set(t_area_effect_shape shape, bool is_fire,
                                                                 t_area_effect_point_set& result)
{
	int radius; // in halves of a cell

	result.clear();

	t_battlefield& battlefield = *m_battlefield;

	switch (shape)
	{
	case k_area_effect_shape_fire_ring:
		radius = 9;
		break;
	case k_area_effect_shape_fireball:
		radius = 8;
		break;
	case k_area_effect_shape_ranged_attack:
		radius = 10;
		break;
	case k_area_effect_shape_inferno:
		radius = 14;
		break;
	case k_area_effect_shape_large_ranged_attack:
		radius = 16;
		break;
	default:
		assert(false);
		return;
	}

	int               size = battlefield.get_size();
	std::vector<bool> is_done;

	is_done.resize(size * size, false);

	t_combat_creature_list::iterator creature;

	for (creature = battlefield.creatures_begin(); creature != battlefield.creatures_end(); creature++)
	{
		t_combat_creature* target = *creature;

		if (target->get_number() <= 0)
			continue;
		if (target->is_active(k_spell_sanctuary))
			continue;

		t_map_point_2d            origin = target->get_cell_position();
		t_combat_footprint const& footprint = target->get_footprint();
		bool const*               cell = footprint.get();
		int                       footprint_size = footprint.get_size();
		t_map_point_2d            offset;

		for (offset.row = 0; offset.row < footprint_size; offset.row++)
		{
			for (offset.column = 0; offset.column < footprint_size; offset.column++)
			{
				if (!*cell++)
					continue;

				t_map_point_2d point = origin + offset;

				if (point.row < size && point.column < size)
					is_done[point.row * size + point.column] = true;
			}
		}
		if (shape == k_area_effect_shape_fire_ring)
		{
			t_combat_creature_list targets;

			t_fire_ring::get_basic_target_list(*m_battlefield, target, targets);

			int count = targets.size();

			if (count != 0)
			{
				t_counted_ptr<t_area_effect_point> area_point(new t_area_effect_point);
				t_combat_creature_list::iterator   iter;

				for (iter = targets.begin(); iter != targets.end(); iter++)
					area_point->add_creature(*iter);

				std::pair<t_area_effect_point_set::iterator, bool> insertion(result.insert(area_point));

				(*insertion.first)->add_point(target->get_footprint_center() >> 4);
			}
		}
		else
		{
			for (offset.row = 0; offset.row < footprint_size; offset.row++)
			{
				for (offset.column = 0; offset.column < footprint_size; offset.column++)
				{
					if (!footprint[offset.row][offset.column])
						continue;
					// Only the edge counts.
					int is_inside = offset.row != 0 && offset.row != footprint_size - 1 && offset.column != 0
					    && offset.column != footprint_size - 1 && footprint[offset.row - 1][offset.column - 1]
					    && footprint[offset.row - 1][offset.column] && footprint[offset.row - 1][offset.column + 1]
					    && footprint[offset.row][offset.column - 1] && footprint[offset.row][offset.column + 1]
					    && footprint[offset.row + 1][offset.column - 1] && footprint[offset.row + 1][offset.column]
					    && footprint[offset.row + 1][offset.column + 1];

					if (is_inside != 0)
						continue;

					t_counted_ptr<t_area_effect_point> area_point(new t_area_effect_point);
					t_map_point_2d                     point = origin + offset;

					add_creatures_for_point(*m_battlefield, get_cell_center(point), radius * 8, is_fire, *area_point);
					if (!area_point->get_affected_list().empty())
					{
						std::pair<t_area_effect_point_set::iterator, bool> insertion(result.insert(area_point));

						(*insertion.first)->add_point(point);
					}
				}
			}
		}
	}
	for (creature = battlefield.creatures_begin(); creature != battlefield.creatures_end(); creature++)
	{
		t_combat_creature*       target = *creature;
		t_circle_point_generator generator(*m_battlefield, *target, radius);
		t_map_point_2d           point;

		while (generator.get_next_point(point))
		{
			assert(point.row < size && point.column < size);

			int index = point.row * size + point.column;

			if (is_done[index])
				continue;
			is_done[index] = true;

			t_counted_ptr<t_area_effect_point> area_point(new t_area_effect_point);

			if (shape == k_area_effect_shape_fire_ring)
			{
				t_combat_creature_list targets;

				t_fire_ring::get_basic_target_list(*m_battlefield, point, targets);

				t_combat_creature_list::iterator iter;

				for (iter = targets.begin(); iter != targets.end(); iter++)
					area_point->add_creature(*iter);
			}
			else
				add_creatures_for_point(*m_battlefield, get_cell_center(point), radius * 8, is_fire, *area_point);
			if (area_point->get_affected_list().empty())
				continue;

			std::pair<t_area_effect_point_set::iterator, bool> insertion(result.insert(area_point));

			(*insertion.first)->add_point(point);
		}
	}
	assert(!result.empty());
}

VA(0x0050e0f0, 0x68)
void t_ai_combat_data_cache::generate_total_combat_values()
{
	m_total_combat_values[0] = 0.0;
	m_total_combat_values[1] = 0.0;

	t_combat_creature_list::iterator iter;
	t_combat_creature_list::iterator end;

	iter = m_battlefield->creatures_begin();
	end = m_battlefield->creatures_end();
	for (; iter != end; iter++)
		m_total_combat_values[(*iter)->get_controller()] += (*iter)->get_combat_value();
}

VA(0x0050e160, 0x285)
t_combat_path_map const& t_ai_combat_data_cache::get_obstacle_map(int footprint_size)
{
	t_obstacle_map_map::iterator iter = m_obstacle_maps.find(footprint_size);

	if (iter == m_obstacle_maps.end())
	{
		t_battlefield&     battlefield = *m_battlefield;
		t_combat_path_map  map(battlefield.get_size());
		t_combat_footprint footprint = get_combat_footprint(footprint_size);

		if (m_blockage_map.get() == 0)
		{
			int                    size = battlefield.get_size();
			t_combat_path_blockage blockage;

			blockage.is_obstacle = false;
			blockage.is_tower = false;
			blockage.is_wall = false;
			m_blockage_map.reset(new t_combat_path_blockage_map(size, k_combat_tile_height, k_battlefield_size, blockage));
			m_blockage_map->mark_obstacles(battlefield);
		}
		map.init_map(battlefield, *m_blockage_map, footprint);
		iter = m_obstacle_maps.insert(std::make_pair(footprint_size, map)).first;
	}
	return iter->second;
}

VA(0x0050e3f0, 0x1f9)
t_combat_terrain_map const& t_ai_combat_data_cache::get_terrain_map(int footprint_size)
{
	t_terrain_map_map::iterator iter = m_terrain_maps.find(footprint_size);

	if (iter == m_terrain_maps.end())
	{
		t_combat_terrain_map map(footprint_size, *m_battlefield);

		iter = m_terrain_maps.insert(std::make_pair(footprint_size, map)).first;
	}
	return iter->second;
}

VA(0x0050e640, 0x95)
bool t_ai_combat_data_cache::get_attack_time(t_combat_creature const& creature, t_combat_creature const& target, int& time)
{
	t_attack_angle_list const& angles = get_attack_angles(creature, target, false);

	if (angles.empty())
		return false;

	int            movement = creature.get_combat_movement();
	t_attack_angle angle = angles.front();

	time = (angle.path_cost + movement - 1) / movement;
	if (time < 1)
		time = 1;
	return true;
}

VA(0x0050e6e0, 0x42)
double t_ai_combat_data_cache::get_retaliation_weight_reduction(t_combat_creature const& creature, bool ranged)
{
	if (!m_retaliation_weight_reductions_are_valid[creature.belongs_to_defender()][ranged])
		compute_retaliation_weight_reductions(creature.belongs_to_defender(), ranged);
	return creature.get_retaliation_weight_reduction(ranged);
}

static double get_lowest_melee_retaliation(t_battlefield& battlefield, t_combat_creature const& creature,
                                           t_combat_creature_list& result, t_ai_combat_data_cache& cache);
static double get_lowest_ranged_retaliation(t_battlefield& battlefield, t_combat_creature const& creature,
                                            t_combat_creature_list& result);

// Finds out for each creature of this side what its retaliation would cost the enemy that attacks
// it next. If the acting creature attacks it first, it draws the retaliation and spares its friend
// that, so the computer takes so much off the price of the attack. Below Intermediate it does not.
VA(0x0050e730, 0x5e3)
void t_ai_combat_data_cache::compute_retaliation_weight_reductions(bool defender, bool ranged)
{
	if (m_retaliation_weight_reductions_are_valid[defender][ranged])
		return;
	m_retaliation_weight_reductions_are_valid[defender][ranged] = true;

	t_battlefield&                   battlefield = *m_battlefield;
	t_combat_creature_list::iterator iter = battlefield.creatures_begin();
	t_combat_creature_list::iterator target;
	t_combat_creature_list::iterator end = battlefield.creatures_end();
	t_combat_creature*               acting_creature = battlefield.get_acting_creature();

	for (iter = battlefield.creatures_begin(); iter != end; ++iter)
	{
		t_combat_creature* creature = *iter;

		if (creature->belongs_to_defender() == defender)
			creature->set_retaliation_weight_reduction(ranged, 0.0);
	}
	if (battlefield.get_difficulty() < k_difficulty_intermediate)
		return;
	for (iter = battlefield.creatures_begin(); iter != end; ++iter)
	{
		t_combat_creature* creature = *iter;

		if (creature->belongs_to_defender() == defender)
			continue;
		if (creature == acting_creature)
			continue;
		if (creature->get_number() == 0)
			continue;
		if (creature->is_incapacitated())
			continue;
		if (creature->is_active(k_spell_song_of_peace))
			continue;

		t_combat_creature_list targets;
		double                 reduction;

		if (ranged)
		{
			if (creature->has_nonmissile_damage_spells())
				continue;
			if (!creature->has_missile_spells() && !battlefield.can_shoot(*creature))
				continue;
			reduction = get_lowest_ranged_retaliation(*m_battlefield, *creature, targets);
		}
		else
		{
			if (creature->has_damage_spells() || battlefield.can_shoot(*creature))
				continue;
			reduction = get_lowest_melee_retaliation(battlefield, *creature, targets, *this);
		}
		for (target = targets.begin(); target != targets.end(); ++target)
		{
			t_combat_creature* target_creature = *target;

			if (reduction > target_creature->get_retaliation_weight_reduction(ranged))
				target_creature->set_retaliation_weight_reduction(ranged, reduction);
		}
	}
}

// Fills the list with the enemies that the creature can reach first, and returns what the weakest
// retaliation among them would cost it.
static double get_lowest_melee_retaliation(t_battlefield& battlefield, t_combat_creature const& creature,
                                           t_combat_creature_list& result, t_ai_combat_data_cache& cache)
{
	t_combat_creature_list::iterator iter = battlefield.creatures_begin();
	t_combat_creature_list::iterator end = battlefield.creatures_end();
	bool                             defender = creature.belongs_to_defender();
	double                           lowest_value;
	int                              best_time;

	for (iter = battlefield.creatures_begin(); iter != end; ++iter)
	{
		t_combat_creature* target = *iter;

		if (target->belongs_to_defender() == defender)
			continue;
		if (target->get_number() == 0)
			continue;

		int time;

		if (!cache.get_attack_time(creature, *target, time))
			continue;
		if (!result.empty() && time > best_time)
			continue;
		if (result.empty() || time < best_time)
		{
			result.clear();
			best_time = time;
		}

		double value = 0.0;

		if (target->can_retaliate(creature, false, time))
		{
			t_attack_angle_list const& angles = cache.get_attack_angles(creature, *target, false);

			if (!angles.empty())
			{
				t_attack_angle                  angle = *angles.get_farthest();
				int                             distance = angle.path_cost;
				int                             movement = creature.get_combat_movement();
				t_combat_creature::t_effect_map effects;

				if (distance > movement)
					distance = movement;
				creature.get_melee_exchange_effect(*target, distance, effects, angle, target->get_cell_position(), true);
				value = creature.get_ai_value(effects[&creature]);
			}
		}
		if (result.empty() || value < lowest_value)
			lowest_value = value;
		result.push_back(target);
	}
	return lowest_value;
}

// The same for the enemies that the creature can shoot at.
static double get_lowest_ranged_retaliation(t_battlefield& battlefield, t_combat_creature const& creature,
                                            t_combat_creature_list& result)
{
	t_combat_creature_list::iterator iter = battlefield.creatures_begin();
	t_combat_creature_list::iterator end = battlefield.creatures_end();
	bool                             defender = creature.belongs_to_defender();
	double                           lowest_value;

	for (; iter != end; ++iter)
	{
		t_combat_creature* target = *iter;

		if (target->belongs_to_defender() == defender)
			continue;
		if (target->get_number() == 0)
			continue;
		if (!battlefield.can_see(creature, *target))
			continue;

		double value;

		if (!target->can_retaliate(creature, true, 1))
			value = 0.0;
		else
		{
			int                      damage;
			t_combat_creature const* damaged_creature;

			creature.project_ranged_damage(*target, damage, damaged_creature);
			value = damaged_creature->get_ai_value(damage);
		}
		if (result.empty() || value < lowest_value)
			lowest_value = value;
		result.push_back(target);
	}
	return lowest_value;
}

static double get_lowest_value(t_isometric_map<double> const& map, t_combat_footprint const& footprint,
                               t_map_point_2d const& position);

// What it costs the acting creature to stand there, as a number that is 0 or less: the worst of the
// cells that it covers, but no more than all it is worth.
VA(0x0050ed50, 0x112)
double t_ai_combat_data_cache::get_influence_weight(t_map_point_2d const& point)
{
	if (!m_influence_map_is_valid)
		create_influence_map();

	t_battlefield&     battlefield = *m_battlefield;
	t_combat_creature* creature = battlefield.get_acting_creature();
	int                hits = creature->get_total_hits();
	double             value = creature->get_ai_value(hits);
	double             result = get_lowest_value(m_influence_map, creature->get_footprint(), point);

	if (result < -value)
		result = -value;
	return result;
}

static double get_lowest_value(t_isometric_map<double> const& map, t_combat_footprint const& footprint,
                               t_map_point_2d const& position)
{
	int            size = footprint.get_size();
	t_map_point_2d offset;
	bool const*    cell = footprint.get();
	double         result = 0.0;

	for (offset.row = 0; offset.row < size; offset.row++)
	{
		for (offset.column = 0; offset.column < size; offset.column++)
		{
			if (!*cell++)
				continue;

			double value = map.get(position + offset);

			if (result > value)
				result = value;
		}
	}
	return result;
}

static void mark_all_multi_headed_attacks(t_battlefield& battlefield, t_isometric_map<double>& map,
                                          t_combat_creature const& creature, t_ai_combat_data_cache& cache);
static void mark_area_effects(t_battlefield& battlefield, t_isometric_map<double>& map, t_combat_creature const& creature,
                              t_ai_combat_data_cache& cache);
static void mark_melee_ranges(t_battlefield& battlefield, t_isometric_map<double>& map, t_combat_creature const& creature,
                              t_ai_combat_data_cache& cache);

// Marks where the acting creature is in danger from the enemies. Below Advanced the map stays
// empty, and the computer does not think of such things.
VA(0x0050ee70, 0x324)
void t_ai_combat_data_cache::create_influence_map()
{
	if (m_influence_map_is_valid)
		return;

	t_battlefield&     battlefield = *m_battlefield;
	t_combat_creature* creature = battlefield.get_acting_creature();

	m_influence_map_is_valid = true;
	if (m_influence_map.get_size() == 0)
		m_influence_map.initialize(battlefield.get_size(), k_combat_tile_height, k_battlefield_size, 0.0);

	t_map_point_2d point;

	point.row = m_influence_map.get_size();
	while (point.row--)
	{
		point.column = m_influence_map.get_row_start(point.row);

		int     count = m_influence_map.get_row_size(point.row);
		double* cell = &m_influence_map.get(point);

		while (count--)
			*cell++ = 0.0;
	}
	if (battlefield.get_difficulty() < k_difficulty_advanced)
		return;
	mark_melee_ranges(*m_battlefield, m_influence_map, *creature, *this);
	mark_area_effects(*m_battlefield, m_influence_map, *creature, *this);
	mark_all_multi_headed_attacks(*m_battlefield, m_influence_map, *creature, *this);
}

// Takes from each cell that an enemy can attack in one turn what the creature would lose there
// beyond the losses of the enemy. Enemies that have somebody to attack already do not count, nor
// those that have moved and are slower, for the creature acts before them in the next turn.
VA(0x0050f1a0, 0x377)
static void mark_melee_ranges(t_battlefield& battlefield, t_isometric_map<double>& map, t_combat_creature const& creature,
                              t_ai_combat_data_cache& cache)
{
	t_combat_creature_list::const_iterator iter = battlefield.creatures_begin();
	t_combat_creature_list::const_iterator end = battlefield.creatures_end();
	t_attack_angle                         angle;

	for (; iter != end; ++iter)
	{
		t_combat_creature* enemy = *iter;

		if (enemy->get_controller() == creature.get_controller())
			continue;
		if (!enemy->is_awake())
			continue;
		if (enemy->is_active(k_spell_song_of_peace))
			continue;
		if (enemy->has_moved() && creature.get_speed() > enemy->get_speed())
			continue;
		if (threatens_enemies(*enemy))
			continue;

		t_combat_creature::t_effect_map effects;
		bool                            retaliates = creature.can_retaliate(*enemy, false, 2);
		double                          value;

		angle.position = enemy->get_cell_position();
		angle.angle = 0;
		enemy->get_melee_exchange_effect(creature, enemy->get_combat_movement(), effects, angle, creature.get_cell_position(),
		                                 retaliates);

		value = enemy->get_ai_value(effects[enemy]) - creature.get_ai_value(effects[&creature]);
		if (value >= 0.0)
			continue;

		t_map_point_2d point;

		point.row = map.get_size();
		while (point.row--)
		{
			point.column = map.get_row_start(point.row);

			int                       count = map.get_row_size(point.row);
			double*                   cell = &map.get(point);
			t_combat_path_data const* data = &enemy->get_path_finder(false).get_data(point);

			while (count--)
			{
				if (data->is_in_attack_reach)
					*cell += value;
				cell++;
				data++;
			}
		}
	}
}

static double get_area_effect_weight(t_battlefield& battlefield, t_combat_creature const& creature,
                                     t_combat_creature const& target);
static void   mark_circles(t_battlefield& battlefield, t_isometric_map<double>& map, t_combat_creature const& creature,
                           double value, int radius, int minimum_radius);

// Keeps the creature away from its friends if an enemy can hit both at once, by a shot or a spell
// on an area or by breath that goes through its target.
static void mark_area_effects(t_battlefield& battlefield, t_isometric_map<double>& map, t_combat_creature const& creature,
                              t_ai_combat_data_cache& cache)
{
	t_combat_creature_list::const_iterator iter = battlefield.creatures_begin();
	t_combat_creature_list::const_iterator end = battlefield.creatures_end();

	for (; iter != end; ++iter)
	{
		t_combat_creature* enemy = *iter;

		if (enemy->get_controller() == creature.get_controller())
			continue;
		if (!enemy->is_awake())
			continue;
		if (enemy->is_active(k_spell_song_of_peace))
			continue;

		double value = -get_area_effect_weight(battlefield, *enemy, creature);

		if (value < 0.0)
			mark_circles(battlefield, map, creature, value, 0, 6);
		if (enemy->has_ability(k_ability_breath_attack))
		{
			int minimum_radius = k_breath_range - creature.get_footprint_size();
			int radius = k_breath_range;

			// Retail bug: breath does not hurt a creature with fire resistance, but the smallest
			// radius stays as it is, so the creature keeps as far away as others or nearly so.
			if (creature.has_ability(k_ability_fire_resistance))
				radius = 0;

			int damage = enemy->get_melee_damage(creature, enemy->get_combat_movement()) * enemy->get_attacks(false);

			value = -creature.get_ai_value(damage);
			mark_circles(battlefield, map, creature, value, radius, minimum_radius);
		}
	}
}

// The most that one attack on an area by the creature, a shot or a spell, takes from the target.
VA(0x0050f520, 0xe2)
static double get_area_effect_weight(t_battlefield& battlefield, t_combat_creature const& creature,
                                     t_combat_creature const& target)
{
	double result = 0.0;

	if (creature.has_area_effect_attack() && battlefield.can_shoot(creature))
	{
		int damage = creature.get_ranged_damage(target, 0, 0) * creature.get_attacks(true);

		result = target.get_ai_value(damage);
	}
	if (creature.can_cast_spells())
	{
		double value = 0.0;

		for (int i = 0; i < k_area_effect_spell_count; i++)
		{
			t_spell spell = k_area_effect_spells[i];

			if (!creature.can_cast(spell))
				continue;
			if (!can_affect(creature, spell, target))
				continue;

			int damage = creature.get_spell_damage(target, spell);

			value = target.get_ai_value(damage);
			if (result < value)
				result = value;
		}
	}
	return result;
}

static void mark_footprint(t_combat_footprint const& footprint, t_map_point_2d const& position, t_isometric_map<double>& map,
                           t_isometric_map<bool>& is_marked, double value, double repeated_value);

// Adds the value, a loss, to the cells around each friend of the creature. The circle ends `radius`
// less the size of the friend behind its edge, and at least `minimum_radius`, all in cells. For a
// cell in several circles each one after the first counts a tenth.
VA(0x0050f610, 0x214)
static void mark_circles(t_battlefield& battlefield, t_isometric_map<double>& map, t_combat_creature const& creature,
                         double value, int radius, int minimum_radius)
{
	t_combat_creature_list::const_iterator iter = battlefield.creatures_begin();
	t_combat_creature_list::const_iterator end = battlefield.creatures_end();
	double                                 repeated_value = value * 0.1;
	t_map_point_2d                         position;
	t_isometric_map<bool>                  is_marked(battlefield.get_size(), k_combat_tile_height, k_battlefield_size, false);

	for (; iter != end; ++iter)
	{
		t_combat_creature* friendly_creature = *iter;

		if (friendly_creature->get_number() == 0)
			continue;
		if (friendly_creature->get_controller() != creature.get_controller())
			continue;
		if (friendly_creature == &creature)
			continue;

		int actual_radius = radius - friendly_creature->get_footprint_size();

		if (actual_radius < minimum_radius)
			actual_radius = minimum_radius;
		position = friendly_creature->get_cell_position();
		position.row -= actual_radius;
		position.column -= actual_radius;

		int                       size = friendly_creature->get_footprint_size() + actual_radius * 2;
		t_combat_footprint const& footprint = get_combat_footprint(size);

		mark_footprint(footprint, position, map, is_marked, value, repeated_value);
	}
}

VA(0x0050f830, 0xf2)
static void mark_footprint(t_combat_footprint const& footprint, t_map_point_2d const& position, t_isometric_map<double>& map,
                           t_isometric_map<bool>& is_marked, double value, double repeated_value)
{
	int            size = footprint.get_size();
	t_map_point_2d offset;
	bool const*    cell = footprint.get();
	t_map_point_2d point;

	for (offset.row = 0; offset.row < size; offset.row++)
	{
		for (offset.column = 0; offset.column < size; offset.column++)
		{
			if (!*cell++)
				continue;

			point = position + offset;
			if (!map.is_valid(point))
				continue;
			if (is_marked.get(point))
				map.get(point) += repeated_value;
			else
			{
				is_marked.get(point) = true;
				map.get(point) += value;
			}
		}
	}
}

static void mark_multi_headed_attacks(t_battlefield& battlefield, t_isometric_map<double>& map,
                                      t_combat_creature const& creature, t_combat_creature const& enemy, double value,
                                      t_ai_combat_data_cache& cache);

VA(0x0050f930, 0x146)
static void mark_all_multi_headed_attacks(t_battlefield& battlefield, t_isometric_map<double>& map,
                                          t_combat_creature const& creature, t_ai_combat_data_cache& cache)
{
	t_combat_creature_list::const_iterator iter = battlefield.creatures_begin();
	t_combat_creature_list::const_iterator end = battlefield.creatures_end();

	for (; iter != end; ++iter)
	{
		t_combat_creature* enemy = *iter;

		if (enemy->get_controller() == creature.get_controller())
			continue;
		if (!enemy->is_awake())
			continue;
		if (enemy->is_active(k_spell_song_of_peace))
			continue;
		if (enemy->has_ability(k_ability_hydra_strike) || enemy->has_ability(k_ability_3_headed_attack)
		    || enemy->has_ability(k_ability_arc_breath_attack))
		{
			int    damage = enemy->get_melee_damage(creature, enemy->get_combat_movement()) * enemy->get_attacks(false);
			double value = -creature.get_ai_value(damage);

			mark_multi_headed_attacks(battlefield, map, creature, *enemy, value, cache);
		}
	}
}

// Adds the value, a loss, to the cells that the enemy would hit too if it attacked a friend of the
// creature in this turn, with several heads or with breath in an arc.
//
// Retail bug: the range lacks parentheses around the choice between breath and heads, so that
// the sum decides. The attack range is never 0, and so the range is always 9 cells. The attack
// of a Hydra or a Cerberus reaches 2 + 2 of them (t_battlefield::multi_attack), and the
// computer keeps its creatures much farther from a friend beside one than it has to. For a Mega
// Dragon, 2 + 9, it is too near.
//
// Evidence: the debug build, without breath in an arc, has get_attack_range() + 2 for the range.
VA(0x0050fa80, 0x396)
static void mark_multi_headed_attacks(t_battlefield& battlefield, t_isometric_map<double>& map,
                                      t_combat_creature const& creature, t_combat_creature const& enemy, double value,
                                      t_ai_combat_data_cache& cache)
{
	t_combat_creature_list::const_iterator iter = battlefield.creatures_begin();
	t_combat_creature_list::const_iterator end = battlefield.creatures_end();
	t_map_point_2d                         position;
	int                                    movement = enemy.get_combat_movement();
	int                                    arc = enemy.get_arc_attack();
	int                                    range
		= enemy.get_attack_range() + enemy.has_ability(k_ability_arc_breath_attack) ? k_breath_range : 2;
	int                                    size = enemy.get_footprint_size() + range * 2;
	t_attack_angle_list                    angles;
	t_isometric_map<bool>                  is_marked(battlefield.get_size(), k_combat_tile_height, k_battlefield_size, false);

	for (; iter != end; ++iter)
	{
		t_combat_creature* friendly_creature = *iter;

		if (friendly_creature->get_number() == 0)
			continue;
		if (friendly_creature->get_controller() != creature.get_controller())
			continue;
		if (friendly_creature == &creature)
			continue;
		angles = cache.get_attack_angles(enemy, *friendly_creature, false);
		if (angles.empty())
			continue;
		if (angles.front().path_cost > movement)
			continue;
		for (int i = 0; i < angles.size(); i++)
		{
			t_direction               direction = get_direction(angles[i].angle);
			t_threat_footprint const& footprint = get_threat_footprint(size, direction, arc);

			position = angles[i].position;
			position.row -= range;
			position.column -= range;
			mark_footprint(footprint, position, map, is_marked, value, 0.0);
		}
	}
}
