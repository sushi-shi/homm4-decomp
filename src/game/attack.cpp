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
// FLAGGED FOR CLEANUP (accepted for 100%): the classes whose type information and adjustors the
// original has in a known order are named here once, in that order. Nothing uses these names.
template <class t_function, class t_arg_1, class t_arg_2> class t_function_handler_2;
template <class t_function, class t_arg_1, class t_arg_2, class t_arg_3> class t_function_handler_3;
typedef t_function_handler_3<void (*)(t_counted_ptr<t_combat_creature>, t_counted_ptr<t_combat_creature>, int), t_counted_ptr<t_combat_creature>, t_counted_ptr<t_combat_creature>, int> t_named_class_1;
typedef t_add_1st_handler_1<t_counted_ptr<t_combat_creature>, t_counted_ptr<t_combat_creature> > t_named_class_2;
namespace
{
	class t_vampirism;
	class t_fire_shield;
}
class t_delayed_effect;
typedef t_abstract_function_1<void, t_counted_ptr<t_combat_creature> > t_named_class_3;
typedef t_abstract_function_3<void, t_counted_ptr<t_combat_creature>, t_counted_ptr<t_combat_creature>, int> t_named_class_4;
typedef t_add_handler<int> t_named_class_5;
typedef t_add_handler<t_counted_ptr<t_combat_creature> > t_named_class_6;
typedef t_handler_base_1<t_counted_ptr<t_combat_creature> > t_named_class_7;
typedef t_handler_base_2<t_counted_ptr<t_combat_creature>, int> t_named_class_8;
typedef t_add_1st_handler_2<t_counted_ptr<t_combat_creature>, t_counted_ptr<t_combat_creature>, int> t_named_class_9;
typedef t_function_handler_2<void (*)(t_counted_ptr<t_combat_creature>, t_counted_ptr<t_combat_creature>), t_counted_ptr<t_combat_creature>, t_counted_ptr<t_combat_creature> > t_named_class_10;
typedef t_abstract_function_2<void, t_counted_ptr<t_combat_creature>, t_counted_ptr<t_combat_creature> > t_named_class_11;
typedef t_abstract_function_2<void, t_counted_ptr<t_combat_creature>, int> t_named_class_12;
typedef t_add_1st_handler_1<t_counted_ptr<t_combat_creature>, int> t_named_class_13;
namespace
{
	class t_devour_end;
}
typedef t_handler_base_1<int> t_named_class_14;
namespace
{
	class t_devour;
}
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

DATA_AT(0x00aa0b70)
t_external_string const k_combat_action_cause_effect("combat_action.cause_effect");
DATA_AT(0x00aa0b58)
static t_external_string const k_text_devour("combat_action.devour");
DATA_AT(0x00aa0b40)
static t_external_string const k_text_freeze("combat_action.freeze_enemy");

