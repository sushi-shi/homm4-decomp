// The numbers and conditions of a script that hold others or name a variable.
//
// Evidence: the classes are in the type information with their bases, and their tables show which
// functions each has of its own; the copies and the comparisons are those that
// create_script_expression.cpp has of the base of each kind. The names of the members follow those
// of the game's classes in script_compound_expression.h and script_variable_expression.h. What the
// header lacks so far are the kinds without another expression in them, and the bodies of the
// functions that create_script_expression.cpp has.
#ifndef EDITOR_SCRIPT_EXPRESSION_SUBTYPES_H
#define EDITOR_SCRIPT_EXPRESSION_SUBTYPES_H

#include <string>

#include "editor_script_boolean_expression_subtype_base.h"
#include "editor_script_numeric_expression_subtype_base.h"
#include "owned_ptr.h"

template <class t_subexpression>
class t_editor_script_binary_expression
{
public:
	t_editor_script_binary_expression(t_editor_script_binary_expression const& other)
		: m_left_subexpression(other.m_left_subexpression->clone()),
		  m_right_subexpression(other.m_right_subexpression->clone())
	{
	}

	t_subexpression const& get_left_subexpression() const
	{
		return *m_left_subexpression;
	}
	t_subexpression const& get_right_subexpression() const
	{
		return *m_right_subexpression;
	}

private:
	t_owned_ptr<t_subexpression> m_left_subexpression;
	t_owned_ptr<t_subexpression> m_right_subexpression;
}; // SIZE(t_editor_script_binary_expression, 0x8)

template <class t_subexpression>
inline bool operator==(t_editor_script_binary_expression<t_subexpression> const& left,
                       t_editor_script_binary_expression<t_subexpression> const& right)
{
	return left.get_left_subexpression().equals(right.get_left_subexpression())
	    && left.get_right_subexpression().equals(right.get_right_subexpression());
}

template <class t_subexpression>
class t_editor_script_unary_expression
{
public:
	t_editor_script_unary_expression(t_editor_script_unary_expression const& other)
		: m_subexpression(other.m_subexpression->clone())
	{
	}

	t_subexpression const& get_subexpression() const
	{
		return *m_subexpression;
	}

private:
	t_owned_ptr<t_subexpression> m_subexpression;
}; // SIZE(t_editor_script_unary_expression, 0x4)

template <class t_subexpression>
inline bool operator==(t_editor_script_unary_expression<t_subexpression> const& left,
                       t_editor_script_unary_expression<t_subexpression> const& right)
{
	return left.get_subexpression().equals(right.get_subexpression());
}

template <t_script_numeric_expression_type t_type>
class t_editor_script_binary_arithmetic_expression : public t_editor_script_numeric_expression_subtype_base<t_type>,
                                                     public t_editor_script_binary_expression<t_editor_script_numeric_expression>
{
public:
	virtual void export_text(std::ostream& stream) const;
	virtual bool has_text() const;
	virtual void import_text(std::istream& stream);

protected:
	virtual bool write_data(std::streambuf& stream) const;
}; // SIZE(t_editor_script_binary_arithmetic_expression, 0xc)

template <t_script_numeric_expression_type t_type>
class t_editor_script_additive_expression : public t_editor_script_binary_arithmetic_expression<t_type>
{
}; // SIZE(t_editor_script_additive_expression, 0xc)

std::string get_description(t_editor_script_additive_expression<k_script_numeric_minus> const& expression);
std::string get_description(t_editor_script_additive_expression<k_script_numeric_plus> const& expression);

template <>
struct t_editor_script_numeric_expression_class<k_script_numeric_minus>
{
	typedef t_editor_script_additive_expression<k_script_numeric_minus> t_class;
};

template <>
struct t_editor_script_numeric_expression_class<k_script_numeric_plus>
{
	typedef t_editor_script_additive_expression<k_script_numeric_plus> t_class;
};

template <t_script_numeric_expression_type t_type>
class t_editor_script_multiplicative_expression : public t_editor_script_binary_arithmetic_expression<t_type>
{
}; // SIZE(t_editor_script_multiplicative_expression, 0xc)

std::string get_description(t_editor_script_multiplicative_expression<k_script_numeric_divided_by> const& expression);
std::string get_description(t_editor_script_multiplicative_expression<k_script_numeric_remainder> const& expression);
std::string get_description(t_editor_script_multiplicative_expression<k_script_numeric_times> const& expression);

template <>
struct t_editor_script_numeric_expression_class<k_script_numeric_divided_by>
{
	typedef t_editor_script_multiplicative_expression<k_script_numeric_divided_by> t_class;
};

template <>
struct t_editor_script_numeric_expression_class<k_script_numeric_remainder>
{
	typedef t_editor_script_multiplicative_expression<k_script_numeric_remainder> t_class;
};

template <>
struct t_editor_script_numeric_expression_class<k_script_numeric_times>
{
	typedef t_editor_script_multiplicative_expression<k_script_numeric_times> t_class;
};

template <t_script_numeric_expression_type t_type>
class t_editor_script_unary_arithmetic_expression : public t_editor_script_numeric_expression_subtype_base<t_type>,
                                                    public t_editor_script_unary_expression<t_editor_script_numeric_expression>
{
public:
	virtual void export_text(std::ostream& stream) const;
	virtual bool has_text() const;
	virtual void import_text(std::istream& stream);

protected:
	virtual bool write_data(std::streambuf& stream) const;
}; // SIZE(t_editor_script_unary_arithmetic_expression, 0x8)

std::string get_description(t_editor_script_unary_arithmetic_expression<k_script_numeric_negate> const& expression);

