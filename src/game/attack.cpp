#include "precompiled.h"

#include "attack.h"

#include "battlefield.h"
#include "can_cast.h"
#include "check_artifact_influence.h"
#include "combat_action_message.h"
#include "combat_creature.h"
#include "combat_spell.h"
#include "combat_spell_registration.h"
#include "creature_stack.h"
#include "damage_type.h"
#include "delay_effect.h"
#include "elements_of.h"
#include "external_string.h"
#include "function_handler.h"
#include "get_artifact_damage_modifier.h"
#include "handler.h"
#include "magic_mirror.h"
#include "replace_keywords.h"
#include "spell_properties.h"
#include "stoning_animation.h"

t_external_string const k_combat_action_cause_effect("combat_action.cause_effect");
static t_external_string const k_combat_action_devour("combat_action.devour");
static t_external_string const k_combat_action_freeze_enemy("combat_action.freeze_enemy");

static std::string get_effect_text(t_spell spell)
{
	return replace_keywords(k_combat_action_cause_effect, "%spell", get_short_spell_name(spell));
}

namespace
{
	// The creatures are eaten when the animation is over.
	class t_devour_end : public t_handler_base_1<t_window*>
	{
	public:
		t_devour_end(t_battlefield& battlefield, t_combat_creature& creature, i32 count, t_combat_action_message const& message);

		virtual void operator()(t_window* window);

	private:
		t_battlefield&          m_battlefield;
		t_combat_creature&      m_creature;
		t_combat_action_message m_message;
		i32                     m_count;
	};

	t_devour_end::t_devour_end(t_battlefield& battlefield, t_combat_creature& creature, i32 count,
                            t_combat_action_message const& message)
		: m_battlefield(battlefield), m_creature(creature), m_message(message), m_count(count)
	{
	}

	void t_devour_end::operator()(t_window* window)
	{
		if (m_count > m_creature.get_number())
			m_count = m_creature.get_number();
		m_creature.kill_permanently(m_count, m_message);
		m_battlefield.end_spell(window, m_creature);
	}

	class t_devour : public t_handler_base
	{
	public:
		t_devour(t_battlefield& battlefield, t_combat_creature& attacker, t_combat_creature& target, i32 count);

		virtual void operator()();

	private:
		t_combat_creature& m_attacker;
		t_battlefield&     m_battlefield;
		t_combat_creature& m_target;
		i32                m_count;
	};

	t_devour::t_devour(t_battlefield& battlefield, t_combat_creature& attacker, t_combat_creature& target, i32 count)
		: m_attacker(attacker), m_battlefield(battlefield), m_target(target), m_count(count)
	{
	}

	void t_devour::operator()()
	{
		t_combat_action_message message(m_attacker, k_combat_action_devour, k_combat_action_message_priority_normal);
		t_handler_1<t_window*>  handler = new t_devour_end(m_battlefield, m_target, m_count, message);

		m_battlefield.start_animation(m_target, k_spell_devour, handler, message);
	}

	// The damage that a creature takes from Fire Shield, Retribution, Fire Aura or the fire of a
	// hero's weapon.
	class t_fire_shield : public t_delayed_effect
	{
	public:
		t_fire_shield(t_battlefield& battlefield, t_combat_creature* target, t_combat_creature* source, i32 damage, t_spell spell);

		virtual void execute(t_window* window);
		virtual void operator()();

	private:
		t_counted_ptr<t_combat_creature> m_target;
		t_battlefield&                   m_battlefield;
		t_counted_ptr<t_combat_creature> m_source;
		i32                              m_damage;
		t_spell                          m_spell;
	};

	t_fire_shield::t_fire_shield(t_battlefield& battlefield, t_combat_creature* target, t_combat_creature* source, i32 damage,
                              t_spell spell)
		: m_battlefield(battlefield)
	{
		m_target = target;
		m_source = source;
		m_damage = damage;
		m_spell = spell;
	}

	void t_fire_shield::execute(t_window* window)
	{
		t_combat_action_message message(*m_source, get_short_spell_name(m_spell), k_combat_action_message_priority_normal);

		m_target->add_damage(m_damage, m_source, false, false, message);
		m_target->check_flinch(message);
		m_target->apply_damage(m_battlefield, true);
		m_battlefield.end_spell(window, *m_source);
	}

