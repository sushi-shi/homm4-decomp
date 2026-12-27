// The actions that change how many creatures wait in a dwelling of a town.
#ifndef SCRIPT_ADJUST_POPULATION_H
#define SCRIPT_ADJUST_POPULATION_H

#include "fixed_ints.h"
#include "abstract_script_action.h"
#include "script_context.h"

class t_script_adjust_population : public t_abstract_script_action
{
public:
	t_script_adjust_population(i32 sign)
		: m_dwelling_number(0), m_adjustment(0), m_sign(sign)
	{
	}

	virtual bool read(std::streambuf& stream, i32 version);
	virtual bool read_from_map(std::streambuf& stream, i32 version);
	virtual bool write(std::streambuf& stream) const;

	i32 get_adjustment() const
	{
		return m_adjustment;
	}
	i32 get_dwelling_number() const
	{
		return m_dwelling_number;
	}

protected:
	virtual void execute(t_script_context_hero const&                      context,
                      t_counted_ptr<t_script_action_execution_context>& execution) const;
	virtual void execute(t_script_context_town const&                      context,
                      t_counted_ptr<t_script_action_execution_context>& execution) const;
	virtual void execute(t_script_context_object const&                    context,
                      t_counted_ptr<t_script_action_execution_context>& execution) const;
	virtual void execute(t_script_context_army const&                      context,
                      t_counted_ptr<t_script_action_execution_context>& execution) const;
	virtual void execute(t_script_context_global const&                    context,
                      t_counted_ptr<t_script_action_execution_context>& execution) const;

private:
	i32 m_dwelling_number;
	i32 m_adjustment;
	i32 m_sign;
};

class t_script_decrease_population : public t_script_adjust_population
{
public:
	t_script_decrease_population()
		: t_script_adjust_population(-1)
	{
	}
};

class t_script_increase_population : public t_script_adjust_population
{
public:
	t_script_increase_population()
		: t_script_adjust_population(1)
	{
	}
};

template <>
class t_script_action<k_script_decrease_population>
	: public t_script_action_base<k_script_decrease_population, t_script_decrease_population>
{
};

template <>
class t_script_action<k_script_increase_population>
	: public t_script_action_base<k_script_increase_population, t_script_increase_population>
{
};

#endif
