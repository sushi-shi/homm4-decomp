#include "precompiled.h"

#include "creature_array.h"

#include <algorithm>
#include <assert.h>
#include <bitset>

#include "adventure_frame.h"
#include "adventure_map.h"
#include "ai_army_data_cache.h"
#include "ai_value.h"
#include "alignment_relationship.h"
#include "basic_dialog.h"
#include "building_traits.h"
#include "creature.h"
#include "elements_of.h"
#include "enum_operators.h"
#include "external_string.h"
#include "get_artifact_damage_modifier.h"
#include "hero.h"
#include "null_grail_data_source.h"
#include "patrol_radius.h"
#include "player.h"
#include "replace_keywords.h"
#include "skill_type.h"
#include "streambuf_operators.h"
#include "terrain_type.h"

i32 const k_version_with_ai_importance = 3;
i32 const k_version = k_version_with_ai_importance;

namespace
{
	// What stands at a place of the army, in a map: the campaign editor writes these numbers.
	enum
	{
		k_stack_type_none = -1,
		k_stack_type_creatures,
		k_stack_type_hero
	};

	// The same in a saved game.
	enum
	{
		k_saved_stack_type_none,
		k_saved_stack_type_creatures,
		k_saved_stack_type_hero
	};
}

t_creature_array::t_creature_array()
	: m_importance(k_ai_importance_normal), m_patrol_type(k_patrol_none), m_patrol_radius(k_unlimited_patrol_radius)
{
	for (i32 i = 0; i < k_size; i++)
		m_stacks[i] = new t_creature_stack;
	m_initial_location.row = -1;
	m_initial_location.column = -1;
	m_initial_location.level = -1;
	m_initial_location.on_bridge = false;
	m_formation = k_formation_loose;
	m_ai_data_cache = new t_ai_army_data_cache;
}

t_creature_array::t_creature_array(t_creature_array* other)
	: m_initial_location(other->m_initial_location), m_patrol_type(other->m_patrol_type),
	  m_patrol_radius(other->m_patrol_radius)
{
	for (i32 i = 0; i < k_size; i++)
		m_stacks[i] = other->m_stacks[i];
	other->clear();
	m_importance = other->m_importance;
	m_formation = other->m_formation;
	m_ai_data_cache = other->m_ai_data_cache;
	other->m_ai_data_cache = new t_ai_army_data_cache;
}

// Never called.
void t_creature_array::move_creatures_from(t_creature_array& other)
{
	for (i32 i = 0; i < k_size; i++)
	{
		if (other.m_stacks[i]->get_number() != 0)
		{
			m_stacks[i] = other.m_stacks[i];
			other.clear(i);
		}
	}
}

t_creature_array::~t_creature_array()
{
}

void t_creature_array::clear()
{
	for (i32 i = 0; i < k_size; i++)
	{
		if (m_stacks[i]->get_number() != 0)
			m_stacks[i] = new t_creature_stack;
	}
	post_change();
}

void t_creature_array::clear(i32 index)
{
	if (m_stacks[index]->get_number() != 0)
		m_stacks[index] = new t_creature_stack;
	post_change();
}

i32 t_creature_array::find(t_hero const* hero) const
{
	for (i32 i = 0; i < k_size; i++)
	{
		if (m_stacks[i].get() == static_cast<t_creature_stack const*>(hero))
			return i;
	}
	return k_no_slot;
}

i32 t_creature_array::find(t_creature_type type) const
{
	for (i32 i = 0; i < k_size; i++)
	{
		if (m_stacks[i]->get_creature() != NULL && m_stacks[i]->get_creature()->get_creature_type() == type)
			return i;
	}
	return k_no_slot;
}

t_abstract_grail_data_source const& t_creature_array::get_grail_data() const
{
	t_player* owner = get_owner();

	if (owner != NULL)
		return *owner;
	return t_null_grail_data_source::get();
}

i32 t_creature_array::get_hero_count() const
{
	i32 result = 0;

	for (i32 i = 0; i < k_size; i++)
	{
		if (m_stacks[i]->get_hero() != NULL)
			result++;
	}
	return result;
}

i32 t_creature_array::get_living_hero_count() const
{
	i32 result = 0;

	for (i32 i = 0; i < k_size; i++)
	{
		if (m_stacks[i]->get_hero() != NULL && !m_stacks[i]->is_dead())
			result++;
	}
	return result;
}

i32 t_creature_array::get_magic_dampener_bonus() const
{
	t_player* owner = get_owner();

	if (owner != NULL)
		return owner->get_magic_dampener_bonus();
	return 0;
}

bool t_creature_array::add(t_counted_ptr<t_creature_stack> stack, i32 index)
{
	if (index < 0)
	{
		for (index = 0; index < k_size; index++)
		{
			if (m_stacks[index]->get_number() > 0 && m_stacks[index]->can_add(*stack))
				break;
		}
		if (index == k_size)
		{
			for (index = 0; index < k_size; index++)
			{
				if (m_stacks[index]->can_add(*stack))
					break;
			}
			if (index == k_size)
				return false;
		}
	}
	if (!m_stacks[index]->can_add(*stack))
		return false;
	if (m_stacks[index]->get_number() == 0)
		m_stacks[index] = stack;
	else
		m_stacks[index]->get_creature()->add(*stack->get_creature());
	post_change();
	return true;
}