	void t_fire_shield::operator()()
	{
		if (m_target->get_number() == 0)
			return;

		t_handler_1<t_window*>  handler;
		t_combat_action_message message(*m_source, get_short_spell_name(m_spell), k_combat_action_message_priority_normal);

		handler = new t_delay_effect(this);
		m_battlefield.start_animation(*m_source, m_spell, handler, message);
	}
}

static void start_freeze(t_counted_ptr<t_combat_creature> attacker, t_counted_ptr<t_combat_creature> target)
{
	if (target->get_number() > 0)
	{
		t_combat_action_message message(*attacker, k_combat_action_freeze_enemy, k_combat_action_message_priority_normal);

		target->set_spell(k_spell_frozen, message, 0, k_spell_source_cast);

		t_counted_ptr<t_freeze_animation> animation = new t_freeze_animation(*target);

		animation->display_action_message(message);
		target->set_animation(animation);
	}
}

// Three of ten attacks freeze the target.
static void check_freeze(t_battlefield& battlefield, t_counted_ptr<t_combat_creature> attacker,
                         t_counted_ptr<t_combat_creature> target)
{
	if (!attacker->has_ability(k_ability_freeze))
		return;
	if (!can_affect(k_spell_frozen, *target))
		return;
	if (battlefield.get_random()(100, target->get_battlefield_id(), attacker->get_battlefield_id(), k_combat_random_freeze) >= 30)
		return;
	if (!battlefield.check_resistance(*attacker, *target, k_spell_frozen))
		return;

	t_handler handler;

	handler = add_argument(add_1st_argument(function_2_handler(start_freeze), attacker), target);
	battlefield.add_action(handler, true);
}

t_attack::t_attack(t_battlefield& battlefield, t_combat_creature* attacker, t_abstract_combat_object* target, bool is_ranged,
                   i32 damage)
	: m_battlefield(&battlefield)
{
	m_attacker = attacker;
	m_target = target;
	m_damage = damage;
	m_is_ranged = is_ranged;
	m_attacker_count = attacker->get_number();
}

// Casts one of the curses that the target does not have yet.
//
// Retail bug: the text of the evil eye names Magic Leech, which is not here. That of the ability
// says Chaos or Death, but Cowardice and Forgetfulness are spells of Order.
void t_attack::check_random_curse()
{
	if (!m_attacker->has_ability(k_ability_random_curse))
		return;

	t_combat_creature* target = dynamic_cast<t_combat_creature*>(m_target.get());

	if (target == NULL)
		return;

	std::list<t_spell> candidates;
	i32                count = 0;
	i32                i;
	t_spell            curses[] = {k_spell_misfortune, k_spell_cancellation, k_spell_curse,
	                               k_spell_ray_of_suffering, k_spell_slow, k_spell_sorrow,
	                               k_spell_weakness, k_spell_cowardice, k_spell_forgetfulness};

	for (i = 0; i < ELEMENTS_OF(curses); i++)
	{
		if (!can_affect(*m_attacker, curses[i], *target))
			continue;
		if (target->is_active(curses[i]))
			continue;
		candidates.push_back(curses[i]);
		count++;
	}
	if (candidates.empty())
		return;

	std::list<t_spell>::iterator spell;
	i32                          choice
		= m_battlefield->get_random()(count, target->get_battlefield_id(), m_attacker->get_battlefield_id(), k_combat_random_curse);

	for (spell = candidates.begin(); spell != candidates.end(); spell++)
	{
		if (--choice < 0)
			break;
	}
	cast_and_mirror(m_attacker, target, *spell, "");
}

static t_external_string const k_combat_action_stone_gaze("combat_action.stone_gaze");

