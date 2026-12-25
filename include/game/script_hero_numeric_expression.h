// The expressions that ask for a number of a hero: the level, or the mastery of a skill.
#ifndef SCRIPT_HERO_NUMERIC_EXPRESSION_H
#define SCRIPT_HERO_NUMERIC_EXPRESSION_H

#include "script_targeted_expression.h"
#include "skill_type.h"

class t_script_hero_numeric_expression : public t_script_targeted_numeric_expression<t_script_hero_target>
{
}; // SIZE(t_script_hero_numeric_expression, 0xc)

class t_script_hero_experience_level : public t_script_hero_numeric_expression
{
public:
	virtual int evaluate(t_expression_context_hero const& context) const;
	virtual int evaluate(t_expression_context_town const& context) const;
	virtual int evaluate(t_expression_context_object const& context) const;
	virtual int evaluate(t_expression_context_army const& context) const;
	virtual int evaluate(t_expression_context_global const& context) const;
}; // SIZE(t_script_hero_experience_level, 0xc)

template <>
class t_script_numeric_expression<k_script_numeric_hero_experience_level>
	: public t_script_numeric_expression_base<k_script_numeric_hero_experience_level, t_script_hero_experience_level>
{
};

class t_script_hero_skill_mastery : public t_script_hero_numeric_expression
{
public:
	t_script_hero_skill_mastery()
		: m_skill_type(t_skill_type())
	{
	}

	virtual int  evaluate(t_expression_context_hero const& context) const;
	virtual int  evaluate(t_expression_context_town const& context) const;
	virtual int  evaluate(t_expression_context_object const& context) const;
	virtual int  evaluate(t_expression_context_army const& context) const;
	virtual int  evaluate(t_expression_context_global const& context) const;
	virtual bool read(std::streambuf& stream, int version);
	virtual bool read_from_map(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream) const;

	t_skill_type get_skill_type() const
	{
		return m_skill_type;
	}

private:
	t_skill_type m_skill_type;
}; // SIZE(t_script_hero_skill_mastery, 0x10)

template <>
class t_script_numeric_expression<k_script_numeric_hero_skill_mastery>
	: public t_script_numeric_expression_base<k_script_numeric_hero_skill_mastery, t_script_hero_skill_mastery>
{
};

#endif