void t_creature_array::remove(i32 count, i32 index)
{
	if (m_stacks[index]->get_number() == count)
		clear(index);
	else
		m_stacks[index]->remove(count);
	post_change();
}

bool t_creature_array::can_add(t_creature_type type) const
{
	for (i32 i = 0; i < k_size; i++)
	{
		if (m_stacks[i]->can_add(type))
			return true;
	}
	return false;
}

bool t_creature_array::can_add_hero() const
{
	for (i32 i = 0; i < k_size; i++)
	{
		if (m_stacks[i]->get_number() == 0)
			return true;
	}
	return false;
}

bool t_creature_array::empty() const
{
	for (i32 i = 0; i < k_size; i++)
	{
		if (m_stacks[i]->get_number() > 0)
			return false;
	}
	return true;
}

// Never called.
i32 t_creature_array::get_empty_slot_count() const
{
	i32 result = 0;

	for (i32 i = 0; i < k_size; i++)
	{
		if (m_stacks[i]->get_number() == 0)
			result++;
	}
	return result;
}

i32 t_creature_array::get_fastest_raw_move() const
{
	i32 result = 0;

	for (i32 i = 0; i < k_size; i++)
	{
		t_creature_stack const& stack = *m_stacks[i];

		if (stack.get_creature() == NULL)
			continue;

		i32 movement = stack.get_raw_adventure_movement();

		if (movement > result)
			result = movement;
	}
	return result;
}

void t_creature_array::expend_all_movement()
{
	for (i32 i = 0; i < k_size; i++)
	{
		if (m_stacks[i]->get_number() == 0)
			continue;
		m_stacks[i]->set_raw_adventure_movement(0);
	}
}

void t_creature_array::expend_most_movement(i32 remaining)
{
	bool  at_sea = is_boat();
	float bonus = get_move_bonus(at_sea);
	float multiplier = get_move_multiplier(at_sea);
	float fastest_movement = get_fastest_raw_move();

	for (i32 i = 0; i < k_size; i++)
	{
		t_creature_stack& stack = *m_stacks[i];

		if (stack.get_number() == 0)
			continue;

		float modifier = stack.get_adventure_movement_modifier(bonus, multiplier, fastest_movement);
		i32   movement = stack.get_raw_adventure_movement_left() * modifier;

		if (movement > remaining && modifier > 0.0)
			stack.set_raw_adventure_movement(remaining / modifier);
	}
}

// The creature that is slowest on this terrain decides. A hero with Pathfinding or with an artifact
// for this terrain can lead the whole army over it for less.
i32 t_creature_array::get_move_cost(t_terrain_type terrain) const
{
	i32                     result = 0;
	i32                     cost;
	i32                     i;
	t_creature_stack const* stack;

	for (i = 0; i < k_size; i++)
	{
		stack = &*m_stacks[i];
		if (stack->get_number() == 0 || stack->is_dead())
			continue;
		if (stack->get_hero() != NULL)
			continue;
		cost = stack->get_move_cost(terrain);
		if (result < cost)
			result = cost;
	}
	if (result == 0)
		result = get_terrain_cost(terrain);
	for (i = 0; i < k_size; i++)
	{
		stack = &*m_stacks[i];
		if (stack->get_number() == 0 || stack->is_dead())
			continue;
		cost = stack->get_army_move_cost(terrain);
		if (result > cost)
			result = cost;
	}
	return result;
}

i32 t_creature_array::get_leader_index() const
{
	i32                     result = 0;
	t_creature_stack const* leader = &*m_stacks[0];
	t_hero const*           leading_hero = leader->get_hero();

	for (i32 i = 0; i < k_size; i++)
	{
		if (m_stacks[i]->get_number() == 0)
			continue;

		t_hero const* hero = m_stacks[i]->get_hero();

		if (leader->get_number() > 0)
		{
			if (!leader->is_dead() && m_stacks[i]->is_dead())
				continue;
			if (leader->is_dead() == m_stacks[i]->is_dead())
			{
				if (leading_hero != NULL)
				{
					if (hero == NULL)
						continue;
					if (leading_hero->get_level() >= hero->get_level())
						continue;
				}
				else if (hero == NULL)
				{
					if (get_traits(leader->get_creature()->get_creature_type()).experience
         >= get_traits(m_stacks[i]->get_creature()->get_creature_type()).experience)
						continue;
				}
			}
		}
		result = i;
		leader = &*m_stacks[i];
		leading_hero = hero;
	}
	return result;
}

t_hero* t_creature_array::get_strongest_hero()
{
	t_hero* result = NULL;
	i32     best_strength = -1;

	for (i32 i = 0; i < k_size; i++)
	{
		t_hero* hero = m_stacks[i]->get_hero();

		if (hero != NULL && !hero->is_dead())
		{
			i32                         strength = 0;
			std::vector<t_skill> const& skills = hero->get_skills();
			i32                         count = skills.size();

			for (i32 j = 0; j < count; j++)
				strength += skills[j].mastery + 1;
			if (strength > best_strength)
			{
				result = hero;
				best_strength = strength;
			}
		}
	}
	return result;
}

