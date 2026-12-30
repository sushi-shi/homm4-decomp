#include "precompiled.h"

#include "fire_ring.h"

#include <math.h>

#include "abstract_combat_ai_spell_action.h"
#include "battlefield.h"
#include "can_cast.h"
#include "combat_actor_model_cache.h"
#include "combat_spell_registration.h"
#include "magic_mirror.h"
#include "spell_actor_animation.h"

namespace
{
	t_combat_spell_registration<t_fire_ring> const k_registration(k_spell_fire_ring);
}

t_fire_ring::t_fire_ring(t_battlefield& battlefield, t_spell spell)
	: t_combat_spell(battlefield, spell)
{
}

bool t_fire_ring::begin_casting()
{
	return true;
}

void t_fire_ring::begin_remote_casting(t_combat_target_list const& targets)
{
	t_combat_target const& target = targets.front();

	if (target.get_type() == k_combat_target_position)
	{
		m_creature = NULL;
		m_cell = *target.get_position();
		m_targets = get_targets(m_cell);
		m_battlefield.begin_spell(m_cell);
		return;
	}
	m_creature = target.get_creature();
	// Retail bug: this is a position in parts of a cell. Nothing uses it, because
	// there is a creature.
	m_cell = m_creature->get_footprint_center();
	m_targets = get_targets(m_creature);
	m_battlefield.begin_spell(m_creature);
}

void t_fire_ring::initiate_remote_casting()
{
	t_combat_target_list targets;

	if (m_creature != NULL)
		targets.push_back(t_combat_target(m_creature));
	else
		targets.push_back(t_combat_target(m_cell));
	net_send_spell(targets);
}

bool t_fire_ring::can_cast(t_screen_point const& point) const
{
	t_counted_ptr<t_combat_creature> creature;
	t_map_point_2d                   cell;
	t_combat_creature_list           targets;

	return can_cast(point, creature, cell, targets, NULL);
}

bool t_fire_ring::cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, i32 power,
                          bool mirrored)
{
	t_combat_action_message message(*caster, get_action_text(mirrored), k_combat_action_message_priority_normal);
	i32                     damage = target->modify_spell_damage(caster, power, m_spell);

	target->add_damage(damage, caster, false, false, message);
	target->check_flinch(message);
	target->apply_damage(m_battlefield, true);
	return true;
}

static t_combat_actor_model_cache_set s_fire_ring_cache("spells.fire ring");

// Retail bug: a creature with Magic Mirror throws the spell of its own hero back at the hero, as in
// t_area_spell::execute.
void t_fire_ring::execute(t_combat_creature& target)
{
	t_combat_creature_list::iterator iterator = m_targets.begin();
	t_combat_creature_list::iterator end = m_targets.end();

	pay_cost();

	i32 power = m_caster->get_spell_power(m_spell);

	play_sound();
	for (; iterator != end; iterator++)
	{
		cast_on(m_caster, *iterator, power, false);
#if HOMM4_FIX_BUGS
		// Only an enemy's mirror throws the spell back.
		if ((*iterator)->has_magic_mirror() && (*iterator)->get_controller() != m_caster->get_controller())
#else
		if ((*iterator)->has_magic_mirror())
#endif
			m_battlefield.add_action(new t_mirror_spell_action(*iterator, this, power), false);
	}

	t_counted_ptr<t_combat_actor>         actor;
	t_cached_ptr<t_combat_actor_model>    model;
	t_map_point_2d                        center;
	t_map_point_2d                        offset;

	model = s_fire_ring_cache.get(m_battlefield.get_model_scale());
	actor = new t_unsaved_combat_actor(&m_battlefield, model, k_combat_actor_action_cast_spell, k_direction_northeast);

	i32 half_size = actor->get_half_footprint_size();
	i32 radius;

	if (m_creature == NULL)
	{
		center = get_cell_center(m_cell);
		// Half of three cells.
		radius = 24;
	}
	else
	{
		center = m_creature->get_footprint_center();
		radius = m_creature->get_half_footprint_size();
	}
	radius += half_size;
	offset.row = half_size;
	offset.column = half_size;

	i32                                    circumference = static_cast<i32>(radius * k_pi * 2.0);
	i32                                    count = circumference / actor->get_footprint_size() >> k_subcell_shift;
	t_map_point_2d                         position;
	t_combat_action_message                message(target, get_action_text(false), k_combat_action_message_priority_normal);
	t_counted_ptr<t_spell_actor_animation> animation;

	for (i32 i = 0; i < count; i++)
	{
		double angle = i * 2 * k_pi / count + k_pi * 0.25;

		position.row = static_cast<i32>(sin(angle) * radius);
		position.column = static_cast<i32>(cos(angle) * radius);
		position += center;
		position -= offset;
		if (m_battlefield.off_map(*actor, get_cell(position)))
			continue;
		m_battlefield.place_object(actor, position);
		animation = new t_spell_actor_animation(m_battlefield, *actor, this);
		animation->display_action_message(message);
		actor->set_animation(animation);
		actor = new t_unsaved_combat_actor(&m_battlefield, model, k_combat_actor_action_cast_spell, k_direction_northeast);
	}
	m_battlefield.set_spell(NULL);
}

