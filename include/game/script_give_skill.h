// The actions that teach a skill to a hero, and the expression that tells
// whether a hero could learn it.
#ifndef SCRIPT_GIVE_SKILL_H
#define SCRIPT_GIVE_SKILL_H

#include "script_hero_action.h"
#include "script_hero_adjustment_action.h"
#include "script_targeted_expression.h"
#include "skill.h"

class t_script_give_skill : public t_script_hero_action
{
public:
	virtual bool read(std::streambuf& stream, int version);
	virtual bool read_from_map(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream) const;

	t_skill const& get_skill() const
	{
		return m_skill;
	}

protected:
	virtual void add_icons(t_basic_dialog* dialog, t_counted_ptr<t_script_action_execution_context> execution) const;

private:
	virtual void do_action(t_hero* hero, t_counted_ptr<t_script_action_execution_context>& execution) const;

	t_skill m_skill;
}; // SIZE(t_script_give_skill, 0x14)

class t_script_can_give_skill : public t_script_targeted_boolean_expression<t_script_hero_target>
{
public:
	virtual bool evaluate(t_expression_context_hero const& context) const;
	virtual bool evaluate(t_expression_context_town const& context) const;
	virtual bool evaluate(t_expression_context_object const& context) const;
	virtual bool evaluate(t_expression_context_army const& context) const;
	virtual bool evaluate(t_expression_context_global const& context) const;
	virtual bool read(std::streambuf& stream, int version);
	virtual bool read_from_map(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream) const;

	t_skill const& get_skill() const
	{
		return m_skill;
	}

private:
	bool do_evaluate(t_hero const* hero) const;

	t_skill m_skill;
}; // SIZE(t_script_can_give_skill, 0x14)

// This gives a hero some levels of a skill, and before them what the skill requires.
class t_script_increase_skill : public t_script_hero_adjustment_action<unsigned char>
{
public:
	t_script_increase_skill()
		: m_skill_type(k_skill_none)
	{
	}

	virtual bool read(std::streambuf& stream, int version);
	virtual bool read_from_map(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream) const;

	t_skill_type get_skill_type() const
	{
		return m_skill_type;
	}

protected:
	virtual void add_icons(t_basic_dialog* dialog, t_counted_ptr<t_script_action_execution_context> execution) const;

private:
	virtual void make_adjustment(t_adventure_map* map, t_hero* hero,
	                             t_counted_ptr<t_script_action_execution_context>& execution) const;

	t_skill_type m_skill_type;
}; // SIZE(t_script_increase_skill, 0x14)

template <>
class t_script_action<k_script_give_skill> : public t_script_action_base<k_script_give_skill, t_script_give_skill>
{
};

template <>
class t_script_boolean_expression<k_script_boolean_can_give_skill>
	: public t_script_boolean_expression_base<k_script_boolean_can_give_skill, t_script_can_give_skill>
{
};

template <>
class t_script_action<k_script_increase_skill> : public t_script_action_base<k_script_increase_skill, t_script_increase_skill>
{
};

#endif
