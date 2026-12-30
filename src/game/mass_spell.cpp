#include "precompiled.h"

#include "mass_spell.h"

#include <vector>

#include "abstract_combat_ai_spell_action.h"
#include "ai_combat_data_cache.h"
#include "battlefield.h"
#include "can_cast.h"
#include "combat_ai.h"
#include "combat_creature.h"
#include "combat_creature_list.h"
#include "combat_side.h"
#include "combat_spell_registration.h"
#include "combat_spell_single_target.h"
#include "elements_of.h"
#include "enum_operators.h"
#include "external_string.h"
#include "format_string.h"
#include "handler.h"
#include "missile_type.h"
#include "replace_keywords.h"
#include "simple_dialog.h"
#include "spell_properties.h"

namespace
{
struct t_spell_pair
{
	t_spell mass_spell;
	t_spell spell;
};

DATA_AT(0x0098bf08)
t_spell_pair const k_mass_spells[] =
{
	{ k_spell_bloodfrenzy, k_spell_bloodlust },
	{ k_spell_divine_aura, k_spell_holy_armor },
	{ k_spell_divine_retribution, k_spell_holy_word },
	{ k_spell_greater_forgetfulness, k_spell_forgetfulness },
	{ k_spell_mass_bless, k_spell_bless },
	{ k_spell_mass_blur, k_spell_blur },
	{ k_spell_mass_cancellation, k_spell_cancellation },
	{ k_spell_mass_curse, k_spell_curse },
	{ k_spell_mass_dispel, k_spell_dispel },
	{ k_spell_mass_exorcism, k_spell_exorcism },
	{ k_spell_mass_first_strike, k_spell_first_strike },
	{ k_spell_mass_fortune, k_spell_fortune },
	{ k_spell_mass_haste, k_spell_nature_haste },
	{ k_spell_mass_healing, k_spell_heal },
	{ k_spell_mass_misfortune, k_spell_misfortune },
	{ k_spell_mass_precision, k_spell_precision },
	{ k_spell_mass_protection_from_chaos, k_spell_protection_from_chaos },
	{ k_spell_mass_protection_from_death, k_spell_protection_from_death },
	{ k_spell_mass_protection_from_nature, k_spell_protection_from_nature },
	{ k_spell_mass_protection_from_order, k_spell_protection_from_order },
	{ k_spell_mass_slayer, k_spell_slayer },
	{ k_spell_mass_slow, k_spell_order_slow },
	{ k_spell_mass_snake_strike, k_spell_snake_strike },
	{ k_spell_mass_sorrow, k_spell_sorrow },
	{ k_spell_mass_spiritual_fervor, k_spell_spiritual_fervor },
	{ k_spell_mass_weakness, k_spell_weakness }
};
int const k_mass_spell_count = ELEMENTS_OF(k_mass_spells);

class t_mass_spell_factory : public t_spell_factory_base
{
public:
	t_mass_spell_factory(t_spell spell)
	{
		m_spell = spell;
	}

	virtual t_combat_spell* create(t_battlefield& battlefield, t_spell spell) const;

protected:
	t_spell m_spell; // for a single target
}; // SIZE(t_mass_spell_factory, 0x8)

class t_mass_spell_register : private t_combat_spell_registration_base
{
public:
	t_mass_spell_register(t_spell_pair const* pairs, int count);

protected:
	std::vector<t_mass_spell_factory> m_factories;
};

t_mass_spell_register k_mass_registration(k_mass_spells, k_mass_spell_count);
}

VA(0x0078c740, 0xa7)
t_combat_spell* t_mass_spell_factory::create(t_battlefield& battlefield, t_spell spell) const
{
	return new t_mass_spell(battlefield, spell, m_spell);
}

VA(0x0078c7f0, 0x128)
t_mass_spell_register::t_mass_spell_register(t_spell_pair const* pairs, int count)
{
	int i;

	m_factories.reserve(count);
	for (i = 0; i < count; i++)
		m_factories.push_back(t_mass_spell_factory(pairs[i].spell));
	for (i = 0; i < count; i++)
		register_spell(pairs[i].mass_spell, &m_factories[i]);
}

