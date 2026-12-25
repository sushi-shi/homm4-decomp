#include "precompiled.h"

#include "combat_ai_melee_action.h"

#include <map>

#include "ai_combat_data_cache.h"
#include "angle.h"
#include "attackable_object.h"
#include "battlefield.h"
#include "castle_gate.h"
#include "circle_calculator.h"
#include "combat_ai.h"
#include "combat_ai_move_action.h"
#include "combat_creature.h"
#include "combat_footprint.h"
#include "combat_path_finder.h"
#include "combat_random_number_generator.h"
#include "isometric_map.h"
#include "va.h"

static t_abstract_combat_object* get_attackable_obstacle(t_combat_creature const& creature, t_map_point_2d const& position);

// Returns the turns that the creature needs if it destroys what stands in its way.
VA(0x005e3ac0, 0x44c)
static int get_alternate_move_time(t_combat_creature const& creature, t_map_point_2d const& position,
                                   t_counted_ptr<t_abstract_combat_object>& obstacle, t_map_point_2d& move_target)
{
	if (creature.get_cell_position() == position)
		return 1;

	int                   movement = creature.get_combat_movement();
	t_combat_path_finder& path_finder = creature.get_path_finder(false);
	t_combat_path_finder& alternate_path_finder = creature.get_path_finder(true);
	t_combat_path         path;

	alternate_path_finder.get_path(position, path);

	int i;

	for (i = 0; i < path.size(); i++)
	{
		t_combat_path_data const& data = path_finder.get_data(path[i]);

		if (data.is_reached && data.cost <= path[i].cost && !data.is_obstacle)
			break;
	}
	if (i == 0)
	{
		move_target = path[0];
		return (path[0].cost + movement - 1) / movement;
	}

	int turns;

	if (i == path.size())
	{
		move_target = creature.get_cell_position();
		turns = (path[0].cost + movement - 1) / movement + 1;
	}
	else
	{
		move_target = path[i];

		int rest = path[0].cost - path[i].cost;

		// Evidence: place and length of the two assertions are those of the debug
		// build, the words are ours.
		assert(rest >= 0);
		turns = (rest + movement - 1) / movement;

		int cost = path[i].cost;

		assert(cost >= 0);
		turns += (cost + movement - 1) / movement;
	}
	while (i--)
	{
		obstacle = get_attackable_obstacle(creature, path[i]);
		if (obstacle != 0)
		{
			t_attackable_object& object = *obstacle->get_attackable_object();
			int                  damage = creature.get_melee_damage(object, 0) * creature.get_attacks(false);

			turns += (object.get_total_hits() - 1) / damage;
			if (turns > 9)
				turns = 9;
			break;
		}
	}
	return turns;
}

VA(0x005e3800, 0x2b1)
t_combat_ai_melee_action::t_combat_ai_melee_action(t_battlefield& battlefield, t_counted_ptr<t_combat_creature> target,
                                                   t_attack_angle const& attack_angle, bool unreachable)
	: t_abstract_combat_ai_action(battlefield), m_attack_angle(attack_angle), m_target(target), m_unreachable(unreachable)
{
	t_combat_creature& creature = *battlefield.get_acting_creature();
	int                movement = creature.get_combat_movement();

	m_is_obstructed = m_unreachable;
	m_move_target = attack_angle.position;
	if (unreachable)
	{
		t_ai_combat_data_cache&    cache = battlefield.get_data_cache();
		t_attack_angle_list const& angles = cache.get_attack_angles(creature, *m_target, true);

		m_turns = 10;
		if (angles.empty())
		{
			// Retail bug: the angle from a cell to itself is 0, wherever the target stands. The
			// weight of the attack is computed as if the creature looked that way.
			m_attack_angle.position = creature.get_cell_position();
			m_attack_angle.angle = get_angle(m_attack_angle.position, creature.get_cell_position());
			m_attack_angle.distance = 0;
			m_attack_angle.path_cost = creature.get_combat_movement() * 10;
		}
		else
		{
			m_unreachable = false;
			m_is_obstructed = true;
			m_attack_angle = *angles.get_closest();
			m_turns = get_alternate_move_time(creature, m_attack_angle.position, m_obstacle, m_move_target);
		}
	}
	else
	{
		m_turns = (attack_angle.path_cost + movement - 1) / movement;
		if (m_turns < 1)
			m_turns = 1;
		if (m_turns > 2)
		{
			t_counted_ptr<t_abstract_combat_object> obstacle;
			t_map_point_2d                          move_target;
			int                                     turns
				= get_alternate_move_time(creature, m_attack_angle.position, obstacle, move_target);

			if (m_turns > turns)
			{
				m_turns = turns;
				m_is_obstructed = true;
				m_obstacle = obstacle;
				m_move_target = move_target;
			}
		}
	}
}

