#include "precompiled.h"

#include "spell_sparks.h"

#include "abstract_combat_ai_action.h"
#include "angle.h"
#include "attack_angle.h"
#include "battlefield.h"
#include "battlefield_size.h"
#include "can_cast.h"
#include "combat_action_message.h"
#include "combat_actor.h"
#include "combat_actor_model_cache.h"
#include "combat_creature.h"
#include "combat_footprint.h"
#include "combat_path_finder_base.h"
#include "combat_spell_registration.h"
#include "combat_target.h"
#include "combat_window.h"
#include "external_string.h"
#include "handler.h"
#include "magic_mirror.h"
#include "spell_actor_animation.h"

extern t_external_string const k_text_no_enemies; // stands in can_cast

t_combat_creature_list get_sparks_targets(t_combat_creature* creature, t_direction direction)
{
	i32                       range = 3; // cells on each side
	i32 const                 k_arc = 180;
	t_map_point_2d            position = creature->get_cell_position();
	t_map_point_2d            center = creature->get_footprint_center();
	i32                       size = creature->get_footprint_size() + range * 2;
	t_combat_footprint const& footprint = get_combat_footprint(size);
	t_map_point_2d            cell;
	t_map_point_2d            offset;
	t_battlefield&            battlefield = creature->get_battlefield();
	t_combat_creature_list    result;
	i32                       angle = get_angle(direction);

	position.row -= range;
	position.column -= range;
	for (offset.row = 0; offset.row < size; offset.row++)
	{
		for (offset.column = 0; offset.column < size; offset.column++)
		{
			if (!footprint[offset.row][offset.column])
				continue;
			cell = position + offset;
			if (!battlefield.is_valid(cell))
				continue;

			t_combat_creature* target = battlefield.get_creature(cell);

			if (target == NULL)
				continue;
			if (target == creature)
				continue;
			if (!can_affect(*creature, k_spell_burning_hands, *target))
				continue;

			t_combat_creature_list::iterator iterator = result.begin();
			t_combat_creature_list::iterator end = result.end();

			for (; iterator != end; iterator++)
			{
				if ((*iterator).get() == target)
					break;
			}
			if (iterator != end)
				continue;
			cell = (cell << k_subcell_shift) + k_half_battlefield_cell;

			i32 difference = get_angle(center, cell);

			difference = get_difference(difference, angle);
			if (difference * 2 > k_arc)
				continue;
			result.push_back(target);
		}
	}
	return result;
}

namespace
{
// Hurts the targets when the sparks reach them.
class t_sparks_damage : public t_handler_base
{
public:
	t_sparks_damage(t_counted_ptr<t_combat_creature> attacker, t_combat_creature_list const& targets, i32 power,
                 t_combat_action_message const& message);

	virtual void operator()();

protected:
	t_counted_ptr<t_combat_creature> m_attacker;
	t_combat_action_message          m_message;
	t_combat_creature_list           m_targets;
	i32                              m_power;
};
}

t_sparks_damage::t_sparks_damage(t_counted_ptr<t_combat_creature> attacker, t_combat_creature_list const& targets, i32 power,
                                 t_combat_action_message const& message)
{
	m_attacker = attacker;
	m_targets = targets;
	m_power = power;
	m_message = message;
}

void t_sparks_damage::operator()()
{
	t_combat_creature_list::iterator iterator = m_targets.begin();
	t_combat_creature_list::iterator end = m_targets.end();

	for (; iterator != end; iterator++)
	{
		i32 damage = (*iterator)->modify_spell_damage(m_attacker, m_power, k_spell_burning_hands);

		(*iterator)->add_damage(damage, m_attacker, false, false, m_message);
		(*iterator)->check_flinch(m_message);
		(*iterator)->apply_damage(true);
	}
}

static t_combat_actor_model_cache_set k_sparks_models("spells.sparks");

namespace
{
t_combat_spell_registration<t_spell_sparks> const k_registration(k_spell_burning_hands);
}

t_spell_sparks::t_spell_sparks(t_battlefield& battlefield, t_spell spell) : t_combat_spell(battlefield, spell)
{
}

bool t_spell_sparks::begin_casting()
{
	if (m_battlefield.is_computer_controlled(*m_caster))
		move_to_attack(m_destination);
	return true;
}

double t_spell_sparks::get_cancel_weight(t_combat_creature const&) const
{
	return 0.0;
}

void t_spell_sparks::begin_remote_casting(t_combat_target_list const& targets)
{
	t_combat_target_list::const_iterator iterator = targets.begin();

	m_target = (*iterator).get_creature();
	iterator++;
	m_destination = *(*iterator).get_position();
	move_to_attack(m_destination);
}

void t_spell_sparks::initiate_remote_casting()
{
	t_combat_target_list targets;

	targets.push_back(t_combat_target(m_target));
	targets.push_back(t_combat_target(m_destination));
	net_send_spell(targets);
}

bool t_spell_sparks::cast_on(t_counted_ptr<t_combat_creature>, t_counted_ptr<t_combat_creature>, i32, bool)
{
	return true;
}