VA(0x0078c920, 0x20)
t_mass_spell_base::t_mass_spell_base(t_battlefield& battlefield, t_spell spell) : t_combat_spell(battlefield, spell)
{
}

DATA_AT(0x00abe750)
t_external_string const k_text_no_effect("spell_no_effect.spells");

VA(0x0078cb00, 0x2a0)
bool t_mass_spell_base::begin_casting()
{
	t_combat_creature_list::iterator iterator = m_battlefield.creatures_begin();
	t_combat_creature_list::iterator end = m_battlefield.creatures_end();
	t_counted_ptr<t_combat_creature> target; // Dead in retail (never used): the game constructs and destroys it
	std::string                      reason; // Dead in retail (never used): the same

	for (; iterator != end; iterator++)
	{
		if (spell_can_affect(*m_caster, **iterator))
			break;
	}

	std::string text;

	if (iterator == end)
	{
		text = replace_keywords(k_text_no_effect, "%spell_name", get_spell_name(m_spell));
		ok_dialog(text);
		return false;
	}
	m_battlefield.begin_spell(NULL);
	return true;
}

void t_mass_spell_base::begin_remote_casting(t_combat_target_list const&)
{
	m_battlefield.begin_spell(NULL);
}

VA(0x0078cda0, 0xb2)
void t_mass_spell_base::initiate_remote_casting()
{
	net_send_spell(t_combat_target_list());
}

VA(0x0078ce60, 0x13e)
void t_mass_spell_base::execute(t_combat_creature&)
{
	t_counted_ptr<t_mass_spell_base> self = this; // the battlefield forgets the spell now

	pay_cost();
	m_battlefield.set_spell(NULL);

	std::string                      reason; // Dead in retail (never used): the game constructs and destroys it
	int                              power = m_caster->get_spell_power(m_spell);
	t_combat_creature_list::iterator iterator = m_battlefield.creatures_begin();
	t_combat_creature_list::iterator end = m_battlefield.creatures_end();

	for (; iterator != end; iterator++)
	{
		if (!spell_can_affect(*m_caster, **iterator))
			continue;
		cast_and_mirror(&**iterator, power);
	}
	m_battlefield.update_state();
}

VA(0x0078cfa0, 0x19)
bool t_mass_spell_base::spell_can_affect(t_combat_creature const& caster, t_combat_creature const& target) const
{
	return can_affect(caster, m_spell, target);
}

VA(0x0078cfc0, 0x388)
t_combat_spell::t_action_list t_mass_spell_base::generate_combat_ai_action_list(t_combat_ai&)
{
	t_action_list                    list;
	double                           weight = 0.0;
	double                           value = 0.0;
	t_combat_creature*               caster = get_caster();
	int                              power = caster->get_spell_power(m_spell); // Dead in retail (never read)
	t_battlefield&                   battlefield = m_battlefield;
	t_combat_creature_list::iterator iterator = battlefield.creatures_begin();
	t_combat_creature_list::iterator end = battlefield.creatures_end();
	bool                             defender = caster->get_controller();
	double                           side_weights[k_combat_side_count] = { 0.0, 0.0 };

	for (; iterator != end; iterator++)
	{
		t_combat_creature* target = *iterator;

		if (!spell_can_affect(*caster, *target))
			continue;

		value = ai_weight(*target);

		weight += value;
		side_weights[target->belongs_to_defender()] += value;
	}
	if (weight <= 0.0)
		return list;

	t_ai_combat_data_cache& cache = battlefield.get_data_cache();

	if (side_weights[defender] * cache.get_total_combat_value(!defender)
	    <= -side_weights[!defender] * cache.get_total_combat_value(defender))
		return list;
	list.push_back(new t_combat_ai_spell_action(m_battlefield, this, weight));
	return list;
}

t_mass_spell::t_mass_spell(t_battlefield& battlefield, t_spell spell, t_spell base_spell)
	: t_mass_spell_base(battlefield, spell)
{
	m_base_spell = base_spell;
	m_spell_for_one = create_combat_spell(battlefield, base_spell);
	m_spell_for_one->set_cast_spell(spell);
}