t_hero const* t_creature_array::get_strongest_hero() const
{
	return const_cast<t_creature_array*>(this)->get_strongest_hero();
}

t_hero* t_creature_array::get_weakest_hero()
{
	t_hero* result = NULL;
	i32     lowest_strength = -1;

	for (i32 i = 0; i < k_size; i++)
	{
		t_hero* hero = m_stacks[i]->get_hero();

		if (hero != NULL && !hero->is_dead())
		{
			i32                         strength = 0;
			std::vector<t_skill> const& skills = hero->get_skills();
			i32                         count = skills.size();

			for (i32 j = 0; j < count; j++)
				strength += skills[j].mastery + 1;
			if (strength < lowest_strength || lowest_strength == -1)
			{
				lowest_strength = strength;
				result = hero;
			}
		}
	}
	return result;
}

t_hero const* t_creature_array::get_weakest_hero() const
{
	return const_cast<t_creature_array*>(this)->get_weakest_hero();
}

t_hero* t_creature_array::get_any_hero()
{
	for (i32 i = 0; i < k_size; i++)
	{
		t_hero* hero = m_stacks[i]->get_hero();

		if (hero != NULL && !hero->is_dead())
			return hero;
	}
	return NULL;
}

t_hero const* t_creature_array::get_any_hero() const
{
	return const_cast<t_creature_array*>(this)->get_any_hero();
}

bool t_creature_array::is_graveyard() const
{
	return false;
}

void t_creature_array::process_new_day(bool creatures_grow)
{
	t_adventure_map* map = get_map();
	t_player*        owner = get_owner();
	i32              day = 0;
	bool             at_sea = is_boat(); // Never read

	if (map != NULL)
		day = map->get_day();
	for (i32 i = 0; i < k_size; i++)
	{
		if (m_stacks[i]->get_number() == 0)
			continue;
		m_stacks[i]->process_new_day(owner, creatures_grow, this, day);
	}
}

bool t_creature_array::add(t_artifact const& artifact)
{
	if (empty())
		return false;

	t_creature_stack& leader = get_leader();

	return leader.add(artifact, true);
}

void t_creature_array::learn_spells(t_town const* town)
{
	for (i32 i = 0; i < k_size; i++)
		m_stacks[i]->learn_spells(town);
}

// Retail bug: a dead hero counts for the mixture, too, also in combat.
i32 t_creature_array::get_morale(t_town_type alignment) const
{
	// For each alignment in the army beside its own: 0 for the same one, -1 for a neighbor in the
	// circle of magic, -2 between might and magic, -5 for the two that lie opposite.
	static i32 k_adjustments[] = { 0, -1, -2, -5 };

	bool present[k_town_type_count];
	bool undead = false;
	i32  result = 1;
	i32  i;

	memset(present, 0, sizeof(present));
	for (i = 0; i < k_size; i++)
	{
		if (m_stacks[i]->get_number() == 0)
			continue;
#if HOMM4_FIX_BUGS
		if (m_stacks[i]->is_dead())
			continue;
#endif
		present[m_stacks[i]->get_alignment()] = true;
		if (m_stacks[i]->is_undead())
			undead = true;
	}
	for (t_town_type town_type = t_town_type(0); town_type < k_town_type_count; enum_incr(town_type))
	{
		if (present[town_type])
			result += k_adjustments[get_alignment_relationship(alignment, town_type)];
	}
	if (undead && alignment != k_town_death)
		result -= 2;
	return result;
}

// The army in a saved game, with the bytes of each part:
//
//     2         7 stacks: 1, data     4     4        1       1
//     +---------+------+--------------+-----+--------+-------+-----------+
//     | version | kind |  its data    | row | column | level | on bridge |  ...
//     +---------+------+--------------+-----+--------+-------+-----------+
//
//          1        1        1           4
//          +--------+--------+-----------+------------+
//     ...  | patrol | radius | formation | importance |
//          +--------+--------+-----------+------------+
//
// The kind is k_saved_stack_type_none for an empty place, which has no data, or one of the two
// behind it. The four numbers in the middle are the place where the army began.
bool t_creature_array::write(std::streambuf& stream) const
{
	put<u16>(stream, k_version);
	for (i32 i = 0; i < k_size; i++)
	{
		t_creature const* creature = m_stacks[i]->get_creature();

		if (creature != NULL)
		{
			put<u8>(stream, k_saved_stack_type_creatures);
			creature->write(stream);
			continue;
		}

		t_hero const* hero = m_stacks[i]->get_hero();

		if (hero != NULL)
		{
			put<u8>(stream, k_saved_stack_type_hero);
			hero->write(stream);
			continue;
		}
		put<u8>(stream, k_saved_stack_type_none);
	}
	put<i32>(stream, m_initial_location.row);
	put<i32>(stream, m_initial_location.column);
	put<i8>(stream, m_initial_location.level);
	put<u8>(stream, m_initial_location.on_bridge);
	put<u8>(stream, m_patrol_type);
	put<u8>(stream, m_patrol_radius);
	put<i8>(stream, m_formation);
	put<t_ai_importance>(stream, m_importance);
	return true;
}