static t_abstract_combat_object* get_attackable_obstacle(t_combat_creature const& creature, t_map_point_2d const& position)
{
	t_battlefield&            battlefield = creature.get_battlefield();
	t_combat_footprint const& footprint = creature.get_footprint();
	int                       size = footprint.get_size();
	t_map_point_2d            offset;
	t_map_point_2d            point;
	bool const*               cell = footprint.get();
	t_abstract_combat_object* result = 0;

	for (offset.row = 0; offset.row < size; offset.row++)
	{
		for (offset.column = 0; offset.column < size; offset.column++)
		{
			if (!*cell++)
				continue;

			point = position + offset;

			t_abstract_combat_object* object = battlefield.get_cell(point).get_attackable_object();

			if (object == 0)
				continue;
			if (object->get_attackable_object()->belongs_to(creature.get_controller()))
				continue;
			if (dynamic_cast<t_combat_creature*>(object) != 0)
				continue;
			result = object;
		}
	}
	return result;
}

VA(0x005e3fa0, 0x86)
void t_combat_ai_melee_action::weigh_action(t_combat_ai const& ai)
{
	if (has_been_weighed())
		return;

	t_combat_creature const& actor = ai.get_actor();
	bool                     target_retaliates = m_target->can_retaliate(actor, false, m_turns)
	                         && m_battlefield.get_difficulty() >= k_difficulty_intermediate;

	set_weight(get_action_weight(ai, target_retaliates), m_target->get_creature_id(), actor.get_creature_id(),
	           k_combat_random_ai_melee);
}

static double get_zoc_change(t_combat_creature const& creature, t_combat_creature const& target, t_attack_angle const& angle,
                             t_combat_creature::t_effect_map& effects, bool target_retaliates);

VA(0x005e4030, 0x4b2)
double t_combat_ai_melee_action::get_action_weight(t_combat_ai const& ai, bool target_retaliates)
{
	t_combat_creature const& actor = ai.get_actor();
	t_battlefield&           battlefield = actor.get_battlefield();
	int                      distance = m_attack_angle.path_cost;
	int                      movement = actor.get_combat_movement();

	if (distance > movement || m_unreachable)
		distance = movement;

	t_combat_creature::t_effect_map effects;

	actor.get_melee_exchange_effect(*m_target, distance, effects, m_attack_angle, m_target->get_cell_position(), target_retaliates);

	double                  weight = get_total_weight(effects, actor.get_controller());
	t_ai_combat_data_cache& cache = battlefield.get_data_cache();
	bool                    dies_before = cache.get_approximate_lifespan(actor) < m_turns;

	if (!m_unreachable)
	{
		double change = get_zoc_change(actor, *m_target, m_attack_angle, effects, target_retaliates);

		change += cache.get_influence_weight(m_attack_angle.position);
		if (!dies_before || change < 0.0)
			weight += change;
	}

	int damage = effects[&actor];

	if (damage > 0)
	{
		double value = actor.get_ai_value(damage);
		double reduction = cache.get_retaliation_weight_reduction(*m_target, false);

		if (value > reduction)
			weight += reduction;
		else
			weight += value;
	}
	if (dies_before)
	{
		if (weight > -m_turns)
			weight = -m_turns;
	}
	if (weight > 0.0)
		weight /= m_turns;
	return weight;
}