VA(0x0078d410, 0x10)
double t_mass_spell::ai_weight(t_combat_creature const& target) const
{
	return m_spell_for_one->ai_weight(target);
}

VA(0x0078d420, 0x10)
double t_mass_spell::get_cancel_weight(t_combat_creature const& target) const
{
	return m_spell_for_one->get_cancel_weight(target);
}

VA(0x0078d430, 0xa6)
bool t_mass_spell::cast_on(t_counted_ptr<t_combat_creature>, t_counted_ptr<t_combat_creature> target, int power, bool)
{
	m_spell_for_one->cast_and_mirror(target, power);
	return true;
}

VA(0x0078d4e0, 0x19)
bool t_mass_spell::spell_can_affect(t_combat_creature const& caster, t_combat_creature const& target) const
{
	return can_affect(caster, m_base_spell, target);
}

namespace
{
class t_divine_intervention : public t_mass_spell_base
{
public:
	t_divine_intervention(t_battlefield& battlefield, t_spell spell);

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual bool   cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power,
	                       bool mirrored);
	virtual double get_cancel_weight(t_combat_creature const& target) const;
}; // SIZE(t_divine_intervention, 0x38)

t_combat_spell_registration<t_divine_intervention> const k_divine_intervention_registration(k_spell_divine_intervention);
}

t_divine_intervention::t_divine_intervention(t_battlefield& battlefield, t_spell spell) : t_mass_spell_base(battlefield, spell)
{
}

VA(0x0078d5d0, 0x1c7)
bool t_divine_intervention::cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power,
                                    bool mirrored)
{
	t_combat_action_message message(*caster, get_action_text(mirrored), k_combat_action_message_priority_normal);

	m_battlefield.start_animation(*target, m_spell, message);
	for (t_spell spell = static_cast<t_spell>(0); spell < k_spell_count; enum_incr(spell))
	{
		if (target->is_active(spell) && is_curse(spell))
			target->clear_spell(spell, message);
	}
	if (target->get_wounds() > 0 || target->get_number() == 0)
	{
		if (target->get_hero() == NULL)
			target->heal(power);
		else
		{
			if (target->get_number() == 0)
				target->show_resurrection(message);
			target->resurrect(power, true);
		}
	}
	return true;
}

// Retail bug: with more power than needed only the wounds count. So the hit points of a dead hero
// count nothing, and what regeneration would heal anyway counts.
//
// The prediction of the combat leaves out the dead, so a dead hero keeps the losses that were
// predicted for it while it lived. If it was expected to live, the spell is worth nothing.
VA(0x0078d7a0, 0x21a)
double t_divine_intervention::ai_weight(t_combat_creature const& target) const
{
	t_battlefield&          battlefield = m_battlefield;
	t_ai_combat_data_cache& cache = battlefield.get_data_cache();
	int                     losses = cache.get_approximate_losses(target);

	if (losses < 1)
		return 0.0;

	int power = m_caster->get_spell_power(m_spell);
	int wounds = target.get_wounds();

	if (target.get_number() == 0)
		wounds += target.get_hit_points();
	else if (target.has_ability(k_ability_regeneration))
		wounds = 0;
	else if (target.is_active(k_spell_regeneration))
	{
		wounds -= target.get_effect_power(k_spell_regeneration);
		if (wounds < 0)
			wounds = 0;
	}
	if (power > wounds)
		power = target.get_wounds();

	int          healed = power;
	double       value = target.get_ai_value_per_hit() * healed;
	t_spell_list spells;

	for (t_spell spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
	{
		if (target.is_active(spell) && is_curse(spell))
			spells.push_back(spell);
	}
	return value + get_cancel_value(m_battlefield, target, spells);
}

double t_divine_intervention::get_cancel_weight(t_combat_creature const&) const
{
	return 0.0;
}

namespace
{
class t_mass_only_spell : public t_mass_spell_base
{
public:
	t_mass_only_spell(t_battlefield& battlefield, t_spell spell);

	virtual bool cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power,
	                     bool mirrored);
}; // SIZE(t_mass_only_spell, 0x38)
}

t_mass_only_spell::t_mass_only_spell(t_battlefield& battlefield, t_spell spell) : t_mass_spell_base(battlefield, spell)
{
}

