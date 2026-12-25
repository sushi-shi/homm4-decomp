// The expressions that ask for a variable of the map.
#ifndef SCRIPT_VARIABLE_EXPRESSION_H
#define SCRIPT_VARIABLE_EXPRESSION_H

#include <string>

#include "abstract_script_expression.h"
#include "streambuf_operators.h"

template <class t_expression>
class t_script_variable_expression : public t_expression
{
public:
	virtual bool read(std::streambuf& stream, int version);
	virtual bool read_from_map(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream) const;

	std::string const& get_name() const;

private:
	std::string m_name;
};

template <class t_expression>
inline bool t_script_variable_expression<t_expression>::read(std::streambuf& stream, int version)
{
	return read_string16(stream, m_name);
}

template <class t_expression>
inline bool t_script_variable_expression<t_expression>::read_from_map(std::streambuf& stream, int version)
{
	return read_string16(stream, m_name);
}

template <class t_expression>
inline bool t_script_variable_expression<t_expression>::write(std::streambuf& stream) const
{
	if (!t_expression::write(stream))
		return false;
	return write_string16(stream, m_name);
}

template <class t_expression>
inline std::string const& t_script_variable_expression<t_expression>::get_name() const
{
	return m_name;
}

class t_script_numeric_variable : public t_script_variable_expression<t_abstract_script_numeric_expression>
{
public:
	virtual int evaluate(t_expression_context_global const& context) const;
}; // SIZE(t_script_numeric_variable, 0x18)

template <>
class t_script_numeric_expression<k_expression_numeric_variable>
	: public t_script_numeric_expression_base<k_expression_numeric_variable, t_script_numeric_variable>
{
};

class t_script_boolean_variable : public t_script_variable_expression<t_abstract_script_boolean_expression>
{
private:
	virtual bool evaluate(t_expression_context_global const& context) const;
}; // SIZE(t_script_boolean_variable, 0x18)

template <>
class t_script_boolean_expression<k_expression_boolean_variable>
	: public t_script_boolean_expression_base<k_expression_boolean_variable, t_script_boolean_variable>
{
};

#endif
