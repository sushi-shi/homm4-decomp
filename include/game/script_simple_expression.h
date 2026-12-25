// The expressions without data of their own: true, false and the numbers of the calendar.
#ifndef SCRIPT_SIMPLE_EXPRESSION_H
#define SCRIPT_SIMPLE_EXPRESSION_H

#include "abstract_script_expression.h"

template <class t_expression>
class t_script_simple_expression : public t_expression
{
public:
	virtual bool read(std::streambuf& stream, int version);
	virtual bool read_from_map(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream) const;
};

template <class t_expression>
inline bool t_script_simple_expression<t_expression>::read(std::streambuf& stream, int version)
{
	return true;
}

template <class t_expression>
inline bool t_script_simple_expression<t_expression>::read_from_map(std::streambuf& stream, int version)
{
	return true;
}

template <class t_expression>
inline bool t_script_simple_expression<t_expression>::write(std::streambuf& stream) const
{
	return t_expression::write(stream);
}

// The first day of a game is 1.
class t_script_expression_day : public t_script_simple_expression<t_abstract_script_numeric_expression>
{
public:
	virtual int evaluate(t_expression_context_global const& context) const;
}; // SIZE(t_script_expression_day, 0x8)

template <>
class t_script_numeric_expression<k_script_numeric_day>
	: public t_script_numeric_expression_base<k_script_numeric_day, t_script_expression_day>
{
};

// 1 to 7
class t_script_expression_day_of_week : public t_script_simple_expression<t_abstract_script_numeric_expression>
{
public:
	virtual int evaluate(t_expression_context_global const& context) const;
}; // SIZE(t_script_expression_day_of_week, 0x8)

template <>
class t_script_numeric_expression<k_script_numeric_day_of_week>
	: public t_script_numeric_expression_base<k_script_numeric_day_of_week, t_script_expression_day_of_week>
{
};

// The first week of a game is 1.
class t_script_expression_week : public t_script_simple_expression<t_abstract_script_numeric_expression>
{
public:
	virtual int evaluate(t_expression_context_global const& context) const;
}; // SIZE(t_script_expression_week, 0x8)

template <>
class t_script_numeric_expression<k_script_numeric_week>
	: public t_script_numeric_expression_base<k_script_numeric_week, t_script_expression_week>
{
};

// 1 to 4
class t_script_expression_week_of_month : public t_script_simple_expression<t_abstract_script_numeric_expression>
{
public:
	virtual int evaluate(t_expression_context_global const& context) const;
}; // SIZE(t_script_expression_week_of_month, 0x8)

template <>
class t_script_numeric_expression<k_script_numeric_week_of_month>
	: public t_script_numeric_expression_base<k_script_numeric_week_of_month, t_script_expression_week_of_month>
{
};

// The first month of a game is 1.
class t_script_expression_month : public t_script_simple_expression<t_abstract_script_numeric_expression>
{
public:
	virtual int evaluate(t_expression_context_global const& context) const;
}; // SIZE(t_script_expression_month, 0x8)

template <>
class t_script_numeric_expression<k_script_numeric_month>
	: public t_script_numeric_expression_base<k_script_numeric_month, t_script_expression_month>
{
};

class t_script_expression_true : public t_script_simple_expression<t_abstract_script_boolean_expression>
{
public:
	virtual bool evaluate(t_expression_context_global const& context) const;
}; // SIZE(t_script_expression_true, 0x8)

template <>
class t_script_boolean_expression<k_script_boolean_true>
	: public t_script_boolean_expression_base<k_script_boolean_true, t_script_expression_true>
{
};

class t_script_expression_false : public t_script_simple_expression<t_abstract_script_boolean_expression>
{
public:
	virtual bool evaluate(t_expression_context_global const& context) const;
}; // SIZE(t_script_expression_false, 0x8)

template <>
class t_script_boolean_expression<k_script_boolean_false>
	: public t_script_boolean_expression_base<k_script_boolean_false, t_script_expression_false>
{
};

#endif