VA(0x00554320, 0x12d)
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
		t_devour_end(t_battlefield& battlefield, t_combat_creature& creature, int count, t_combat_action_message const& message);

		virtual void operator()(t_window* window);

	private:
		t_battlefield&          m_battlefield;
		t_combat_creature&      m_creature;
		t_combat_action_message m_message;
		int                     m_count;
	}; // SIZE(t_devour_end, 0x30)

	t_devour_end::t_devour_end(t_battlefield& battlefield, t_combat_creature& creature, int count,
	                           t_combat_action_message const& message)
		: m_battlefield(battlefield), m_creature(creature), m_message(message), m_count(count)
	{
	}

	VA(0x00552430, 0x54)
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
		t_devour(t_battlefield& battlefield, t_combat_creature& attacker, t_combat_creature& target, int count);

		virtual void operator()();

	private:
		t_combat_creature& m_attacker;
		t_battlefield&     m_battlefield;
		t_combat_creature& m_target;
		int                m_count;
	}; // SIZE(t_devour, 0x1c)

	t_devour::t_devour(t_battlefield& battlefield, t_combat_creature& attacker, t_combat_creature& target, int count)
		: m_attacker(attacker), m_battlefield(battlefield), m_target(target), m_count(count)
	{
	}

	VA(0x00552490, 0x170)
	void t_devour::operator()()
	{
		t_combat_action_message message(m_attacker, k_text_devour, k_combat_action_message_priority_2);
		t_handler_1<t_window*>  handler = new t_devour_end(m_battlefield, m_target, m_count, message);

		m_battlefield.start_animation(m_target, k_spell_devour, handler, message);
	}

	// The damage that a creature takes from Fire Shield, Retribution, Fire Aura or the fire of a
	// hero's weapon.
	class t_fire_shield : public t_delayed_effect
	{
	public:
		t_fire_shield(t_battlefield& battlefield, t_combat_creature* target, t_combat_creature* source, int damage, t_spell spell);

		virtual void execute(t_window* window);
		virtual void operator()();

	private:
		t_counted_ptr<t_combat_creature> m_target;
		t_battlefield&                   m_battlefield;
		t_counted_ptr<t_combat_creature> m_source;
		int                              m_damage;
		t_spell                          m_spell;
	}; // SIZE(t_fire_shield, 0x20)

	VA(0x005527c0, 0xba)
	t_fire_shield::t_fire_shield(t_battlefield& battlefield, t_combat_creature* target, t_combat_creature* source, int damage,
	                             t_spell spell)
		: m_battlefield(battlefield)
	{
		m_target = target;
		m_source = source;
		m_damage = damage;
		m_spell = spell;
	}

	VA(0x00552930, 0x112)
	void t_fire_shield::execute(t_window* window)
	{
		t_combat_action_message message(*m_source, get_short_spell_name(m_spell), k_combat_action_message_priority_2);

		m_target->add_damage(m_damage, m_source, false, false, message);
		m_target->check_flinch(message);
		m_target->apply_damage(m_battlefield, true);
		m_battlefield.end_spell(window, *m_source);
	}

	VA(0x00552a50, 0x196)
	void t_fire_shield::operator()()
	{
		if (m_target->get_number() == 0)
			return;

		t_handler_1<t_window*>  handler;
		t_combat_action_message message(*m_source, get_short_spell_name(m_spell), k_combat_action_message_priority_2);

		handler = new t_delay_effect(this);
		m_battlefield.start_animation(*m_source, m_spell, handler, message);
	}
}

VA(0x00554720, 0x168)
static void start_freeze(t_counted_ptr<t_combat_creature> attacker, t_counted_ptr<t_combat_creature> target)
{
	if (target->get_number() > 0)
	{
		t_combat_action_message message(*attacker, k_text_freeze, k_combat_action_message_priority_2);

		target->set_spell(k_spell_frozen, message, 0, k_spell_source_cast);

		t_counted_ptr<t_freeze_animation> animation = new t_freeze_animation(*target);

		animation->display_action_message(message);
		target->set_animation(animation);
	}
}

// Three of ten attacks freeze the target.
VA(0x00554470, 0x2af)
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

VA(0x00552bf0, 0xb8)
t_attack::t_attack(t_battlefield& battlefield, t_combat_creature* attacker, t_abstract_combat_object* target, bool is_ranged,
                   int damage)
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
VA(0x00552cb0, 0x26d)
void t_attack::check_random_curse()
{
	if (!m_attacker->has_ability(k_ability_random_curse))
		return;

	t_combat_creature* target = dynamic_cast<t_combat_creature*>(m_target.get());

	if (target == 0)
		return;

	std::list<t_spell> candidates;
	int                count = 0;
	int                i;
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
	int                          choice
		= m_battlefield->get_random()(count, target->get_battlefield_id(), m_attacker->get_battlefield_id(), k_combat_random_curse);

	for (spell = candidates.begin(); spell != candidates.end(); spell++)
	{
		if (--choice < 0)
			break;
	}
	cast_and_mirror(m_attacker, target, *spell, "");
}

DATA_AT(0x00aa0b28)
static t_external_string const k_text_stone_gaze("combat_action.stone_gaze");

VA(0x005532c0, 0x179)
static void start_stone_gaze(t_counted_ptr<t_combat_creature> attacker, t_counted_ptr<t_combat_creature> target, int count)
{
	if (count > target->get_number())
		count = target->get_number();
	if (count > 0)
	{
		t_combat_action_message            message(*attacker, k_text_stone_gaze, k_combat_action_message_priority_2);
		t_counted_ptr<t_stoning_animation> animation = new t_stoning_animation(*target, count);
		t_battlefield&                     battlefield = target->get_battlefield();

		battlefield.start_animation(*target, k_spell_stone_gaze, message);
		animation->display_action_message(message);
		target->set_animation(animation);
	}
}

int const k_max_attacker_rolls = 100; // of more attackers only so many are tried, and the result is multiplied

