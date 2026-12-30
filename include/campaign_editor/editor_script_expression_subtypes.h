// The operands of a script expression. Copies own independent copies of their operands.
#ifndef EDITOR_SCRIPT_EXPRESSION_SUBTYPES_H
#define EDITOR_SCRIPT_EXPRESSION_SUBTYPES_H

#include <exception>
#include <string>

#include "fixed_ints.h"
#include "editor_script_boolean_expression_subtype_base.h"
#include "editor_script_numeric_expression_subtype_base.h"
#include "owned_ptr.h"
#include "streambuf_operators.h"
#include "string_import_export.h"

class t_failed_to_read_expression : public std::exception
{
public:
	virtual char const* what() const noexcept;
};

template <class t_subexpression>
class t_editor_script_binary_expression
{
public:
	t_editor_script_binary_expression(std::unique_ptr<t_subexpression> left_subexpression,
                                   std::unique_ptr<t_subexpression> right_subexpression);
	t_editor_script_binary_expression(std::streambuf& stream, i32 version);
	t_editor_script_binary_expression(t_editor_script_binary_expression const& other);

	t_subexpression& get_left_subexpression()
	{
		return *m_left_subexpression_ptr;
	}
	t_subexpression const& get_left_subexpression() const
	{
		return *m_left_subexpression_ptr;
	}
	t_subexpression& get_right_subexpression()
	{
		return *m_right_subexpression_ptr;
	}
	t_subexpression const& get_right_subexpression() const
	{
		return *m_right_subexpression_ptr;
	}

protected:
	void export_operands(std::ostream& stream) const;
	void import_operands(std::istream& stream);
	bool operands_have_text() const;
	bool write_operands(std::streambuf& stream) const;

private:
	t_owned_ptr<t_subexpression> m_left_subexpression_ptr;
	t_owned_ptr<t_subexpression> m_right_subexpression_ptr;
};

template <class t_subexpression>
t_editor_script_binary_expression<t_subexpression>::t_editor_script_binary_expression(
	std::unique_ptr<t_subexpression> left_subexpression, std::unique_ptr<t_subexpression> right_subexpression)
	: m_left_subexpression_ptr(std::move(left_subexpression)), m_right_subexpression_ptr(std::move(right_subexpression))
{
}

template <class t_subexpression>
t_editor_script_binary_expression<t_subexpression>::t_editor_script_binary_expression(
	t_editor_script_binary_expression const& other)
	: m_left_subexpression_ptr(other.m_left_subexpression_ptr->clone()),
	  m_right_subexpression_ptr(other.m_right_subexpression_ptr->clone())
{
}

template <class t_subexpression>
void t_editor_script_binary_expression<t_subexpression>::export_operands(std::ostream& stream) const
{
	get_left_subexpression().export_text(stream);
	get_right_subexpression().export_text(stream);
}

template <class t_subexpression>
void t_editor_script_binary_expression<t_subexpression>::import_operands(std::istream& stream)
{
	get_left_subexpression().import_text(stream);
	get_right_subexpression().import_text(stream);
}

template <class t_subexpression>
bool t_editor_script_binary_expression<t_subexpression>::operands_have_text() const
{
	return get_left_subexpression().has_text() || get_right_subexpression().has_text();
}

template <class t_subexpression>
bool t_editor_script_binary_expression<t_subexpression>::write_operands(std::streambuf& stream) const
{
	return get_left_subexpression().write(stream) && get_right_subexpression().write(stream);
}