VA(0x0078d9c0, 0x129)
bool t_mass_only_spell::cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power,
                                bool mirrored)
{
	t_combat_action_message message(*caster, get_action_text(mirrored), k_combat_action_message_priority_normal);

	return m_battlefield.cast_spell(*caster, *target, m_spell, message, power);
}

namespace
{
class t_spell_divine_protection : public t_mass_only_spell
{
public:
	t_spell_divine_protection(t_battlefield& battlefield, t_spell spell) : t_mass_only_spell(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual double get_cancel_weight(t_combat_creature const& target) const;
}; // SIZE(t_spell_divine_protection, 0x38)

t_combat_spell_registration<t_spell_divine_protection> const k_divine_protection_registration(k_spell_divine_protection);

class t_spell_sanctuary : public t_mass_only_spell
{
public:
	t_spell_sanctuary(t_battlefield& battlefield, t_spell spell) : t_mass_only_spell(battlefield, spell)
	{
	}

	virtual double        ai_weight(t_combat_creature const& target) const;
	virtual bool          begin_casting();
	virtual void          execute(t_combat_creature& caster);
	virtual t_action_list generate_combat_ai_action_list(t_combat_ai& ai);
	virtual double        get_cancel_weight(t_combat_creature const& target) const;
}; // SIZE(t_spell_sanctuary, 0x38)

t_combat_spell_registration<t_spell_sanctuary> const k_sanctuary_registration(k_spell_sanctuary);
}

static t_external_string const k_text_sanctuary_in_timeout("sanctuary_in_timeout.spells");

VA(0x0078dc40, 0x229)
bool t_spell_sanctuary::begin_casting()
{
	if (m_battlefield.is_sanctuary_blocked(m_caster->get_controller()))
	{
		ok_dialog(replace_keywords(k_text_sanctuary_in_timeout, "%spell_name", get_spell_name(m_spell)));
		return false;
	}
	return t_mass_spell_base::begin_casting();
}

VA(0x0078de70, 0x6f)
t_combat_spell::t_action_list t_spell_sanctuary::generate_combat_ai_action_list(t_combat_ai& ai)
{
	if (m_battlefield.is_sanctuary_blocked(ai.get_actor().get_controller()))
		return t_action_list();
	return t_mass_spell_base::generate_combat_ai_action_list(ai);
}

double t_spell_divine_protection::ai_weight(t_combat_creature const&) const
{
	return 0.0;
}

VA(0x0078dee0, 0x41)
double t_spell_divine_protection::get_cancel_weight(t_combat_creature const& target) const
{
	double value = ai_weight(target);

	if (target.belongs_to_defender() == m_caster->get_controller())
		value = -value;
	return value;
}

double t_spell_sanctuary::ai_weight(t_combat_creature const&) const
{
	return 0.0;
}

double t_spell_sanctuary::get_cancel_weight(t_combat_creature const& target) const
{
	double value = ai_weight(target);

	if (target.belongs_to_defender() == m_caster->get_controller())
		value = -value;
	return value;
}

VA(0x0078df30, 0x2d)
void t_spell_sanctuary::execute(t_combat_creature& caster)
{
	m_battlefield.sanctuary_cast(caster.get_controller());
	t_mass_spell_base::execute(caster);
}

namespace
{
// A spell that is good for one side and bad for the other.
class t_spell_affects_all : public t_mass_only_spell
{
public:
	t_spell_affects_all(t_battlefield& battlefield, t_spell spell) : t_mass_only_spell(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual double get_cancel_weight(t_combat_creature const& target) const;
	virtual double get_value(t_combat_creature const& target) const = 0; // for the creature
}; // SIZE(t_spell_affects_all, 0x38)

class t_spell_evil_hour : public t_spell_affects_all
{
public:
	t_spell_evil_hour(t_battlefield& battlefield, t_spell spell) : t_spell_affects_all(battlefield, spell)
	{
	}