void t_fire_ring::execute_mirror_spell(t_counted_ptr<t_combat_creature> target, i32 power)
{
	play_sound();
	cast_on(target, m_caster, power, true);

	t_counted_ptr<t_combat_actor>          actor;
	t_cached_ptr<t_combat_actor_model>     model;
	t_map_point_2d                         position;
	t_combat_action_message                message(*target, get_action_text(true), k_combat_action_message_priority_normal);
	t_counted_ptr<t_spell_actor_animation> animation;

	model = s_fire_ring_cache.get(m_battlefield.get_model_scale());
	actor = new t_unsaved_combat_actor(&m_battlefield, model, k_combat_actor_action_cast_spell, k_direction_northeast);

	i32 half_size = actor->get_half_footprint_size();

	position = m_caster->get_footprint_center();
	position.row -= half_size;
	position.column -= half_size;
	m_battlefield.place_object(actor, position);
	animation = new t_spell_actor_animation(m_battlefield, *actor, this);
	animation->display_action_message(message);
	actor->set_animation(animation);
}

t_combat_spell::t_action_list t_fire_ring::generate_combat_ai_action_list(t_combat_ai&)
{
	return t_action_list();
}

double t_fire_ring::get_cancel_weight(t_combat_creature const&) const
{
	return 0.0;
}

// Retail bug: the caster does not keep the spell as its default spell, though the table allows it.
// Fireball and most spells with a single target call set_default_spell().
bool t_fire_ring::left_click(t_screen_point const& point)
{
	if (!can_cast(point, m_creature, m_cell, m_targets, NULL))
		return false;
#if HOMM4_FIX_BUGS
	if (!m_is_from_artifact)
		m_caster->set_default_spell(m_spell);
#endif
	if (m_creature == NULL)
		m_battlefield.begin_spell(m_cell);
	else
		m_battlefield.begin_spell(m_creature);
	return true;
}

bool t_fire_ring::can_cast(t_screen_point const& point, t_counted_ptr<t_combat_creature>& creature, t_map_point_2d& cell,
                           t_combat_creature_list& targets, std::string* help_text) const
{
	creature = m_battlefield.creature_hit_test(point);
	if (creature == NULL)
	{
		if (!m_battlefield.cell_hit_test(point, cell))
			return false;
		if (!check_line_of_sight(*m_caster, m_spell, cell, help_text))
			return false;
		targets = get_targets(cell);
	}
	else
	{
		if (!check_line_of_sight(*m_caster, m_spell, *creature, help_text))
			return false;
		targets = get_targets(creature);
	}
	return contains_enemies(*m_caster, m_spell, targets, help_text);
}

t_mouse_window* t_fire_ring::mouse_move(t_screen_point const& point, std::string& help_text)
{
	t_counted_ptr<t_combat_creature> creature;
	t_combat_creature_list           targets;
	t_map_point_2d                   cell;
	t_mouse_window*                  cursor = m_battlefield.get_blocked_cursor(); // Never read

	if (!can_cast(point, creature, cell, targets, &help_text))
	{
		m_battlefield.select_target(creature);
		return m_battlefield.get_blocked_cursor();
	}
	m_battlefield.select_targets(targets);
	return m_battlefield.get_spell_cursor();
}

// Everybody that the spell can affect up to three cells from the edge of the middle, which is
// `size` cells wide. Positions and distances are in parts of a cell, 16 for each.
t_combat_creature_list t_fire_ring::get_targets(t_map_point_2d const& position, t_combat_creature* center, i32 size) const
{
	t_combat_creature_list           targets;
	t_combat_creature_list::iterator iterator = m_battlefield.creatures_begin();
	t_combat_creature_list::iterator end = m_battlefield.creatures_end();
	i32                              distance = size * 8;

	distance += 48;

	for (; iterator != end; iterator++)
	{
		t_combat_creature* creature = *iterator;

		if (creature->get_number() <= 0)
			continue;
		if (creature->get_edge_subcell_distance(position) >= distance)
			continue;
		if (creature == center)
			continue;
		if (!can_affect(*m_caster, m_spell, *creature))
			continue;
		targets.push_back(creature);
	}
	return targets;
}

t_combat_creature_list t_fire_ring::get_targets(t_combat_creature* center) const
{
	t_map_point_2d position = center->get_footprint_center();

	return get_targets(position, center, center->get_footprint_size());
}

t_combat_creature_list t_fire_ring::get_targets(t_map_point_2d const& cell) const
{
	t_map_point_2d position = get_cell_center(cell);

	return get_targets(position, NULL, 3);
}

// The same without the question whether the spell can affect them.
void t_fire_ring::get_basic_target_list(t_battlefield& battlefield, t_map_point_2d const& position,
                                        t_combat_creature const* center, i32 size, t_combat_creature_list& targets)
{
	t_combat_creature_list::iterator iterator = battlefield.creatures_begin();
	t_combat_creature_list::iterator end = battlefield.creatures_end();

	targets.clear();

	i32 distance = size * 8;

	distance += 48;

	for (; iterator != end; iterator++)
	{
		t_combat_creature* creature = *iterator;

		if (creature->get_number() <= 0)
			continue;
		if (creature->get_edge_subcell_distance(position) >= distance)
			continue;
		if (creature == center)
			continue;
		targets.push_back(creature);
	}
}

void t_fire_ring::get_basic_target_list(t_battlefield& battlefield, t_map_point_2d const& cell, t_combat_creature_list& targets)
{
	t_map_point_2d position = get_cell_center(cell);

	get_basic_target_list(battlefield, position, NULL, 3, targets);
}

void t_fire_ring::get_basic_target_list(t_battlefield& battlefield, t_combat_creature const* center,
                                        t_combat_creature_list& targets)
{
	t_map_point_2d position = center->get_footprint_center();

	get_basic_target_list(battlefield, position, center, center->get_footprint_size(), targets);
}