template <class t_subexpression>
t_editor_script_binary_expression<t_subexpression>::t_editor_script_binary_expression(
	std::streambuf& stream, i32 version)
{
	m_left_subexpression_ptr = t_subexpression::read(stream, version);
	if (m_left_subexpression_ptr.get() == NULL)
		throw t_failed_to_read_expression();
	m_right_subexpression_ptr = t_subexpression::read(stream, version);
	if (m_right_subexpression_ptr.get() == NULL)
		throw t_failed_to_read_expression();
}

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
	t_editor_script_unary_expression(std::unique_ptr<t_subexpression> subexpression);
	t_editor_script_unary_expression(std::streambuf& stream, i32 version);
	t_editor_script_unary_expression(t_editor_script_unary_expression const& other);

	t_subexpression& get_subexpression()
	{
		return *m_subexpression_ptr;
	}
	t_subexpression const& get_subexpression() const
	{
		return *m_subexpression_ptr;
	}

private:
	t_owned_ptr<t_subexpression> m_subexpression_ptr;
};

template <class t_subexpression>
t_editor_script_unary_expression<t_subexpression>::t_editor_script_unary_expression(
	std::unique_ptr<t_subexpression> subexpression)
	: m_subexpression_ptr(std::move(subexpression))
{
}

template <class t_subexpression>
t_editor_script_unary_expression<t_subexpression>::t_editor_script_unary_expression(std::streambuf& stream, i32 version)
{
	m_subexpression_ptr = t_subexpression::read(stream, version);
	if (m_subexpression_ptr.get() == NULL)
		throw t_failed_to_read_expression();
}

template <class t_subexpression>
t_editor_script_unary_expression<t_subexpression>::t_editor_script_unary_expression(
	t_editor_script_unary_expression const& other)
	: m_subexpression_ptr(other.m_subexpression_ptr->clone())
{
}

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
	t_editor_script_binary_arithmetic_expression(std::unique_ptr<t_editor_script_numeric_expression> left,
                                              std::unique_ptr<t_editor_script_numeric_expression> right);
	t_editor_script_binary_arithmetic_expression(std::streambuf& stream, i32 version);

	virtual void export_text(std::ostream& stream) const;
	virtual bool has_text() const;
	virtual void import_text(std::istream& stream);

protected:
	virtual bool write_data(std::streambuf& stream) const;
};

// These compare the operands, for a kind that is made of others. Without them a standard compiler prefers the operator
// for any two expressions of editor_script_expression.h to the template for t_editor_script_binary_expression, and that
// operator calls equals, which is where the question comes from: it never ends. Visual C++ 6 takes the template.
template <t_script_numeric_expression_type t_type>
inline bool operator==(t_editor_script_binary_arithmetic_expression<t_type> const& left,
                       t_editor_script_binary_arithmetic_expression<t_type> const& right)
{
	typedef t_editor_script_binary_expression<t_editor_script_numeric_expression> t_operands;

	return static_cast<t_operands const&>(left) == static_cast<t_operands const&>(right);
}

template <t_script_numeric_expression_type t_type>
t_editor_script_binary_arithmetic_expression<t_type>::t_editor_script_binary_arithmetic_expression(
	std::unique_ptr<t_editor_script_numeric_expression> left, std::unique_ptr<t_editor_script_numeric_expression> right)
	: t_editor_script_binary_expression<t_editor_script_numeric_expression>(std::move(left), std::move(right))
{
}

template <t_script_numeric_expression_type t_type>
void t_editor_script_binary_arithmetic_expression<t_type>::export_text(std::ostream& stream) const
{
	t_editor_script_numeric_expression::export_text(stream);
	export_operands(stream);
}

template <t_script_numeric_expression_type t_type>
bool t_editor_script_binary_arithmetic_expression<t_type>::has_text() const
{
	return t_editor_script_numeric_expression::has_text()
	    || operands_have_text();
}

template <t_script_numeric_expression_type t_type>
void t_editor_script_binary_arithmetic_expression<t_type>::import_text(std::istream& stream)
{
	try
	{
		t_editor_script_numeric_expression::import_text(stream);
		import_operands(stream);
	}
	catch (t_import_text_error const&)
	{
		typedef t_typed_import_text_error<t_editor_script_numeric_expression, t_import_text_error> t_base_error;

		throw t_typed_import_text_error<t_editor_script_binary_arithmetic_expression, t_base_error>();
	}
}