	virtual double get_value(t_combat_creature const& target) const;
}; // SIZE(t_spell_evil_hour, 0x38)

t_combat_spell_registration<t_spell_evil_hour> const k_evil_hour_registration(k_spell_evil_hour);
}

// Evidence: the debug build multiplies with the chance only
// `if (is_curse(m_spell))`. The game has no test.
VA(0x0078df80, 0x64)
double t_spell_affects_all::ai_weight(t_combat_creature const& target) const
{
	double value = get_value(target);

	if (target.belongs_to_defender() != m_caster->get_controller())
		value = -value;
	value = m_caster->get_spell_chance(target, m_spell) * value * 0.01;
	return value;
}

VA(0x0078dff0, 0x41)
double t_spell_affects_all::get_cancel_weight(t_combat_creature const& target) const
{
	double value = get_value(target);

	if (target.belongs_to_defender() == m_caster->get_controller())
		value = -value;
	return value;
}

VA(0x0078e040, 0xd4)
double t_spell_evil_hour::get_value(t_combat_creature const& target) const
{
	double damage_change = (target.get_damage_low() + target.get_damage_high()) / 2.0 * 0.2;

	if (!spellcasting_is_worthwhile(m_battlefield, false) || !spellcasting_is_worthwhile(m_battlefield, true))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;

	double value = -target.get_damage_decrease_ai_value(damage_change);

	// Retail bug: the second one should be the defense against melee attacks. It is the function
	// for the damage, for which 0.25 is a quarter of a point.
	value -= target.get_defense_decrease_ai_value(0.25, true) + target.get_damage_decrease_ai_value(0.25, false);
	return value;
}

namespace
{
class t_spell_prayer : public t_spell_affects_all
{
public:
	t_spell_prayer(t_battlefield& battlefield, t_spell spell) : t_spell_affects_all(battlefield, spell)
	{
	}

	virtual double get_value(t_combat_creature const& target) const;
}; // SIZE(t_spell_prayer, 0x38)

t_combat_spell_registration<t_spell_prayer> const k_prayer_registration(k_spell_prayer);
}

VA(0x0078e140, 0xd2)
double t_spell_prayer::get_value(t_combat_creature const& target) const
{
	double damage_change = (target.get_damage_low() + target.get_damage_high()) / 2.0 * 0.25;

	if (!spellcasting_is_worthwhile(m_battlefield, false) || !spellcasting_is_worthwhile(m_battlefield, true))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;
	return target.get_damage_increase_ai_value(damage_change) + target.get_defense_increase_ai_value(0.25, true)
	       + target.get_defense_increase_ai_value(0.25, false);
}

namespace
{
class t_spell_plague : public t_mass_only_spell
{
public:
	t_spell_plague(t_battlefield& battlefield, t_spell spell) : t_mass_only_spell(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual bool   cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power,
	                       bool mirrored);
	virtual double get_cancel_weight(t_combat_creature const& target) const;
}; // SIZE(t_spell_plague, 0x38)

t_combat_spell_registration<t_spell_plague> const k_plague_registration(k_spell_plague);
}

VA(0x0078e240, 0xd5)
double t_spell_plague::ai_weight(t_combat_creature const& target) const
{
	int power = m_caster->get_spell_power(m_spell);

	if (!spellcasting_is_worthwhile(m_battlefield, m_caster->get_controller()))
		return 0.0;
	power = target.modify_spell_damage(m_caster, power, m_spell);
	power -= target.get_effect_power(m_spell);
	if (power <= 0)
		return 0.0;

	double value = get_poison_value(target, power);

	if (target.belongs_to_defender() == m_caster->get_controller())
		value = -value;
	return value;
}

VA(0x0078e320, 0x154)
bool t_spell_plague::cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power,
                             bool mirrored)
{
	t_combat_action_message message(*caster, get_action_text(mirrored), k_combat_action_message_priority_normal);
	int                     poison = target->modify_spell_damage(caster, power, m_spell);

	target->set_spell(m_spell, message, poison, k_spell_source_cast);
	m_battlefield.start_animation(*target, m_spell, message);
	return true;
}

double t_spell_plague::get_cancel_weight(t_combat_creature const& target) const
{
	double value = get_poison_value(target, target.get_effect_power(m_spell));

	if (target.belongs_to_defender() != m_caster->get_controller())
		value = -value;
	return value;
}

namespace
{
class t_spell_mana_flare : public t_mass_only_spell
{
public:
	t_spell_mana_flare(t_battlefield& battlefield, t_spell spell) : t_mass_only_spell(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual double get_cancel_weight(t_combat_creature const& target) const;
}; // SIZE(t_spell_mana_flare, 0x38)

int const k_mana_flare_cost_reduction = 2;

t_combat_spell_registration<t_spell_mana_flare> const k_mana_flare_registration(k_spell_mana_flare);
}

VA(0x0078e4a0, 0x1be)
double t_spell_mana_flare::ai_weight(t_combat_creature const& target) const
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