bool t_creature_array::read_version(std::streambuf& stream, i32 version)
{
	i32 i;

	if (version < 0 || version > k_version)
		return false;
	for (i = 0; i < k_size; i++)
	{
		t_counted_ptr<t_creature_stack> old_stack = m_stacks[i];

		switch (get<u8>(stream))
		{
		case k_saved_stack_type_none:
			m_stacks[i] = new t_creature_stack;
			break;
		case k_saved_stack_type_creatures:
			m_stacks[i] = new t_creature;
			break;
		case k_saved_stack_type_hero:
			m_stacks[i] = new t_hero;
			break;
		default:
			return false;
		}
		if (!m_stacks[i]->read(stream))
		{
			m_stacks[i] = old_stack;
			return false;
		}
	}
	if (version >= 1)
	{
		m_initial_location.row = get<i32>(stream);
		m_initial_location.column = get<i32>(stream);
		m_initial_location.level = get<i8>(stream);
		m_initial_location.on_bridge = get<u8>(stream) != 0;
		m_patrol_type = t_patrol_type(get<u8>(stream));
		m_patrol_radius = get<u8>(stream);
	}
	else
	{
		m_initial_location.row = -1;
		m_initial_location.column = -1;
		m_initial_location.level = -1;
		m_initial_location.on_bridge = false;
	}
	if (version < 2)
		m_formation = k_formation_loose;
	else
		m_formation = t_formation_type(get<i8>(stream));
	if (version < k_version_with_ai_importance)
		m_importance = k_ai_importance_normal;
	else
		m_importance = get<t_ai_importance>(stream);
	post_change();
	return true;
}

bool t_creature_array::read(std::streambuf& stream)
{
	i32 version = get<u16>(stream);

	return read_version(stream, version);
}

void t_creature_array::read_postplacement(t_adventure_map& map)
{
	if (m_initial_location.level == -1)
		m_initial_location = get_position();
	for (i32 i = 0; i < k_size; i++)
		m_stacks[i]->read_postplacement(map);
}

namespace
{
	t_counted_ptr<t_creature_stack> reconstruct_stack_from_map(std::streambuf& stream)
	{
		t_counted_ptr<t_creature_stack> result;

		i32 kind = get<i8>(stream);

		switch (kind)
		{
		case k_stack_type_none:
			result = new t_creature_stack;
			break;
		case k_stack_type_creatures:
			result = new t_creature;
			break;
		case k_stack_type_hero:
			result = new t_hero;
			break;
		default:
			return t_counted_ptr<t_creature_stack>();
		}
		if (!result->read_from_map(stream))
			return t_counted_ptr<t_creature_stack>();
		return result;
	}
}

bool t_creature_array::read_from_map(std::streambuf& stream)
{
	i32 const k_map_version = 0;
	i32       version = get<u16>(stream);

	if (version < 0 || version > k_map_version)
		return false;

	t_counted_ptr<t_creature_stack> stacks[k_size];

	for (i32 i = 0; i < k_size; i++)
	{
		t_counted_ptr<t_creature_stack>& stack = stacks[i];

		stack = reconstruct_stack_from_map(stream);
		if (stack.get() == NULL)
			return false;
	}
	std::copy(stacks, stacks + k_size, m_stacks);
	post_change();
	return true;
}

bool t_creature_array::read_summary_from_map(std::streambuf& stream)
{
	i32 const k_map_version = 0;
	i32       version = get<u16>(stream);

	if (version < 0 || version > k_map_version)
		return false;

	t_counted_ptr<t_creature_stack> stacks[k_size];

	stacks[0] = reconstruct_stack_from_map(stream);
	if (stacks[0].get() == NULL)
		return false;
	for (i32 i = 1; i < k_size; i++)
		stacks[i] = new t_creature_stack;
	std::copy(stacks, stacks + k_size, m_stacks);
	post_change();
	return true;
}

void t_creature_array::initialize()
{
	m_initial_location = get_position();
}

bool t_creature_array::add(t_creature_type type, i32 count, i32 index)
{
	t_counted_ptr<t_creature_stack> stack;

	stack = new t_creature(type, count);
	stack->process_new_day(NULL, false, NULL, 0); // it can walk today
	return add(stack, index);
}

i32 t_creature_array::get_experience_value() const
{
	i32 result = 0;

	for (i32 i = 0; i < k_size; i++)
		result += m_stacks[i]->get_experience_value(k_whole_stack);
	return result;
}

static t_external_string const k_max_level_reached_multiple("max_level_reached_multiple.misc");

