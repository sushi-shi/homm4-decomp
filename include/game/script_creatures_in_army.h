// The expressions that count the creatures or the heroes of an army.
#ifndef SCRIPT_CREATURES_IN_ARMY_H
#define SCRIPT_CREATURES_IN_ARMY_H

#include "fixed_ints.h"
#include "creature_type.h"
#include "script_targeted_expression.h"

class t_script_creatures_in_army : public t_script_targeted_numeric_expression<t_script_army_target>
{
public:
	t_script_creatures_in_army()
		: m_creature_type(t_creature_type())
	{
	}

	virtual i32  evaluate(t_expression_context_hero const& context) const;
	virtual i32  evaluate(t_expression_context_town const& context) const;
	virtual i32  evaluate(t_expression_context_object const& context) const;
	virtual i32  evaluate(t_expression_context_army const& context) const;
	virtual i32  evaluate(t_expression_context_global const& context) const;
	virtual bool read(std::streambuf& stream, i32 version);
	virtual bool read_from_map(std::streambuf& stream, i32 version);
	virtual bool write(std::streambuf& stream) const;

	t_creature_type get_creature_type() const
	{
		return m_creature_type;
	}

private:
	i32 do_evaluate(t_creature_array const* army) const;

	t_creature_type m_creature_type;
};

template <>
class t_script_numeric_expression<k_script_numeric_creatures_in_army>
	: public t_script_numeric_expression_base<k_script_numeric_creatures_in_army, t_script_creatures_in_army>
{
};

class t_script_total_creatures_in_army : public t_script_targeted_numeric_expression<t_script_army_target>
{
public:
	virtual i32 evaluate(t_expression_context_hero const& context) const;
	virtual i32 evaluate(t_expression_context_town const& context) const;
	virtual i32 evaluate(t_expression_context_object const& context) const;
	virtual i32 evaluate(t_expression_context_army const& context) const;
	virtual i32 evaluate(t_expression_context_global const& context) const;

private:
	i32 do_evaluate(t_creature_array const* army) const;
};

template <>
class t_script_numeric_expression<k_script_numeric_total_creatures_in_army>
	: public t_script_numeric_expression_base<k_script_numeric_total_creatures_in_army, t_script_total_creatures_in_army>
{
};

class t_script_total_heroes_in_army : public t_script_targeted_numeric_expression<t_script_army_target>
{
public:
	virtual i32 evaluate(t_expression_context_hero const& context) const;
	virtual i32 evaluate(t_expression_context_town const& context) const;
	virtual i32 evaluate(t_expression_context_object const& context) const;
	virtual i32 evaluate(t_expression_context_army const& context) const;
	virtual i32 evaluate(t_expression_context_global const& context) const;

private:
	i32 do_evaluate(t_creature_array const* army) const;
};

template <>
class t_script_numeric_expression<k_script_numeric_total_heroes_in_army>
	: public t_script_numeric_expression_base<k_script_numeric_total_heroes_in_army, t_script_total_heroes_in_army>
{
};

#endif