static void start_stone_gaze(t_counted_ptr<t_combat_creature> attacker, t_counted_ptr<t_combat_creature> target, i32 count)
{
	if (count > target->get_number())
		count = target->get_number();
	if (count > 0)
	{
		t_combat_action_message            message(*attacker, k_combat_action_stone_gaze, k_combat_action_message_priority_normal);
		t_counted_ptr<t_stoning_animation> animation = new t_stoning_animation(*target, count);
		t_battlefield&                     battlefield = target->get_battlefield();

		battlefield.start_animation(*target, k_spell_stone_gaze, message);
		animation->display_action_message(message);
		target->set_animation(animation);
	}
}

i32 const k_max_attacker_rolls = 100; // of more attackers only so many are tried, and the result is multiplied

// Each attacker turns one creature into stone with some chance.
void t_attack::check_stone_gaze()
{
	if (!m_attacker->has_ability(k_ability_stone_gaze))
		return;

	t_combat_creature* target = dynamic_cast<t_combat_creature*>(m_target.get());

	if (target == NULL)
		return;

	i32 count = 0;
	i32 chance = m_attacker->get_stoning_chance(*target); // of 1000
	i32 i;

	if (m_attacker_count * chance < 500) // less than half a creature can be expected
		return;
	if (m_attacker_count > k_max_attacker_rolls)
	{
		for (i = 0; i < k_max_attacker_rolls; i++)
		{
			if (m_battlefield->get_random()(1000, target->get_battlefield_id(), m_attacker->get_battlefield_id(),
			                                  k_combat_random_stone_gaze)
       < chance)
				count++;
		}
		count = count * m_attacker_count / k_max_attacker_rolls;
	}
	else
	{
		for (i = 0; i < m_attacker_count; i++)
		{
			if (m_battlefield->get_random()(1000, target->get_battlefield_id(), m_attacker->get_battlefield_id(),
			                                  k_combat_random_stone_gaze)
       < chance)
				count++;
		}
	}
	if (count == 0)
		return;

	t_handler                        handler;
	t_counted_ptr<t_combat_creature> target_ptr = target;

	handler = add_argument(add_1st_argument(add_1st_argument(function_3_handler(start_stone_gaze), m_attacker), target_ptr), count);
	m_battlefield->add_action(handler, true);
}

// The lightning and the fire of a hero's weapon.
static void check_magic_damage(t_battlefield& battlefield, t_combat_creature* attacker, t_combat_creature* target, bool is_ranged)
{
	t_hero const* hero = attacker->get_hero();

	if (hero == NULL)
		return;

	std::vector<i32> damage;

	if (get_artifact_damage(*hero, is_ranged, damage) == 0)
		return;
	if (damage[k_damage_lightning] > 0 && can_affect(k_spell_lightning, *target))
	{
		t_counted_ptr<t_combat_spell> spell;

		spell = create_combat_spell(battlefield, k_spell_lightning);
		spell->cast_and_mirror(target, damage[k_damage_lightning]);
	}
	if (damage[k_damage_fire] > 0 && can_affect(k_spell_fire_aura_effect, *target))
	{
		i32 fire_damage = target->modify_spell_damage(NULL, damage[k_damage_fire], k_spell_fire_aura_effect);

		battlefield.add_action(new t_fire_shield(battlefield, target, attacker, fire_damage, k_spell_firebreathing), true);
	}
}