// A hero above the limit loses what is too much, and the others get it. That happens only if a map
// sets such a hero, or a hero brings a higher level from the map before.
void t_creature_array::add_experience(i32 experience, t_adventure_frame* frame, bool equally)
{
	i32 weights[k_size];
	i32 total_weight = 0;
	i32 i;

	for (i = 0; i < k_size; i++)
	{
		t_hero* hero = m_stacks[i]->get_hero();

		if (hero != NULL && !hero->is_dead())
		{
			if (equally)
				weights[i] = 1;
			else
				weights[i] = hero->get_level() + 2;
			total_weight += weights[i];
		}
		else
			weights[i] = 0;
	}
	if (total_weight == 0)
		return;

	bool      any_at_limit = false;
	t_player* owner = get_owner();
	i32       gains[k_size];
	t_hero*   heroes[k_size];
	bool      at_limit[k_size];

	for (i = 0; i < k_size; i++)
	{
		gains[i] = 0;
		at_limit[i] = false;
		heroes[i] = m_stacks[i]->get_hero();
	}

	bool again = true;

	while (experience > 0 && again)
	{
		i32 weight_left = total_weight;

		for (i = 0; i < k_size; i++)
		{
			if (heroes[i] == NULL)
				continue;
			if (heroes[i]->is_dead())
				continue;
			if (at_limit[i])
				continue;

			i32 weight = weights[i];
			i32 gain = float(weight) * experience / weight_left + 0.5;

			gains[i] += gain;
			experience -= gain;
			weight_left -= weight;
		}
		if (owner != NULL && owner->has_max_level())
		{
			again = false;
			for (i = 0; i < k_size; i++)
			{
				if (heroes[i] == NULL)
					continue;
				if (heroes[i]->is_dead())
					continue;
				if (at_limit[i])
					continue;

				i32 limit = t_hero::get_experience(owner->get_max_level());
				i32 new_experience = gains[i] + heroes[i]->get_experience();

				if (new_experience > limit)
				{
					at_limit[i] = true;
					any_at_limit = true;
					experience += new_experience - limit;
					gains[i] = limit - heroes[i]->get_experience();
					total_weight -= weights[i];
					again = true;
				}
			}
		}
	}

	for (i = 0; i < k_size; i++)
	{
		if (heroes[i] != NULL)
			heroes[i]->add_experience(gains[i], get_map(), owner, frame);
	}

	if (any_at_limit && !get_owner()->is_computer())
	{
		std::vector<t_hero*> limited_heroes;

		for (i = 0; i < k_size; i++)
		{
			if (at_limit[i] && !heroes[i]->get_max_experience_flag())
			{
				limited_heroes.push_back(heroes[i]);
				heroes[i]->set_max_experience_flag();
			}
		}
		if (!limited_heroes.empty())
		{
			t_counted_ptr<t_basic_dialog> dialog = new t_basic_dialog(frame);

			dialog->add_experience_icon();

			std::string text;

			if (limited_heroes.size() == 1)
				text = replace_keywords(k_max_level_reached, limited_heroes.front());
			else
				text = replace_keywords(k_max_level_reached_multiple, limited_heroes);
			dialog->set_text(text);
			dialog->add_ok_button();
			dialog->set_title(k_max_level_reached_title);
			dialog->open();
			dialog->run_modal();
		}
	}
}

void t_creature_array::consolidate()
{
	t_counted_ptr<t_creature_stack> stack;

	for (i32 i = 1; i < k_size; i++)
	{
		stack = m_stacks[i];
		if (stack->get_number() == 0)
			continue;
		if (stack->get_creature_type() == k_creature_none)
			continue;
		for (i32 j = 0; j < i; j++)
		{
			if (m_stacks[j]->get_creature_type() == stack->get_creature_type())
			{
				m_stacks[j]->get_creature()->add(*stack->get_creature());
				clear(i);
				break;
			}
		}
	}
	post_change();
}

bool can_combine(t_creature_array const& left, t_creature_array const& right)
{
	std::bitset<k_creature_count> types;
	i32                           hero_count = 0;

	types.reset();
	for (i32 i = 0; i < 2; i++)
	{
		t_creature_array const& army = i == 0 ? left : right;

		for (i32 j = 0; j < t_creature_array::k_size; j++)
		{
			t_creature_stack const& stack = army[j];

			if (stack.get_number() == 0)
				continue;
			if (stack.get_hero() != NULL)
			{
				hero_count++;
				continue;
			}

			t_creature_type type = stack.get_creature_type();

			if (type != k_creature_none)
				types.set(type);
		}
	}
	return hero_count + types.count() <= t_creature_array::k_size;
}

bool t_creature_array::preplacement(t_adventure_map& map, i32 pass, t_player* player)
{
	bool result = false;

	for (i32 i = 0; i < k_size; i++)
		result = m_stacks[i]->preplacement(map, pass, player) || result;
	return result;
}

// Retail bug: the formations are not exchanged.
void t_creature_array::swap(t_creature_array& other)
{
	std::swap(m_initial_location, other.m_initial_location);
	std::swap(m_patrol_type, other.m_patrol_type);
	std::swap(m_patrol_radius, other.m_patrol_radius);
	std::swap(m_ai_data_cache, other.m_ai_data_cache);
	std::swap(m_importance, other.m_importance);
	std::swap_ranges(m_stacks, m_stacks + k_size, other.m_stacks);
	post_change();
	other.post_change();
}

void t_creature_array::swap_creatures(t_creature_array& other)
{
	std::swap_ranges(m_stacks, m_stacks + k_size, other.m_stacks);
	post_change();
	other.post_change();
}