static bool   contains_other_members(t_combat_creature_list const& creatures, t_combat_creature const* creature);
static double get_zoc_add_value(t_battlefield& battlefield, t_combat_creature_list const& creatures, t_combat_creature const* creature);
static double get_zoc_removal_value(t_combat_creature const& creature);

// What it is worth to the creature that the attack changes who keeps whom from
// going where they want.
static double get_zoc_change(t_combat_creature const& creature, t_combat_creature const& target, t_attack_angle const& angle,
                             t_combat_creature::t_effect_map& effects, bool target_retaliates)
{
	t_battlefield&          battlefield = creature.get_battlefield();
	double                  bonus = creature.get_interference_bonus();
	double                  weight = 0.0;
	t_ai_combat_data_cache& cache = battlefield.get_data_cache();

	weight -= get_zoc_removal_value(creature);
	weight += get_zoc_removal_value(target);
	if (bonus > 0.0 && target.interferes(creature))
		weight -= bonus;

	t_direction direction = get_direction(angle.angle);
	t_direction target_direction;

	direction = creature.get_wait_direction(direction, angle.position);
	if (target_retaliates)
	{
		int opposite_angle = (angle.angle + 180) % 360;

		target_direction = get_direction(opposite_angle);
		target_direction = target.get_wait_direction(target_direction);
	}
	else
		target_direction = target.get_current_direction();

	t_combat_creature_list creatures;

	if (effects[&creature] < creature.get_total_hits())
	{
		creature.get_interfere_with_list(creatures, angle.position, direction);
		weight += get_zoc_add_value(battlefield, creatures, &creature);
	}
	else
	{
		double target_bonus = target.get_interference_bonus();

		if (target_bonus > 0.0)
		{
			// Retail bug: it asks for the creatures that hinder the target, but then it
			// looks into the empty list.
			cache.get_interferes_with_creature_list(target);
			if (contains_other_members(creatures, &creature))
				weight += target_bonus;
		}
	}

	int damage = effects[&target];

	creatures.clear();
	if (damage < target.get_total_hits())
	{
		target.get_interfere_with_list(creatures, target.get_cell_position(), target_direction);
		weight -= get_zoc_add_value(battlefield, creatures, &target);
	}
	if (bonus > 0.0)
	{
		t_combat_creature_list::iterator iter = creatures.begin();
		t_combat_creature_list::iterator end = creatures.end();

		for (; iter != end; ++iter)
		{
			if ((*iter).get() == &creature)
				break;
		}
		if (iter == end)
		{
			if (target_retaliates && damage < target.get_total_hits())
				weight -= bonus;
			else
			{
				creature.get_interfered_by_list(creatures, angle.position);
				if (contains_other_members(creatures, &target))
					weight -= bonus;
			}
		}
	}
	return weight;
}

VA(0x005e4530, 0x22)
static bool contains_other_members(t_combat_creature_list const& creatures, t_combat_creature const* creature)
{
	t_combat_creature_list::const_iterator iter = creatures.begin();
	t_combat_creature_list::const_iterator end = creatures.end();

	for (; iter != end; ++iter)
	{
		if ((*iter).get() != creature)
			return true;
	}
	return false;
}

