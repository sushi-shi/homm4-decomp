#include "precompiled.h"

#include "script_give_skill.h"

#include "basic_dialog.h"
#include "enum_operators.h"
#include "hero.h"
#include "script_action_execution_context.h"
#include "script_context.h"
#include "script_targeting.h"
#include "skill_properties.h"
#include "streambuf_operators.h"
#include "va.h"

#include <list>

namespace
{
	int const k_most_primary_skills = 5; // of one hero

	// The skills that the hero got.
	class t_skill_execution_context : public t_script_action_execution_context
	{
	public:
		std::list<t_skill> const& get_skills() const
		{
			return m_skills;
		}
		void add_skill(t_skill skill)
		{
			m_skills.push_back(skill);
		}
		void raise_skill(t_skill_type type, t_skill_mastery mastery)
		{
			for (std::list<t_skill>::iterator i = m_skills.begin(); i != m_skills.end(); i++)
				if (i->type == type)
				{
					if (i->mastery < mastery)
						i->mastery = mastery;
					return;
				}
			m_skills.push_front(t_skill(type, mastery));
		}

	private:
		std::list<t_skill> m_skills;
	};
}

bool t_script_give_skill::read_from_map(std::streambuf& stream, int version)
{
	if (!t_script_hero_action::read_from_map(stream, version))
		return false;
	m_skill.type = static_cast<t_skill_type>(get<unsigned char>(stream));
	if (m_skill.type < 0 || m_skill.type >= k_skill_type_count)
		return false;
	m_skill.mastery = static_cast<t_skill_mastery>(get<unsigned char>(stream));
	return m_skill.mastery >= 0 && m_skill.mastery < k_skill_mastery_count;
}

bool t_script_give_skill::read(std::streambuf& stream, int version)
{
	if (!t_script_hero_action::read(stream, version))
		return false;
	m_skill.type = get<t_skill_type>(stream);
	if (m_skill.type < 0 || m_skill.type >= k_skill_type_count)
		return false;
	m_skill.mastery = get<t_skill_mastery>(stream);
	return m_skill.mastery >= 0 && m_skill.mastery < k_skill_mastery_count;
}

VA(0x0082AA40, 0xa7)
bool t_script_give_skill::write(std::streambuf& stream) const
{
	if (!t_script_hero_action::write(stream))
		return false;
	put(stream, m_skill.type);
	put(stream, m_skill.mastery);
	return true;
}

VA(0x0082AAF0, 0x98)
void t_script_give_skill::add_icons(t_basic_dialog* dialog, t_counted_ptr<t_script_action_execution_context> execution) const
{
	t_skill_execution_context const* context = dynamic_cast<t_skill_execution_context const*>(execution.get());

	if (context != 0)
		for (std::list<t_skill>::const_iterator i = context->get_skills().begin(); i != context->get_skills().end(); i++)
			dialog->add_skill(*i, false);
}

// The hero gets what the skill requires too.
VA(0x0082AB90, 0x26d)
void t_script_give_skill::do_action(t_hero* hero, t_counted_ptr<t_script_action_execution_context>& execution) const
{
	if (hero == 0)
		return;

	t_skill_type primary_skill = get_primary_skill(get_skill().type);

	if (hero->get_skill(primary_skill) == k_mastery_none && hero->get_primary_skill_count() >= k_most_primary_skills)
		return;

	t_counted_ptr<t_skill_execution_context> context = new t_skill_execution_context;

	execution = context.get();

	std::list<t_skill> skills;

	skills.push_back(get_skill());
	while (!skills.empty())
	{
		t_skill skill = skills.back();

		skills.pop_back();
		if (hero->get_skill(skill.type) < skill.mastery)
		{
			std::vector<t_skill> const& requirements = get_requirements(skill);

			hero->learn_skill(skill);
			context->add_skill(skill);
			for (std::vector<t_skill>::const_iterator i = requirements.begin(); i != requirements.end(); i++)
				if (hero->get_skill(i->type) < i->mastery)
					skills.push_back(*i);
		}
	}
}

VA(0x0082AEA0, 0x39)
bool t_script_can_give_skill::evaluate(t_expression_context_hero const& context) const
{
	t_hero const* hero = select_hero_by_target(get_target(), 0, context.hero, context.army, context.other_army);

	return do_evaluate(hero);
}

VA(0x0082AEE0, 0x37)
bool t_script_can_give_skill::evaluate(t_expression_context_town const& context) const
{
	t_hero const* hero = select_hero_by_target(get_target(), context.army, 0, 0, context.other_army);

	return do_evaluate(hero);
}

bool t_script_can_give_skill::evaluate(t_expression_context_object const& context) const
{
	assert(false);
	return false;
}

VA(0x0082AF20, 0x37)
bool t_script_can_give_skill::evaluate(t_expression_context_army const& context) const
{
	t_hero const* hero = select_hero_by_target(get_target(), 0, 0, context.army, context.other_army);

	return do_evaluate(hero);
}