// Never called.
t_skill_mastery t_creature_array::get_skill(t_skill_type skill, t_hero** hero) const
{
	t_skill_mastery result = k_mastery_none;

	if (hero != NULL)
		*hero = NULL;
	for (i32 i = 0; i < k_size; i++)
	{
		if (m_stacks[i]->get_number() == 0 || m_stacks[i]->is_dead())
			continue;
		if (m_stacks[i]->get_wounds() >= m_stacks[i]->get_hit_points())
			continue;

		t_skill_mastery mastery = m_stacks[i]->get_skill(skill);

		if (mastery > result)
		{
			result = mastery;
			if (hero != NULL)
				*hero = const_cast<t_hero*>(m_stacks[i]->get_hero());
		}
	}
	return result;
}

t_hero const* t_creature_array::get_most_powerful_skill_const(t_skill_type skill) const
{
	t_hero const* result = NULL;
	i32           best_power = 0;
	i32           power = 0;

	for (i32 i = 0; i < k_size; i++)
	{
		t_hero const* hero = m_stacks[i]->get_hero();

		if (hero == NULL)
			continue;
		if (hero->get_number() == 0 || hero->is_dead())
			continue;
		if (hero->get_wounds() >= hero->get_hit_points())
			continue;
		power = hero->get_skill_power(skill);
		if (power > best_power)
		{
			result = hero;
			best_power = power;
		}
	}
	return result;
}

i32 t_creature_array::get_most_powerful_skill_power(t_skill_type skill) const
{
	t_hero const* hero = get_most_powerful_skill(skill);

	if (hero == NULL)
		return 0;
	return hero->get_skill_power(skill);
}

void t_creature_array::add_bonus(t_stat_type stat, i32 amount)
{
	for (i32 i = 0; i < k_size; i++)
	{
		t_creature_stack* stack = m_stacks[i].get();

		if (stack != NULL)
			stack->add_temp_bonus(stat, amount);
	}
}

i32 t_creature_array::get_recruitment_discount() const
{
	i32 result = 0;

	for (i32 i = 0; i < k_size; i++)
	{
		t_hero const* hero = m_stacks[i]->get_hero();

		if (hero == NULL)
			continue;

		i32 discount = get_artifact_recruitment_discount(*hero);

		if (result < discount)
			result = discount;
	}
	return result;
}

bool t_creature_array::has_seamans_hat() const
{
	for (i32 i = 0; i < k_size; i++)
	{
		t_hero const* hero = m_stacks[i]->get_hero();

		if (hero == NULL)
			continue;
		if (::has_seamans_hat(*hero))
			return true;
	}
	return false;
}

void t_creature_array::change_movement(i32 amount)
{
	bool  at_sea = is_boat();
	float bonus = get_move_bonus(at_sea);
	float multiplier = get_move_multiplier(at_sea);
	float fastest_movement = get_fastest_raw_move();

	for (i32 i = 0; i < k_size; i++)
	{
		t_creature_stack& stack = *m_stacks[i];

		if (stack.get_number() == 0 || stack.is_dead())
			continue;

		float modifier = stack.get_adventure_movement_modifier(bonus, multiplier, fastest_movement);

		stack.change_raw_adventure_movement(amount / modifier);
	}
}

i32 t_creature_array::get_movement(bool at_sea) const
{
	float bonus = get_move_bonus(at_sea);
	float multiplier = get_move_multiplier(at_sea);
	float fastest_movement = get_fastest_raw_move();
	bool  first = true;
	i32   result = 0;

	for (i32 i = 0; i < k_size; i++)
	{
		t_creature_stack const& stack = *m_stacks[i];

		if (stack.get_number() == 0 || m_stacks[i]->is_dead())
			continue;

		float modifier = stack.get_adventure_movement_modifier(bonus, multiplier, fastest_movement);
		float raw_movement = stack.get_raw_adventure_movement_left();
		i32   movement = raw_movement * modifier + 0.5;

		if (first || result > movement)
			result = movement;
		first = false;
	}
	return result;
}

i32 t_creature_array::get_max_movement(bool at_sea) const
{
	float bonus = get_move_bonus(at_sea);
	float multiplier = get_move_multiplier(at_sea);
	float fastest_movement = get_fastest_raw_move();
	bool  first = true;
	i32   result = 0;

	for (i32 i = 0; i < k_size; i++)
	{
		t_creature_stack const& stack = *m_stacks[i];

		if (stack.get_number() == 0 || m_stacks[i]->is_dead())
			continue;

		float modifier = stack.get_adventure_movement_modifier(bonus, multiplier, fastest_movement);
		float raw_movement = stack.get_raw_adventure_movement();
		i32   movement = raw_movement * modifier + 0.5;

		if (first || result > movement)
			result = movement;
		first = false;
	}
	return result;
}

bool t_creature_array::add_move_bonus(i32 amount, t_qualified_adv_object_type const& source, i32 time)
{
	bool result = false;

	for (i32 i = 0; i < k_size; i++)
	{
		t_creature_stack& stack = *m_stacks[i];

		if (stack.get_number() == 0)
			continue;

		i32 old_time = stack.get_bonus_time(source);

		if (old_time == 0)
			stack.change_raw_adventure_movement(amount);
		if (stack.add_timed_bonus(k_stat_adventure_movement, amount, source, time))
			result = true;
	}
	return result;
}

