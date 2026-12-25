// The expressions about one hero of the map, whom the expression names.
#ifndef SCRIPT_SPECIFIC_HERO_BOOLEAN_EXPRESSION_H
#define SCRIPT_SPECIFIC_HERO_BOOLEAN_EXPRESSION_H

#include <string>

#include "abstract_script_expression.h"

class t_script_specific_hero_boolean_expression : public t_abstract_script_boolean_expression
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
	virtual bool do_evaluate(t_hero const* hero) const = 0;

private:
	std::string m_hero_name;
}; // SIZE(t_script_specific_hero_boolean_expression, 0x18)

class t_script_hero_is_dead : public t_script_specific_hero_boolean_expression
{
public:
	virtual bool do_evaluate(t_hero const* hero) const;
}; // SIZE(t_script_hero_is_dead, 0x18)

template <>
class t_script_boolean_expression<k_script_boolean_hero_is_dead>
	: public t_script_boolean_expression_base<k_script_boolean_hero_is_dead, t_script_hero_is_dead>
{
};

class t_script_hero_is_imprisoned : public t_script_specific_hero_boolean_expression
{
public:
	virtual bool do_evaluate(t_hero const* hero) const;
}; // SIZE(t_script_hero_is_imprisoned, 0x18)

template <>
class t_script_boolean_expression<k_script_boolean_hero_is_imprisoned>
	: public t_script_boolean_expression_base<k_script_boolean_hero_is_imprisoned, t_script_hero_is_imprisoned>
{
};

#endif
