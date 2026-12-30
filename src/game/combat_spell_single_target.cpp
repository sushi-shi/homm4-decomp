#include "precompiled.h"
#include "adv_object_strings.h"
#include "army.h"
#include "attack_angle.h"
#include "battlefield.h"
#include "can_cast.h"
#include "combat_ai.h"
#include "combat_ai_spell_single_action.h"
#include "combat_escape_data.h"
#include "combat_spell_registration.h"
// Chosen for the match, not proven: the place of this line among the others.
#include "combat_spell_single_target.h"
#include "combat_target.h"
#include "creature_stack.h"
#include "elements_of.h"
#include "enum_operators.h"
#include "external_string.h"
#include "format_string.h"
#include "function_handler.h"
#include "magic_mirror.h"
// Chosen for the match, not proven: this file names t_mouse_window and read the header through
// nothing.
#include "mouse_window.h"
#include "replace_keywords.h"
#include "simple_dialog.h"
#include "spell_properties.h"

VA(0x006143d0, 0x1fc)
bool t_combat_spell_single_target::begin_casting()
{
	if (m_battlefield.is_computer_controlled(*m_caster))
	{
		assert(m_target != NULL);
		m_battlefield.begin_spell(m_target);
		return true;
	}
	if (is_potion() && is_blessing(m_spell) && !is_curse(m_spell))
	{
		std::string reason;

		m_target = m_caster;
		if (!::can_cast(*m_caster, m_spell, *m_caster, &reason))
		{
			ok_dialog(reason);
			return false;
		}
		m_battlefield.begin_spell(NULL);
	}
	return true;
}

VA(0x006145d0, 0x9f)
void t_combat_spell_single_target::begin_remote_casting(t_combat_target_list const& targets)
{
	m_target = targets.front().get_creature();
	m_battlefield.begin_spell(m_target);
}

VA(0x00614670, 0x2d)
bool t_combat_spell_single_target::can_cast(t_screen_point const& point) const
{
	t_combat_creature* creature = m_battlefield.creature_hit_test(point);

	if (creature == NULL)
		return false;
	if (!can_cast_on(creature, NULL))
		return false;
	return true;
}

VA(0x006146a0, 0x8)
t_mouse_window* t_combat_spell_single_target::get_spell_cursor() const
{
	return m_battlefield.get_spell_cursor();
}

VA(0x006146b0, 0x52)
t_mouse_window* t_combat_spell_single_target::mouse_move(t_screen_point const& point, std::string& help_text)
{
	t_combat_creature* creature = m_battlefield.creature_hit_test(point);
	t_mouse_window*    cursor;

	m_battlefield.select_target(creature);
	cursor = m_battlefield.get_blocked_cursor();
	if (creature == NULL)
		return cursor;
	if (can_cast_on(creature, &help_text))
		cursor = get_spell_cursor();
	else
		cursor = m_battlefield.get_spell_cannot_cast_cursor();
	return cursor;
}

VA(0x00614710, 0xa6)
bool t_combat_spell_single_target::left_click(t_screen_point const& point)
{
	t_combat_creature* creature = m_battlefield.creature_hit_test(point);

	if (creature == NULL)
		return false;
	if (!can_cast_on(creature, NULL))
		return false;
	m_target = creature;
	if (!m_is_from_artifact)
		get_caster()->set_default_spell(m_spell);
	m_battlefield.begin_spell(creature);
	return true;
}

VA(0x006147c0, 0x11a)
void t_combat_spell_single_target::initiate_remote_casting()
{
	t_combat_target_list targets;

	targets.push_back(t_combat_target(m_target));
	net_send_spell(targets);
}

VA(0x00614930, 0xa5)
void t_combat_spell_single_target::execute(t_combat_creature& target)
{
	t_counted_ptr<t_combat_spell> self = this; // the battlefield forgets the spell now

	pay_cost();
	m_battlefield.set_spell(NULL);
	cast_and_mirror(m_target, m_caster->get_spell_power(m_spell));
}

VA(0x006149e0, 0x129)
bool t_combat_spell_single_target::cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power,
                                           bool mirrored)
{
	t_combat_action_message message(*caster, get_action_text(mirrored), k_combat_action_message_priority_normal);

	return m_battlefield.cast_spell(*caster, *target, m_spell, message, power);
}

VA(0x00614b10, 0x1e1)
void t_combat_spell_single_target::cast_and_mirror(t_counted_ptr<t_combat_creature> target, int power)
{
	if (cast_on(m_caster, target, power, false) && (is_curse(m_spell) || is_damage(m_spell))
	    && target->has_magic_mirror()
	    && target->get_controller() != m_caster->get_controller() && !m_caster->is_active(m_spell) && m_caster->get_number() > 0
	    && can_affect(m_spell, *m_caster))
		m_battlefield.add_action(new t_mirror_spell_action(target, this, power), false);
}

VA(0x00614d00, 0x93)
void t_combat_spell_single_target::execute_mirror_spell(t_counted_ptr<t_combat_creature> target, int power)
{
	cast_on(target, m_caster, power, true);
}

VA(0x00614da0, 0x2ea)
t_combat_spell::t_action_list t_combat_spell_single_target::generate_combat_ai_action_list(t_combat_ai& ai)
{
	t_action_list                    list;
	t_battlefield&                   battlefield = m_battlefield;
	t_combat_creature_list::iterator creature;
	t_combat_creature_list::iterator end;

	m_caster = &ai.get_actor();
	end = battlefield.creatures_end();
	for (creature = battlefield.creatures_begin(); creature != end; ++creature)
	{
		t_counted_ptr<t_combat_creature> target = *creature;

		if (target->belongs_to_defender() == m_caster->get_controller())
		{
			if (!affects_friends(m_spell))
				continue;
		}
		else
		{
			if (!affects_enemies(m_spell))
				continue;
		}
		if (m_caster->get_spell_chance(*target, m_spell) <= 0)
			continue;
		if (!can_cast_on(target, NULL))
			continue;
		list.push_back(new t_combat_ai_spell_single_action(m_battlefield, this, target, false));
	}
	return list;
}

namespace
{
class t_simple_single_target_spell : public t_combat_spell_single_target
{
public:
	t_simple_single_target_spell(t_battlefield& battlefield, t_spell spell);

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual double get_cancel_weight(t_combat_creature const& target) const;
}; // SIZE(t_simple_single_target_spell, 0x3c)
}