i32 t_creature_array::get_shortest_bonus(t_qualified_adv_object_type const& source) const
{
	i32  result = 0;
	bool found = false;

	for (i32 i = 0; i < k_size; i++)
	{
		t_creature_stack const& stack = *m_stacks[i];

		if (stack.get_number() == 0)
			continue;

		i32 time = stack.get_bonus_time(source);

		if (found && time > result)
			continue;
		result = time;
		found = true;
	}
	return result;
}

void t_creature_array::post_change()
{
}

void t_creature_array::visit_town(t_abstract_town* town)
{
	for (i32 i = 0; i < k_size; i++)
	{
		t_hero* hero = m_stacks[i]->get_hero();

		if (hero != NULL)
			hero->visit_town(town, *this);
	}
}

void t_creature_array::set_patrol_radius(i8 radius)
{
	m_patrol_radius = radius;
}

void t_creature_array::set_patrol_type(t_patrol_type type)
{
	m_patrol_type = type;
}

bool t_creature_array::is_in_patrol_radius(t_adv_map_point const& point) const
{
	if (m_patrol_radius != k_unlimited_patrol_radius)
	{
		i32 rows = point.row - m_initial_location.row;
		i32 columns = point.column - m_initial_location.column;

		return rows * rows + columns * columns <= m_patrol_radius * m_patrol_radius;
	}
	return true;
}

float t_creature_array::ai_value() const
{
	float modifier = ai_bonus_for_generalship_skills(this, false) + 1.0f;
	float result = 0;

	for (i32 i = 0; i < k_size; i++)
	{
		t_creature_stack const& stack = *m_stacks[i];
		float                   value = stack.ai_value(this);

		if (stack.get_const_creature() != NULL)
			value *= modifier;
		result += value;
	}
	return result;
}

float t_creature_array::ai_value_including_dead() const
{
	float modifier = ai_bonus_for_generalship_skills(this, true) + 1.0f;
	float result = 0;

	for (i32 i = 0; i < k_size; i++)
	{
		t_creature_stack const& stack = *m_stacks[i];
		t_hero const*           hero = stack.get_const_hero();
		float                   value;

		if (hero == NULL)
			value = stack.ai_value(this);
		else
			value = hero->ai_value_including_dead();
		if (stack.get_const_creature() != NULL)
			value *= modifier;
		result += value;
	}
	return result;
}

float t_creature_array::ai_value_creatures(bool) const
{
	float modifier = ai_bonus_for_generalship_skills(this, false) + 1.0f;
	float result = 0;

	for (i32 i = 0; i < k_size; i++)
	{
		t_creature_stack const& stack = *m_stacks[i];

		if (stack.get_creature() != NULL)
			result += stack.ai_value() * modifier;
	}
	return result;
}

t_creature_stack const* t_creature_array::ai_get_most_powerful(float& best, float& total) const
{
	float                   modifier = ai_bonus_for_generalship_skills(this, false) + 1.0f;
	t_creature_stack const* result = NULL;

	total = 0;
	best = 0;
	for (i32 i = 0; i < k_size; i++)
	{
		t_creature_stack const& stack = *m_stacks[i];
		float                   value = stack.ai_value();

		if (stack.get_creature() != NULL)
			value *= modifier;
		if (best < value)
		{
			best = value;
			result = &stack;
		}
		total += value;
	}
	return result;
}

i32 t_creature_array::compute_scouting_range() const
{
	i32 result = 0;

	for (i32 i = 0; i < k_size; i++)
	{
		i32 range = m_stacks[i]->compute_scouting_range();

		if (range > result)
			result = range;
	}
	return result;
}

// Never called.
bool t_creature_array::is_full_army() const
{
	for (i32 i = 0; i < k_size; i++)
	{
		if (m_stacks[i]->get_number() == 0)
			return false;
	}
	return true;
}

void t_creature_array::ai_start_turn()
{
	m_ai_data_cache->start_turn();
	for (i32 i = 0; i < k_size; i++)
		m_stacks[i]->ai_start_turn();
}

t_adv_map_point const& t_creature_array::get_initial_location() const
{
	return m_initial_location;
}

t_ai_army_data_cache* t_creature_array::get_ai_data_cache() const
{
	return m_ai_data_cache.get();
}

void t_creature_array::set_ai_data_cache(t_counted_ptr<t_ai_army_data_cache> cache)
{
	m_ai_data_cache = cache;
}

void t_creature_array::set_initial_location(t_adv_map_point const& location)
{
	m_initial_location = location;
}

void t_creature_array::copy_extra_properties(t_creature_array const& other)
{
	m_initial_location = other.m_initial_location;
	m_patrol_type = other.m_patrol_type;
	m_patrol_radius = other.m_patrol_radius;
	m_importance = other.m_importance;
	*m_ai_data_cache = *other.m_ai_data_cache;
}

void t_creature_array::on_begin_turn()
{
	t_player* owner = get_owner();

	for (i32 i = 0; i < k_size; i++)
		(*this)[i].on_begin_turn(owner, this);
}

void t_creature_array::on_end_turn()
{
	t_player* owner = get_owner();

	for (i32 i = 0; i < k_size; i++)
		(*this)[i].on_end_turn(owner, this);
}

t_creature_array* t_creature_array::get_creature_array()
{
	return this;
}