	if (cost < 2)
		return 0.0;

	int spell_points = target.get_spell_points();
	int turns = spell_points / cost;

	if (turns < 1)
		turns = 1;
	cost -= k_mana_flare_cost_reduction;
	if (cost < 1)
		cost = 1;

	int new_turns = spell_points / cost;

	if (turns > lifespan)
		turns = lifespan;
	if (new_turns > lifespan)
		new_turns = lifespan;
	if (new_turns <= turns)
		return 0.0;

	double value_per_hit = spellcasting_value - other_value;
	double value = target.get_total_hits() * value_per_hit;

	value = value * (new_turns - turns) / turns;
	if (target.belongs_to_defender() != m_caster->get_controller())
		value = -value;
	return value;
}

VA(0x0078e660, 0x1b4)
double t_spell_mana_flare::get_cancel_weight(t_combat_creature const& target) const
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

	int spell_points = target.get_spell_points();
	int turns = spell_points / cost;

	if (turns < 1)
		turns = 1;

	cost += k_mana_flare_cost_reduction;

	int new_turns = spell_points / cost;

	if (turns > lifespan)
		turns = lifespan;
	if (new_turns > lifespan)
		new_turns = lifespan;
	if (new_turns >= turns)
		return 0.0;

	double value_per_hit = spellcasting_value - other_value;
	double value = target.get_total_hits() * value_per_hit;

	value = value * (turns - new_turns) / turns;
	if (target.belongs_to_defender() == m_caster->get_controller())
		value = -value;
	return value;
}

namespace
{
// The game shows the spell as Necromancy Ward. Its keyword in the table is "sacred ground".
class t_spell_necromancy_ward : public t_mass_only_spell
{
public:
	t_spell_necromancy_ward(t_battlefield& battlefield, t_spell spell) : t_mass_only_spell(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual double get_cancel_weight(t_combat_creature const& target) const;

private:
	double get_spell_protection(t_combat_creature const& caster, t_combat_creature const& target) const;
}; // SIZE(t_spell_necromancy_ward, 0x38)

t_combat_spell_registration<t_spell_necromancy_ward> const k_necromancy_ward_registration(k_spell_sacred_ground);
}

VA(0x0078e840, 0xe2)
double t_spell_necromancy_ward::get_spell_protection(t_combat_creature const& caster, t_combat_creature const& target) const
{
	double other_value = 0.0;
	double necromancy_value = 0.0;
	double target_value = target.get_ai_value_per_hit() * target.get_total_hits(); // Dead in retail (never read)

	for (t_spell spell = static_cast<t_spell>(0); spell < k_spell_count; enum_incr(spell))
	{
		if (!caster.can_cast(spell))
			continue;

		double value = caster.get_ai_estimated_value(spell);

		if (spell != k_spell_raise_skeletons && spell != k_spell_raise_ghost && spell != k_spell_raise_vampires
		    && spell != k_spell_animate_dead && spell != k_spell_death_call)
		{
			if (other_value < value)
				other_value = value;
		}
		else
		{
			if (necromancy_value < value)
				necromancy_value = value;
		}
	}
	if (other_value > necromancy_value)
		return 0.0;
	return necromancy_value - other_value;
}

VA(0x0078e930, 0x24a)
double t_spell_necromancy_ward::ai_weight(t_combat_creature const& target) const
{
	if (target.get_salvageable_bodies() == 0)
		return 0.0;
	if (!spellcasting_is_worthwhile(m_battlefield, false) || !spellcasting_is_worthwhile(m_battlefield, true))
		return 0.0;
	if (get_approximate_battle_length(m_battlefield) < 2)
		return 0.0;

	t_battlefield&                   battlefield = m_battlefield;
	t_combat_creature_list::iterator iterator = battlefield.creatures_begin();
	t_combat_creature_list::iterator end = battlefield.creatures_end();
	double                           friendly_value = 0.0;
	double                           enemy_value = 0.0;
	double                           maximum = target.get_ai_value_per_hit() * target.get_salvageable_bodies()
	                                            * target.get_hit_points();

	for (; iterator != end; ++iterator)
	{
		t_combat_creature const& creature = **iterator;

		if (creature.get_number() == 0)
			continue;
		if (creature.get_spell_points() <= 0)
			continue;
		if (!creature.can_cast(k_spell_raise_skeletons) && !creature.can_cast(k_spell_raise_ghost)
		    && !creature.can_cast(k_spell_raise_vampires) && !creature.can_cast(k_spell_animate_dead)
		    && !creature.can_cast(k_spell_death_call))
			continue;

		double value = get_spell_protection(creature, target);

		if (value > maximum)
			value = maximum;
		if (creature.belongs_to_defender() == m_caster->get_controller())
		{
			if (friendly_value < value)
				friendly_value = value;
		}
		else
		{
			if (enemy_value < value)
				enemy_value = value;
		}
	}
	return enemy_value - friendly_value;
}

VA(0x0078eb80, 0xf)
double t_spell_necromancy_ward::get_cancel_weight(t_combat_creature const& target) const
{
	return -ai_weight(target);
}

namespace
{
class t_life_drain : public t_mass_spell_base
{
public:
	t_life_drain(t_battlefield& battlefield, t_spell spell);