// What it would be worth if the creature hindered nobody any more, and nobody had to hinder it.
VA(0x005e4560, 0xd3)
static double get_zoc_removal_value(t_combat_creature const& creature)
{
	t_battlefield& battlefield = creature.get_battlefield();
	double         value = 0.0;
	int            hits = creature.get_total_hits();

	assert(hits > 0);

	t_ai_combat_data_cache&                cache = battlefield.get_data_cache();
	t_combat_creature_list const&          creatures = cache.get_creature_interferes_with_list(creature);
	t_combat_creature_list::const_iterator iter;

	for (iter = creatures.begin(); iter != creatures.end(); ++iter)
	{
		t_combat_creature&            other = **iter;
		t_combat_creature_list const& hindered = cache.get_interferes_with_creature_list(other);

		if (!contains_other_members(hindered, &creature))
			value += other.get_interference_bonus();
	}

	double bonus = creature.get_interference_bonus();

	if (bonus > 0.0 && !cache.get_interferes_with_creature_list(creature).empty())
		value -= bonus;
	return value;
}

VA(0x005e4640, 0x6f)
static double get_zoc_add_value(t_battlefield& battlefield, t_combat_creature_list const& creatures, t_combat_creature const* creature)
{
	t_combat_creature_list::const_iterator iter = creatures.begin();
	t_combat_creature_list::const_iterator end = creatures.end();
	t_ai_combat_data_cache&                cache = battlefield.get_data_cache();
	double                                 value = 0.0;

	for (; iter != end; ++iter)
	{
		t_combat_creature*            other = *iter;
		t_combat_creature_list const& hindered = cache.get_interferes_with_creature_list(*other);

		if (!contains_other_members(hindered, creature))
			value += other->get_interference_bonus();
	}
	return value;
}

static void attack(t_battlefield& battlefield, t_abstract_combat_object* target, t_attack_angle angle);
static bool attack_gate(t_combat_creature const& creature, t_combat_creature const& target, t_attack_angle const& attack_angle,
                        double weight);
static bool attack_obstacle(t_combat_creature const& creature, t_abstract_combat_object& obstacle);
static void nudge_creatures_on_path(t_combat_creature const& creature, t_map_point_2d const& position);
static bool unblock_paths(t_combat_creature& creature);

VA(0x005e46b0, 0x673)
void t_combat_ai_melee_action::perform_action()
{
	t_battlefield&     battlefield = m_battlefield;
	t_combat_creature& actor = *battlefield.get_acting_creature();
	// Evidence: the debug build asks for the data cache here and makes one more call, with the
	// creature and one member of the action, such as can_see_cell(actor,
	// m_attack_angle.position), and keeps its result. Complete does neither: with a local for the
	// cache alone our code is still exact, but the Chinese edition, which another compiler made,
	// has two sums the other way.

	if (!actor.is_waiting() && !actor.get_ai_data().is_nudged && !actor.has_ability(k_ability_berserk)
	    && battlefield.get_difficulty() >= k_difficulty_advanced
	    && (m_unreachable || m_turns > 1 || !threatens_enemies(*m_target)))
	{
		if (m_is_obstructed && !m_unreachable)
		{
			nudge_creatures_on_path(actor, m_attack_angle.position);
			actor.set_melee_action(this);
		}
		battlefield.wait_action();
		return;
	}
	if (m_unreachable || m_is_obstructed)
	{
		if (unblock_paths(actor))
			return;
	}
	if (!m_unreachable)
	{
		if (m_is_obstructed)
		{
			if (m_obstacle != 0)
			{
				if (attack_obstacle(actor, *m_obstacle))
					return;
			}
			if (m_move_target == actor.get_cell_position())
			{
				actor.set_melee_action(this);
				nudge_creatures_on_path(actor, m_attack_angle.position);
				battlefield.defend();
				return;
			}
			t_combat_ai_move_action::perform_move(battlefield, m_move_target);
			return;
		}
		if (attack_gate(actor, *m_target, m_attack_angle, m_weight))
			return;
		attack(battlefield, m_target, m_attack_angle);
		return;
	}

	t_combat_path_finder& path_finder = actor.get_path_finder(false);
	t_circle_calculator   circle(m_target->get_cell_position());
	t_map_point_2d        point;

	while (circle.get_next_point(point))
	{
		if (point.column >= 0 && point.column < battlefield.get_size() && battlefield.is_valid(point))
		{
			t_combat_path_data const& data = path_finder.get_data(point);

			if (data.is_reached && !data.is_obstacle)
			{
				t_combat_ai_move_action::perform_move(battlefield, point);
				return;
			}
		}
	}
	battlefield.defend();
}