// Applies the damage and then all that an attack does besides. A stunning attack works with the
// share of the hit points that it takes away, in percent, less 5. Three of ten attacks blind or
// hypnotize. One of ten attackers devours a creature, but no more than a tenth of them together.
//
// Retail bug: the damage of a fire shield is halved when the owner of the shield is protected from
// Chaos, not when the attacker is, who gets it. So a Titan that strikes an Efreet takes all of it.
void t_attack::resolve()
{
	t_combat_creature* target = dynamic_cast<t_combat_creature*>(m_target.get());

	if (target != NULL && m_attacker->is_active(k_spell_poison_attack) && can_affect(*m_attacker, k_spell_poison, *target))
	{
		i32 damage = m_attacker->get_effect_power(k_spell_poison_attack);

		if (target->has_ability(k_ability_death_protection))
			damage >>= 1;
		target->add_poison(damage, *m_attacker);
	}
	if (!m_is_ranged && target != NULL)
	{
		if (target->has_ability(k_ability_fire_shield) && can_affect(k_spell_fire_shield, *m_attacker))
		{
			i32 damage = (m_damage + 3) >> 2;

#if HOMM4_FIX_BUGS
			if (m_attacker->has_ability(k_ability_chaos_protection))
#else
			if (target->has_ability(k_ability_chaos_protection))
#endif
				damage = (damage + 1) >> 1;
			m_battlefield->add_action(new t_fire_shield(*m_battlefield, m_attacker, target, damage, k_spell_fire_shield), true);
		}
		if (target->is_active(k_spell_holy_retribution) && can_affect(k_spell_holy_retribution, *m_attacker))
		{
			i32 damage = target->get_effect_power(k_spell_holy_retribution);

			damage = m_attacker->modify_spell_damage(NULL, damage, k_spell_holy_retribution);
			if (damage > 0)
				m_battlefield->add_action(new t_fire_shield(*m_battlefield, m_attacker, target, damage, k_spell_holy_retribution),
                              true);
		}
	}

	t_attackable_object* object = m_target->get_attackable_object();

	object->apply_damage(*m_battlefield, true);
	if (!object->is_alive())
		return;
	check_random_curse();
	check_stone_gaze();
	if (target != NULL)
	{
		if (m_attacker->has_ability(k_ability_weakness) && target->is_living_creature())
			cast_and_mirror(m_attacker, target, k_spell_weakness, "");
		check_artifact_spell_attack(*m_attacker, *target, m_is_ranged);
		check_magic_damage(*m_battlefield, m_attacker, target, m_is_ranged);
		if (target->is_living_creature()
      && ((m_attacker->has_ability(k_ability_stunning) && !m_is_ranged)
          || (m_attacker->has_ability(k_ability_ranged_stun) && m_is_ranged)))
		{
			i32  hits = target->get_total_hits() + m_damage;
			i32 attacker_id = m_attacker->get_battlefield_id();
			i32 target_id = target->get_battlefield_id();

			if (m_battlefield->get_random()(100, target_id, attacker_id, k_combat_random_stun) < m_damage * 100 / hits - 5)
			{
				t_combat_action_message message(*m_attacker, get_effect_text(k_spell_stun), k_combat_action_message_priority_normal);

				m_battlefield->start_animation(*target, k_spell_stun, message);
				target->set_spell(k_spell_stun, message, 0, k_spell_source_cast);
			}
		}
	}
	if (!m_is_ranged && target != NULL)
	{
		if (m_attacker->has_ability(k_ability_aging))
			cast_and_mirror(m_attacker, target, k_spell_aging, "");
		if (m_attacker->has_ability(k_ability_blinding))
		{
			i32 attacker_id = m_attacker->get_battlefield_id();
			i32 target_id = target->get_battlefield_id();

			if (m_battlefield->get_random()(100, target_id, attacker_id, k_combat_random_blinding) < 30)
				cast_and_mirror(m_attacker, target, k_spell_blind, "");
		}
		if (m_attacker->has_ability(k_ability_curse))
			cast_and_mirror(m_attacker, target, k_spell_curse, "");
		check_freeze(*m_battlefield, m_attacker, target);
		if (m_attacker->has_ability(k_ability_devouring))
		{
			i32 count = 0;
			i32 i;

			if (m_attacker_count > k_max_attacker_rolls)
			{
				for (i = 0; i < k_max_attacker_rolls; i++)
				{
					i32 attacker_id = m_attacker->get_battlefield_id();
					i32 target_id = target->get_battlefield_id();

					if (m_battlefield->get_random()(10, target_id, attacker_id, k_combat_random_devouring) == 0)
						count++;
				}
				count = count * m_attacker_count / k_max_attacker_rolls;
			}
			else
			{
				for (i = 0; i < m_attacker_count; i++)
				{
					i32 attacker_id = m_attacker->get_battlefield_id();
					i32 target_id = target->get_battlefield_id();

					if (m_battlefield->get_random()(10, target_id, attacker_id, k_combat_random_devouring) == 0)
						count++;
				}
			}
			if (count > (m_attacker_count + 9) / 10)
				count = (m_attacker_count + 9) / 10;
			if (count > 0)
				m_battlefield->add_action(new t_devour(*m_battlefield, *m_attacker, *target, count), true);
		}
		if (m_attacker->has_ability(k_ability_hypnotize)
      && m_battlefield->get_random()(10, target->get_battlefield_id(), m_attacker->get_battlefield_id(),
		                                         k_combat_random_hypnotize) < 3
      && m_battlefield->check_resistance(*m_attacker, *target, k_spell_short_hypnotism))
		{
			t_combat_action_message message(*m_attacker, get_effect_text(k_spell_short_hypnotism), k_combat_action_message_priority_normal);

			target->set_spell(k_spell_short_hypnotism, message, 0, k_spell_source_cast);
			m_battlefield->start_animation(*target, k_spell_short_hypnotism, message);
		}
		if (m_attacker->has_ability(k_ability_binding) && m_attacker->get_number() > 0
      && !target->has_ability(k_ability_insubstantial))
		{
			t_combat_action_message message(*m_attacker,
                                   replace_keywords(k_combat_action_cause_effect, "%spell", get_short_spell_name(k_spell_binding)),
                                   k_combat_action_message_priority_normal);

			m_attacker->set_binding(*target, message);
		}
		if (m_attacker->has_ability(k_ability_lightning) && can_affect(k_spell_lightning, *target))
		{
			i32                           damage = m_attacker_count * 30; // the thunderbird's
			t_counted_ptr<t_combat_spell> spell;

			spell = create_combat_spell(*m_battlefield, k_spell_lightning);
			spell->cast_and_mirror(target, damage);
		}
		if (m_attacker->is_active(k_spell_firebreathing) && can_affect(k_spell_fire_aura_effect, *target))
		{
			i32 damage = m_attacker->get_effect_power(k_spell_firebreathing);

			damage = target->modify_spell_damage(NULL, damage, k_spell_fire_aura_effect);
			m_battlefield->add_action(new t_fire_shield(*m_battlefield, target, m_attacker, damage, k_spell_firebreathing), true);
		}
	}
}