float t_creature_array::get_movement_modifier(t_creature_stack const& stack, bool at_sea) const
{
	float bonus = get_move_bonus(at_sea);
	float multiplier = get_move_multiplier(at_sea);
	float fastest_movement = 0;

	if (stack.get_hero() != NULL)
		fastest_movement = get_fastest_raw_move();
	return stack.get_adventure_movement_modifier(bonus, multiplier, fastest_movement);
}

i32 t_creature_array::get_move_bonus(bool at_sea) const
{
	i32 result = 0;

	for (i32 i = 0; i < k_size; i++)
	{
		i32 bonus = m_stacks[i]->get_army_move_bonus(at_sea);

		if (result < bonus)
			result = bonus;
	}
	if (at_sea && get_map() != NULL)
	{
		if (get_map()->get_team_lighthouse_count(get_owner_number()) > 0)
			result += 1000;
	}
	return result;
}

float t_creature_array::get_move_multiplier(bool at_sea) const
{
	if (at_sea)
		return 0;

	float result = 1.0f;

	for (i32 i = 0; i < k_size; i++)
	{
		float multiplier = m_stacks[i]->get_army_move_multiplier(at_sea);

		if (result < multiplier)
			result = multiplier;
	}
	return result;
}

bool t_creature_array::is_alive() const
{
	for (i32 i = 0; i < k_size; i++)
	{
		if (m_stacks[i]->get_number() > 0 && !m_stacks[i]->is_dead())
			return true;
	}
	return false;
}

// Retail bug: a dead hero still sees hidden armies. get_stealth_level() and the scouting range
// leave the dead out.
t_skill_mastery t_creature_array::get_anti_stealth_level() const
{
	t_skill_mastery result = k_mastery_none;

	for (i32 i = 0; i < k_size; i++)
	{
		if (m_stacks[i]->get_number() <= 0)
			continue;
#if HOMM4_FIX_BUGS
		if (m_stacks[i]->is_dead())
			continue;
#endif

		t_skill_mastery level = m_stacks[i]->get_anti_stealth_level();

		if (result < level)
			result = level;
	}
	return result;
}

t_skill_mastery t_creature_array::get_stealth_level() const
{
	t_skill_mastery result = k_mastery_grandmaster;
	bool            found = false;

	for (i32 i = 0; i < k_size; i++)
	{
		t_creature_stack const& stack = *m_stacks[i];

		if (stack.get_number() <= 0 || stack.is_dead())
			continue;
		found = true;

		t_skill_mastery level = stack.get_stealth_level();

		if (result > level)
			result = level;
	}
	if (!found)
		result = k_mastery_none;
	return result;
}

void t_creature_array::set_in_combat(bool in_combat)
{
}

bool t_creature_array::is_aquatic() const
{
	if (get_owner() != NULL)
		return false;

	bool result = false;

	for (i32 i = 0; i < k_size; i++)
	{
		if (m_stacks[i]->get_const_hero() != NULL)
			return false;

		t_creature_type type = m_stacks[i]->get_creature_type();

		if (type == k_creature_none)
			continue;
		if (type == k_creature_sea_monster || type == k_creature_mermaid)
			result = true;
		else
			return false;
	}
	return result;
}

void t_creature_array::check_hero_levels(bool show_dialogs)
{
	for (i32 i = 0; i < k_size; i++)
	{
		t_hero* hero = m_stacks[i]->get_hero();

		if (hero != NULL)
		{
			hero->check_level(*get_map(), show_dialogs ? get_adventure_frame() : NULL, get_owner());
			if (show_dialogs && get_owner() != NULL && !get_owner()->is_computer())
				hero->update_class(get_owner());
			else
				hero->update_class();
		}
	}
}

bool t_creature_array::select_on_map()
{
	return false;
}

// The best places first: who shoots stands behind in the loose formation, the others in front, both
// from the middle outwards.
static i32 const k_ranged_slots[] = { 3, 1, 5 };
static i32 const k_melee_slots[] = { 2, 4, 0, 6 };

static i32 choose_slot(t_creature_array const& army, t_creature_type type, i32 const* slots, i32 count)
{
	for (i32 i = 0; i < count; i++)
	{
		if (army[slots[i]].can_add(type))
			return slots[i];
	}
	return t_creature_array::k_no_slot;
}

void add_start_creature(t_creature_array& army, t_town_type town, t_town_building building)
{
	t_building_traits const& building_traits = get_traits(town, building);
	t_creature_type          type = building_traits.creature;
	t_creature_traits const& traits = get_traits(type);
	i32                      count = traits.growth;
	i32                      slot;

	if (traits.has_ability(k_ability_ranged))
	{
		slot = choose_slot(army, type, k_ranged_slots, ELEMENTS_OF(k_ranged_slots));
		if (slot < 0)
			slot = choose_slot(army, type, k_melee_slots, ELEMENTS_OF(k_melee_slots));
	}
	else
	{
		slot = choose_slot(army, type, k_melee_slots, ELEMENTS_OF(k_melee_slots));
		if (slot < 0)
			slot = choose_slot(army, type, k_ranged_slots, ELEMENTS_OF(k_ranged_slots));
	}
	if (slot >= 0)
		army.add(type, count, slot);
}