template <t_script_numeric_expression_type t_type>
bool t_editor_script_binary_arithmetic_expression<t_type>::write_data(std::streambuf& stream) const
{
	return write_operands(stream);
}

template <t_script_numeric_expression_type t_type>
t_editor_script_binary_arithmetic_expression<t_type>::t_editor_script_binary_arithmetic_expression(
	std::streambuf& stream, i32 version)
	: t_editor_script_binary_expression<t_editor_script_numeric_expression>(stream, version)
{
}

template <t_script_numeric_expression_type t_type>
class t_editor_script_additive_expression : public t_editor_script_binary_arithmetic_expression<t_type>
{
public:
	t_editor_script_additive_expression(std::unique_ptr<t_editor_script_numeric_expression> left,
                                     std::unique_ptr<t_editor_script_numeric_expression> right);
	t_editor_script_additive_expression(std::streambuf& stream, i32 version);

	virtual bool is_additive() const
	{
		return true;
	}
};

template <t_script_numeric_expression_type t_type>
t_editor_script_additive_expression<t_type>::t_editor_script_additive_expression(
	std::unique_ptr<t_editor_script_numeric_expression> left, std::unique_ptr<t_editor_script_numeric_expression> right)
	: t_editor_script_binary_arithmetic_expression<t_type>(std::move(left), std::move(right))
{
}

template <t_script_numeric_expression_type t_type>
t_editor_script_additive_expression<t_type>::t_editor_script_additive_expression(std::streambuf& stream, i32 version)
	: t_editor_script_binary_arithmetic_expression<t_type>(stream, version)
{
}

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
public:
	t_editor_script_multiplicative_expression(std::unique_ptr<t_editor_script_numeric_expression> left,
                                           std::unique_ptr<t_editor_script_numeric_expression> right);
	t_editor_script_multiplicative_expression(std::streambuf& stream, i32 version);

	virtual bool is_multiplicative() const
	{
		return true;
	}
};

template <t_script_numeric_expression_type t_type>
t_editor_script_multiplicative_expression<t_type>::t_editor_script_multiplicative_expression(
	std::unique_ptr<t_editor_script_numeric_expression> left, std::unique_ptr<t_editor_script_numeric_expression> right)
	: t_editor_script_binary_arithmetic_expression<t_type>(std::move(left), std::move(right))
{
}

template <t_script_numeric_expression_type t_type>
t_editor_script_multiplicative_expression<t_type>::t_editor_script_multiplicative_expression(std::streambuf& stream,
                                                                                             i32 version)
	: t_editor_script_binary_arithmetic_expression<t_type>(stream, version)
{
}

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
	t_editor_script_unary_arithmetic_expression(std::unique_ptr<t_editor_script_numeric_expression> operand);
	t_editor_script_unary_arithmetic_expression(std::streambuf& stream, i32 version);

	virtual void export_text(std::ostream& stream) const;
	virtual bool has_text() const;
	virtual void import_text(std::istream& stream);

protected:
	virtual bool write_data(std::streambuf& stream) const;
};

template <t_script_numeric_expression_type t_type>
inline bool operator==(t_editor_script_unary_arithmetic_expression<t_type> const& left,
                       t_editor_script_unary_arithmetic_expression<t_type> const& right)
{
	typedef t_editor_script_unary_expression<t_editor_script_numeric_expression> t_operands;

	return static_cast<t_operands const&>(left) == static_cast<t_operands const&>(right);
}

template <t_script_numeric_expression_type t_type>
t_editor_script_unary_arithmetic_expression<t_type>::t_editor_script_unary_arithmetic_expression(
	std::unique_ptr<t_editor_script_numeric_expression> operand)
	: t_editor_script_unary_expression<t_editor_script_numeric_expression>(std::move(operand))
{
}