namespace
{
	class t_vampirism : public t_handler_base_1<t_window*>
	{
	public:
		t_vampirism(t_battlefield& battlefield, t_combat_creature& creature, i32 hits)
			: m_battlefield(battlefield), m_creature(creature), m_hits(hits)
		{
		}

		virtual void operator()(t_window* window);

	private:
		t_battlefield&     m_battlefield;
		t_combat_creature& m_creature;
		i32                m_hits;
	};

	void t_vampirism::operator()(t_window* window)
	{
		m_creature.resurrect(m_hits, true);
		m_battlefield.end_spell(window, m_creature);
	}
}

static t_external_string const k_combat_action_vampirism("combat_action.vampirism");

// Half of the damage heals the attacker and brings its dead back to life, a quarter if the target
// is protected from death.
void t_attack::check_vampirism()
{
	if (m_attacker->get_number() == 0)
		return;
	if (m_is_ranged)
		return;

	t_combat_creature* target = dynamic_cast<t_combat_creature*>(m_target.get());
	t_battlefield&     battlefield = *m_battlefield;

	if (target == NULL || !target->is_living_creature())
		return;
	if (!m_attacker->has_ability(k_ability_vampire) && !m_attacker->is_active(k_spell_vampiric_touch))
		return;
	if (m_attacker->get_wounds() == 0 && m_attacker->get_number() >= m_attacker->get_creature_stack()->get_number())
		return;

	i32 hits = (m_damage + 1) >> 1;

	if (target->has_ability(k_ability_death_protection))
		hits = (hits + 1) >> 1;
	if (m_attacker->has_ability(k_ability_vampire))
	{
		m_attacker->resurrect(hits, true);
		return;
	}

	t_handler_1<t_window*>  handler;
	t_combat_action_message message(*m_attacker, k_combat_action_vampirism, k_combat_action_message_priority_normal);

	handler = new t_vampirism(*m_battlefield, *m_attacker, hits);
	battlefield.start_animation(*m_attacker, k_spell_vampirism, handler, message);
}