bool t_script_can_give_skill::evaluate(t_expression_context_global const& context) const
{
	assert(false);
	return false;
}

bool t_script_can_give_skill::do_evaluate(t_hero const* hero) const
{
	if (hero == 0)
		return false;
	return hero->can_learn(get_skill());
}

VA(0x0082AF60, 0xee)
bool t_script_can_give_skill::read_from_map(std::streambuf& stream, int version)
{
	if (!t_script_targeted_boolean_expression<t_script_hero_target>::read_from_map(stream, version))
		return false;
	m_skill.type = static_cast<t_skill_type>(get<unsigned char>(stream));
	if (m_skill.type < 0 || m_skill.type >= k_skill_type_count)
		return false;
	m_skill.mastery = static_cast<t_skill_mastery>(get<unsigned char>(stream));
	return m_skill.mastery >= 0 && m_skill.mastery < k_skill_mastery_count;
}

VA(0x0082B050, 0xd4)
bool t_script_can_give_skill::read(std::streambuf& stream, int version)
{
	if (!t_script_targeted_boolean_expression<t_script_hero_target>::read(stream, version))
		return false;
	m_skill.type = get<t_skill_type>(stream);
	if (m_skill.type < 0 || m_skill.type >= k_skill_type_count)
		return false;
	m_skill.mastery = get<t_skill_mastery>(stream);
	return m_skill.mastery >= 0 && m_skill.mastery < k_skill_mastery_count;
}

VA(0x0082B130, 0xf6)
bool t_script_can_give_skill::write(std::streambuf& stream) const
{
	if (!t_script_targeted_boolean_expression<t_script_hero_target>::write(stream))
		return false;
	put(stream, m_skill.type);
	put(stream, m_skill.mastery);
	return true;
}

VA(0x0082B230, 0xdf)
bool t_script_increase_skill::read_from_map(std::streambuf& stream, int version)
{
	if (!t_script_hero_adjustment_action<unsigned char>::read_from_map(stream, version))
		return false;
	m_skill_type = static_cast<t_skill_type>(get<unsigned char>(stream));
	return m_skill_type >= 0 && m_skill_type < k_skill_type_count;
}

VA(0x0082B310, 0xc7)
bool t_script_increase_skill::read(std::streambuf& stream, int version)
{
	if (!t_script_hero_adjustment_action<unsigned char>::read(stream, version))
		return false;
	m_skill_type = get<t_skill_type>(stream);
	return m_skill_type >= 0 && m_skill_type < k_skill_type_count;
}

VA(0x0082B3E0, 0xaf)
bool t_script_increase_skill::write(std::streambuf& stream) const
{
	if (!t_script_hero_adjustment_action<unsigned char>::write(stream))
		return false;
	put(stream, m_skill_type);
	return true;
}

VA(0x0082B490, 0x98)
void t_script_increase_skill::add_icons(t_basic_dialog* dialog, t_counted_ptr<t_script_action_execution_context> execution) const
{
	t_skill_execution_context const* context = dynamic_cast<t_skill_execution_context const*>(execution.get());

	if (context != 0)
		for (std::list<t_skill>::const_iterator i = context->get_skills().begin(); i != context->get_skills().end(); i++)
			dialog->add_skill(*i, false);
}

static void recursive_increase_skill(t_hero* hero, t_skill_type type, t_skill_execution_context* context);

VA(0x0082B530, 0x143)
void t_script_increase_skill::make_adjustment(t_adventure_map* map, t_hero* hero,
                                              t_counted_ptr<t_script_action_execution_context>& execution) const
{
	if (hero == 0)
		return;

	t_skill_type primary_skill = get_primary_skill(get_skill_type());

	if (hero->get_skill(primary_skill) == k_mastery_none && hero->get_primary_skill_count() >= k_most_primary_skills)
		return;

	t_counted_ptr<t_skill_execution_context> context = new t_skill_execution_context;
	int                                      adjustment;

	execution = context.get();
	adjustment = get_adjustment();
	while (hero->get_skill(get_skill_type()) < k_mastery_grandmaster && adjustment-- != 0)
		recursive_increase_skill(hero, get_skill_type(), context.get());
}

// Raises the skill by one level, or in its place a skill that this level requires.
VA(0x0082B680, 0x105)
static void recursive_increase_skill(t_hero* hero, t_skill_type type, t_skill_execution_context* context)
{
	if (hero == 0)
		return;

	t_skill_mastery             mastery = enum_add(hero->get_skill(type), 1);
	t_skill                     skill(type, mastery);
	std::vector<t_skill> const& requirements = get_requirements(skill);

	for (std::vector<t_skill>::const_iterator i = requirements.begin(); i != requirements.end(); i++)
		if (hero->get_skill(i->type) < i->mastery)
		{
			recursive_increase_skill(hero, i->type, context);
			return;
		}
	hero->learn_skill(skill);
	context->raise_skill(type, mastery);
}