template <>
struct t_editor_script_numeric_expression_class<k_script_numeric_negate>
{
	typedef t_editor_script_unary_arithmetic_expression<k_script_numeric_negate> t_class;
};

class t_editor_script_numeric_variable;

std::string get_description(t_editor_script_numeric_variable const& expression);

template <>
struct t_editor_script_numeric_expression_class<k_script_numeric_variable>
{
	typedef t_editor_script_numeric_variable t_class;
};

class t_editor_script_numeric_variable : public t_editor_script_numeric_expression_subtype_base<k_script_numeric_variable>
{
public:
	std::string const& get_name() const
	{
		return m_name;
	}

protected:
	virtual bool write_data(std::streambuf& stream) const;

private:
	std::string m_name;
}; // SIZE(t_editor_script_numeric_variable, 0x14)

bool operator==(t_editor_script_numeric_variable const& left, t_editor_script_numeric_variable const& right);

template <t_script_boolean_expression_type t_type>
class t_editor_script_binary_logical_expression : public t_editor_script_boolean_expression_subtype_base<t_type>,
                                                  public t_editor_script_binary_expression<t_editor_script_boolean_expression>
{
public:
	virtual void export_text(std::ostream& stream) const;
	virtual bool has_text() const;
	virtual void import_text(std::istream& stream);

protected:
	virtual bool write_data(std::streambuf& stream) const;
}; // SIZE(t_editor_script_binary_logical_expression, 0xc)

std::string get_description(t_editor_script_binary_logical_expression<k_script_boolean_and> const& expression);
std::string get_description(t_editor_script_binary_logical_expression<k_script_boolean_or> const& expression);

template <>
struct t_editor_script_boolean_expression_class<k_script_boolean_and>
{
	typedef t_editor_script_binary_logical_expression<k_script_boolean_and> t_class;
};

template <>
struct t_editor_script_boolean_expression_class<k_script_boolean_or>
{
	typedef t_editor_script_binary_logical_expression<k_script_boolean_or> t_class;
};

template <t_script_boolean_expression_type t_type>
class t_editor_script_relational_expression : public t_editor_script_boolean_expression_subtype_base<t_type>,
                                              public t_editor_script_binary_expression<t_editor_script_numeric_expression>
{
public:
	virtual void export_text(std::ostream& stream) const;
	virtual bool has_text() const;
	virtual void import_text(std::istream& stream);

protected:
	virtual bool write_data(std::streambuf& stream) const;
}; // SIZE(t_editor_script_relational_expression, 0xc)

std::string get_description(t_editor_script_relational_expression<k_script_boolean_equals> const& expression);
std::string get_description(t_editor_script_relational_expression<k_script_boolean_greater_than> const& expression);
std::string get_description(t_editor_script_relational_expression<k_script_boolean_greater_than_or_equals> const& expression);
std::string get_description(t_editor_script_relational_expression<k_script_boolean_less_than> const& expression);
std::string get_description(t_editor_script_relational_expression<k_script_boolean_less_than_or_equals> const& expression);

template <>
struct t_editor_script_boolean_expression_class<k_script_boolean_equals>
{
	typedef t_editor_script_relational_expression<k_script_boolean_equals> t_class;
};

template <>
struct t_editor_script_boolean_expression_class<k_script_boolean_greater_than>
{
	typedef t_editor_script_relational_expression<k_script_boolean_greater_than> t_class;
};

template <>
struct t_editor_script_boolean_expression_class<k_script_boolean_greater_than_or_equals>
{
	typedef t_editor_script_relational_expression<k_script_boolean_greater_than_or_equals> t_class;
};

template <>
struct t_editor_script_boolean_expression_class<k_script_boolean_less_than>
{
	typedef t_editor_script_relational_expression<k_script_boolean_less_than> t_class;
};

template <>
struct t_editor_script_boolean_expression_class<k_script_boolean_less_than_or_equals>
{
	typedef t_editor_script_relational_expression<k_script_boolean_less_than_or_equals> t_class;
};

template <t_script_boolean_expression_type t_type>
class t_editor_script_unary_logical_expression : public t_editor_script_boolean_expression_subtype_base<t_type>,
                                                 public t_editor_script_unary_expression<t_editor_script_boolean_expression>
{
public:
	virtual void export_text(std::ostream& stream) const;
	virtual bool has_text() const;
	virtual void import_text(std::istream& stream);

protected:
	virtual bool write_data(std::streambuf& stream) const;
}; // SIZE(t_editor_script_unary_logical_expression, 0x8)

std::string get_description(t_editor_script_unary_logical_expression<k_script_boolean_not> const& expression);

template <>
struct t_editor_script_boolean_expression_class<k_script_boolean_not>
{
	typedef t_editor_script_unary_logical_expression<k_script_boolean_not> t_class;
};

class t_editor_script_boolean_variable;

std::string get_description(t_editor_script_boolean_variable const& expression);

template <>
struct t_editor_script_boolean_expression_class<k_script_boolean_variable>
{
	typedef t_editor_script_boolean_variable t_class;
};

class t_editor_script_boolean_variable : public t_editor_script_boolean_expression_subtype_base<k_script_boolean_variable>
{
public:
	std::string const& get_name() const
	{
		return m_name;
	}

protected:
	virtual bool write_data(std::streambuf& stream) const;

private:
	std::string m_name;
}; // SIZE(t_editor_script_boolean_variable, 0x14)

bool operator==(t_editor_script_boolean_variable const& left, t_editor_script_boolean_variable const& right);

#endif
