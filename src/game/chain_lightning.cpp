#include "precompiled.h"

#include "chain_lightning.h"

#include <algorithm>

#include "battlefield.h"
#include "can_cast.h"
#include "combat_ai.h"
#include "combat_creature.h"
#include "combat_creature_list.h"
#include "combat_random_number_generator.h"
#include "combat_spell_registration.h"
#include "function_handler.h"
#include "handler.h"
#include "missile_type.h"
#include "va.h"

namespace
{
	int const k_maximum_targets = 5;

	t_combat_spell_registration<t_chain_lightning> const k_registration(k_spell_chain_lightning);

	// Goes from creature to creature.
	class t_chain_bolt : public t_handler_base_1<t_window*>
	{
	public:
		t_chain_bolt(t_battlefield& battlefield, t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target,
		             int power, t_combat_action_message const& message);

		virtual void operator()(t_window*);

		void impact();

	protected:
		void get_next_target();

		t_combat_action_message          m_message;
		t_combat_creature_list           m_targets; // so far
		t_battlefield&                   m_battlefield;
		t_counted_ptr<t_combat_creature> m_caster;
		int                              m_power;
	}; // SIZE(t_chain_bolt, 0x3c)
}

VA(0x005c7960, 0x159)
t_chain_bolt::t_chain_bolt(t_battlefield& battlefield, t_counted_ptr<t_combat_creature> caster,
                           t_counted_ptr<t_combat_creature> target, int power, t_combat_action_message const& message)
	: m_message(message), m_battlefield(battlefield)
{
	m_caster = caster;
	m_power = power;
	m_targets.push_back(target);
}

VA(0x005c7be0, 0xb)
void t_chain_bolt::operator()(t_window*)
{
	get_next_target();
}

static void bolt_impact(t_counted_ptr<t_combat_creature> caster, t_map_point_2d position, t_counted_ptr<t_chain_bolt> bolt);
static void get_next_target_list(t_battlefield& battlefield, t_combat_creature const* caster,
                                 t_counted_ptr<t_combat_creature> const& last_target, t_combat_creature_list const& old_targets,
                                 t_combat_creature_list& targets);

VA(0x005c7bf0, 0x2ff)
void t_chain_bolt::get_next_target()
{
	t_counted_ptr<t_combat_creature> target = m_targets.back();

	target->apply_damage(m_battlefield, true);
	m_power /= 2;
	if (m_power <= 0 || m_targets.size() >= k_maximum_targets)
	{
		m_battlefield.update_state();
		return;
	}

	t_combat_creature_list targets;

	get_next_target_list(m_battlefield, m_caster, target, m_targets, targets);

	unsigned int count = targets.size();

	if (count == 0)
	{
		m_battlefield.update_state();
		return;
	}

	int index = m_battlefield.get_random()(count, target->get_creature_id(), m_caster->get_creature_id(),
	                                         k_combat_random_chain_lightning);
	t_combat_creature_list::iterator iterator = targets.begin();

	while (iterator != targets.end() && index-- > 0)
		iterator++;

	t_combat_creature*                                            next_target = *iterator;
	t_handler_2<t_counted_ptr<t_combat_creature>, t_map_point_2d> handler;

	handler = add_3rd_argument(function_3_handler(bolt_impact), t_counted_ptr<t_chain_bolt>(this));
	m_targets.push_back(next_target);
	m_battlefield.launch_missile(k_missile_chain_lightning, *target, target->get_body_center(), next_target->get_body_center(),
	                             handler, m_message);
}

