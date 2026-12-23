// Expressions made of one or two others. t_expression is the kind of the whole, and t_subexpression
// that of the parts.
#ifndef SCRIPT_COMPOUND_EXPRESSION_H
#define SCRIPT_COMPOUND_EXPRESSION_H

#include <assert.h>

#include "abstract_script_expression.h"

template <class t_expression, class t_subexpression>
class t_script_unary_expression : public t_expression
{
public:
	t_script_unary_expression();
	// The copy gets a subexpression of its own.
	t_script_unary_expression(t_script_unary_expression const& other);

	virtual bool read(std::streambuf& stream, int version);
	virtual bool read_from_map(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream) const;

	t_subexpression const& get_subexpression() const;

private:
	t_counted_ptr<t_subexpression> m_subexpression_ptr;
};

template <class t_expression, class t_subexpression>
inline t_script_unary_expression<t_expression, t_subexpression>::t_script_unary_expression()
{
}

template <class t_expression, class t_subexpression>
inline t_script_unary_expression<t_expression, t_subexpression>::t_script_unary_expression(
	t_script_unary_expression const& other)
	: t_expression(other)
{
	if (other.m_subexpression_ptr.get() != 0)
		m_subexpression_ptr = other.m_subexpression_ptr->clone();
}

template <class t_expression, class t_subexpression>
inline bool t_script_unary_expression<t_expression, t_subexpression>::read(std::streambuf& stream, int version)
{
	m_subexpression_ptr = t_subexpression::reconstruct(stream, version);
	return m_subexpression_ptr.get() != 0;
}

template <class t_expression, class t_subexpression>
inline bool t_script_unary_expression<t_expression, t_subexpression>::read_from_map(std::streambuf& stream,
                                                                                    int             version)
{
	m_subexpression_ptr = t_subexpression::reconstruct_from_map(stream, version);
	return m_subexpression_ptr.get() != 0;
}

template <class t_expression, class t_subexpression>
inline bool t_script_unary_expression<t_expression, t_subexpression>::write(std::streambuf& stream) const
{
	if (!t_expression::write(stream))
		return false;
	return m_subexpression_ptr->write(stream);
}

template <class t_expression, class t_subexpression>
inline t_subexpression const& t_script_unary_expression<t_expression, t_subexpression>::get_subexpression() const
{
	assert(m_subexpression_ptr.get() != 0);
	return *m_subexpression_ptr;
}

template <class t_expression, class t_subexpression>
class t_script_binary_expression : public t_expression
{
public:
	t_script_binary_expression();
	// The copy gets subexpressions of its own.
	t_script_binary_expression(t_script_binary_expression const& other);

	virtual bool read(std::streambuf& stream, int version);
	virtual bool read_from_map(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream) const;

	t_subexpression const& get_left_subexpression() const;
	t_subexpression const& get_right_subexpression() const;

private:
	t_counted_ptr<t_subexpression> m_left_subexpression_ptr;
	t_counted_ptr<t_subexpression> m_right_subexpression_ptr;
};

template <class t_expression, class t_subexpression>
inline t_script_binary_expression<t_expression, t_subexpression>::t_script_binary_expression()
{
}

template <class t_expression, class t_subexpression>
inline t_script_binary_expression<t_expression, t_subexpression>::t_script_binary_expression(
	t_script_binary_expression const& other)
	: t_expression(other)
{
	if (other.m_left_subexpression_ptr.get() != 0)
		m_left_subexpression_ptr = other.m_left_subexpression_ptr->clone();
	if (other.m_right_subexpression_ptr.get() != 0)
		m_right_subexpression_ptr = other.m_right_subexpression_ptr->clone();
}

template <class t_expression, class t_subexpression>
inline bool t_script_binary_expression<t_expression, t_subexpression>::read(std::streambuf& stream, int version)
{
	m_left_subexpression_ptr = t_subexpression::reconstruct(stream, version);
	if (m_left_subexpression_ptr.get() == 0)
		return false;
	m_right_subexpression_ptr = t_subexpression::reconstruct(stream, version);
	if (m_right_subexpression_ptr.get() == 0)
		return false;
	return true;
}

template <class t_expression, class t_subexpression>
inline bool t_script_binary_expression<t_expression, t_subexpression>::read_from_map(std::streambuf& stream,
                                                                                     int             version)
{
	m_left_subexpression_ptr = t_subexpression::reconstruct_from_map(stream, version);
	if (m_left_subexpression_ptr.get() == 0)
		return false;
	m_right_subexpression_ptr = t_subexpression::reconstruct_from_map(stream, version);
	if (m_right_subexpression_ptr.get() == 0)
		return false;
	return true;
}

template <class t_expression, class t_subexpression>
inline bool t_script_binary_expression<t_expression, t_subexpression>::write(std::streambuf& stream) const
{
	if (!t_expression::write(stream))
		return false;
	if (!m_left_subexpression_ptr->write(stream))
		return false;
	return m_right_subexpression_ptr->write(stream);
}

template <class t_expression, class t_subexpression>
inline t_subexpression const& t_script_binary_expression<t_expression, t_subexpression>::get_left_subexpression()
	const
{
	assert(m_left_subexpression_ptr.get() != 0);
	return *m_left_subexpression_ptr;
}

template <class t_expression, class t_subexpression>
inline t_subexpression const& t_script_binary_expression<t_expression, t_subexpression>::get_right_subexpression()
	const
{
	assert(m_right_subexpression_ptr.get() != 0);
	return *m_right_subexpression_ptr;
}

#endif