// Each attacker turns one creature into stone with some chance.
VA(0x00553030, 0x28f)
void t_attack::check_stone_gaze()
{
	if (!m_attacker->has_ability(k_ability_stone_gaze))
		return;

	t_combat_creature* target = dynamic_cast<t_combat_creature*>(m_target.get());

	if (target == 0)
		return;

	int count = 0;
	int chance = m_attacker->get_stoning_chance(*target); // of 1000
	int i;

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

	if (hero == 0)
		return;

	std::vector<int> damage;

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
		int fire_damage = target->modify_spell_damage(0, damage[k_damage_fire], k_spell_fire_aura_effect);

		battlefield.add_action(new t_fire_shield(battlefield, target, attacker, fire_damage, k_spell_firebreathing), true);
	}
}

// Applies the damage and then all that an attack does besides. A stunning attack works with the
// share of the hit points that it takes away, in percent, less 5. Three of ten attacks blind or
// hypnotize. One of ten attackers devours a creature, but no more than a tenth of them together.
//
// Retail bug: the damage of a fire shield is halved when the owner of the shield is protected from
// Chaos, not when the attacker is, who gets it. So a Titan that strikes an Efreet takes all of it.
//
// Evidence: the ids of the two creatures have names in front of the rolls for stunning,
// blinding and devouring (`int` or `long`). Written into the call at one of the four places
// they give the same code there, but then the compilers of Complete, of the Chinese edition and
// of 2.2 copy a call that the program keeps. With all four in the calls the function is still
// too cheap when every `if` has braces. The debug build rolls without ids.
VA(0x00553440, 0xed7)
void t_attack::resolve()
{
	t_combat_creature* target = dynamic_cast<t_combat_creature*>(m_target.get());

	if (target != 0 && m_attacker->is_active(k_spell_poison_attack) && can_affect(*m_attacker, k_spell_poison, *target))
	{
		int damage = m_attacker->get_effect_power(k_spell_poison_attack);

		if (target->has_ability(k_ability_death_protection))
			damage >>= 1;
		target->add_poison(damage, *m_attacker);
	}
	if (!m_is_ranged && target != 0)
	{
		if (target->has_ability(k_ability_fire_shield) && can_affect(k_spell_fire_shield, *m_attacker))
		{
			int damage = (m_damage + 3) >> 2;

			if (target->has_ability(k_ability_chaos_protection))
				damage = (damage + 1) >> 1;
			m_battlefield->add_action(new t_fire_shield(*m_battlefield, m_attacker, target, damage, k_spell_fire_shield), true);
		}
		if (target->is_active(k_spell_holy_retribution) && can_affect(k_spell_holy_retribution, *m_attacker))
		{
			int damage = target->get_effect_power(k_spell_holy_retribution);

			damage = m_attacker->modify_spell_damage(0, damage, k_spell_holy_retribution);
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
	if (target != 0)
	{
		if (m_attacker->has_ability(k_ability_weakness) && target->is_living_creature())
			cast_and_mirror(m_attacker, target, k_spell_weakness, "");
		check_artifact_spell_attack(*m_attacker, *target, m_is_ranged);
		check_magic_damage(*m_battlefield, m_attacker, target, m_is_ranged);
		if (target->is_living_creature()
		    && ((m_attacker->has_ability(k_ability_stunning) && !m_is_ranged)
		        || (m_attacker->has_ability(k_ability_ranged_stun) && m_is_ranged)))
		{
			int  hits = target->get_total_hits() + m_damage;
			long attacker_id = m_attacker->get_battlefield_id();
			long target_id = target->get_battlefield_id();

			if (m_battlefield->get_random()(100, target_id, attacker_id, k_combat_random_stun) < m_damage * 100 / hits - 5)
			{
				t_combat_action_message message(*m_attacker, get_effect_text(k_spell_stun), k_combat_action_message_priority_2);

				m_battlefield->start_animation(*target, k_spell_stun, message);
				target->set_spell(k_spell_stun, message, 0, k_spell_source_cast);
			}
		}
	}
	if (!m_is_ranged && target != 0)
	{
		if (m_attacker->has_ability(k_ability_aging))
			cast_and_mirror(m_attacker, target, k_spell_aging, "");
		if (m_attacker->has_ability(k_ability_blinding))
		{
			long attacker_id = m_attacker->get_battlefield_id();
			long target_id = target->get_battlefield_id();

			if (m_battlefield->get_random()(100, target_id, attacker_id, k_combat_random_blinding) < 30)
				cast_and_mirror(m_attacker, target, k_spell_blind, "");
		}
		if (m_attacker->has_ability(k_ability_curse))
			cast_and_mirror(m_attacker, target, k_spell_curse, "");
		check_freeze(*m_battlefield, m_attacker, target);
		if (m_attacker->has_ability(k_ability_devouring))
		{
			int count = 0;
			int i;

			if (m_attacker_count > k_max_attacker_rolls)
			{
				for (i = 0; i < k_max_attacker_rolls; i++)
				{
					long attacker_id = m_attacker->get_battlefield_id();
					long target_id = target->get_battlefield_id();

					if (m_battlefield->get_random()(10, target_id, attacker_id, k_combat_random_devouring) == 0)
						count++;
				}
				count = count * m_attacker_count / k_max_attacker_rolls;
			}
			else
			{
				for (i = 0; i < m_attacker_count; i++)
				{
					long attacker_id = m_attacker->get_battlefield_id();
					long target_id = target->get_battlefield_id();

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
			t_combat_action_message message(*m_attacker, get_effect_text(k_spell_short_hypnotism), k_combat_action_message_priority_2);

			target->set_spell(k_spell_short_hypnotism, message, 0, k_spell_source_cast);
			m_battlefield->start_animation(*target, k_spell_short_hypnotism, message);
		}
		if (m_attacker->has_ability(k_ability_binding) && m_attacker->get_number() > 0
		    && !target->has_ability(k_ability_insubstantial))
		{
			t_combat_action_message message(*m_attacker,
			                                replace_keywords(k_combat_action_cause_effect, "%spell", get_short_spell_name(k_spell_binding)),
			                                k_combat_action_message_priority_2);

			m_attacker->set_binding(*target, message);
		}
		if (m_attacker->has_ability(k_ability_lightning) && can_affect(k_spell_lightning, *target))
		{
			int                           damage = m_attacker_count * 30; // the thunderbird's
			t_counted_ptr<t_combat_spell> spell;

			spell = create_combat_spell(*m_battlefield, k_spell_lightning);
			spell->cast_and_mirror(target, damage);
		}
		if (m_attacker->is_active(k_spell_firebreathing) && can_affect(k_spell_fire_aura_effect, *target))
		{
			int damage = m_attacker->get_effect_power(k_spell_firebreathing);

			damage = target->modify_spell_damage(0, damage, k_spell_fire_aura_effect);
			m_battlefield->add_action(new t_fire_shield(*m_battlefield, target, m_attacker, damage, k_spell_firebreathing), true);
		}
	}
}

namespace
{
	class t_vampirism : public t_handler_base_1<t_window*>
	{
	public:
		t_vampirism(t_battlefield& battlefield, t_combat_creature& creature, int hits)
			: m_battlefield(battlefield), m_creature(creature), m_hits(hits)
		{
		}

		virtual void operator()(t_window* window);

	private:
		t_battlefield&     m_battlefield;
		t_combat_creature& m_creature;
		int                m_hits;
	}; // SIZE(t_vampirism, 0x18)

	VA(0x00554890, 0x26)
	void t_vampirism::operator()(t_window* window)
	{
		m_creature.resurrect(m_hits, true);
		m_battlefield.end_spell(window, m_creature);
	}
}

DATA_AT(0x00aa0b10)
static t_external_string const k_text_vampirism("combat_action.vampirism");

// Half of the damage heals the attacker and brings its dead back to life, a quarter if the target
// is protected from death.
VA(0x005549d0, 0x2ce)
void t_attack::check_vampirism()
{
	if (m_attacker->get_number() == 0)
		return;
	if (m_is_ranged)
		return;

	t_combat_creature* target = dynamic_cast<t_combat_creature*>(m_target.get());
	t_battlefield&     battlefield = *m_battlefield;

	if (target == 0 || !target->is_living_creature())
		return;
	if (!m_attacker->has_ability(k_ability_vampire) && !m_attacker->is_active(k_spell_vampiric_touch))
		return;
	if (m_attacker->get_wounds() == 0 && m_attacker->get_number() >= m_attacker->get_creature_stack()->get_number())
		return;

	int hits = (m_damage + 1) >> 1;

	if (target->has_ability(k_ability_death_protection))
		hits = (hits + 1) >> 1;
	if (m_attacker->has_ability(k_ability_vampire))
	{
		m_attacker->resurrect(hits, true);
		return;
	}

	t_handler_1<t_window*>  handler;
	t_combat_action_message message(*m_attacker, k_text_vampirism, k_combat_action_message_priority_2);

	handler = new t_vampirism(*m_battlefield, *m_attacker, hits);
	battlefield.start_animation(*m_attacker, k_spell_vampirism, handler, message);
}