template <t_script_numeric_expression_type t_type>
t_editor_script_unary_arithmetic_expression<t_type>::t_editor_script_unary_arithmetic_expression(std::streambuf& stream,
                                                                                                 i32 version)
	: t_editor_script_unary_expression<t_editor_script_numeric_expression>(stream, version)
{
}

template <t_script_numeric_expression_type t_type>
void t_editor_script_unary_arithmetic_expression<t_type>::export_text(std::ostream& stream) const
{
	t_editor_script_numeric_expression::export_text(stream);
	get_subexpression().export_text(stream);
}

template <t_script_numeric_expression_type t_type>
bool t_editor_script_unary_arithmetic_expression<t_type>::has_text() const
{
	return t_editor_script_numeric_expression::has_text()
	    || get_subexpression().has_text();
}

template <t_script_numeric_expression_type t_type>
void t_editor_script_unary_arithmetic_expression<t_type>::import_text(std::istream& stream)
{
	try
	{
		t_editor_script_numeric_expression::import_text(stream);
		get_subexpression().import_text(stream);
	}
	catch (t_import_text_error const&)
	{
		typedef t_typed_import_text_error<t_editor_script_numeric_expression, t_import_text_error> t_base_error;

		throw t_typed_import_text_error<t_editor_script_unary_arithmetic_expression, t_base_error>();
	}
}

template <t_script_numeric_expression_type t_type>
bool t_editor_script_unary_arithmetic_expression<t_type>::write_data(std::streambuf& stream) const
{
	return get_subexpression().write(stream);
}

std::string get_description(t_editor_script_unary_arithmetic_expression<k_script_numeric_negate> const& expression);

template <>
struct t_editor_script_numeric_expression_class<k_script_numeric_negate>
{
	typedef t_editor_script_unary_arithmetic_expression<k_script_numeric_negate> t_class;
};

std::string get_description(t_editor_script_numeric_variable const& expression);

template <>
struct t_editor_script_numeric_expression_class<k_script_numeric_variable>
{
	typedef t_editor_script_numeric_variable t_class;
};

class t_editor_script_numeric_variable : public t_editor_script_numeric_expression_subtype_base<k_script_numeric_variable>
{
public:
	t_editor_script_numeric_variable(std::string const& name)
		: m_name(name)
	{
	}
	t_editor_script_numeric_variable(std::streambuf& stream, i32 version);

	std::string const& get_name() const
	{
		return m_name;
	}

protected:
	virtual bool write_data(std::streambuf& stream) const;

private:
	std::string m_name;
};

bool operator==(t_editor_script_numeric_variable const& left, t_editor_script_numeric_variable const& right);

template <t_script_boolean_expression_type t_type>
class t_editor_script_binary_logical_expression : public t_editor_script_boolean_expression_subtype_base<t_type>,
                                                  public t_editor_script_binary_expression<t_editor_script_boolean_expression>
{
public:
	t_editor_script_binary_logical_expression(std::unique_ptr<t_editor_script_boolean_expression> left,
                                           std::unique_ptr<t_editor_script_boolean_expression> right);
	t_editor_script_binary_logical_expression(std::streambuf& stream, i32 version);

	virtual void export_text(std::ostream& stream) const;
	virtual bool has_text() const;
	virtual void import_text(std::istream& stream);
	virtual bool is_binary_logical() const
	{
		return true;
	}

protected:
	virtual bool write_data(std::streambuf& stream) const;
};

template <t_script_boolean_expression_type t_type>
inline bool operator==(t_editor_script_binary_logical_expression<t_type> const& left,
                       t_editor_script_binary_logical_expression<t_type> const& right)
{
	typedef t_editor_script_binary_expression<t_editor_script_boolean_expression> t_operands;

	return static_cast<t_operands const&>(left) == static_cast<t_operands const&>(right);
}

template <t_script_boolean_expression_type t_type>
t_editor_script_binary_logical_expression<t_type>::t_editor_script_binary_logical_expression(
	std::unique_ptr<t_editor_script_boolean_expression> left, std::unique_ptr<t_editor_script_boolean_expression> right)
	: t_editor_script_binary_expression<t_editor_script_boolean_expression>(std::move(left), std::move(right))
{
}