	virtual bool   cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power,
	                       bool mirrored);
	virtual double get_cancel_weight(t_combat_creature const& target) const;
	virtual int    get_value(t_combat_creature* target) const;

protected:
	void receive_life(t_counted_ptr<t_combat_creature> attacker, t_map_point_2d position, t_combat_action_message message);

	int m_life; // hits for the caster that are on the way
}; // SIZE(t_life_drain, 0x3c)

t_combat_spell_registration<t_life_drain> const k_life_drain_registration(k_spell_life_drain);
}

t_life_drain::t_life_drain(t_battlefield& battlefield, t_spell spell) : t_mass_spell_base(battlefield, spell)
{
	m_life = 0;
}

VA(0x0078ec60, 0x2e5)
bool t_life_drain::cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power,
                           bool mirrored)
{
	int damage = target->modify_spell_damage(caster, power, m_spell);

	if (damage == 0)
		return false;

	t_handler_2<t_counted_ptr<t_combat_creature>, t_map_point_2d> handler;
	t_combat_action_message message(*caster, get_action_text(mirrored), k_combat_action_message_priority_normal);

	damage = target->add_damage(damage, caster, false, false, message);
	target->check_flinch(message);
	target->apply_damage(true);

	damage /= 2;
	handler = add_3rd_argument(bound_handler(*this, &t_life_drain::receive_life), message);
	m_life += damage;
	m_battlefield.launch_missile(k_missile_life_force, *target, target->get_body_center(), caster->get_body_center(), handler,
	                             message);
	m_battlefield.set_spell(this);
	return true;
}

// Dead in retail (never called).
VA(0x0078ef50, 0x8)
int t_life_drain::get_value(t_combat_creature*) const
{
	return 10;
}

double t_life_drain::get_cancel_weight(t_combat_creature const&) const
{
	return 0.0;
}

VA(0x0078ef60, 0x189)
void t_life_drain::receive_life(t_counted_ptr<t_combat_creature>, t_map_point_2d, t_combat_action_message message)
{
	t_battlefield& battlefield = m_battlefield;

	int rest = 0;

	if (m_life > 0)
	{
		rest = m_life - m_caster->heal(m_life);

		if (rest > 0)
			m_caster->set_spell(m_spell, message, rest, k_spell_source_cast);
		battlefield.add_text(*m_caster, format_string("+%i", m_life), m_caster->get_message_color(), k_message_icon_heal);
		m_life = 0;
	}
	battlefield.update_state();
}
