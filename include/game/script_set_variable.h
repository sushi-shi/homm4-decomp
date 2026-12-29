// The actions that give a variable of the map a new value.
#ifndef SCRIPT_SET_VARIABLE_H
#define SCRIPT_SET_VARIABLE_H

#include <assert.h>
#include <string>

#include "abstract_script_action.h"
#include "abstract_script_expression.h"
#include "counted_ptr.h"
#include "script_context.h"
#include "streambuf_operators.h"

template <class t_expression>
class t_script_set_variable : public t_abstract_script_action
{
public:
	virtual bool read(std::streambuf& stream, int version)
	{
		if (!read_string16(stream, m_variable_name))
			return false;
		m_expression_ptr = t_expression::reconstruct(stream, version);
		return m_expression_ptr.get() != NULL;
	}
	virtual bool read_from_map(std::streambuf& stream, int version)
	{
		if (!read_string16(stream, m_variable_name))
			return false;
		m_expression_ptr = t_expression::reconstruct_from_map(stream, version);
		return m_expression_ptr.get() != NULL;
	}
	// Retail bug: a failure to write the expression is not reported.
	virtual bool write(std::streambuf& stream) const
	{
		if (!t_abstract_script_action::write(stream))
			return false;
		if (!write_string16(stream, m_variable_name))
			return false;
		m_expression_ptr->write(stream);
		return m_expression_ptr.get() != NULL;
	}

	t_expression const& get_expression() const
	{
		assert(m_expression_ptr.get() != NULL);
		return *m_expression_ptr;
	}
	std::string const& get_variable_name() const
	{
		return m_variable_name;
	}

private:
	t_counted_ptr<t_expression> m_expression_ptr;
	std::string                 m_variable_name;
};

class t_script_set_numeric_variable : public t_script_set_variable<t_abstract_script_numeric_expression>
{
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
}; // SIZE(t_script_set_numeric_variable, 0x1c)

template <>
class t_script_action<k_script_set_numeric_variable>
	: public t_script_action_base<k_script_set_numeric_variable, t_script_set_numeric_variable>
{
};

class t_script_set_boolean_variable : public t_script_set_variable<t_abstract_script_boolean_expression>
{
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
}; // SIZE(t_script_set_boolean_variable, 0x1c)

template <>
class t_script_action<k_script_set_boolean_variable>
	: public t_script_action_base<k_script_set_boolean_variable, t_script_set_boolean_variable>
{
};

#endif