void t_spell_sparks::cast(t_counted_ptr<t_combat_creature> caster, t_direction direction, i32 power,
                          t_combat_creature_list const& targets, bool mirrored)
{
	double                  scale = m_battlefield.get_model_scale();
	t_map_point_2d          position;
	t_handler               handler;
	t_combat_action_message message(*caster, get_action_text(mirrored), k_combat_action_message_priority_normal);

	play_sound();
	handler = new t_sparks_damage(caster, targets, power, message);
	for (i32 i = -1; i <= 1; i++)
	{
		t_direction             spark_direction = static_cast<t_direction>((direction + i + 8) & 7);
		t_unsaved_combat_actor* actor = new t_unsaved_combat_actor(&m_battlefield, k_sparks_models.get(scale),
                                                             k_combat_actor_action_melee, spark_direction);

		actor->move(m_battlefield, t_map_point_3d(0, 0, 0));
		position = caster->get_footprint_center();
		position -= actor->get_footprint_center();
		position += get_direction_offset(spark_direction) * (caster->get_footprint_size() << 3);
		m_battlefield.place_object(actor, position);

		t_counted_ptr<t_spell_actor_animation> animation = new t_spell_actor_animation(m_battlefield, *actor, this, handler);

		animation->display_action_message(message);
		actor->set_animation(animation);
		handler = NULL;
	}
}

// Retail bug: a creature with Magic Mirror throws the spell of its own hero back at the hero, as in
// t_area_spell::execute.
void t_spell_sparks::execute(t_combat_creature& target)
{
	t_counted_ptr<t_combat_spell> self = this; // the battlefield forgets the spell now
	t_direction                   direction = target.get_current_direction();
	t_combat_creature_list        targets = get_sparks_targets(m_caster, direction);

	pay_cost();
	m_battlefield.set_spell(NULL);

	i32 power = target.get_spell_power(m_spell);

	cast(m_caster, direction, power, targets, false);

	t_combat_creature_list::iterator iterator = targets.begin();
	t_combat_creature_list::iterator end = targets.end();

	for (; iterator != end; iterator++)
	{
#if HOMM4_FIX_BUGS
		// Only an enemy's mirror throws the spell back.
		if ((*iterator)->has_magic_mirror() && (*iterator)->get_controller() != m_caster->get_controller())
#else
		if ((*iterator)->has_magic_mirror())
#endif
			m_battlefield.add_action(new t_mirror_spell_action(*iterator, this, power), false);
	}
}

// Never called.
i32 t_spell_sparks::get_value(t_combat_creature*) const
{
	return 100;
}

static t_external_string const k_text_sparks_no_angle("no_angle.sparks");
static t_external_string const k_text_sparks_too_far("too_far.sparks");

t_mouse_window* t_spell_sparks::mouse_move(t_screen_point const& point, std::string& help_text)
{
	t_combat_creature* creature = m_battlefield.creature_hit_test(point);
	t_mouse_window*    cursor;
	t_attack_angle     angle;

	m_battlefield.select_target(creature);
	cursor = m_battlefield.get_blocked_cursor();
	if (creature == NULL)
	{
		help_text = replace_spell_keywords(k_text_no_enemies, *m_caster, m_spell, NULL);
		return cursor;
	}
	cursor = m_battlefield.get_spell_cannot_cast_cursor();
	if (!::can_cast(*m_caster, m_spell, *creature, &help_text))
		return cursor;
	if (!m_battlefield.get_attack_angle(point, creature, angle))
	{
		help_text = replace_spell_keywords(k_text_sparks_no_angle, *m_caster, m_spell, creature);
		return cursor;
	}
	if (angle.path_cost > m_caster->get_combat_movement())
	{
		help_text = replace_spell_keywords(k_text_sparks_too_far, *m_caster, m_spell, creature);
		return cursor;
	}

	std::string text;

	return m_battlefield.get_melee_cursor(point, creature, text);
}

void t_spell_sparks::begin_attack(t_combat_creature&)
{
	m_battlefield.begin_spell(m_target);
}

void t_spell_sparks::move_to_attack(t_map_point_2d const& position)
{
	t_handler_1<t_combat_creature&> handler;

	m_battlefield.begin_action(true);

	t_combat_path_data const& path_point = m_battlefield.get_path_point(position);

	if (path_point.cost > 0)
	{
		if (path_point.cost > m_caster->get_combat_movement())
		{
			m_battlefield.begin_move(position);
			m_battlefield.set_spell(NULL);
			return;
		}
		handler = bound_handler(*this, &t_spell_sparks::begin_attack);
		m_battlefield.begin_move(position, handler);

		t_direction direction = get_direction(*m_caster, position, *m_target);

		m_battlefield.preload(*m_caster, k_combat_actor_action_cast_spell, direction);
		return;
	}
	begin_attack(*m_target);
}

bool t_spell_sparks::left_click(t_screen_point const& point)
{
	t_combat_creature* creature = m_battlefield.creature_hit_test(point);
	std::string        text; // Unused: the game constructs and destroys it

	if (creature == NULL)
		return false;
	if (!::can_cast(*m_caster, m_spell, *creature, NULL))
		return false;

	t_attack_angle angle;

	if (!m_battlefield.get_attack_angle(point, creature, angle))
		return false;
	if (angle.path_cost > m_caster->get_combat_movement())
		return false;
	m_target = creature;
	m_destination = angle.position;
	if (m_battlefield.get_combat_window()->is_networked_combat())
		initiate_remote_casting();
	move_to_attack(angle.position);
	return true;
}

void t_spell_sparks::execute_mirror_spell(t_counted_ptr<t_combat_creature> target, i32 power)
{
	t_direction            direction = get_direction(*target, *m_caster);
	t_combat_creature_list targets = get_sparks_targets(target, direction);

	cast(target, direction, power, targets, true);
}

t_combat_spell::t_action_list t_spell_sparks::generate_combat_ai_action_list(t_combat_ai&)
{
	return t_action_list();
}