VA(0x005e4d70, 0x5e)
static void attack(t_battlefield& battlefield, t_abstract_combat_object* target, t_attack_angle angle)
{
	if (angle.path_cost > battlefield.get_acting_creature()->get_combat_movement())
	{
		t_combat_ai_move_action::perform_move(battlefield, angle.position);
		return;
	}
	battlefield.move_to_attack(target, angle.position,
	                           battlefield.get_acting_creature()->has_ability(k_ability_strike_and_return));
}

static bool attack_obstacle(t_combat_creature const& creature, t_abstract_combat_object& obstacle)
{
	t_battlefield&             battlefield = creature.get_battlefield();
	t_ai_combat_data_cache&    cache = battlefield.get_data_cache();
	t_attackable_object*       target = obstacle.get_attackable_object();
	t_attack_angle_list const& angles = cache.get_attack_angles(creature, *target, false);
	t_attack_angle const*      angle;

	if (creature.has_ability(k_ability_charging))
		angle = angles.get_farthest();
	else
		angle = angles.get_closest();
	if (angle == 0)
		return false;
	attack(battlefield, &obstacle, *angle);
	return true;
}

static double gate_destruction_value(t_battlefield& battlefield, bool defender);

// Attacks the gate if the castle stands between the creature and the target and if that is
// worth more than the attack.
VA(0x005e4dd0, 0x3dc)
static bool attack_gate(t_combat_creature const& creature, t_combat_creature const& target, t_attack_angle const& attack_angle,
                        double weight)
{
	t_battlefield& battlefield = creature.get_battlefield();

	if (battlefield.gate_is_open())
		return false;
	if (creature.has_ability(k_ability_flying))
		return false;

	t_map_point_2d start = creature.get_footprint_center(attack_angle.position);
	t_map_point_2d end = target.get_footprint_center();
	t_wall_bonus   wall_bonus = battlefield.crosses_wall(start, end);

	if (wall_bonus != k_wall_bonus_defender)
		return false;

	t_attackable_object* gate = battlefield.get_gate();
	int                  low = creature.get_damage_low();
	int                  high = creature.get_damage_high();
	int                  damage = (low + high) * creature.get_number() / 2;
	int                  hits = gate->get_total_hits();

	damage = creature.adjust_attack_damage(damage, *gate, false, 0, k_wall_bonus_none);
	if (damage > hits)
		damage = hits;

	double value = gate_destruction_value(battlefield, creature.get_controller());

	if (value * damage / hits <= weight)
		return false;
	return attack_obstacle(creature, *gate->get_object());
}

// What it is worth for a side that attacks the castle to have no gate in its way.
static double gate_destruction_value(t_battlefield& battlefield, bool defender)
{
	double                           wall_bonus = battlefield.get_castle_wall_bonus();
	t_combat_creature_list::iterator iter = battlefield.creatures_begin();
	t_combat_creature_list::iterator end = battlefield.creatures_end();
	double                           melee_value = 0.0;
	double                           total_value = 0.0;
	double                           enemy_value = 0.0;

	for (; iter != end; ++iter)
	{
		t_combat_creature& creature = **iter;

		if (creature.get_number() == 0)
			continue;
		if (creature.get_controller() == defender)
		{
			double value = creature.get_combat_value();

			if (creature.get_ai_melee_value_per_hit() > creature.get_ai_ranged_value_per_hit()
			    && creature.get_ai_melee_value_per_hit() > creature.get_ai_spellcasting_value_per_hit())
				melee_value += value;
			total_value += value;
		}
		else
		{
			double value = creature.get_defense_decrease_ai_value(wall_bonus - 1.0, false);
			double damage = (creature.get_damage_low() + creature.get_damage_high()) * 0.5;

			value += creature.get_damage_decrease_ai_value(damage - damage / wall_bonus, false);
			enemy_value += value;
		}
	}
	if (melee_value == 0.0)
		return 0.0;
	return enemy_value * melee_value / total_value;
}