// The creatures of either side that are nearest to the last one, without those
// that are hit already.
VA(0x005c7ef0, 0x1af)
static void get_next_target_list(t_battlefield& battlefield, t_combat_creature const* caster,
                                 t_counted_ptr<t_combat_creature> const& last_target, t_combat_creature_list const& old_targets,
                                 t_combat_creature_list& targets)
{
	t_combat_creature_list::iterator iterator = battlefield.creatures_begin();
	t_combat_creature_list::iterator end = battlefield.creatures_end();
	t_map_point_2d                   offset;
	t_map_point_2d                   center = last_target->get_footprint_center();
	int                              best_distance;

	targets.clear();

	t_combat_creature_list::const_iterator old_target;

	for (; iterator != end; iterator++)
	{
		old_target = std::find(old_targets.begin(), old_targets.end(), *iterator);
		if (old_target != old_targets.end())
			continue;
		if (!can_affect(*caster, k_spell_chain_lightning, **iterator))
			continue;
		offset = (*iterator)->get_footprint_center() - center;

		int distance = offset.row * offset.row + offset.column * offset.column;

		if (!targets.empty())
		{
			if (distance > best_distance)
				continue;
			if (distance < best_distance)
				targets.clear();
		}
		best_distance = distance;
		targets.push_back(*iterator);
	}
}

void t_chain_bolt::impact()
{
	t_counted_ptr<t_combat_creature> target = m_targets.back();
	int                              damage = target->modify_spell_damage(m_caster, m_power, k_spell_lightning);

	target->add_damage(damage, m_caster, false, false, m_message);
	target->check_flinch(m_message);
	get_next_target();
}

VA(0x005c80a0, 0xff)
static void bolt_impact(t_counted_ptr<t_combat_creature>, t_map_point_2d, t_counted_ptr<t_chain_bolt> bolt)
{
	bolt->impact();
}

t_chain_lightning::t_chain_lightning(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
{
}

static double ai_weight_recurse(t_battlefield& battlefield, t_combat_creature const& caster, t_combat_creature* target, int power,
                                t_combat_creature_list old_targets);

VA(0x005c82f0, 0x94)
double t_chain_lightning::ai_weight(t_combat_creature const& target) const
{
	int power = m_caster->get_spell_power(m_spell);

	return ai_weight_recurse(m_battlefield, *m_caster, const_cast<t_combat_creature*>(&target), power, t_combat_creature_list());
}

VA(0x005c8390, 0x2ce)
static double ai_weight_recurse(t_battlefield& battlefield, t_combat_creature const& caster, t_combat_creature* target, int power,
                                t_combat_creature_list old_targets)
{
	int damage = target->modify_spell_damage(&caster, power, k_spell_lightning);

	if (damage > target->get_total_hits())
		damage = target->get_total_hits();

	double weight = target->get_ai_value(damage);

	weight += t_combat_ai::get_zoc_change_weight(damage, *target, false, 0);
	if (target->belongs_to_defender() == caster.get_controller())
		weight = -weight;
	power /= 2;
	if (power == 0 || old_targets.size() == k_maximum_targets - 1)
		return weight;
	old_targets.push_back(target);

	t_combat_creature_list targets;

	get_next_target_list(battlefield, &caster, target, old_targets, targets);

	t_combat_creature_list::iterator iterator = targets.begin();
	t_combat_creature_list::iterator end = targets.end();

	while (iterator != end)
	{
		weight += ai_weight_recurse(battlefield, caster, *iterator, power, old_targets) / targets.size();
		iterator++;
	}
	return weight;
}

VA(0x005c8660, 0x260)
bool t_chain_lightning::cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power,
                                bool mirrored)
{
	t_handler_1<t_window*>  handler;
	t_combat_action_message message(*caster, get_action_text(mirrored), k_combat_action_message_priority_2);

	handler = new t_chain_bolt(m_battlefield, m_caster, target, power, message);

	int damage = target->modify_spell_damage(caster, power, k_spell_lightning);

	target->add_damage(damage, caster, false, false, message);
	m_battlefield.start_animation(*target, k_spell_lightning, handler, message);

	t_combat_actor_action_id action
	    = damage >= target->get_total_hits() ? k_combat_actor_action_die : k_combat_actor_action_flinch;

	target->set_animation(action, message);
	return true;
}

double t_chain_lightning::get_cancel_weight(t_combat_creature const&) const
{
	return 0.0;
}