template <t_script_boolean_expression_type t_type>
void t_editor_script_binary_logical_expression<t_type>::export_text(std::ostream& stream) const
{
	t_editor_script_boolean_expression::export_text(stream);
	export_operands(stream);
}

template <t_script_boolean_expression_type t_type>
bool t_editor_script_binary_logical_expression<t_type>::has_text() const
{
	return t_editor_script_boolean_expression::has_text()
	    || operands_have_text();
}

template <t_script_boolean_expression_type t_type>
void t_editor_script_binary_logical_expression<t_type>::import_text(std::istream& stream)
{
	try
	{
		t_editor_script_boolean_expression::import_text(stream);
		import_operands(stream);
	}
	catch (t_import_text_error const&)
	{
		typedef t_typed_import_text_error<t_editor_script_boolean_expression, t_import_text_error> t_base_error;

		throw t_typed_import_text_error<t_editor_script_binary_logical_expression, t_base_error>();
	}
}

template <t_script_boolean_expression_type t_type>
bool t_editor_script_binary_logical_expression<t_type>::write_data(std::streambuf& stream) const
{
	return write_operands(stream);
}

template <t_script_boolean_expression_type t_type>
t_editor_script_binary_logical_expression<t_type>::t_editor_script_binary_logical_expression(
	std::streambuf& stream, i32 version)
	: t_editor_script_binary_expression<t_editor_script_boolean_expression>(stream, version)
{
}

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
	t_editor_script_relational_expression(std::unique_ptr<t_editor_script_numeric_expression> left,
                                       std::unique_ptr<t_editor_script_numeric_expression> right);
	t_editor_script_relational_expression(std::streambuf& stream, i32 version);

	virtual void export_text(std::ostream& stream) const;
	virtual bool has_text() const;
	virtual void import_text(std::istream& stream);

protected:
	virtual bool write_data(std::streambuf& stream) const;
};

template <t_script_boolean_expression_type t_type>
inline bool operator==(t_editor_script_relational_expression<t_type> const& left,
                       t_editor_script_relational_expression<t_type> const& right)
{
	typedef t_editor_script_binary_expression<t_editor_script_numeric_expression> t_operands;

	return static_cast<t_operands const&>(left) == static_cast<t_operands const&>(right);
}

template <t_script_boolean_expression_type t_type>
t_editor_script_relational_expression<t_type>::t_editor_script_relational_expression(
	std::unique_ptr<t_editor_script_numeric_expression> left, std::unique_ptr<t_editor_script_numeric_expression> right)
	: t_editor_script_binary_expression<t_editor_script_numeric_expression>(std::move(left), std::move(right))
{
}

template <t_script_boolean_expression_type t_type>
void t_editor_script_relational_expression<t_type>::export_text(std::ostream& stream) const
{
	t_editor_script_boolean_expression::export_text(stream);
	export_operands(stream);
}

template <t_script_boolean_expression_type t_type>
bool t_editor_script_relational_expression<t_type>::has_text() const
{
	return t_editor_script_boolean_expression::has_text()
	    || operands_have_text();
}

template <t_script_boolean_expression_type t_type>
void t_editor_script_relational_expression<t_type>::import_text(std::istream& stream)
{
	try
	{
		t_editor_script_boolean_expression::import_text(stream);
		import_operands(stream);
	}
	catch (t_import_text_error const&)
	{
		typedef t_typed_import_text_error<t_editor_script_boolean_expression, t_import_text_error> t_base_error;

		throw t_typed_import_text_error<t_editor_script_relational_expression, t_base_error>();
	}
}

template <t_script_boolean_expression_type t_type>
bool t_editor_script_relational_expression<t_type>::write_data(std::streambuf& stream) const
{
	return write_operands(stream);
}