static bool contains_path(t_isometric_map<bool>& map, t_combat_creature const& creature, t_map_point_2d const& position);
static bool mark_all_paths(t_isometric_map<bool>& map, t_combat_creature const& creature);

// Makes room for the friends who wait for it. Returns false if the creature stands in nobody's way,
// or if every place that it can reach is in the way too.
static bool unblock_paths(t_combat_creature& creature)
{
	t_battlefield&        battlefield = creature.get_battlefield();
	t_isometric_map<bool> map(battlefield.get_size(), k_combat_tile_height, k_battlefield_size, false);
	t_map_point_2d        position = creature.get_cell_position();

	if (!mark_all_paths(map, creature))
		return false;
	if (!contains_path(map, creature, position))
		return false;

	t_map_point_2d        point;
	t_map_point_2d        vector;
	t_map_point_2d        best_point;
	int                   best_distance;
	bool                  found = false;
	t_combat_path_finder& path_finder = creature.get_path_finder(false);
	int                   size = path_finder.get_size();

	for (point.row = 0; point.row < size; point.row++)
	{
		point.column = path_finder.get_row_start(point.row);

		int end = path_finder.get_row_end(point.row);

		for (; point.column < end; point.column++)
		{
			t_combat_path_data const& data = path_finder.get_data(point);

			if (!data.is_reached)
				continue;
			if (data.is_obstacle)
				continue;
			vector = point - position;

			int distance = vector.row * vector.row + vector.column * vector.column;

			if (found && distance >= best_distance)
				continue;
			if (contains_path(map, creature, point))
				continue;
			found = true;
			best_distance = distance;
			best_point = point;
		}
	}
	if (!found)
		return false;
	t_combat_ai_move_action::perform_move(battlefield, best_point);
	return true;
}

static void mark_path_area(t_isometric_map<bool>& map, t_combat_creature const& creature, t_map_point_2d const& position);

// Marks the ways on which the friends of the creature wait to go. Returns false if there is none.
VA(0x005e51d0, 0x23b)
static bool mark_all_paths(t_isometric_map<bool>& map, t_combat_creature const& creature)
{
	t_battlefield&                   battlefield = creature.get_battlefield();
	t_combat_creature_list::iterator iter = battlefield.creatures_begin();
	t_combat_creature_list::iterator end = battlefield.creatures_end();
	bool                             defender = creature.get_controller();
	bool                             result = false;

	for (; iter != end; ++iter)
	{
		t_combat_creature* other = *iter;

		if (other->get_number() == 0)
			continue;
		if (other->get_controller() != defender)
			continue;
		if (other == &creature)
			continue;

		t_combat_ai_melee_action* action = other->get_melee_action();

		if (action == 0)
			continue;

		t_map_point_2d position = action->get_attack_angle().position;

		result = true;
		mark_path_area(map, *other, position);
	}
	return result;
}

static void mark_path_cell(t_isometric_map<bool>& map, t_combat_creature const& creature, t_map_point_2d const& position);

static void mark_path_area(t_isometric_map<bool>& map, t_combat_creature const& creature, t_map_point_2d const& position)
{
	t_combat_path_finder& path_finder = creature.get_path_finder(true);
	t_combat_path         path;
	int                   i;

	if (!path_finder.get_path(position, path))
		return;
	for (i = 0; i < path.size(); i++)
		mark_path_cell(map, creature, path[i]);
}