t_simple_single_target_spell::t_simple_single_target_spell(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
{
}

double t_simple_single_target_spell::ai_weight(t_combat_creature const& target) const
{
	return 0.0;
}

double t_simple_single_target_spell::get_cancel_weight(t_combat_creature const& target) const
{
	return 0.0;
}

namespace
{
// The computer does not cast these.
t_spell const k_simple_spells[] = {k_spell_fire_resistance, k_spell_luck, k_spell_magic_mirror, k_spell_magic_resistance,
                                   k_spell_morale, k_spell_pain_mirror, k_spell_poison_attack, k_spell_quickness,
                                   k_spell_speed, k_spell_strength, k_spell_terrain_walk};

t_combat_spell_registration<t_simple_single_target_spell> const k_simple_register(k_simple_spells,
                                                                                  ELEMENTS_OF(k_simple_spells));
}

namespace
{
class t_spell_aging : public t_combat_spell_single_target
{
public:
	t_spell_aging(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual double get_cancel_weight(t_combat_creature const& target) const;
}; // SIZE(t_spell_aging, 0x3c)

t_combat_spell_registration<t_spell_aging> k_aging_register(k_spell_aging);
}

double t_spell_aging::ai_weight(t_combat_creature const& target) const
{
	return 0.0;
}

VA(0x006152e0, 0x9f)
double t_spell_aging::get_cancel_weight(t_combat_creature const& target) const
{
	double value = target.get_defense_increase_ai_value(0.25, true) + target.get_defense_increase_ai_value(0.25, false);

	value += target.get_ai_move_value(target.get_combat_movement());
	value += target.get_ai_speed_value(target.get_speed(), 0);
	if (target.belongs_to_defender() != m_caster->get_controller())
		value = -value;
	return value;
}

namespace
{
class t_spell_anti_magic : public t_combat_spell_single_target
{
public:
	t_spell_anti_magic(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual double get_cancel_weight(t_combat_creature const& target) const;

protected:
	double get_spell_protection(t_combat_creature const& caster, t_combat_creature const& target) const;
	double get_spell_protection(t_combat_creature const& target) const;
}; // SIZE(t_spell_anti_magic, 0x3c)

t_combat_spell_registration<t_spell_anti_magic> k_anti_magic_register(k_spell_anti_magic);
}

VA(0x006153a0, 0x1c6)
double get_spell_protection_value(t_combat_creature const& caster, t_combat_creature const& target, t_spell spell, double target_value,
                                  double chance)
{
	t_ai_spell_type type = get_ai_spell_type(spell);

	if (type != k_ai_spell_curse && type != k_ai_spell_damage && type != k_ai_spell_hand_of_death)
		return 0.0;
	if (!can_affect(caster, spell, target))
		return 0.0;

	double value;

	switch (type)
	{
		case k_ai_spell_curse:
			value = 0.0;
			if (affects_offense(spell))
				value += get_ai_spell_value(spell) * target_value * 0.005;
			if (affects_defense(spell))
				value += get_ai_spell_value(spell) * target_value * 0.005;
			break;
		case k_ai_spell_damage:
			value = caster.get_spell_power(spell) * target.get_defense_basic(false) * target.get_defense_bonus(false);
			break;
		case k_ai_spell_hand_of_death:
			value = caster.get_spell_power(spell) * target.get_hit_points() * target.get_defense_basic(false)
			        * target.get_defense_bonus(false);
			break;
	}
	value *= chance;
	if (value > target_value)
		value = target_value;
	return value;
}

double t_spell_anti_magic::get_spell_protection(t_combat_creature const& caster, t_combat_creature const& target) const
{
	double result = 0.0;
	double target_value = target.get_ai_value_per_hit() * target.get_total_hits();
	double chance = (100 - target.get_magic_resistance(caster, k_spell_none)) * 0.01;

	for (t_spell spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
	{
		if (!caster.can_cast(spell))
			continue;

		double value = get_spell_protection_value(caster, target, spell, target_value, chance);

		if (result < value)
			result = value;
	}
	return result;
}

VA(0x00615570, 0x170)
double t_spell_anti_magic::get_spell_protection(t_combat_creature const& target) const
{
	t_battlefield&                   battlefield = m_battlefield;
	t_combat_creature_list::iterator iterator = battlefield.creatures_begin();
	t_combat_creature_list::iterator end = battlefield.creatures_end();
	double                           result = 0.0;

	for (; iterator != end; ++iterator)
	{
		t_combat_creature* creature = *iterator;

		if (creature->get_number() == 0)
			continue;
		if (creature->belongs_to_defender() == target.belongs_to_defender())
			continue;
		if (creature->get_spell_points() <= 0)
			continue;

		double value = get_spell_protection(*creature, target);

		if (result < value)
			result = value;
	}
	return result;
}

VA(0x006156e0, 0x34a)
double t_spell_anti_magic::ai_weight(t_combat_creature const& target) const
{
	t_spell_list::const_iterator spell;
	t_spell_list::const_iterator end; // Dead in retail (never used)
	t_spell_list const&          active_spells = target.get_active_spells();
	t_spell_list                 spells;
	t_battlefield&               battlefield = m_battlefield;
	t_ai_combat_data_cache&      cache = battlefield.get_data_cache();

	if (target.is_active(m_spell))
		return 0.0;
	if (target.belongs_to_defender() != m_caster->get_controller())
		return 0.0;
	if (cache.get_approximate_battle_length() < 2)
		return 0.0;
	if (cache.get_approximate_losses(target) < 1)
		return 0.0;

	for (spell = active_spells.begin(); spell != active_spells.end(); ++spell)
	{
		if (!is_physical(*spell) && target.can_remove(*spell))
			spells.push_back(*spell);
	}
	// Retail bug: the spells that end are in the list `spells`, but the value of
	// all active ones is taken.

	return get_cancel_value(m_battlefield, target, active_spells)
	       + get_spell_protection(target) * get_friendly_weighing_factor(m_battlefield, m_caster->get_controller());
}

double t_spell_anti_magic::get_cancel_weight(t_combat_creature const& target) const
{
	return 0.0;
}

namespace
{
class t_spell_berserk : public t_combat_spell_single_target
{
public:
	t_spell_berserk(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual double get_cancel_weight(t_combat_creature const& target) const;

protected:
	double get_weight(t_combat_creature const& target, bool defender) const;
}; // SIZE(t_spell_berserk, 0x3c)

t_combat_spell_registration<t_spell_berserk> k_berserk_registration(k_spell_berserk);
}

VA(0x00615a50, 0x3fa)
double t_spell_berserk::get_weight(t_combat_creature const& target, bool defender) const
{
	if (target.get_controller() == defender)
		return 0.0;
	if (!target.is_awake())
		return 0.0;

	t_battlefield& battlefield = m_battlefield;

	if (!spellcasting_is_worthwhile(m_battlefield, defender))
		return 0.0;

	t_ai_combat_data_cache& cache = battlefield.get_data_cache();
	t_combat_creature_list  targets;
	double                  total = 0.0;
	int                     count = 0;

	battlefield.get_berserk_targets(target, targets);
	if (targets.empty())
		return 0.0;

	t_combat_creature_list::iterator iterator = targets.begin();
	t_combat_creature_list::iterator end = targets.end();

	for (; iterator != end; ++iterator)
	{
		t_combat_creature::t_effect_map effects;
		t_combat_creature*              victim = *iterator;
		t_attack_angle_list const&      angles = cache.get_attack_angles(target, *victim, false);
		t_attack_angle const&           angle = *angles.get_closest();

		if (cache.get_approximate_battle_length() <= angle.path_cost / target.get_combat_movement() + 1)
			return 0.0;

		bool retaliates = victim->can_retaliate(target, false, 1);

		target.get_melee_exchange_effect(*victim, angle.path_cost, effects, angle, victim->get_cell_position(), retaliates);
		if (victim->belongs_to_defender() == defender)
			total -= victim->get_ai_value(effects[victim]);
		else
			total += get_total_weight(effects, defender);
		count++;
	}
	return total / count * get_friendly_weighing_factor(battlefield, defender);
}

VA(0x00615ea0, 0x52)
double t_spell_berserk::ai_weight(t_combat_creature const& target) const
{
	return get_weight(target, m_caster->get_controller()) * m_caster->get_spell_chance(target, m_spell) * 0.01;
}

VA(0x00615f00, 0x2b)
double t_spell_berserk::get_cancel_weight(t_combat_creature const& target) const
{
	return get_weight(target, !m_caster->get_controller());
}

namespace
{
class t_spell_bless : public t_combat_spell_single_target
{
public:
	t_spell_bless(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual double get_cancel_weight(t_combat_creature const& target) const;
}; // SIZE(t_spell_bless, 0x3c)

t_combat_spell_registration<t_spell_bless> k_bless_registration(k_spell_bless);
}

VA(0x00615f50, 0xd5)
double t_spell_bless::ai_weight(t_combat_creature const& target) const
{
	t_creature_stack const* stack = target.get_creature_stack();

	if (!spellcasting_is_worthwhile(m_battlefield, m_caster->get_controller()))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;

	double average = (target.get_damage_low() + target.get_damage_high()) * 0.5;
	double increase = stack->get_damage_high() - average;

	return target.get_damage_increase_ai_value(increase);
}

VA(0x00616030, 0x101)
double t_spell_bless::get_cancel_weight(t_combat_creature const& target) const
{
	t_creature_stack const* stack = target.get_creature_stack();

	if (!spellcasting_is_worthwhile(m_battlefield, m_caster->get_controller()))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;

	// Retail bug: the creature is under the bless already, so that its average is the high
	// damage itself and nothing is left of the difference. The computer player sees no value
	// in the end of the spell.
	double average = (target.get_damage_low() + target.get_damage_high()) * 0.5;
	double decrease = stack->get_damage_high() - average;
	double value = target.get_damage_decrease_ai_value(decrease);

	if (target.get_controller() == m_caster->get_controller())
		value = -value;
	return value;
}

namespace
{
class t_spell_blind : public t_combat_spell_single_target
{
public:
	t_spell_blind(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual double get_cancel_weight(t_combat_creature const& target) const;

protected:
	double get_basic_weight(t_combat_creature const& target) const;
}; // SIZE(t_spell_blind, 0x3c)

t_combat_spell_registration<t_spell_blind> k_blind_registration(k_spell_blind);
}

VA(0x00616160, 0x80)
double t_spell_blind::ai_weight(t_combat_creature const& target) const
{
	if (target.is_incapacitated() || target.get_controller() == m_caster->get_controller())
		return 0.0;
	return get_basic_weight(target) * m_caster->get_spell_chance(target, m_spell) * 0.01;
}

VA(0x006161e0, 0x131)
double t_spell_blind::get_cancel_weight(t_combat_creature const& target) const
{
	double value = target.get_ai_value_per_action() * target.get_effect_duration(m_spell);

	if (target.get_controller() != m_caster->get_controller())
		value = -value;
	else
		value *= get_friendly_weighing_factor(m_battlefield, m_caster->get_controller());
	return value;
}

VA(0x00616320, 0xcb)
double t_spell_blind::get_basic_weight(t_combat_creature const& target) const
{
	int            hits = target.get_total_hits();
	t_battlefield& battlefield = m_battlefield;

	if (!spellcasting_is_worthwhile(m_battlefield, false) || !spellcasting_is_worthwhile(m_battlefield, true))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;
	if (!battlefield.can_shoot(target))
	{
		int count = battlefield.get_active_creature_count(target.get_controller());

		if (!target.is_incapacitated())
			count--;
		if (count == 0)
			return target.get_ai_value_per_hit() * hits * 0.2;
	}
	return target.get_ai_value_per_action() * 3.0;
}

namespace
{
class t_spell_bloodlust : public t_combat_spell_single_target
{
public:
	t_spell_bloodlust(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual double get_cancel_weight(t_combat_creature const& target) const;
}; // SIZE(t_spell_bloodlust, 0x3c)

t_combat_spell_registration<t_spell_bloodlust> k_bloodlust_registration(k_spell_bloodlust);
}

// Retail bug: the damage of shots counts too, though the spell helps only in hand to hand combat.
// So the computer casts it on shooters, who have nothing of it. For Precision only shots count.
VA(0x00616410, 0xb7)
double t_spell_bloodlust::ai_weight(t_combat_creature const& target) const
{
	if (!spellcasting_is_worthwhile(m_battlefield, m_caster->get_controller()))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;

	double average = (target.get_damage_low() + target.get_damage_high()) * 0.5;
	double increase = average * 0.25;
	double value = target.get_damage_increase_ai_value(increase);

	return value;
}

VA(0x006164d0, 0xe0)
double t_spell_bloodlust::get_cancel_weight(t_combat_creature const& target) const
{
	if (!spellcasting_is_worthwhile(m_battlefield, m_caster->get_controller()))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;

	double average = (target.get_damage_low() + target.get_damage_high()) * 0.5;
	double decrease = average * 0.25;
	double value = target.get_damage_decrease_ai_value(decrease);

	if (target.get_controller() == m_caster->get_controller())
		value = -value;
	return value;
}

namespace
{
class t_spell_blur : public t_combat_spell_single_target
{
public:
	t_spell_blur(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual double get_cancel_weight(t_combat_creature const& target) const;
}; // SIZE(t_spell_blur, 0x3c)

t_combat_spell_registration<t_spell_blur> k_blur_registration(k_spell_blur);
}

VA(0x006165d0, 0x163)
double t_spell_blur::ai_weight(t_combat_creature const& target) const
{
	if (!spellcasting_is_worthwhile(m_battlefield, m_caster->get_controller()))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;

	return target.get_defense_increase_ai_value(0.5, true)
	       * get_friendly_weighing_factor(m_battlefield, m_caster->get_controller());
}

VA(0x00616740, 0x189)
double t_spell_blur::get_cancel_weight(t_combat_creature const& target) const
{
	double value = target.get_defense_decrease_ai_value(0.5, true);

	if (!spellcasting_is_worthwhile(m_battlefield, m_caster->get_controller()))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;
	if (target.get_controller() == m_caster->get_controller())
		value = -value * get_friendly_weighing_factor(m_battlefield, m_caster->get_controller());
	return value;
}

namespace
{
class t_spell_cancellation : public t_combat_spell_single_target
{
public:
	t_spell_cancellation(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual double get_cancel_weight(t_combat_creature const& target) const;
}; // SIZE(t_spell_cancellation, 0x3c)

t_combat_spell_registration<t_spell_cancellation> k_cancellation_registration(k_spell_cancellation);
}

VA(0x006168f0, 0x196)
double t_spell_cancellation::ai_weight(t_combat_creature const& target) const
{
	t_spell_list const&          active_spells = target.get_active_spells();
	t_spell_list                 spells;
	t_spell_list::const_iterator spell = active_spells.begin();
	int                          size = active_spells.size();

	if (size == 0)
		return 0.0;

	for (; spell != active_spells.end(); ++spell)
	{
		assert(target.is_active(*spell));
		if (!is_physical(*spell) && spell_is(*spell, k_spell_property_blessing | k_spell_property_summoning)
		    && target.can_remove(*spell))
			spells.push_back(*spell);
	}
	return get_cancel_value(m_battlefield, target, spells);
}

double t_spell_cancellation::get_cancel_weight(t_combat_creature const& target) const
{
	return 0.0;
}

namespace
{
// The target can do nothing for some turns.
class t_incapacitation_spell : public t_combat_spell_single_target
{
public:
	t_incapacitation_spell(t_battlefield& battlefield, t_spell spell, int duration)
		: t_combat_spell_single_target(battlefield, spell), m_duration(duration)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual double get_cancel_weight(t_combat_creature const& target) const;

protected:
	int m_duration; // in turns
}; // SIZE(t_incapacitation_spell, 0x40)

class t_incapacitation_factory : public t_spell_factory_base
{
public:
	t_incapacitation_factory(int duration)
	{
		m_duration = duration;
	}

	virtual t_combat_spell* create(t_battlefield& battlefield, t_spell spell) const;

protected:
	int m_duration;
};

class t_incapacitation_registration : private t_combat_spell_registration_base
{
public:
	t_incapacitation_registration(t_spell spell, int duration) : m_factory(duration)
	{
		register_spell(spell, &m_factory);
	}

private:
	t_incapacitation_factory m_factory;
};

t_incapacitation_registration const k_confusion_registration(k_spell_confusion, 1);
t_incapacitation_registration const k_summon_stinkbug_registration(k_spell_summon_stinkbug, 1);
t_incapacitation_registration const k_terror_registration(k_spell_terror, 2);
t_incapacitation_registration const k_frozen_registration(k_spell_frozen, 2);
}

VA(0x00616b50, 0x84)
t_combat_spell* t_incapacitation_factory::create(t_battlefield& battlefield, t_spell spell) const
{
	return new t_incapacitation_spell(battlefield, spell, m_duration);
}

VA(0x00616ca0, 0xff)
double t_incapacitation_spell::ai_weight(t_combat_creature const& target) const
{
	if (target.is_incapacitated() || target.get_controller() == m_caster->get_controller())
		return 0.0;
	if (m_battlefield.get_active_creature_count(m_caster->get_controller()) < 2)
		return 0.0;
	if (!spellcasting_is_worthwhile(m_battlefield, false) || !spellcasting_is_worthwhile(m_battlefield, true))
		return 0.0;

	int duration = get_approximate_battle_length(m_battlefield) - 1;

	if (duration > m_duration)
		duration = m_duration;
	return target.get_ai_value_per_action() * m_caster->get_spell_chance(target, m_spell) * duration * 0.01;
}

VA(0x00616da0, 0x97)
double t_incapacitation_spell::get_cancel_weight(t_combat_creature const& target) const
{
	double value = target.get_ai_value_per_action() * target.get_effect_duration(m_spell);

	if (!spellcasting_is_worthwhile(m_battlefield, false) || !spellcasting_is_worthwhile(m_battlefield, true))
		return 0.0;
	if (target.get_controller() != m_caster->get_controller())
		value = -value;
	return value;
}

namespace
{
class t_negative_spell : public t_combat_spell_single_target
{
public:
	t_negative_spell(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual double get_cancel_weight(t_combat_creature const& target) const;

protected:
	virtual double get_value(t_combat_creature const& target) const = 0;
}; // SIZE(t_negative_spell, 0x3c)
}

VA(0x00616e40, 0xc0)
double t_negative_spell::ai_weight(t_combat_creature const& target) const
{
	if (!spellcasting_is_worthwhile(m_battlefield, false) || !spellcasting_is_worthwhile(m_battlefield, true))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;
	if (target.get_controller() == m_caster->get_controller())
		return 0.0;
	if (target.is_incapacitated())
		return 0.0;
	return get_value(target) * m_caster->get_spell_chance(target, m_spell) * 0.01;
}

VA(0x00616f00, 0x8b)
double t_negative_spell::get_cancel_weight(t_combat_creature const& target) const
{
	double value = get_value(target);

	if (!spellcasting_is_worthwhile(m_battlefield, false) || !spellcasting_is_worthwhile(m_battlefield, true))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;
	if (target.belongs_to_defender() != m_caster->get_controller())
		value = -value;
	return value;
}

namespace
{
class t_spell_song_of_peace : public t_negative_spell
{
public:
	t_spell_song_of_peace(t_battlefield& battlefield, t_spell spell) : t_negative_spell(battlefield, spell)
	{
	}

protected:
	virtual double get_value(t_combat_creature const& target) const;
}; // SIZE(t_spell_song_of_peace, 0x3c)

t_combat_spell_registration<t_spell_song_of_peace> k_song_of_peace_registration(k_spell_song_of_peace);
}

// Evidence: the debug build multiplies the value by a constant that the release does without, so it
// is a factor of 1, among the factors of 0.5 to 3 that the other spells have at this place.
VA(0x00616fb0, 0xf2)
double t_spell_song_of_peace::get_value(t_combat_creature const& target) const
{
	bool has_spell = false;

	if (target.get_spell_points() > 0)
	{
		for (t_spell spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
		{
			if (!target.can_cast(spell))
				continue;
			if (is_blessing(spell))
				return 0.0;
			if (is_summoning(spell))
				return 0.0;
			has_spell = true;
		}
	}

	double                  value = target.get_ai_value_per_action() * 1.0;
	t_battlefield&          battlefield = m_battlefield;
	t_ai_combat_data_cache& cache = battlefield.get_data_cache();

	if (has_spell || battlefield.can_shoot(target))
		return value;

	t_combat_creature* victim = target.get_closest_melee_target();
	int                time;

	if (victim == NULL)
		return 0.0;
	if (!cache.get_attack_time(target, *victim, time))
		return 0.0;
	if (time > 1)
		return 0.0;
	return value;
}

namespace
{
class t_spell_cowardice : public t_combat_spell_single_target
{
public:
	t_spell_cowardice(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual double get_cancel_weight(t_combat_creature const& target) const;

protected:
	double get_value(t_combat_creature const& target) const;
}; // SIZE(t_spell_cowardice, 0x3c)

t_combat_spell_registration<t_spell_cowardice> k_cowardice_registration(k_spell_cowardice);
}

VA(0x006170d0, 0xa3)
double t_spell_cowardice::ai_weight(t_combat_creature const& target) const
{
	if (target.get_controller() == m_caster->get_controller())
		return 0.0;
	if (m_battlefield.get_active_creature_count(target.get_controller()) < 2)
		return 0.0;
	return get_value(target) * m_caster->get_spell_chance(target, m_spell) * 0.01;
}

VA(0x00617180, 0x4a)
double t_spell_cowardice::get_cancel_weight(t_combat_creature const& target) const
{
	double value = get_value(target);

	if (target.get_controller() != m_caster->get_controller())
		return -value;
	return value;
}

VA(0x006171d0, 0x113)
double t_spell_cowardice::get_value(t_combat_creature const& target) const
{
	if (target.is_incapacitated())
		return 0.0;
	if (!spellcasting_is_worthwhile(m_battlefield, false) || !spellcasting_is_worthwhile(m_battlefield, true))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;

	t_battlefield&                   battlefield = m_battlefield;
	t_combat_creature_list::iterator iterator = battlefield.creatures_begin();
	t_combat_creature_list::iterator end = battlefield.creatures_end();
	int                              hits = target.get_total_hits();

	for (; iterator != end; ++iterator)
	{
		t_combat_creature* creature = *iterator;

		if (creature->get_number() == 0)
			continue;
		if (creature->get_controller() == target.get_controller())
			continue;
		if (creature->get_total_hits() <= hits)
			return 0.0;
	}
	return target.get_ai_value_per_action() * 2.5;
}

namespace
{
class t_spell_curse : public t_combat_spell_single_target
{
public:
	t_spell_curse(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual double get_cancel_weight(t_combat_creature const& target) const;
}; // SIZE(t_spell_curse, 0x3c)

t_combat_spell_registration<t_spell_curse> k_curse_registration(k_spell_curse);
}

VA(0x00617310, 0x1ea)
double t_spell_curse::ai_weight(t_combat_creature const& target) const
{
	t_creature_stack const* stack = target.get_creature_stack();

	if (!spellcasting_is_worthwhile(m_battlefield, false) || !spellcasting_is_worthwhile(m_battlefield, true))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;
	if (target.get_controller() == m_caster->get_controller())
		return 0.0;
	if (get_friendly_weighing_factor(m_battlefield, m_caster->get_controller()) == 0.0)
		return 0.0;

	double average = (target.get_damage_low() + target.get_damage_high()) * 0.5;
	double decrease = average - stack->get_damage_low();

	return target.get_damage_decrease_ai_value(decrease) * m_caster->get_spell_chance(target, m_spell) * 0.01;
}

VA(0x00617500, 0xfa)
double t_spell_curse::get_cancel_weight(t_combat_creature const& target) const
{
	t_creature_stack const* stack = target.get_creature_stack();

	if (!spellcasting_is_worthwhile(m_battlefield, false) || !spellcasting_is_worthwhile(m_battlefield, true))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;

	// Retail bug: the creature is under the curse already, so that its average is the low damage
	// itself and nothing is left of the difference, as in Bless. The computer player sees no value
	// in the end of the spell.
	double average = (target.get_damage_low() + target.get_damage_high()) * 0.5;
	double loss = average - stack->get_damage_low();
	double value = target.get_damage_increase_ai_value(loss);

	// Retail bug: the wrong way round, copied from Bless: for a curse the end is good on a friend.
	// It shows only if a spell like Strength leaves a difference.
	if (target.get_controller() == m_caster->get_controller())
		value = -value;
	return value;
}

namespace
{
class t_spell_dispel : public t_combat_spell_single_target
{
public:
	t_spell_dispel(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual double get_cancel_weight(t_combat_creature const& target) const;
}; // SIZE(t_spell_dispel, 0x3c)

t_combat_spell_registration<t_spell_dispel> k_dispel_registration(k_spell_dispel);
}

VA(0x00617620, 0x150)
double t_spell_dispel::ai_weight(t_combat_creature const& target) const
{
	t_spell_list const&          active_spells = target.get_active_spells();
	t_spell_list::const_iterator spell = active_spells.begin();
	t_spell_list                 spells;

	for (; spell != active_spells.end(); ++spell)
	{
		if (!is_physical(*spell) && target.can_remove(*spell))
			spells.push_back(*spell);
	}
	return get_cancel_value(m_battlefield, target, spells);
}

double t_spell_dispel::get_cancel_weight(t_combat_creature const& target) const
{
	return 0.0;
}

namespace
{
class t_strength_spell : public t_combat_spell_single_target
{
public:
	t_strength_spell(t_battlefield& battlefield, t_spell spell, double damage_bonus, double defense_bonus)
		: t_combat_spell_single_target(battlefield, spell), m_damage_bonus(damage_bonus), m_defense_bonus(defense_bonus)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual double get_cancel_weight(t_combat_creature const& target) const;

protected:
	double m_damage_bonus; // 1 is twice the damage
	double m_defense_bonus;
}; // SIZE(t_strength_spell, 0x50)

class t_spell_dragon_strength : public t_strength_spell
{
public:
	t_spell_dragon_strength(t_battlefield& battlefield, t_spell spell) : t_strength_spell(battlefield, spell, 1.0, 1.0)
	{
	}
}; // SIZE(t_spell_dragon_strength, 0x50)

t_combat_spell_registration<t_spell_dragon_strength> k_dragon_strength_registration(k_spell_dragon_strength);

class t_spell_giant_strength : public t_strength_spell
{
public:
	t_spell_giant_strength(t_battlefield& battlefield, t_spell spell) : t_strength_spell(battlefield, spell, 0.25, 0.25)
	{
	}
}; // SIZE(t_spell_giant_strength, 0x50)

t_combat_spell_registration<t_spell_giant_strength> k_giant_strength_registration(k_spell_giant_strength);

class t_spell_toughness : public t_strength_spell
{
public:
	t_spell_toughness(t_battlefield& battlefield, t_spell spell) : t_strength_spell(battlefield, spell, 0.0, 0.25)
	{
	}
}; // SIZE(t_spell_toughness, 0x50)

DATA_AT(0x00aae820)
t_combat_spell_registration<t_spell_toughness> k_toughness_registration(k_spell_health_boost);
DATA_AT(0x00aae81c)
t_combat_spell_registration<t_spell_toughness> k_holy_armor_registration(k_spell_holy_armor);
DATA_AT(0x00aae818)
t_combat_spell_registration<t_spell_toughness> k_stoneskin_registration(k_spell_stoneskin);
}

VA(0x00617810, 0x1c4)
double t_strength_spell::ai_weight(t_combat_creature const& target) const
{
	if (!spellcasting_is_worthwhile(m_battlefield, m_caster->get_controller()))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;

	double increase = (target.get_damage_low() + target.get_damage_high()) * m_damage_bonus * 0.5;
	double value = target.get_damage_increase_ai_value(increase);

	value += target.get_defense_increase_ai_value(m_defense_bonus, true) + target.get_defense_increase_ai_value(m_defense_bonus, false);
	return get_friendly_weighing_factor(m_battlefield, m_caster->get_controller()) * value;
}

VA(0x006179e0, 0x1fd)
double t_strength_spell::get_cancel_weight(t_combat_creature const& target) const
{
	if (!spellcasting_is_worthwhile(m_battlefield, m_caster->get_controller()))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;

	double average = (target.get_damage_low() + target.get_damage_high()) * 0.5;
	double value = target.get_damage_decrease_ai_value(average - average / (m_damage_bonus + 1.0));

	value += target.get_defense_decrease_ai_value(m_defense_bonus, true) + target.get_defense_decrease_ai_value(m_defense_bonus, false);
	if (target.get_controller() == m_caster->get_controller())
		value = -value * get_friendly_weighing_factor(m_battlefield, m_caster->get_controller());
	return value;
}

namespace
{
class t_spell_weakness : public t_combat_spell_single_target
{
public:
	t_spell_weakness(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual double get_cancel_weight(t_combat_creature const& target) const;
}; // SIZE(t_spell_weakness, 0x3c)

t_combat_spell_registration<t_spell_weakness> k_weakness_registration(k_spell_weakness);
}

VA(0x00617c00, 0x1a3)
double t_spell_weakness::ai_weight(t_combat_creature const& target) const
{
	if (!spellcasting_is_worthwhile(m_battlefield, false) || !spellcasting_is_worthwhile(m_battlefield, true))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;
	if (get_friendly_weighing_factor(m_battlefield, m_caster->get_controller()) == 0.0)
		return 0.0;

	double average = (target.get_damage_low() + target.get_damage_high()) * 0.5;
	double decrease = average - average / 1.25;

	return target.get_damage_decrease_ai_value(decrease) * m_caster->get_spell_chance(target, m_spell) * 0.01;
}

VA(0x00617db0, 0xcf)
double t_spell_weakness::get_cancel_weight(t_combat_creature const& target) const
{
	if (!spellcasting_is_worthwhile(m_battlefield, false) || !spellcasting_is_worthwhile(m_battlefield, true))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;

	double increase = (target.get_damage_low() + target.get_damage_high()) * 0.5 * 0.25;
	double value = target.get_damage_increase_ai_value(increase);

	if (target.get_controller() != m_caster->get_controller())
		value = -value;
	return value;
}

namespace
{
class t_spell_blessing : public t_combat_spell_single_target
{
public:
	t_spell_blessing(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
	{
	}

	virtual double get_cancel_weight(t_combat_creature const& target) const;
}; // SIZE(t_spell_blessing, 0x3c)
}

VA(0x00617e80, 0x4a)
double t_spell_blessing::get_cancel_weight(t_combat_creature const& target) const
{
	double value = ai_weight(target);

	if (target.get_controller() == m_caster->get_controller())
		value = -value;
	return value;
}

namespace
{
class t_spell_fear : public t_spell_blessing
{
public:
	t_spell_fear(t_battlefield& battlefield, t_spell spell) : t_spell_blessing(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
}; // SIZE(t_spell_fear, 0x3c)

t_combat_spell_registration<t_spell_fear> k_fear_registration(k_spell_fear);
}

// How much the computer wants the spell on a creature. Nothing for one that shoots, that has
// the ability of no retaliation or of panic, or that is expected to last less than 2, and
// nothing when casting is not worthwhile. Otherwise it takes the enemy that scores most by
// half its average damage with its offense, divided by the time the creature needs to attack
// it, but no more than the creature scores itself; this is halved for a summoned creature and
// counts by the share of the living enemies that qualify. An enemy does not qualify if it is
// stunned or frozen, if the fear cannot affect it, or if its reach is shorter.
VA(0x00617ef0, 0x31e)
double t_spell_fear::ai_weight(t_combat_creature const& target) const
{
	t_battlefield& battlefield = m_battlefield;

	if (battlefield.can_shoot(target))
		return 0.0;
	if (target.has_ability(k_ability_no_retaliation))
		return 0.0;
	if (target.has_ability(k_ability_panic))
		return 0.0;
	if (!spellcasting_is_worthwhile(m_battlefield, m_caster->get_controller()))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;

	t_combat_creature_list::iterator iterator = battlefield.creatures_begin();
	t_combat_creature_list::iterator end = battlefield.creatures_end();
	t_ai_combat_data_cache&          cache = battlefield.get_data_cache();
	double                           best_value = 0.0;
	int                              enemies = 0;
	int                              frightened = 0;
	int                              time;

	for (; iterator != end; ++iterator)
	{
		t_combat_creature* creature = *iterator;

		if (creature->get_number() == 0)
			continue;
		if (creature->belongs_to_defender() == target.get_controller())
			continue;
		enemies++;
		if (creature->is_active(k_spell_stun) || creature->is_active(k_spell_frozen))
			continue;
		if (!can_affect(k_spell_fear_effect, *creature))
			continue;
		if (target.get_attack_range() > creature->get_attack_range())
			continue;
		frightened++;

		if (!cache.get_attack_time(target, *creature, time))
			continue;

		double value = (creature->get_damage_low() + creature->get_damage_high()) * creature->get_offense(false)
		               * creature->get_number() * 0.25 / time;

		if (best_value < value)
			best_value = value;
	}
	if (enemies == 0)
		return 0.0;

	double damage = (target.get_damage_low() + target.get_damage_high()) * target.get_offense(false) * target.get_number() * 0.25;

	damage *= target.get_ai_melee_reduction();
	if (best_value > damage)
		best_value = damage;
	if (target.is_summoned())
		best_value *= 0.5;
	return best_value * frightened / enemies;
}

namespace
{
class t_spell_freezing_attack : public t_spell_blessing
{
public:
	t_spell_freezing_attack(t_battlefield& battlefield, t_spell spell) : t_spell_blessing(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
}; // SIZE(t_spell_freezing_attack, 0x3c)

t_combat_spell_registration<t_spell_freezing_attack> k_freezing_attack_registration(k_spell_freeze);
}

VA(0x00618230, 0x19f)
double t_spell_freezing_attack::ai_weight(t_combat_creature const& target) const
{
	t_battlefield& battlefield = m_battlefield;
	double         best_value = 0.0;

	if (battlefield.can_shoot(target))
		return 0.0;
	if (!spellcasting_is_worthwhile(m_battlefield, m_caster->get_controller()))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;

	t_ai_combat_data_cache&          cache = battlefield.get_data_cache();
	t_combat_creature_list::iterator iterator = battlefield.creatures_begin();
	t_combat_creature_list::iterator end = battlefield.creatures_end();
	int                              lifespan = cache.get_approximate_lifespan(target);

	for (; iterator != end; ++iterator)
	{
		t_combat_creature* creature = *iterator;

		int time;

		if (creature->get_number() == 0)
			continue;
		if (creature->belongs_to_defender() == target.get_controller())
			continue;
		if (creature->is_incapacitated())
			continue;
		if (!can_affect(k_spell_frozen, *creature))
			continue;
		if (!cache.get_attack_time(target, *creature, time))
			continue;
		if (time > lifespan)
			continue;

		double value = creature->get_ai_value_per_action() * 0.6;

		if (best_value < value)
			best_value = value;
	}

	double own_value = target.get_ai_value_per_action();

	if (best_value > own_value)
		best_value = own_value;
	return best_value;
}

namespace
{
class t_powered_blessing : public t_combat_spell_single_target
{
public:
	t_powered_blessing(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual double get_cancel_weight(t_combat_creature const& target) const;

protected:
	virtual double get_value(t_combat_creature const& target, int power) const = 0;
}; // SIZE(t_powered_blessing, 0x3c)
}

VA(0x006183d0, 0xcf)
double t_powered_blessing::ai_weight(t_combat_creature const& target) const
{
	if (!spellcasting_is_worthwhile(m_battlefield, m_caster->get_controller()))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;

	int power = m_caster->get_spell_power(m_spell);

	if (target.is_active(m_spell))
		power -= target.get_effect_power(m_spell) * 2;
	if (power <= 0)
		return 0.0;
	return get_value(target, power);
}

VA(0x006184a0, 0xab)
double t_powered_blessing::get_cancel_weight(t_combat_creature const& target) const
{
	int    power = target.get_effect_power(m_spell);
	double value = get_value(target, power);

	if (!spellcasting_is_worthwhile(m_battlefield, m_caster->get_controller()))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;
	if (target.belongs_to_defender() == m_caster->get_controller())
		value = -value;
	return value;
}

namespace
{
class t_spell_fire_aura : public t_powered_blessing
{
public:
	t_spell_fire_aura(t_battlefield& battlefield, t_spell spell) : t_powered_blessing(battlefield, spell)
	{
	}

protected:
	virtual double get_value(t_combat_creature const& target, int power) const;
}; // SIZE(t_spell_fire_aura, 0x3c)

t_combat_spell_registration<t_spell_fire_aura> k_fire_aura_registration(k_spell_firebreathing);
}

// What the spell is worth to the computer on the creature that gets it: nothing if the creature
// can shoot or is incapacitated. Otherwise the most that the fire adds against one enemy,
// which is its damage to that enemy, but no more than the enemy has left after the creature's
// own attack, weighed with the enemy's defense. If the creature is worth more than its attack
// does, the difference is taken off. The rest counts for the share of the battle that the
// creature is expected to live.
VA(0x00618570, 0x307)
double t_spell_fire_aura::get_value(t_combat_creature const& target, int power) const
{
	t_battlefield& battlefield = m_battlefield;

	if (battlefield.can_shoot(target))
		return 0.0;
	if (target.is_incapacitated())
		return 0.0;

	double                           best_value = 0.0;
	t_ai_combat_data_cache&          cache = battlefield.get_data_cache();
	t_combat_creature_list::iterator iterator = battlefield.creatures_begin();
	t_combat_creature_list::iterator end = battlefield.creatures_end();
	int damage = (target.get_damage_low() + target.get_damage_high()) * (target.get_attacks(false) + 1) * target.get_number() / 4;

	for (; iterator != end; ++iterator)
	{
		t_combat_creature* creature = *iterator;

		if (creature->belongs_to_defender() == target.get_controller())
			continue;
		if (creature->get_number() == 0)
			continue;
		if (creature->is_active(k_spell_sanctuary))
			continue;
		if (!can_affect(m_spell, *creature))
			continue;

		int    spell_damage = creature->modify_spell_damage(NULL, power, k_spell_fire_aura_effect);
		int    attack_damage = target.adjust_attack_damage(damage, *creature, false, target.get_combat_movement(), k_wall_bonus_none);
		double remaining = creature->get_total_hits() - attack_damage;

		if (remaining <= 0.0)
			continue;
		if (spell_damage > remaining)
			spell_damage = remaining;

		double value = spell_damage * creature->get_defense_bonus(false) * creature->get_defense_basic(false);

		if (best_value < value)
			best_value = value;
	}

	double reduction = target.get_ai_melee_reduction();

	best_value *= reduction;

	double own_value = target.get_ai_value_per_hit() * target.get_number() * target.get_hit_points();

	double melee_value = damage * target.get_offense(false) * reduction;

	if (melee_value < own_value)
	{
		best_value -= own_value - melee_value;
		if (best_value < 0.0)
			return 0.0;
	}

	int lifespan = cache.get_approximate_lifespan(target);
	int battle_length = cache.get_approximate_battle_length();

	if (lifespan > battle_length)
		lifespan = battle_length;
	return lifespan * best_value / battle_length;
}

namespace
{
class t_spell_first_strike : public t_combat_spell_single_target
{
public:
	t_spell_first_strike(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual double get_cancel_weight(t_combat_creature const& target) const;

protected:
	double get_value(t_combat_creature const& target) const;
}; // SIZE(t_spell_first_strike, 0x3c)

DATA_AT(0x00aae804)
t_combat_spell_registration<t_spell_first_strike> k_first_strike_registration(k_spell_first_strike);
DATA_AT(0x00aae800)
t_combat_spell_registration<t_spell_first_strike> k_snake_strike_registration(k_spell_snake_strike);
}

VA(0x006188c0, 0x35)
double t_spell_first_strike::ai_weight(t_combat_creature const& target) const
{
	if (target.has_ability(k_ability_first_strike))
		return 0.0;
	return get_value(target);
}

VA(0x00618900, 0x41)
double t_spell_first_strike::get_cancel_weight(t_combat_creature const& target) const
{
	double value = get_value(target);

	if (target.belongs_to_defender() == m_caster->get_controller())
		value = -value;
	return value;
}

VA(0x00618950, 0x449)
double t_spell_first_strike::get_value(t_combat_creature const& target) const
{
	t_battlefield& battlefield = m_battlefield;

	if (battlefield.can_shoot(target))
		return 0.0;
	if (!spellcasting_is_worthwhile(m_battlefield, m_caster->get_controller()))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;

	t_ai_combat_data_cache&          cache = battlefield.get_data_cache();
	t_combat_creature_list::iterator iterator = battlefield.creatures_begin();
	t_combat_creature_list::iterator end = battlefield.creatures_end();
	double                           best_value = 0.0;

	for (; iterator != end; ++iterator)
	{
		t_combat_creature* creature = *iterator;

		if (creature->get_number() == 0)
			continue;
		if (creature->belongs_to_defender() == target.get_controller())
			continue;
		if (!creature->is_awake())
			continue;
		if (target.get_attack_range() > creature->get_attack_range())
			continue;
		// Retail bug: the enemy is meant, for First Strike is lost on one that negates it. So the
		// computer player casts it for a fight against such creatures too.
		if (target.has_ability(k_ability_first_strike_immunity))
			continue;

		t_attack_angle_list const& angles = cache.get_attack_angles(target, *creature, false);

		if (angles.empty())
			continue;

		bool strikes_first = creature->has_ability(k_ability_first_strike) && !target.has_ability(k_ability_first_strike);
		t_combat_creature::t_effect_map effects;
		t_attack_angle const&           angle = *angles.get_closest();

		assert(angle.position != creature->get_cell_position());
		target.get_melee_exchange_effect(*creature, target.get_combat_movement(), effects, angle, creature->get_cell_position(), true,
		                                 false, strikes_first);

		double normal_value = creature->get_ai_value(effects[creature]) - target.get_ai_value(effects[&target]);

		effects.clear();
		target.get_melee_exchange_effect(*creature, target.get_combat_movement(), effects, angle, creature->get_cell_position(), true,
		                                 true, strikes_first);

		double value = creature->get_ai_value(effects[creature]) - target.get_ai_value(effects[&target]);

		value -= normal_value;

		if (best_value < value)
			best_value = value;
	}

	int lifespan = cache.get_approximate_lifespan(target);
	int battle_length = cache.get_approximate_battle_length();

	if (lifespan > battle_length)
		lifespan = battle_length;
	return lifespan * best_value / battle_length;
}

namespace
{
class t_spell_flight : public t_combat_spell_single_target
{
public:
	t_spell_flight(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual double get_cancel_weight(t_combat_creature const& target) const;

protected:
	double get_value(t_combat_creature const& target) const;
}; // SIZE(t_spell_flight, 0x3c)

t_combat_spell_registration<t_spell_flight> k_flight_registration(k_spell_flight);
}

VA(0x00618dc0, 0x35)
double t_spell_flight::ai_weight(t_combat_creature const& target) const
{
	if (target.has_ability(k_ability_flying))
		return 0.0;
	return get_value(target);
}

VA(0x00618e00, 0x26)
double t_spell_flight::get_cancel_weight(t_combat_creature const& target) const
{
	double value = get_value(target);

	if (target.belongs_to_defender() == m_caster->belongs_to_defender())
		value = -value;
	return value;
}

VA(0x00618e30, 0x143)
double t_spell_flight::get_value(t_combat_creature const& target) const
{
	t_battlefield& battlefield = m_battlefield;

	if (battlefield.can_shoot(target))
		return 0.0;
	if (!spellcasting_is_worthwhile(m_battlefield, m_caster->get_controller()))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;

	int melee_value = target.get_ai_melee_value_per_hit();
	int spellcasting_value = target.get_ai_spellcasting_value_per_hit();

	if (spellcasting_value >= melee_value)
		return 0.0;

	t_combat_creature* victim = target.get_closest_melee_target();

	if (victim == NULL)
		return target.get_ai_value_per_hit() * target.get_total_hits() * 0.5;

	t_ai_combat_data_cache& cache = battlefield.get_data_cache();
	int                     time = 1;

	if (cache.get_attack_time(target, *victim, time) && time < 2)
		return 0.0;
	return target.get_ai_value_per_action() * 0.5;
}

namespace
{
class t_spell_forgetfulness : public t_combat_spell_single_target
{
public:
	t_spell_forgetfulness(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual double get_cancel_weight(t_combat_creature const& target) const;
}; // SIZE(t_spell_forgetfulness, 0x3c)

t_combat_spell_registration<t_spell_forgetfulness> k_forgetfulness_registration(k_spell_forgetfulness);
}

VA(0x00618fa0, 0x94)
double t_spell_forgetfulness::ai_weight(t_combat_creature const& target) const
{
	t_battlefield& battlefield = m_battlefield;

	if (!battlefield.can_shoot(target))
		return 0.0;
	if (!spellcasting_is_worthwhile(m_battlefield, false) || !spellcasting_is_worthwhile(m_battlefield, true))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;
	return target.get_interference_bonus() * m_caster->get_spell_chance(target, m_spell) * 0.01;
}

VA(0x00619040, 0x8c)
double t_spell_forgetfulness::get_cancel_weight(t_combat_creature const& target) const
{
	double value = target.get_interference_bonus();

	if (!spellcasting_is_worthwhile(m_battlefield, false) || !spellcasting_is_worthwhile(m_battlefield, true))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;
	if (target.belongs_to_defender() != m_caster->get_controller())
		value = -value;
	return value;
}

namespace
{
class t_spell_fortune : public t_combat_spell_single_target
{
public:
	t_spell_fortune(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual double get_cancel_weight(t_combat_creature const& target) const;
}; // SIZE(t_spell_fortune, 0x3c)

t_combat_spell_registration<t_spell_fortune> k_fortune_registration(k_spell_fortune);

class t_spell_misfortune : public t_combat_spell_single_target
{
public:
	t_spell_misfortune(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual double get_cancel_weight(t_combat_creature const& target) const;
}; // SIZE(t_spell_misfortune, 0x3c)

t_combat_spell_registration<t_spell_misfortune> k_misfortune_registration(k_spell_misfortune);
}

VA(0x00619110, 0x1a0)
double t_spell_fortune::ai_weight(t_combat_creature const& target) const
{
	int luck = target.get_luck();

	if (!spellcasting_is_worthwhile(m_battlefield, m_caster->get_controller()))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;

	double value = target.get_defense_increase_ai_value(0.5, true) + target.get_defense_increase_ai_value(0.5, false);

	if (luck < -k_max_luck)
		luck = -k_max_luck;
	if (luck > k_max_luck)
		luck = k_max_luck;
	return (k_max_luck - luck) * value * 0.1 * get_friendly_weighing_factor(m_battlefield, m_caster->get_controller());
}

VA(0x006192b0, 0x1d0)
double t_spell_fortune::get_cancel_weight(t_combat_creature const& target) const
{
	int luck = target.get_luck_without_spells();

	if (!spellcasting_is_worthwhile(m_battlefield, m_caster->get_controller()))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;

	double value = target.get_defense_increase_ai_value(0.5, true) + target.get_defense_increase_ai_value(0.5, false);

	if (luck < -k_max_luck)
		luck = -k_max_luck;
	if (luck > k_max_luck)
		luck = k_max_luck;
	value = (k_max_luck - luck) * value * 0.1;
	if (target.belongs_to_defender() == m_caster->get_controller())
		value = -value * get_friendly_weighing_factor(m_battlefield, m_caster->get_controller());
	return value;
}

VA(0x00619480, 0xf3)
double t_spell_misfortune::ai_weight(t_combat_creature const& target) const
{
	int luck = target.get_luck();

	if (!spellcasting_is_worthwhile(m_battlefield, m_caster->get_controller()))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;

	double value = target.get_defense_decrease_ai_value(0.5, true) + target.get_defense_decrease_ai_value(0.5, false);

	if (luck < -k_max_luck)
		luck = -k_max_luck;
	if (luck > k_max_luck)
		luck = k_max_luck;
	return (luck + k_max_luck) * value * 0.1 * m_caster->get_spell_chance(target, m_spell) * 0.01;
}

VA(0x00619580, 0xf8)
double t_spell_misfortune::get_cancel_weight(t_combat_creature const& target) const
{
	int luck = target.get_luck_without_spells();

	if (!spellcasting_is_worthwhile(m_battlefield, m_caster->get_controller()))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;

	double base_value = target.get_defense_decrease_ai_value(0.5, true) + target.get_defense_decrease_ai_value(0.5, false);

	if (luck < -k_max_luck)
		luck = -k_max_luck;
	if (luck > k_max_luck)
		luck = k_max_luck;

	double value = (luck + k_max_luck) * base_value * 0.1;

	if (target.belongs_to_defender() != m_caster->get_controller())
		value = -value;
	return value;
}

namespace
{
class t_spell_mirth : public t_combat_spell_single_target
{
public:
	t_spell_mirth(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual double get_cancel_weight(t_combat_creature const& target) const;
}; // SIZE(t_spell_mirth, 0x3c)

t_combat_spell_registration<t_spell_mirth> const k_mirth_registration(k_spell_spiritual_fervor);

class t_spell_sorrow : public t_combat_spell_single_target
{
public:
	t_spell_sorrow(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual double get_cancel_weight(t_combat_creature const& target) const;
}; // SIZE(t_spell_sorrow, 0x3c)

t_combat_spell_registration<t_spell_sorrow> const k_sorrow_registration(k_spell_sorrow);
}

// Retail bug: the value asked for is what the loss of that much damage would cost. Mirth brings
// more damage, so get_damage_increase_ai_value is meant, as in Bless. Only the computer player
// asks.
VA(0x006196c0, 0x103)
double t_spell_mirth::ai_weight(t_combat_creature const& target) const
{
	int    morale = target.get_morale();
	double decrease = (target.get_damage_low() + target.get_damage_high()) * 0.5 * 0.25;

	if (!spellcasting_is_worthwhile(m_battlefield, m_caster->get_controller()))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;

	double value = target.get_damage_decrease_ai_value(decrease);

	if (morale < -k_max_morale)
		morale = -k_max_morale;
	if (morale > k_max_morale)
		morale = k_max_morale;
	morale = k_max_morale - morale;
	value = morale * value * 0.1;
	return value += target.get_ai_speed_value(0, morale);
}

VA(0x006197d0, 0x130)
double t_spell_mirth::get_cancel_weight(t_combat_creature const& target) const
{
	int morale = target.get_morale_without_spells();

	if (!spellcasting_is_worthwhile(m_battlefield, m_caster->get_controller()))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;

	double decrease = (target.get_damage_low() + target.get_damage_high()) * 0.5 * 0.2;
	double value = target.get_damage_decrease_ai_value(decrease);

	if (morale < -k_max_morale)
		morale = -k_max_morale;
	if (morale > k_max_morale)
		morale = k_max_morale;
	value = (k_max_morale - morale) * value * 0.1 - target.get_ai_speed_value(0, morale - k_max_morale);
	if (target.belongs_to_defender() == m_caster->get_controller())
		value = -value;
	return value;
}

VA(0x00619900, 0x1f4)
double t_spell_sorrow::ai_weight(t_combat_creature const& target) const
{
	int morale = target.get_morale();

	if (!spellcasting_is_worthwhile(m_battlefield, false) || !spellcasting_is_worthwhile(m_battlefield, true))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;
	if (get_friendly_weighing_factor(m_battlefield, m_caster->get_controller()) == 0.0)
		return 0.0;

	double value = (target.get_damage_low() + target.get_damage_high()) * 0.5 * 0.2;
	value = target.get_damage_decrease_ai_value(value);

	if (morale < -k_max_morale)
		morale = -k_max_morale;
	if (morale > k_max_morale)
		morale = k_max_morale;
	value = (morale + k_max_morale) * value * 0.1;
	value -= target.get_ai_speed_value(0, -k_max_morale - morale);
	return m_caster->get_spell_chance(target, m_spell) * value * 0.01;
}

VA(0x00619b00, 0x11f)
double t_spell_sorrow::get_cancel_weight(t_combat_creature const& target) const
{
	int morale = target.get_morale_without_spells();

	if (!spellcasting_is_worthwhile(m_battlefield, false) || !spellcasting_is_worthwhile(m_battlefield, true))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;

	double value = (target.get_damage_low() + target.get_damage_high()) * 0.5 * 0.25;
	value = target.get_damage_increase_ai_value(value);

	if (morale < -k_max_morale)
		morale = -k_max_morale;
	if (morale > k_max_morale)
		morale = k_max_morale;
	value = (morale + k_max_morale) * value * 0.1 + target.get_ai_speed_value(0, morale + k_max_morale);
	if (target.belongs_to_defender() != m_caster->get_controller())
		value = -value;
	return value;
}

namespace
{
class t_spell_disrupting_ray : public t_negative_spell
{
public:
	t_spell_disrupting_ray(t_battlefield& battlefield, t_spell spell) : t_negative_spell(battlefield, spell)
	{
	}

	virtual double get_value(t_combat_creature const& target) const;
}; // SIZE(t_spell_disrupting_ray, 0x3c)

t_combat_spell_registration<t_spell_disrupting_ray> k_disrupting_ray_registration(k_spell_ray_of_suffering);
}

VA(0x00619c40, 0x37)
double t_spell_disrupting_ray::get_value(t_combat_creature const& target) const
{
	double value = target.get_defense_decrease_ai_value(0.25, true) + target.get_defense_decrease_ai_value(0.25, false);

	return value;
}

namespace
{
class t_spell_guardian_angel : public t_powered_blessing
{
public:
	t_spell_guardian_angel(t_battlefield& battlefield, t_spell spell) : t_powered_blessing(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual bool   cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power, bool mirrored);

protected:
	virtual double get_value(t_combat_creature const& target, int power) const;
}; // SIZE(t_spell_guardian_angel, 0x3c)

DATA_AT(0x00aae7e0)
t_combat_spell_registration<t_spell_guardian_angel> k_guardian_angel_registration(k_spell_guardian_angel);
DATA_AT(0x00aae7dc)
t_combat_spell_registration<t_spell_guardian_angel> k_immortality_registration(k_spell_immortality);
}

VA(0x00619cc0, 0x42)
double t_spell_guardian_angel::ai_weight(t_combat_creature const& target) const
{
	if (target.is_active(m_spell))
		return 0.0;
	return t_powered_blessing::ai_weight(target);
}

VA(0x00619d10, 0x141)
bool t_spell_guardian_angel::cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power,
                                     bool mirrored)
{
	if (!t_powered_blessing::cast_on(caster, target, power, mirrored))
		return false;
	// The Potion of Immortality stays with the hero after the combat, until it has brought the
	// hero back once.
	if (m_spell == k_spell_immortality)
		target->get_creature_stack()->set_spell(k_spell_guardian_angel, true);
	return true;
}

VA(0x00619e60, 0x166)
double t_spell_guardian_angel::get_value(t_combat_creature const& target, int power) const
{
	t_battlefield&          battlefield = m_battlefield;
	t_ai_combat_data_cache& cache = battlefield.get_data_cache();
	int                     hit_points = target.get_hit_points();
	int                     losses = cache.get_approximate_losses(target);

	if (power > losses)
		power = losses;
	if (power == 0)
		return 0.0;

	double value = target.get_ai_value_per_hit() * hit_points * power;

	if (target.belongs_to_defender() == m_caster->get_controller())
		value *= get_friendly_weighing_factor(m_battlefield, m_caster->get_controller());
	return value;
}

namespace
{
class t_spell_haste : public t_combat_spell_single_target
{
public:
	t_spell_haste(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual double get_cancel_weight(t_combat_creature const& target) const;
}; // SIZE(t_spell_haste, 0x3c)

DATA_AT(0x00aae7d8)
t_combat_spell_registration<t_spell_haste> k_haste_registration(k_spell_haste);
DATA_AT(0x00aae7d4)
t_combat_spell_registration<t_spell_haste> k_nature_haste_registration(k_spell_nature_haste);

class t_spell_slow : public t_combat_spell_single_target
{
public:
	t_spell_slow(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual double get_cancel_weight(t_combat_creature const& target) const;
}; // SIZE(t_spell_slow, 0x3c)

DATA_AT(0x00aae7d0)
t_combat_spell_registration<t_spell_slow> k_slow_registration(k_spell_slow);
DATA_AT(0x00aae7cc)
t_combat_spell_registration<t_spell_slow> k_order_slow_registration(k_spell_order_slow);
}

VA(0x0061a050, 0x140)
double t_spell_haste::ai_weight(t_combat_creature const& target) const
{
	if (target.is_active(k_spell_haste) || target.is_active(k_spell_nature_haste))
		return 0.0;
	if (!spellcasting_is_worthwhile(m_battlefield, m_caster->get_controller()))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;

	int speed = k_haste_speed;
	int movement = k_haste_movement;

	if (target.is_active(k_spell_slow) || target.is_active(k_spell_order_slow))
	{
		speed += target.get_speed();
		movement += target.get_combat_movement();
	}
	return target.get_ai_move_value(movement) + target.get_ai_speed_value(speed, 0);
}

VA(0x0061a190, 0xa4)
double t_spell_haste::get_cancel_weight(t_combat_creature const& target) const
{
	if (!spellcasting_is_worthwhile(m_battlefield, false) || !spellcasting_is_worthwhile(m_battlefield, true))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;

	double value = target.get_ai_move_value(-k_haste_movement) + target.get_ai_speed_value(-k_haste_speed, 0);

	if (target.belongs_to_defender() != m_caster->get_controller())
		value = -value;
	return value;
}

VA(0x0061a240, 0x1b2)
double t_spell_slow::ai_weight(t_combat_creature const& target) const
{
	if (target.is_active(k_spell_slow) || target.is_active(k_spell_order_slow))
		return 0.0;
	if (target.get_controller() == m_caster->get_controller())
		return 0.0;
	if (!spellcasting_is_worthwhile(m_battlefield, false) || !spellcasting_is_worthwhile(m_battlefield, true))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;

	int speed;
	int movement;

	if (target.is_active(k_spell_haste) || target.is_active(k_spell_nature_haste))
	{
		speed = (target.get_speed() - k_haste_speed) / 2 + k_haste_speed;
		// Retail bug: this is the speed, not the movement.
		movement = (target.get_speed() - k_haste_movement) / 2 + k_haste_movement;
	}
	else
	{
		speed = target.get_speed() / 2;
		movement = target.get_combat_movement() / 2;
	}

	double value = target.get_ai_move_value(-movement) + target.get_ai_speed_value(-speed, 0);

	return -value * m_caster->get_spell_chance(target, m_spell) * 0.01;
}

VA(0x0061a400, 0xbd)
double t_spell_slow::get_cancel_weight(t_combat_creature const& target) const
{
	if (!spellcasting_is_worthwhile(m_battlefield, false) || !spellcasting_is_worthwhile(m_battlefield, true))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;

	double value = target.get_ai_move_value(target.get_combat_movement()) + target.get_ai_speed_value(target.get_speed(), 0);

	if (target.belongs_to_defender() != m_caster->get_controller())
		value = -value;
	return value;
}

namespace
{
class t_spell_hypnotize : public t_combat_spell_single_target
{
public:
	t_spell_hypnotize(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual double get_cancel_weight(t_combat_creature const& target) const;
}; // SIZE(t_spell_hypnotize, 0x3c)

DATA_AT(0x00aae7c8)
t_combat_spell_registration<t_spell_hypnotize> k_hypnotize_registration(k_spell_hypnotize);
DATA_AT(0x00aae7c4)
t_combat_spell_registration<t_spell_hypnotize> k_short_hypnotize_registration(k_spell_short_hypnotism);
}

VA(0x0061a500, 0x176)
double t_spell_hypnotize::ai_weight(t_combat_creature const& target) const
{
	if (target.is_incapacitated())
		return 0.0;
	if (!spellcasting_is_worthwhile(m_battlefield, m_caster->get_controller()))
		return 0.0;

	// Three turns, each worth twice an action because the enemy loses what the caster gains, and
	// the chance is in percent. Charm lasts one turn but counts the same.
	return target.get_ai_value_per_action() * m_caster->get_spell_chance(target, m_spell) * 0.06
	       * get_friendly_weighing_factor(m_battlefield, m_caster->get_controller());
}

VA(0x0061a680, 0x7c)
double t_spell_hypnotize::get_cancel_weight(t_combat_creature const& target) const
{
	if (target.is_incapacitated())
		return 0.0;

	double value = target.get_ai_value_per_action() * target.get_effect_duration(m_spell) * 2.0;

	if (target.get_controller() == m_caster->get_controller())
		value = -value;
	return value;
}

namespace
{
class t_missile_spell : public t_combat_spell_single_target
{
public:
	t_missile_spell(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual void   cast_and_mirror(t_counted_ptr<t_combat_creature> target, int power);
	virtual void   execute_mirror_spell(t_counted_ptr<t_combat_creature> target, int power);
	virtual double get_cancel_weight(t_combat_creature const& target) const;

	void cast(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power, bool mirrored);
}; // SIZE(t_missile_spell, 0x3c)

t_spell const k_missile_spells[] = {k_spell_fire_bolt, k_spell_ice_bolt, k_spell_magic_arrow, k_spell_magic_fist};

t_combat_spell_registration<t_missile_spell> const k_missile_registration(k_missile_spells,
                                                                          ELEMENTS_OF(k_missile_spells));
}

VA(0x0061a730, 0x18)
double t_missile_spell::ai_weight(t_combat_creature const& target) const
{
	return get_damage_spell_weight(*m_caster, target, m_spell);
}

VA(0x0061a750, 0x3a2)
void t_missile_spell::cast(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power, bool mirrored)
{
	t_combat_action_message message(*caster, get_action_text(mirrored), k_combat_action_message_priority_normal);

	target->set_blocking(false);

	int damage = target->modify_spell_damage(caster, power, m_spell);

	target->add_damage(damage, caster, false, false, message);

	t_missile_type type;

	switch (m_spell)
	{
		case k_spell_fire_bolt:
			type = k_missile_fire_bolt;
			break;
		case k_spell_ice_bolt:
			type = k_missile_ice_bolt;
			break;
		case k_spell_magic_arrow:
			type = k_missile_magic_arrow;
			break;
		case k_spell_magic_fist:
			type = k_missile_magic_fist;
			break;
	}

	t_map_point_3d                                                end = target->get_body_center();
	t_handler_2<t_counted_ptr<t_combat_creature>, t_map_point_2d> handler;
	t_map_point_3d                                                start;

	if (is_potion())
		type = k_missile_potion;
	start = caster->get_missile_offset();
	play_sound();

	t_battlefield::t_missile_strike_data data(false, message);

	handler = add_3rd_argument(bound_handler(m_battlefield, &t_battlefield::missile_strike), data);
	m_battlefield.launch_missile(type, *caster, start, end, handler, message);
}

VA(0x0061ab00, 0x14e)
void t_missile_spell::cast_and_mirror(t_counted_ptr<t_combat_creature> target, int power)
{
	if (target->has_magic_mirror() && can_affect(m_spell, *m_caster))
		m_battlefield.add_action(new t_mirror_spell_action(target, this, power), false);
	cast(m_caster, target, power, false);
	m_battlefield.set_spell(NULL);
}

VA(0x0061ac50, 0x93)
void t_missile_spell::execute_mirror_spell(t_counted_ptr<t_combat_creature> target, int power)
{
	cast(target, m_caster, power, true);
}

double t_missile_spell::get_cancel_weight(t_combat_creature const& target) const
{
	return 0.0;
}

namespace
{
class t_potion_missile_spell : public t_combat_spell_single_target
{
public:
	t_potion_missile_spell(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual void   cast_and_mirror(t_counted_ptr<t_combat_creature> target, int power);
	virtual double get_cancel_weight(t_combat_creature const& target) const;
}; // SIZE(t_potion_missile_spell, 0x3c)

struct t_potion_spell_data
{
	t_spell                 spell;
	t_combat_action_message message;
};
}

namespace
{
double t_potion_missile_spell::ai_weight(t_combat_creature const& target) const
{
	return 0.0;
}

double t_potion_missile_spell::get_cancel_weight(t_combat_creature const& target) const
{
	return 0.0;
}

VA(0x0061acf0, 0x1a3)
void set_potion_spell(t_counted_ptr<t_combat_creature> caster, t_map_point_2d position, t_potion_spell_data data)
{
	t_battlefield& battlefield = caster->get_battlefield();

	t_combat_creature* creature = battlefield.get_creature(get_cell(position));

	if (creature == NULL || !battlefield.check_resistance(*caster, *creature, data.spell))
	{
		battlefield.update_state();
		return;
	}
	battlefield.start_animation(*creature, data.spell, data.message);
	creature->set_spell(data.spell, data.message, 0, k_spell_source_cast);
}
}

VA(0x0061af00, 0x2c9)
void t_potion_missile_spell::cast_and_mirror(t_counted_ptr<t_combat_creature> target, int power)
{
	t_map_point_3d                                                end = target->get_body_center();
	t_handler_2<t_counted_ptr<t_combat_creature>, t_map_point_2d> handler;
	t_map_point_3d                                                start;
	t_potion_spell_data                                           data;
	t_combat_action_message message(*m_caster, get_action_text(false), k_combat_action_message_priority_normal);

	data.spell = m_spell;
	data.message = message;
	start = m_caster->get_spell_origin();
	handler = add_3rd_argument(function_3_handler(set_potion_spell), data);
	m_battlefield.launch_missile(k_missile_potion, *m_caster, start, end, handler, message);
	m_battlefield.check_ranged_retaliation(target, m_caster);
	m_battlefield.set_spell(NULL);
}

namespace
{
t_combat_spell_registration<t_potion_missile_spell> const k_potion_missile_registration(k_spell_bind_flyer);

class t_damage_spell : public t_combat_spell_single_target
{
public:
	t_damage_spell(t_battlefield& battlefield, t_spell spell);

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual bool   cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power, bool mirrored);
	virtual double get_cancel_weight(t_combat_creature const& target) const;
}; // SIZE(t_damage_spell, 0x3c)

t_spell const k_damage_spells[] = {k_spell_holy_word, k_spell_implosion, k_spell_lightning, k_spell_disintegrate};

t_combat_spell_registration<t_damage_spell> const k_damage_registration(k_damage_spells, ELEMENTS_OF(k_damage_spells));
}

t_damage_spell::t_damage_spell(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
{
}

double t_damage_spell::ai_weight(t_combat_creature const& target) const
{
	return get_damage_spell_weight(*m_caster, target, m_spell);
}

double t_damage_spell::get_cancel_weight(t_combat_creature const& target) const
{
	return 0.0;
}

VA(0x0061b2e0, 0x168)
bool t_damage_spell::cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power, bool mirrored)
{
	t_combat_action_message message(*caster, get_action_text(mirrored), k_combat_action_message_priority_normal);

	int damage = target->modify_spell_damage(caster, power, m_spell);

	m_battlefield.start_damage_spell(caster, *target, damage, m_spell, message);
	return true;
}

namespace
{
class t_banish : public t_combat_spell_single_target
{
public:
	t_banish(t_battlefield& battlefield, t_spell spell);

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual bool   cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power, bool mirrored);
	virtual double get_cancel_weight(t_combat_creature const& target) const;
}; // SIZE(t_banish, 0x3c)

t_combat_spell_registration<t_banish> const k_banish_registration(k_spell_banish);
}

t_banish::t_banish(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
{
}

VA(0x0061b530, 0xc2)
double t_banish::ai_weight(t_combat_creature const& target) const
{
	int hit_points = target.get_hit_points();

	if (!spellcasting_is_worthwhile(m_battlefield, false) || !spellcasting_is_worthwhile(m_battlefield, true))
		return 0.0;

	int damage = target.modify_spell_damage(m_caster, m_caster->get_spell_power(m_spell), m_spell);

	damage = damage / hit_points * hit_points; // only whole creatures go

	double value = target.get_ai_value(damage);

	value += t_combat_ai::get_zoc_change_weight(damage, target, false, 0);
	return value;
}

double t_banish::get_cancel_weight(t_combat_creature const& target) const
{
	return 0.0;
}

VA(0x0061b600, 0x185)
bool t_banish::cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power, bool mirrored)
{
	int                     hit_points = target->get_hit_points();
	t_combat_action_message message(*caster, get_action_text(mirrored), k_combat_action_message_priority_normal);
	int                     damage = target->modify_spell_damage(caster, power, m_spell);

	damage = damage / hit_points * hit_points;
	m_battlefield.start_damage_spell(caster, *target, damage, m_spell, message);
	return true;
}

namespace
{
class t_poison_spell : public t_combat_spell_single_target
{
public:
	t_poison_spell(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual bool   cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power, bool mirrored);
	virtual double get_cancel_weight(t_combat_creature const& target) const;
}; // SIZE(t_poison_spell, 0x3c)

t_combat_spell_registration<t_poison_spell> const k_poison_registration(k_spell_poison);
}

VA(0x0061b7b0, 0x15f)
double get_poison_value(t_combat_creature const& target, int poison)
{
	t_battlefield&          battlefield = target.get_battlefield();
	t_ai_combat_data_cache& cache = battlefield.get_data_cache();
	int                     turns = cache.get_approximate_lifespan(target);
	int                     battle_length = cache.get_approximate_battle_length();

	if (!spellcasting_is_worthwhile(battlefield, battlefield.get_acting_creature()->get_controller()))
		return 0.0;
	if (turns > battle_length)
		turns = battle_length;

	int          damage = turns * poison;
	int          hits = target.get_total_hits();
	// By the number of turns n: the mean of n numbers that begin with 1 and of which each is 0.8 of
	// the one before. So the damage of a later turn counts for less.
	//
	//     turns       1    2     3      4       5
	//     a turn      1   0.8   0.64   0.512   0.41
	//     the mean    1   0.9   0.81   0.74    0.67
	double const factors[] = {1.0, 1.0, 0.9, 0.81, 0.74, 0.67, 0.61, 0.56, 0.52, 0.48};

	if (damage > hits)
	{
		turns = hits / poison;
		damage = hits;
	}
	if (turns >= ELEMENTS_OF(factors))
		turns = ELEMENTS_OF(factors) - 1;
	return target.get_ai_value(damage) * factors[turns];
}

VA(0x0061b910, 0x68)
double t_poison_spell::ai_weight(t_combat_creature const& target) const
{
	int power = m_caster->get_spell_power(m_spell);

	power = target.modify_spell_damage(m_caster, power, m_spell);
	power -= target.get_effect_power(m_spell);
	if (power <= 0)
		return 0.0;
	return get_poison_value(target, power);
}

VA(0x0061b980, 0x154)
bool t_poison_spell::cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power, bool mirrored)
{
	t_combat_action_message message(*caster, get_action_text(mirrored), k_combat_action_message_priority_normal);

	power = target->modify_spell_damage(caster, power, m_spell);
	target->set_spell(m_spell, message, power, k_spell_source_cast);
	m_battlefield.start_animation(*target, m_spell, message);
	return true;
}

VA(0x0061bae0, 0x51)
double t_poison_spell::get_cancel_weight(t_combat_creature const& target) const
{
	double value = get_poison_value(target, target.get_effect_power(m_spell));

	if (target.belongs_to_defender() != m_caster->get_controller())
		value = -value;
	return value;
}

namespace
{
class t_spell_precision : public t_combat_spell_single_target
{
public:
	t_spell_precision(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual double get_cancel_weight(t_combat_creature const& target) const;

protected:
	double get_value(t_combat_creature const& target, t_abstract_creature const& creature) const;
}; // SIZE(t_spell_precision, 0x3c)

t_combat_spell_registration<t_spell_precision> const k_precision_register(k_spell_precision);
}

VA(0x0061bb60, 0x24)
double t_spell_precision::ai_weight(t_combat_creature const& target) const
{
	return get_value(target, target);
}

VA(0x0061bb90, 0x5a)
double t_spell_precision::get_cancel_weight(t_combat_creature const& target) const
{
	double value = get_value(target, *target.get_creature_stack());

	if (target.belongs_to_defender() == m_caster->get_controller())
		value = -value;
	return value;
}

VA(0x0061bbf0, 0x2fc)
double t_spell_precision::get_value(t_combat_creature const& target, t_abstract_creature const& creature) const
{
	t_battlefield& battlefield = m_battlefield;

	if (!battlefield.can_shoot(target))
		return 0.0;
	if (target.is_incapacitated())
		return 0.0;
	if (!spellcasting_is_worthwhile(m_battlefield, m_caster->get_controller()))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;

	double average = (target.get_damage_low() + target.get_damage_high()) * 0.5;
	double value = target.get_damage_increase_ai_value(average * 0.25, true);

	if (creature.has_ability(k_ability_long_range) && creature.has_ability(k_ability_siege_machine))
		return value;

	bool                             is_first = true;
	int                              best_effect;
	t_combat_creature_list::iterator iterator = battlefield.creatures_begin();
	t_combat_creature_list::iterator end = battlefield.creatures_end();

	for (; iterator != end; ++iterator)
	{
		t_combat_creature* enemy = *iterator;
		t_ranged_result    result;

		if (enemy->get_number() == 0)
			continue;
		if (enemy->belongs_to_defender() == target.get_controller())
			continue;
		if (enemy->is_active(k_spell_sanctuary))
			continue;
		// Dead in retail (never read): the height.
		int                height = enemy->get_footprint_center().height >> k_subcell_shift;
		t_combat_creature* found = battlefield.get_ranged_target(target, enemy->get_footprint_center(), result, false, NULL);

		if (result == k_ranged_result_blocked || found != enemy)
			continue;

		int effect = creature.get_range_effect(target.get_edge_distance(*enemy), result == k_ranged_result_obscured);

		if (is_first || effect < best_effect)
		{
			is_first = false;
			best_effect = effect;
		}
		else
			continue;
		if (best_effect == 1)
			break;
	}
	if (is_first)
		return 0.0;
	if (best_effect > 1)
	{
		t_ai_combat_data_cache& cache = battlefield.get_data_cache();
		int                     battle_length = cache.get_approximate_battle_length();
		double                  bonus = (best_effect - 1) * 1.25;

		bonus /= battle_length;
		if (creature.has_ability(k_ability_short_range))
			bonus *= 1.5;
		value += target.get_damage_increase_ai_value(bonus * average, true);
	}
	return value;
}

namespace
{
class t_bind_wounds : public t_combat_spell_single_target
{
public:
	t_bind_wounds(t_battlefield& battlefield, t_spell spell);

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual void   cast_and_mirror(t_counted_ptr<t_combat_creature> target, int power);
	virtual double get_cancel_weight(t_combat_creature const& target) const;
}; // SIZE(t_bind_wounds, 0x3c)

t_combat_spell_registration<t_bind_wounds> const k_bind_wounds_registration(k_spell_bind_wound);
}

t_bind_wounds::t_bind_wounds(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
{
}

VA(0x0061bfd0, 0x1b1)
double t_bind_wounds::ai_weight(t_combat_creature const& target) const
{
	t_battlefield&          battlefield = m_battlefield;
	t_ai_combat_data_cache& cache = battlefield.get_data_cache();
	int                     losses = cache.get_approximate_losses(target);

	if (losses < 1)
		return 0.0;

	int power = m_caster->get_spell_power(m_spell);
	int wounds = target.get_wounds();

	if (target.has_ability(k_ability_regeneration))
		return 0.0;
	if (target.is_active(k_spell_regeneration))
		wounds -= target.get_effect_power(k_spell_regeneration);
	if (wounds <= 0)
		return 0.0;
	if (power > wounds)
		power = wounds;
	return power * target.get_ai_value_per_hit() * get_friendly_weighing_factor(m_battlefield, m_caster->get_controller());
}

double t_bind_wounds::get_cancel_weight(t_combat_creature const& target) const
{
	return 0.0;
}

VA(0x0061c190, 0x178)
void t_bind_wounds::cast_and_mirror(t_counted_ptr<t_combat_creature> target, int power)
{
	t_combat_action_message message(*m_caster, get_action_text(false), k_combat_action_message_priority_normal);

	m_battlefield.start_animation(*target, m_spell, message);

	int healed = target->heal(power);

	if (healed > 0)
		m_battlefield.add_text(*target, format_string("+%i", healed), target->get_message_color(), k_message_icon_heal);
}

namespace
{
class t_heal : public t_bind_wounds
{
public:
	t_heal(t_battlefield& battlefield, t_spell spell);

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual void   cast_and_mirror(t_counted_ptr<t_combat_creature> target, int power);
}; // SIZE(t_heal, 0x3c)

t_combat_spell_registration<t_heal> const k_heal_registration(k_spell_heal);
t_combat_spell_registration<t_heal> const k_simple_healing_registration(k_spell_simple_healing);
}

t_heal::t_heal(t_battlefield& battlefield, t_spell spell) : t_bind_wounds(battlefield, spell)
{
}

VA(0x0061c410, 0x232)
double t_heal::ai_weight(t_combat_creature const& target) const
{
	t_battlefield& battlefield = m_battlefield;

	t_ai_combat_data_cache& cache = battlefield.get_data_cache();
	int                     losses = cache.get_approximate_losses(target);

	if (losses < 1)
		return 0.0;

	t_spell_list spells;
	double       value = t_bind_wounds::ai_weight(target);

	if (target.is_active(k_spell_poison))
		spells.push_back(k_spell_poison);
	if (target.is_active(k_spell_plague))
		spells.push_back(k_spell_plague);
	if (target.is_active(k_spell_stun))
		spells.push_back(k_spell_stun);
	return value + get_cancel_value(m_battlefield, target, spells);
}

VA(0x0061c650, 0x158)
void t_heal::cast_and_mirror(t_counted_ptr<t_combat_creature> target, int power)
{
	t_bind_wounds::cast_and_mirror(target, power);

	t_combat_action_message message(*m_caster, get_action_text(false), k_combat_action_message_priority_normal);

	target->clear_spell(k_spell_poison, message);
	target->clear_spell(k_spell_stun, message);
	target->clear_spell(k_spell_plague, message);
}

namespace
{
class t_exorcism : public t_combat_spell_single_target
{
public:
	t_exorcism(t_battlefield& battlefield, t_spell spell);

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual void   cast_and_mirror(t_counted_ptr<t_combat_creature> target, int power);
	virtual double get_cancel_weight(t_combat_creature const& target) const;
}; // SIZE(t_exorcism, 0x3c)

t_combat_spell_registration<t_exorcism> const k_exorcism_register(k_spell_exorcism);
}

t_exorcism::t_exorcism(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
{
}

VA(0x0061c890, 0x195)
double t_exorcism::ai_weight(t_combat_creature const& target) const
{
	if (m_caster->get_controller() != target.belongs_to_defender())
		return 0.0;

	t_spell_list                 spells;
	t_spell_list const&          active_spells = target.get_active_spells();
	t_spell_list::const_iterator spell;

	for (spell = active_spells.begin(); spell != active_spells.end(); spell++)
	{
		assert(target.is_active(*spell));
		if (!is_physical(*spell) && target.can_remove(*spell) && is_curse(*spell))
			spells.push_back(*spell);
	}
	return get_cancel_value(m_battlefield, target, spells);
}

double t_exorcism::get_cancel_weight(t_combat_creature const& target) const
{
	return 0.0;
}

VA(0x0061ca30, 0x165)
void t_exorcism::cast_and_mirror(t_counted_ptr<t_combat_creature> target, int power)
{
	t_combat_action_message message(*m_caster, get_action_text(false), k_combat_action_message_priority_normal);

	m_battlefield.start_animation(*target, m_spell, message);
	for (t_spell spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
	{
		if (target->is_active(spell) && !is_physical(spell) && is_curse(spell) && target->can_remove(spell))
			target->clear_spell(spell, message);
	}
}

namespace
{
class t_spell_retribution : public t_powered_blessing
{
public:
	t_spell_retribution(t_battlefield& battlefield, t_spell spell) : t_powered_blessing(battlefield, spell)
	{
	}

protected:
	virtual double get_value(t_combat_creature const& target, int power) const;
}; // SIZE(t_spell_retribution, 0x3c)

t_combat_spell_registration<t_spell_retribution> k_retribution_registration(k_spell_holy_retribution);
}

VA(0x0061cbc0, 0x280)
double t_spell_retribution::get_value(t_combat_creature const& target, int power) const
{
	t_battlefield&                   battlefield = m_battlefield;
	double                           best_value = 0.0;
	t_ai_combat_data_cache&          cache = battlefield.get_data_cache();
	t_combat_creature_list::iterator iterator = battlefield.creatures_begin();
	t_combat_creature_list::iterator end = battlefield.creatures_end();

	if (cache.get_approximate_losses(target) < 1)
		return 0.0;

	int damage = (target.get_damage_low() + target.get_damage_high()) * target.get_number() / 2;

	for (; iterator != end; ++iterator)
	{
		t_combat_creature* creature = *iterator;

		if (creature->belongs_to_defender() == target.get_controller())
			continue;
		if (creature->get_number() == 0)
			continue;
		if (creature->is_active(k_spell_sanctuary))
			continue;
		if (creature->is_incapacitated())
			continue;
		if (battlefield.can_shoot(*creature))
			continue;
		if (!can_affect(m_spell, *creature))
			continue;

		int    spell_damage = creature->modify_spell_damage(NULL, power, m_spell);
		int    attack_damage = target.adjust_attack_damage(damage, *creature, false, target.get_combat_movement(), k_wall_bonus_none);
		double remaining = creature->get_total_hits() - attack_damage;

		if (remaining <= 0.0)
			continue;
		if (spell_damage > remaining)
			spell_damage = remaining;

		double value = spell_damage * creature->get_defense_bonus(false) * creature->get_defense_basic(false);

		if (best_value < value)
			best_value = value;
	}
	best_value *= target.get_ai_melee_reduction();

	int lifespan = cache.get_approximate_lifespan(target);
	int battle_length = cache.get_approximate_battle_length();

	if (lifespan > battle_length)
		lifespan = battle_length;
	best_value = lifespan * best_value / battle_length * target.get_threat_type_weight(false);
	return best_value;
}

namespace
{
class t_self_target_spell : public t_powered_blessing
{
public:
	t_self_target_spell(t_battlefield& battlefield, t_spell spell) : t_powered_blessing(battlefield, spell)
	{
	}

	virtual bool          begin_casting();
	virtual void          begin_remote_casting(t_combat_target_list const& targets);
	virtual void          execute(t_combat_creature& target);
	virtual t_action_list generate_combat_ai_action_list(t_combat_ai& ai);
	virtual double        get_value(t_combat_creature const& target, int power) const;
	virtual void          initiate_remote_casting();
}; // SIZE(t_self_target_spell, 0x3c)

t_combat_spell_registration<t_self_target_spell> const k_self_target_registration(k_spell_celestial_armor);
}

// Evidence: the debug build begins with an assert that compares a member with a small number. Its
// text is not known; the class is registered for this one spell.
VA(0x0061ce60, 0x16f)
double t_self_target_spell::get_value(t_combat_creature const& target, int power) const
{
	assert(m_spell == k_spell_celestial_armor);

	t_battlefield&          battlefield = m_battlefield;
	t_ai_combat_data_cache& cache = battlefield.get_data_cache();
	int                     losses = cache.get_approximate_losses(target);

	if (losses < 1)
		return 0.0;
	if (target.is_active(k_spell_regeneration))
		return 0.0;

	double value = power * target.get_ai_value_per_hit();

	if (target.belongs_to_defender() == m_caster->get_controller())
		value *= get_friendly_weighing_factor(m_battlefield, m_caster->get_controller());
	return value;
}

VA(0x0061cfd0, 0x186)
bool t_self_target_spell::begin_casting()
{
	std::string reason;

	if (!::can_cast(*m_caster, m_spell, *m_caster, &reason))
	{
		ok_dialog(reason);
		return false;
	}
	m_battlefield.begin_spell(NULL);
	return true;
}

VA(0x0061d160, 0xd)
void t_self_target_spell::begin_remote_casting(t_combat_target_list const& targets)
{
	m_battlefield.begin_spell(NULL);
}

VA(0x0061d170, 0xb2)
void t_self_target_spell::initiate_remote_casting()
{
	net_send_spell(t_combat_target_list());
}

VA(0x0061d230, 0x125)
void t_self_target_spell::execute(t_combat_creature& target)
{
	t_counted_ptr<t_combat_spell> self = this; // the battlefield forgets the spell now
	t_combat_action_message       message(*m_caster, get_action_text(false), k_combat_action_message_priority_normal);

	pay_cost();
	m_battlefield.set_spell(NULL);

	m_battlefield.cast_spell(*m_caster, *m_caster, m_spell, message, m_caster->get_spell_power(m_spell));
}

VA(0x0061d360, 0x1ca)
t_combat_spell::t_action_list t_self_target_spell::generate_combat_ai_action_list(t_combat_ai& ai)
{
	t_action_list      list;
	t_combat_creature& caster = ai.get_actor();

	if (::can_cast(caster, m_spell, caster, NULL))
		list.push_back(new t_combat_ai_spell_single_action(m_battlefield, this, &caster, false));
	return list;
}

namespace
{
class t_hand_of_death : public t_combat_spell_single_target
{
public:
	t_hand_of_death(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual bool   cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power, bool mirrored);
	virtual double get_cancel_weight(t_combat_creature const& target) const;
}; // SIZE(t_hand_of_death, 0x3c)

t_combat_spell_registration<t_hand_of_death> const k_hand_of_death_register(k_spell_hand_of_death);
}

VA(0x0061d550, 0xe7)
double t_hand_of_death::ai_weight(t_combat_creature const& target) const
{
	int power = m_caster->get_spell_power(k_spell_hand_of_death);
	int damage;

	if (power >= target.get_number())
	{
		if (!target.is_active(k_spell_guardian_angel))
			damage = target.get_total_hits();
		else
			damage = target.get_number() * target.get_hit_points();
	}
	else
		damage = power * target.get_hit_points();

	double value = target.get_ai_value(damage);

	value += t_combat_ai::get_zoc_change_weight(damage, target, false, 0);

	return (100.0 - target.get_magic_resistance(*m_caster, m_spell)) * value * 0.01;
}

double t_hand_of_death::get_cancel_weight(t_combat_creature const& target) const
{
	return 0.0;
}

VA(0x0061d640, 0x1f0)
bool t_hand_of_death::cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power, bool mirrored)
{
	if (!m_battlefield.check_resistance(*caster, *target, m_spell))
		return false;

	t_combat_action_message message(*caster, get_action_text(mirrored), k_combat_action_message_priority_normal);

	if (power > target->get_number())
		power = target->get_number();
	m_battlefield.start_animation(*target, m_spell, message);
	target->kill(power);
	m_battlefield.add_text(*target, format_string("-%i", power), target->get_message_color(), k_message_icon_killed);
	if (target->get_number() > 0)
		target->set_animation(k_combat_actor_action_flinch, message);
	else
		target->animate_death(true, message);
	return true;
}

namespace
{
class t_holy_water : public t_missile_spell
{
public:
	t_holy_water(t_battlefield& battlefield, t_spell spell) : t_missile_spell(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual void   cast_and_mirror(t_counted_ptr<t_combat_creature> target, int power);
}; // SIZE(t_holy_water, 0x3c)

t_combat_spell_registration<t_holy_water> const k_holy_water_registration(k_spell_holy_water);
}

double t_holy_water::ai_weight(t_combat_creature const& target) const
{
	return 0.0;
}

VA(0x0061d850, 0x1d8)
void t_holy_water::cast_and_mirror(t_counted_ptr<t_combat_creature> target, int power)
{
	if (m_caster->is_hostile(*target))
	{
		cast(m_caster, target, power, false);
		return;
	}

	t_combat_action_message message(*m_caster, get_action_text(false), k_combat_action_message_priority_normal);

	m_battlefield.start_animation(*target, k_spell_bless, message);
	m_battlefield.start_animation(*target, k_spell_protection_from_death, message);
	target->set_spell(k_spell_bless, message, 0, k_spell_source_cast);
	target->set_spell(k_spell_protection_from_death, message, 0, k_spell_source_cast);
}

namespace
{
class t_spell_power_drain : public t_combat_spell_single_target
{
public:
	t_spell_power_drain(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual double get_cancel_weight(t_combat_creature const& target) const;
}; // SIZE(t_spell_power_drain, 0x3c)

t_combat_spell_registration<t_spell_power_drain> const k_power_drain_registration(k_spell_power_drain);
}

VA(0x0061da50, 0x3c)
int get_spell_cost_per_turn(t_combat_creature const& creature)
{
	int cost = 1;

	for (t_spell spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
	{
		if (!creature.can_cast(spell))
			continue;

		int spell_cost = creature.get_spell_cost(spell);

		if (cost < spell_cost)
			cost = spell_cost;
	}
	return cost;
}

VA(0x0061da90, 0x197)
double t_spell_power_drain::ai_weight(t_combat_creature const& target) const
{
	double spellcasting_value = target.get_ai_spellcasting_value_per_hit();
	double other_value = target.get_ai_melee_value_per_hit();
	double ranged_value = target.get_ai_ranged_value_per_hit();

	if (!spellcasting_is_worthwhile(m_battlefield, false) || !spellcasting_is_worthwhile(m_battlefield, true))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;
	if (other_value < ranged_value)
		other_value = ranged_value;
	if (spellcasting_value < other_value)
		return 0.0;

	t_battlefield&          battlefield = m_battlefield;
	t_ai_combat_data_cache& cache = battlefield.get_data_cache();
	int                     lifespan = cache.get_approximate_lifespan(target);
	int                     battle_length = cache.get_approximate_battle_length();

	if (lifespan > battle_length)
		lifespan = battle_length;

	int cost = get_spell_cost_per_turn(target);

	if (cost < 1)
		return 0.0;

	int turns = target.get_spell_points() / cost;

	if (turns < 1)
		turns = 1;

	int new_turns = turns;

	new_turns /= 2;

	if (turns > lifespan)
		turns = lifespan;
	if (new_turns >= turns)
		return 0.0;

	double value = (spellcasting_value - other_value) * target.get_total_hits();

	value = value * (turns - new_turns) / turns;
	return value;
}

VA(0x0061dc30, 0x1d2)
double t_spell_power_drain::get_cancel_weight(t_combat_creature const& target) const
{
	double spellcasting_value = target.get_ai_spellcasting_value_per_hit();
	double other_value = target.get_ai_melee_value_per_hit();
	double ranged_value = target.get_ai_ranged_value_per_hit();

	if (!spellcasting_is_worthwhile(m_battlefield, false) || !spellcasting_is_worthwhile(m_battlefield, true))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;
	if (other_value < ranged_value)
		other_value = ranged_value;
	if (spellcasting_value < other_value)
		return 0.0;

	t_battlefield&          battlefield = m_battlefield;
	t_ai_combat_data_cache& cache = battlefield.get_data_cache();
	int                     lifespan = cache.get_approximate_lifespan(target);
	int                     battle_length = cache.get_approximate_battle_length();

	if (lifespan > battle_length)
		lifespan = battle_length;

	int cost = get_spell_cost_per_turn(target);

	if (cost < 1)
		return 0.0;

	int turns = target.get_spell_points() / cost;

	if (turns < 1)
		turns = 1;

	int new_turns = turns;

	new_turns *= 2;

	if (turns > lifespan)
		turns = lifespan;
	if (new_turns > lifespan)
		new_turns = lifespan;
	if (new_turns <= turns)
		return 0.0;

	double value = (spellcasting_value - other_value) * target.get_total_hits();

	value = value * (new_turns - turns) / turns;

	if (target.belongs_to_defender() != m_caster->get_controller())
		value = -value;
	return value;
}

namespace
{
class t_magic_leech : public t_spell_power_drain
{
public:
	t_magic_leech(t_battlefield& battlefield, t_spell spell) : t_spell_power_drain(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual bool   cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power, bool mirrored);
	virtual double get_cancel_weight(t_combat_creature const& target) const;
}; // SIZE(t_magic_leech, 0x3c)

t_combat_spell_registration<t_magic_leech> const k_magic_leech_registration(k_spell_magic_leech);
}

VA(0x0061de30, 0x13)
double t_magic_leech::ai_weight(t_combat_creature const& target) const
{
	return t_spell_power_drain::ai_weight(target) * 1.5;
}

VA(0x0061de50, 0x13)
double t_magic_leech::get_cancel_weight(t_combat_creature const& target) const
{
	return t_spell_power_drain::get_cancel_weight(target) * 1.5;
}

VA(0x0061de70, 0x1b8)
bool t_magic_leech::cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power, bool mirrored)
{
	t_combat_action_message message(*caster, get_action_text(mirrored), k_combat_action_message_priority_normal);

	if (!m_battlefield.cast_spell(*caster, *target, m_spell, message, power))
		return false;
	target->set_magic_leech_client(caster);
	return true;
}

namespace
{
class t_spell_spell_shackle : public t_negative_spell
{
public:
	t_spell_spell_shackle(t_battlefield& battlefield, t_spell spell) : t_negative_spell(battlefield, spell)
	{
	}

	virtual double get_value(t_combat_creature const& target) const;
}; // SIZE(t_spell_spell_shackle, 0x3c)

t_combat_spell_registration<t_spell_spell_shackle> const k_spell_shackle_registration(k_spell_spell_shackle);
}

VA(0x0061e050, 0x12e)
double t_spell_spell_shackle::get_value(t_combat_creature const& target) const
{
	double spellcasting_value = target.get_ai_spellcasting_value_per_hit();
	double melee_value = target.get_ai_melee_value_per_hit();
	double ranged_value = target.get_ai_ranged_value_per_hit();

	if (!spellcasting_is_worthwhile(m_battlefield, false) || !spellcasting_is_worthwhile(m_battlefield, true))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;
	if (spellcasting_value < melee_value || spellcasting_value < ranged_value)
		return 0.0;

	int cost = get_spell_cost_per_turn(target);
	int damage = cost * 10;

	return damage * target.get_defense_basic(true) * target.get_defense_bonus(true);
}

namespace
{
class t_town_gate : public t_combat_spell_single_target
{
public:
	t_town_gate(t_battlefield& battlefield, t_spell spell);

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual bool   begin_casting();
	virtual void   begin_remote_casting(t_combat_target_list const& targets);
	virtual void   execute(t_combat_creature& target);
	virtual double get_cancel_weight(t_combat_creature const& target) const;
	virtual void   initiate_remote_casting();
}; // SIZE(t_town_gate, 0x3c)

t_combat_spell_registration<t_town_gate> const k_town_gate_registration(k_spell_town_gate);
}

t_town_gate::t_town_gate(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
{
}

double t_town_gate::ai_weight(t_combat_creature const& target) const
{
	return 0.0;
}

double t_town_gate::get_cancel_weight(t_combat_creature const& target) const
{
	return 0.0;
}

DATA_AT(0x00aae768)
t_external_string const k_text_spells_no_town("no_town.spells");
DATA_AT(0x00aae750)
extern t_external_string const k_text_spells_town_blocked_by_enemy("town_blocked_by_enemy.spells");
DATA_AT(0x00aae738)
t_external_string const k_text_spells_town_blocked("town_blocked.spells");
DATA_AT(0x00aae720)
static t_external_string const k_text_spells_towns_too_close("towns_too_close.spells");

VA(0x0061e6a0, 0x450)
bool t_town_gate::begin_casting()
{
	std::string text;

	if (!::can_cast(*m_caster, m_spell, *m_caster, &text))
	{
		ok_dialog(text);
		return false;
	}

	t_combat_escape_data const& data = m_battlefield.get_escape_data();
	bool                        defender = m_caster->get_controller();

	switch (data.town_gate_status[defender])
	{
		case k_town_gate_possible:
			m_battlefield.begin_spell(NULL);
			return true;
		case k_town_gate_not_available:
		default:
			return false;
		case k_town_gate_object_prevents:
		{
			t_qualified_adv_object_type type = data.object_type;

			text = replace_keywords(get_string(type, "town_gate_override"), "%object_name", get_string(type, "name"));
			break;
		}
		case k_town_gate_town_blocked:
			text = k_text_spells_town_blocked;
			break;
		case k_town_gate_town_blocked_by_enemy:
			text = k_text_spells_town_blocked_by_enemy;
			break;
		case k_town_gate_towns_too_close:
			text = k_text_spells_towns_too_close;
			break;
		case k_town_gate_no_town:
			text = k_text_spells_no_town;
			break;
	}
	text = replace_spell_keywords(text, *m_caster, m_spell, m_caster);
	ok_dialog(text);
	return false;
}

// Evidence: folded with t_self_target_spell::begin_remote_casting, an ordinary function, so this
// one is no inline function.
void t_town_gate::begin_remote_casting(t_combat_target_list const& targets)
{
	m_battlefield.begin_spell(NULL);
}

VA(0x0061eaf0, 0xb2)
void t_town_gate::initiate_remote_casting()
{
	net_send_spell(t_combat_target_list());
}

VA(0x0061ebb0, 0x208)
void t_town_gate::execute(t_combat_creature& target)
{
	t_handler               handler;
	t_battlefield&          battlefield = m_battlefield;
	t_combat_action_message message(*m_caster, get_action_text(false), k_combat_action_message_priority_normal);

	pay_cost();
	play_sound();
	handler = bound_handler(battlefield, &t_battlefield::use_town_gate);
	m_caster->fade_out(handler, message);
	battlefield.start_animation(*m_caster, m_spell, message);

	t_combat_creature_list::iterator iterator = battlefield.creatures_begin();
	t_combat_creature_list::iterator end = battlefield.creatures_end();

	for (; iterator != end; ++iterator)
	{
		t_combat_creature* creature = *iterator;

		if (creature->belongs_to_defender() == target.get_controller() && creature->get_number() > 0
		    && !creature->is_summoned() && creature != m_caster)
		{
			battlefield.start_animation(*creature, m_spell, message);
			creature->fade_out(message);
		}
	}
}

namespace
{
class t_mana : public t_combat_spell_single_target
{
public:
	t_mana(t_battlefield& battlefield, t_spell spell);

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual void   cast_and_mirror(t_counted_ptr<t_combat_creature> target, int power);
	virtual double get_cancel_weight(t_combat_creature const& target) const;
}; // SIZE(t_mana, 0x3c)

t_combat_spell_registration<t_mana> const k_mana_registration(k_spell_mana);
}

t_mana::t_mana(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
{
	assert(spell == k_spell_mana);
}

double t_mana::ai_weight(t_combat_creature const& target) const
{
	return 0.0;
}

double t_mana::get_cancel_weight(t_combat_creature const& target) const
{
	return 0.0;
}

VA(0x0061eea0, 0x142)
void t_mana::cast_and_mirror(t_counted_ptr<t_combat_creature> target, int power)
{
	t_combat_action_message message(*m_caster, get_action_text(false), k_combat_action_message_priority_normal);

	target->set_spell(k_spell_mana, message, get_basic_spell_power(k_spell_mana, 0, 100), k_spell_source_cast);
	m_battlefield.start_animation(*target, k_spell_mana, message);
}

namespace
{
class t_spell_reflexes : public t_combat_spell_single_target
{
public:
	t_spell_reflexes(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual double get_cancel_weight(t_combat_creature const& target) const;
}; // SIZE(t_spell_reflexes, 0x3c)

t_combat_spell_registration<t_spell_reflexes> const k_reflexes_registration(k_spell_reflexes);
}

// Retail bug: only the blows count, though the spell gives a further shot too (get_attacks). For
// most shooters the value is 0.
VA(0x0061f010, 0x186)
double t_spell_reflexes::ai_weight(t_combat_creature const& target) const
{
	if (!spellcasting_is_worthwhile(m_battlefield, m_caster->get_controller()))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;

	double average = (target.get_damage_low() + target.get_damage_high()) * 0.5;
	double damage = average * target.get_number() * target.get_offense(false) * 0.5 * target.get_ai_melee_reduction();

	double value = target.get_attacks(false) + 1;
	double new_value = value + 1.0;

	value *= damage;
	new_value *= damage;

	double own_value = target.get_ai_value_per_hit() * target.get_number() * target.get_hit_points();

	if (value < own_value)
		value = own_value;
	if (value > new_value)
		return 0.0;
	return new_value - value;
}

VA(0x0061f1a0, 0xfa)
double t_spell_reflexes::get_cancel_weight(t_combat_creature const& target) const
{
	if (!spellcasting_is_worthwhile(m_battlefield, false) || !spellcasting_is_worthwhile(m_battlefield, true))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;

	double value = (target.get_damage_low() + target.get_damage_high()) * 0.5;

	value *= target.get_number() * target.get_offense(false) * 0.5 * target.get_ai_melee_reduction();
	if (target.belongs_to_defender() == m_caster->get_controller())
		value = -value;
	return value;
}

namespace
{
class t_spell_regeneration : public t_powered_blessing
{
public:
	t_spell_regeneration(t_battlefield& battlefield, t_spell spell) : t_powered_blessing(battlefield, spell)
	{
	}

protected:
	virtual double get_value(t_combat_creature const& target, int power) const;
}; // SIZE(t_spell_regeneration, 0x3c)

t_combat_spell_registration<t_spell_regeneration> const k_regeneration_registration(k_spell_regeneration);
}

VA(0x0061f2c0, 0xb3)
double t_spell_regeneration::get_value(t_combat_creature const& target, int power) const
{
	t_battlefield&          battlefield = m_battlefield;
	t_ai_combat_data_cache& cache = battlefield.get_data_cache();
	int                     hit_points = target.get_hit_points();
	int                     losses = cache.get_approximate_losses(target);
	int                     lifespan = cache.get_approximate_lifespan(target);

	if (losses < 1)
		return 0.0;
	if (lifespan < 2)
		return 0.0;
	if (power > hit_points / 2)
		power = hit_points / 2;
	return power * target.get_defense_bonus(false) * target.get_defense_basic(false);
}

namespace
{
class t_spell_slayer : public t_combat_spell_single_target
{
public:
	t_spell_slayer(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual double get_cancel_weight(t_combat_creature const& target) const;

protected:
	double get_value(t_combat_creature const& target) const;
	double get_value(t_combat_creature const& target, bool ranged) const;
}; // SIZE(t_spell_slayer, 0x3c)

t_combat_spell_registration<t_spell_slayer> const k_slayer_registration(k_spell_slayer);
}

VA(0x0061f3a0, 0x232)
double t_spell_slayer::get_value(t_combat_creature const& target, bool ranged) const
{
	t_battlefield&                   battlefield = m_battlefield;
	t_combat_creature_list::iterator iterator = battlefield.creatures_begin();
	t_combat_creature_list::iterator end = battlefield.creatures_end();
	double                           total_value = 0.0;
	double                           total_bonus = 0.0;
	int                              damage = (target.get_damage_low() + target.get_damage_high()) * (target.get_attacks(ranged) + 1)
	                                          * target.get_number() / 4;
	int                              new_damage = damage * 3 / 2;

	for (; iterator != end; ++iterator)
	{
		t_combat_creature* creature = *iterator;

		if (creature->belongs_to_defender() == target.get_controller())
			continue;
		if (creature->get_number() == 0)
			continue;
		if (creature->is_active(k_spell_sanctuary))
			continue;

		double value = creature->get_ai_value_per_hit() * creature->get_total_hits();

		total_value += value;
		if (!creature->is_giant())
			continue;

		int hits = creature->get_total_hits();
		int percentage = target.adjust_attack_damage(100, *creature, ranged, target.get_combat_movement(), k_wall_bonus_none);

		if (ranged)
		{
			int factor = battlefield.get_range_factor(target, *creature);

			if (factor == 0)
				continue;
			percentage /= factor;
		}

		int needed_damage = hits * 100 / percentage;

		if (needed_damage < damage)
			continue;

		double bonus;

		if (needed_damage < new_damage)
			bonus = needed_damage - damage;
		else
			bonus = new_damage - damage;
		total_bonus += bonus * value;
	}

	total_bonus *= target.get_offense(ranged) / total_value;
	if (!ranged)
		total_bonus *= target.get_ai_melee_reduction();
	return total_bonus;
}

VA(0x0061f5e0, 0x106)
double t_spell_slayer::get_value(t_combat_creature const& target) const
{
	if (target.is_incapacitated())
		return 0.0;
	if (target.is_active(k_spell_song_of_peace))
		return 0.0;
	if (!spellcasting_is_worthwhile(m_battlefield, m_caster->get_controller()))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;

	t_battlefield& battlefield = m_battlefield;
	double         value = get_value(target, false);

	if (battlefield.can_shoot(target))
	{
		double ranged_value = get_value(target, true);

		if (value < ranged_value)
			value = ranged_value;
	}
	return value;
}

VA(0x0061f6f0, 0x3f)
double t_spell_slayer::ai_weight(t_combat_creature const& target) const
{
	if (target.belongs_to_defender() != m_caster->get_controller())
		return 0.0;
	return get_value(target);
}

VA(0x0061f730, 0x41)
double t_spell_slayer::get_cancel_weight(t_combat_creature const& target) const
{
	double value = get_value(target);

	if (target.belongs_to_defender() == m_caster->get_controller())
		value = -value;
	return value;
}

namespace
{
// Protection from the spells and creatures of one town.
class t_spell_ward : public t_combat_spell_single_target
{
public:
	t_spell_ward(t_battlefield& battlefield, t_spell spell, t_town_type alignment)
		: t_combat_spell_single_target(battlefield, spell), m_alignment(alignment)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual double get_cancel_weight(t_combat_creature const& target) const;

protected:
	double get_spell_protection(t_combat_creature const& caster, t_combat_creature const& target) const;
	double get_spell_protection(t_combat_creature const& target) const;

	t_town_type m_alignment;
}; // SIZE(t_spell_ward, 0x40)

class t_ward_factory : public t_spell_factory_base
{
public:
	t_ward_factory(t_town_type alignment)
	{
		m_alignment = alignment;
	}

	virtual t_combat_spell* create(t_battlefield& battlefield, t_spell spell) const;

protected:
	t_town_type m_alignment;
};

class t_ward_registration : private t_combat_spell_registration_base
{
public:
	t_ward_registration(t_spell spell, t_town_type alignment) : m_factory(alignment)
	{
		register_spell(spell, &m_factory);
	}

private:
	t_ward_factory m_factory;
};

t_ward_registration const k_chaos_ward_registration(k_spell_protection_from_chaos, k_town_chaos);
t_ward_registration const k_death_ward_registration(k_spell_protection_from_death, k_town_death);
t_ward_registration const k_nature_ward_registration(k_spell_protection_from_nature, k_town_nature);
t_ward_registration const k_order_ward_registration(k_spell_protection_from_order, k_town_order);
}

VA(0x0061f840, 0x84)
t_combat_spell* t_ward_factory::create(t_battlefield& battlefield, t_spell spell) const
{
	return new t_spell_ward(battlefield, spell, m_alignment);
}

// How much of the enemy army belongs to the town, from 0 to 1.
VA(0x0061fa90, 0xed)
static double get_enemy_alignment_ratio(t_battlefield& battlefield, bool defender, t_town_type alignment)
{
	t_combat_creature_list::iterator iterator = battlefield.creatures_begin();
	t_combat_creature_list::iterator end = battlefield.creatures_end();
	double                           total = 0.0;
	double                           matching = 0.0;

	for (; iterator != end; ++iterator)
	{
		t_combat_creature* creature = *iterator;

		if (creature->get_number() == 0)
			continue;
		if (creature->belongs_to_defender() == defender)
			continue;

		double value = creature->get_ai_value_per_hit() * creature->get_total_hits();

		total += value;
		if (creature->get_alignment() != alignment)
			continue;
		matching += value;
	}
	if (total > 0.0)
		return matching / total;
	return 0.0;
}

VA(0x0061f990, 0xfe)
double t_spell_ward::ai_weight(t_combat_creature const& target) const
{
	if (target.belongs_to_defender() != m_caster->get_controller())
		return 0.0;
	if (!spellcasting_is_worthwhile(m_battlefield, m_caster->get_controller()))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;

	double value = target.get_defense_increase_ai_value(0.5, true) + target.get_defense_increase_ai_value(0.5, false);

	value *= get_enemy_alignment_ratio(m_battlefield, target.belongs_to_defender(), m_alignment);
	value += get_spell_protection(target);
	return value;
}

VA(0x0061fb80, 0xd7)
double t_spell_ward::get_cancel_weight(t_combat_creature const& target) const
{
	if (!spellcasting_is_worthwhile(m_battlefield, false) || !spellcasting_is_worthwhile(m_battlefield, true))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;

	double value = target.get_defense_decrease_ai_value(0.5, true) + target.get_defense_decrease_ai_value(0.5, false);

	value *= get_enemy_alignment_ratio(m_battlefield, target.belongs_to_defender(), m_alignment);
	value += get_spell_protection(target);
	if (target.belongs_to_defender() == m_caster->belongs_to_defender())
		value = -value;
	return value;
}

VA(0x0061fc60, 0x16e)
double t_spell_ward::get_spell_protection(t_combat_creature const& caster, t_combat_creature const& target) const
{
	double best_other_value = 0.0;
	double best_ward_value = 0.0;
	double target_value = target.get_ai_value_per_hit() * target.get_total_hits();
	double chance = (100 - target.get_magic_resistance(caster, k_spell_none)) * 0.01;

	for (t_spell spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
	{
		if (!caster.can_cast(spell))
			continue;

		double value = get_spell_protection_value(caster, target, spell, target_value, chance);

		if (get_spell_alignment(spell) == m_alignment)
		{
			if (best_ward_value < value)
				best_ward_value = value;
		}
		else
		{
			if (best_other_value < value)
				best_other_value = value;
		}
	}
	if (best_other_value > best_ward_value)
		return 0.0;
	// Retail bug: the other value is not above that of the ward here, so that its half is always
	// below it and the last line only ever gives 0.
	if (best_other_value * 0.5 < best_ward_value)
		return best_ward_value * 0.5;
	return best_ward_value - best_other_value;
}

VA(0x0061fdd0, 0xaa)
double t_spell_ward::get_spell_protection(t_combat_creature const& target) const
{
	t_battlefield&                   battlefield = m_battlefield;
	t_combat_creature_list::iterator iterator = battlefield.creatures_begin();
	t_combat_creature_list::iterator end = battlefield.creatures_end();
	double                           result = 0.0;

	for (; iterator != end; ++iterator)
	{
		t_combat_creature* creature = *iterator;

		if (creature->get_number() == 0)
			continue;
		if (creature->belongs_to_defender() == target.belongs_to_defender())
			continue;
		if (creature->get_spell_points() <= 0)
			continue;
		if (creature->has_ability(k_ability_ignore_wards))
			continue;

		double value = get_spell_protection(*creature, target);

		if (result < value)
			result = value;
	}
	return result;
}

namespace
{
class t_spell_vampiric_touch : public t_spell_blessing
{
public:
	t_spell_vampiric_touch(t_battlefield& battlefield, t_spell spell) : t_spell_blessing(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
}; // SIZE(t_spell_vampiric_touch, 0x3c)

t_combat_spell_registration<t_spell_vampiric_touch> const k_vampiric_touch_registration(k_spell_vampiric_touch);
}

VA(0x0061fea0, 0x292)
double t_spell_vampiric_touch::ai_weight(t_combat_creature const& target) const
{
	t_battlefield&          battlefield = m_battlefield;
	t_ai_combat_data_cache& cache = battlefield.get_data_cache();

	int losses = cache.get_approximate_losses(target);

	if (losses < 1)
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;

	double average = (target.get_damage_low() + target.get_damage_high()) * 0.5;
	double value = average * target.get_offense(false) * (target.get_attacks(false) + 1) * 0.5 * target.get_ai_melee_reduction()
	             * target.get_number();
	double new_value = value * 1.5;
	double own_value = target.get_ai_value_per_hit() * target.get_number() * target.get_hit_points();

	if (value < own_value)
		value = own_value;
	if (new_value < value)
		return 0.0;

	double                           result = new_value - value;
	t_combat_creature_list::iterator iterator = battlefield.creatures_begin();
	t_combat_creature_list::iterator end = battlefield.creatures_end();
	double                           total = 0.0;
	double                           living = 0.0;

	for (; iterator != end; ++iterator)
	{
		t_combat_creature* creature = *iterator;

		if (creature->get_number() == 0)
			continue;
		if (creature->belongs_to_defender() == target.belongs_to_defender())
			continue;

		double creature_value = creature->get_ai_value_per_hit() * creature->get_total_hits();

		total += creature_value;
		if (creature->has_ability(k_ability_death_protection) || !creature->is_living_creature())
			continue;
		living += creature_value;
	}
	if (total > 0.0)
		result = living / total * result;
	return result;
}
