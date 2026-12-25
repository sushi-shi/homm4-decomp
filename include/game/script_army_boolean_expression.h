// The expressions that ask whether an army has a creature of an alignment, or a hero.
#ifndef SCRIPT_ARMY_BOOLEAN_EXPRESSION_H
#define SCRIPT_ARMY_BOOLEAN_EXPRESSION_H

#include <string>

#include "script_targeted_expression.h"
#include "town_type.h"

class t_script_army_boolean_expression : public t_script_targeted_boolean_expression<t_script_army_target>
{
}; // SIZE(t_script_army_boolean_expression, 0xc)

class t_script_army_has_alignment : public t_script_army_boolean_expression
{
public:
	t_script_army_has_alignment()
		: m_alignment(t_town_type())
	{
	}

	virtual bool evaluate(t_expression_context_hero const& context) const;
	virtual bool evaluate(t_expression_context_town const& context) const;
	virtual bool evaluate(t_expression_context_object const& context) const;
	virtual bool evaluate(t_expression_context_army const& context) const;
	virtual bool evaluate(t_expression_context_global const& context) const;
	virtual bool read(std::streambuf& stream, int version);
	virtual bool read_from_map(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream) const;

	t_town_type get_alignment() const
	{
		return m_alignment;
	}

private:
	virtual bool do_evaluate(t_creature_array const* army) const;

	t_town_type m_alignment;
}; // SIZE(t_script_army_has_alignment, 0x10)

template <>
class t_script_boolean_expression<k_script_boolean_army_has_alignment>
	: public t_script_boolean_expression_base<k_script_boolean_army_has_alignment, t_script_army_has_alignment>
{
};

class t_script_army_has_hero : public t_script_army_boolean_expression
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

	std::string const& get_hero_name() const;

private:
	virtual bool do_evaluate(t_creature_array const* army) const;

	std::string m_hero_name;
}; // SIZE(t_script_army_has_hero, 0x1c)

template <>
class t_script_boolean_expression<k_script_boolean_army_has_hero>
	: public t_script_boolean_expression_base<k_script_boolean_army_has_hero, t_script_army_has_hero>
{
};

#endif