static void mark_path_cell(t_isometric_map<bool>& map, t_combat_creature const& creature, t_map_point_2d const& position)
{
	t_battlefield&            battlefield = creature.get_battlefield(); // Dead in retail (never read)
	t_combat_footprint const& footprint = creature.get_footprint();
	int                       size = footprint.get_size();
	t_map_point_2d            offset;
	t_map_point_2d            point;
	bool const*               cell = footprint.get();

	for (offset.row = 0; offset.row < size; offset.row++)
	{
		for (offset.column = 0; offset.column < size; offset.column++)
		{
			if (!*cell++)
				continue;
			point = position + offset;
			map.get(point) = true;
		}
	}
}

// Whether the creature would stand on a marked cell.
VA(0x005e5430, 0x75)
static bool contains_path(t_isometric_map<bool>& map, t_combat_creature const& creature, t_map_point_2d const& position)
{
	t_map_point_2d            offset;
	t_map_point_2d            point;
	t_combat_footprint const& footprint = creature.get_footprint();
	int                       size = footprint.get_size();
	bool const*               cell = footprint.get();

	for (offset.row = 0; offset.row < size; offset.row++)
	{
		for (offset.column = 0; offset.column < size; offset.column++)
		{
			if (!*cell++)
				continue;
			point = position + offset;
			if (map.get(point))
				return true;
		}
	}
	return false;
}

static void nudge_creatures(t_combat_creature const& creature, t_map_point_2d const& position);

static void nudge_creatures_on_path(t_combat_creature const& creature, t_map_point_2d const& position)
{
	t_combat_path_finder& path_finder = creature.get_path_finder(true);
	t_combat_path         path;

	if (!path_finder.get_path(position, path))
		return;
	for (int i = 0; i < path.size(); i++)
		nudge_creatures(creature, path[i]);
}

// Asks the friends that stand there, and that can still move, to make room.
VA(0x005e54b0, 0x133)
static void nudge_creatures(t_combat_creature const& creature, t_map_point_2d const& position)
{
	t_battlefield&            battlefield = creature.get_battlefield();
	t_combat_footprint const& footprint = creature.get_footprint();
	int                       size = footprint.get_size();
	t_map_point_2d            offset;
	t_map_point_2d            point;
	bool const*               cell = footprint.get();

	for (offset.row = 0; offset.row < size; offset.row++)
	{
		for (offset.column = 0; offset.column < size; offset.column++)
		{
			if (!*cell++)
				continue;

			point = position + offset;

			t_abstract_combat_object* object = battlefield.get_cell(point).get_attackable_object();

			if (object == 0)
				continue;

			t_combat_creature* other = dynamic_cast<t_combat_creature*>(object);

			if (other == 0)
				continue;
			if (other == &creature)
				continue;
			if (other->get_controller() != creature.get_controller())
				continue;
			if (other->is_waiting() || other->has_moved())
				continue;
			other->get_ai_data().is_nudged = true;
		}
	}
}

bool less_than(t_combat_ai_melee_action& left, t_combat_ai_melee_action& right, t_combat_ai const& ai)
{
	if (left.get_unreachable())
	{
		if (!right.get_unreachable())
			return true;
	}
	else
	{
		if (right.get_unreachable())
			return false;

		int left_turns = left.get_turns();
		int right_turns = right.get_turns();

		if (left_turns > 1)
		{
			if (right_turns <= 1)
				return true;
		}
		else if (right_turns > 1)
			return false;
	}
	return left.get_weight(ai) < right.get_weight(ai);
}

static t_counted_ptr<t_combat_ai_melee_action> generate_melee_action(t_combat_creature* target, t_combat_ai const& ai,
                                                                     bool stay_in_castle);
static bool                                    has_creatures_outside_castle(t_battlefield& battlefield, bool defender);