template <t_script_boolean_expression_type t_type>
t_editor_script_relational_expression<t_type>::t_editor_script_relational_expression(
	std::streambuf& stream, i32 version)
	: t_editor_script_binary_expression<t_editor_script_numeric_expression>(stream, version)
{
}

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
	t_editor_script_unary_logical_expression(std::unique_ptr<t_editor_script_boolean_expression> operand);
	t_editor_script_unary_logical_expression(std::streambuf& stream, i32 version);

	virtual void export_text(std::ostream& stream) const;
	virtual bool has_text() const;
	virtual void import_text(std::istream& stream);

protected:
	virtual bool write_data(std::streambuf& stream) const;
};

template <t_script_boolean_expression_type t_type>
inline bool operator==(t_editor_script_unary_logical_expression<t_type> const& left,
                       t_editor_script_unary_logical_expression<t_type> const& right)
{
	typedef t_editor_script_unary_expression<t_editor_script_boolean_expression> t_operands;

	return static_cast<t_operands const&>(left) == static_cast<t_operands const&>(right);
}

template <t_script_boolean_expression_type t_type>
t_editor_script_unary_logical_expression<t_type>::t_editor_script_unary_logical_expression(
	std::unique_ptr<t_editor_script_boolean_expression> operand)
	: t_editor_script_unary_expression<t_editor_script_boolean_expression>(std::move(operand))
{
}

template <t_script_boolean_expression_type t_type>
t_editor_script_unary_logical_expression<t_type>::t_editor_script_unary_logical_expression(
	std::streambuf& stream, i32 version)
	: t_editor_script_unary_expression<t_editor_script_boolean_expression>(stream, version)
{
}

template <t_script_boolean_expression_type t_type>
void t_editor_script_unary_logical_expression<t_type>::export_text(std::ostream& stream) const
{
	t_editor_script_boolean_expression::export_text(stream);
	get_subexpression().export_text(stream);
}

template <t_script_boolean_expression_type t_type>
bool t_editor_script_unary_logical_expression<t_type>::has_text() const
{
	return t_editor_script_boolean_expression::has_text()
	    || get_subexpression().has_text();
}

template <t_script_boolean_expression_type t_type>
void t_editor_script_unary_logical_expression<t_type>::import_text(std::istream& stream)
{
	try
	{
		t_editor_script_boolean_expression::import_text(stream);
		get_subexpression().import_text(stream);
	}
	catch (t_import_text_error const&)
	{
		typedef t_typed_import_text_error<t_editor_script_boolean_expression, t_import_text_error> t_base_error;

		throw t_typed_import_text_error<t_editor_script_unary_logical_expression, t_base_error>();
	}
}

template <t_script_boolean_expression_type t_type>
bool t_editor_script_unary_logical_expression<t_type>::write_data(std::streambuf& stream) const
{
	return get_subexpression().write(stream);
}

std::string get_description(t_editor_script_unary_logical_expression<k_script_boolean_not> const& expression);

template <>
struct t_editor_script_boolean_expression_class<k_script_boolean_not>
{
	typedef t_editor_script_unary_logical_expression<k_script_boolean_not> t_class;
};

std::string get_description(t_editor_script_boolean_variable const& expression);

template <>
struct t_editor_script_boolean_expression_class<k_script_boolean_variable>
{
	typedef t_editor_script_boolean_variable t_class;
};

class t_editor_script_boolean_variable : public t_editor_script_boolean_expression_subtype_base<k_script_boolean_variable>
{
public:
	t_editor_script_boolean_variable(std::string const& name)
		: m_name(name)
	{
	}
	t_editor_script_boolean_variable(std::streambuf& stream, i32 version);

	std::string const& get_name() const
	{
		return m_name;
	}

protected:
	virtual bool write_data(std::streambuf& stream) const;

private:
	std::string m_name;
};

bool operator==(t_editor_script_boolean_variable const& left, t_editor_script_boolean_variable const& right);

#endif