VA(0x005e55f0, 0x46b)
t_counted_ptr<t_abstract_combat_ai_action> generate_best_melee_action(t_combat_ai& ai)
{
	t_combat_creature&                      actor = ai.get_actor();
	t_battlefield&                          battlefield = actor.get_battlefield();
	t_ai_combat_data_cache&                 cache = battlefield.get_data_cache();
	bool                                    defender = actor.get_controller();
	t_combat_creature_list::iterator        iter;
	t_counted_ptr<t_combat_ai_melee_action> action;
	t_counted_ptr<t_combat_ai_melee_action> best;
	bool can_leave = has_creatures_outside_castle(battlefield, defender) || battlefield.gate_is_open();
	bool loses_hits = actor.is_active(k_spell_poison) || actor.is_active(k_spell_plague);
	bool stay_in_castle = !can_leave && !loses_hits
	                      && cache.get_total_combat_value(defender) < cache.get_total_combat_value(!defender) * 3.0;

	for (iter = battlefield.creatures_begin(); iter != battlefield.creatures_end(); ++iter)
	{
		t_counted_ptr<t_combat_creature> target = *iter;

		if (target->belongs_to_defender() == defender)
			continue;
		if (target.get() == &actor)
			continue;
		if (target->get_number() == 0)
			continue;
		if (actor.check_cowardice(*target))
			continue;
		if (target->is_active(k_spell_sanctuary))
			continue;
		action = generate_melee_action(target, ai, stay_in_castle);
		if (action == 0)
			continue;
		if (best == 0 || less_than(*best, *action, ai))
			best = action;
	}
	return best;
}

static int get_move_time(int distance, t_combat_creature const& creature);

// Returns 0 if there is nothing to do against the target.
VA(0x005e5a60, 0x430)
static t_counted_ptr<t_combat_ai_melee_action> generate_melee_action(t_combat_creature* target, t_combat_ai const& ai,
                                                                     bool stay_in_castle)
{
	t_combat_creature const& actor = ai.get_actor();
	t_attack_angle           angle;
	t_attack_angle_list      angles;
	t_battlefield&           battlefield = actor.get_battlefield();

	battlefield.get_attack_angles(actor, *target, angles);
	if (angles.empty())
	{
		if (stay_in_castle && !battlefield.is_in_castle(target->get_cell_position()))
			return 0;
		return new t_combat_ai_melee_action(battlefield, target, angle, true);
	}
	angle = *angles.get_closest();

	int turns = get_move_time(angle.path_cost, actor);

	if (stay_in_castle && !battlefield.is_in_castle(angle.position))
		return 0;
	if (turns > 1)
		return new t_combat_ai_melee_action(battlefield, target, angle, false);

	int                                     movement = actor.get_combat_movement();
	t_counted_ptr<t_combat_ai_melee_action> best;
	t_counted_ptr<t_combat_ai_melee_action> action;
	t_attack_angle_list::iterator           iter;

	for (iter = angles.begin(); iter != angles.end(); ++iter)
	{
		if (iter->path_cost > movement)
			continue;
		action = new t_combat_ai_melee_action(battlefield, target, *iter, false);
		if (best == 0 || action->get_weight(ai) > best->get_weight(ai))
			best = action;
	}
	return best;
}

// The turns after which the creature can attack.
static int get_move_time(int distance, t_combat_creature const& creature)
{
	int turns = (distance - 1) / creature.get_combat_movement() + 1;

	if (turns < 1)
		turns = 1;
	if (turns < 2 && creature.is_active(k_spell_song_of_peace))
		turns = 2; // Dead in retail (never reached): such a creature has no attack angles
	return turns;
}

static bool has_creatures_outside_castle(t_battlefield& battlefield, bool defender)
{
	if (battlefield.get_castle_level() == k_town_image_village)
		return true;

	t_combat_creature_list::iterator iter = battlefield.creatures_begin();
	t_combat_creature_list::iterator end = battlefield.creatures_end();

	for (; iter != end; ++iter)
	{
		t_combat_creature* creature = *iter;

		if (creature->get_number() == 0)
			continue;
		if (creature->belongs_to_defender() != defender)
			continue;
		if (!battlefield.is_in_castle(creature->get_cell_position()))
			return true;
	}
	return false;
}
