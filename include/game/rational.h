// A fraction in its lowest terms, with a denominator above 0.
//
// Evidence: battlefield_window.cpp has a greatest_common_divisor(int, int) of its own in an unnamed
// namespace, so there the calls in this file are ambiguous. VC6 compiles a friend only where it is
// used, an ordinary inline operator always.
#ifndef RATIONAL_H
#define RATIONAL_H

#include <cassert>

#include "greatest_common_divisor.h"

template <class t_type>
class t_rational;

namespace rational_details
{
	template <class t_type>
	inline bool less_than_helper(t_rational<t_type> const& left, t_rational<t_type> const& right)
	{
		t_type divisor_1 = greatest_common_divisor(left.numerator(), right.numerator());
		t_type divisor_2 = greatest_common_divisor(left.denominator(), right.denominator());

		return left.numerator() / divisor_1 * (right.denominator() / divisor_2)
		       < right.numerator() / divisor_1 * (left.denominator() / divisor_2);
	}
}

template <class t_type>
class t_rational
{
public:
	t_rational(t_type numerator, t_type denominator);
	t_rational(t_type value);
	t_rational(t_rational const& other);

	t_type denominator() const;
	t_type numerator() const;

	t_rational& operator+=(t_rational const& other);
	t_rational& operator-=(t_rational const& other);
	t_rational& operator*=(t_rational const& other);
	t_rational& operator/=(t_rational const& other);

	friend bool operator<(t_rational const& left, t_rational const& right)
	{
		return rational_details::less_than_helper(left, right);
	}
	friend bool operator>=(t_rational const& left, t_rational const& right)
	{
		return !rational_details::less_than_helper(left, right);
	}
	friend t_rational operator+(t_rational const& left, t_rational const& right)
	{
		t_rational result = left;

		return result += right;
	}
	friend t_rational operator-(t_rational const& left, t_rational const& right)
	{
		t_rational result = left;

		return result -= right;
	}
	friend t_rational operator*(t_rational const& left, t_rational const& right)
	{
		t_rational result = left;

		return result *= right;
	}
	friend t_rational operator/(t_rational const& left, t_rational const& right)
	{
		t_rational result = left;

		return result /= right;
	}

private:
	void normalize();

	t_type m_numerator;
	t_type m_denominator;
};

template <class t_type>
t_rational<t_type>::t_rational(t_type numerator, t_type denominator)
{
	m_numerator = numerator;
	m_denominator = denominator;
	normalize();
}

template <class t_type>
t_rational<t_type>::t_rational(t_type value)
{
	m_numerator = value;
	m_denominator = 1;
}

template <class t_type>
t_rational<t_type>::t_rational(t_rational const& other)
{
	m_numerator = other.m_numerator;
	m_denominator = other.m_denominator;
}

template <class t_type>
t_type t_rational<t_type>::denominator() const
{
	return m_denominator;
}

template <class t_type>
t_type t_rational<t_type>::numerator() const
{
	return m_numerator;
}

template <class t_type>
t_rational<t_type>& t_rational<t_type>::operator+=(t_rational const& other)
{
	t_type multiple = least_common_multiple(m_denominator, other.m_denominator);

	m_numerator = m_numerator * (multiple / m_denominator) + other.m_numerator * (multiple / other.m_denominator);
	m_denominator = multiple;
	normalize();
	return *this;
}

template <class t_type>
t_rational<t_type>& t_rational<t_type>::operator-=(t_rational const& other)
{
	t_type multiple = least_common_multiple(m_denominator, other.m_denominator);

	m_numerator = m_numerator * (multiple / m_denominator) - other.m_numerator * (multiple / other.m_denominator);
	m_denominator = multiple;
	normalize();
	return *this;
}

template <class t_type>
t_rational<t_type>& t_rational<t_type>::operator*=(t_rational const& other)
{
	t_type divisor_1 = greatest_common_divisor(m_numerator, other.m_denominator);
	t_type divisor_2 = greatest_common_divisor(other.m_numerator, m_denominator);

	m_numerator = m_numerator / divisor_1 * (other.m_numerator / divisor_2);
	m_denominator = m_denominator / divisor_2 * (other.m_denominator / divisor_1);
	return *this;
}

template <class t_type>
t_rational<t_type>& t_rational<t_type>::operator/=(t_rational const& other)
{
	assert(other.m_numerator != 0);

	t_type divisor_1 = greatest_common_divisor(m_numerator, other.m_numerator);
	t_type divisor_2 = greatest_common_divisor(m_denominator, other.m_denominator);

	m_numerator = m_numerator / divisor_1 * (other.m_denominator / divisor_2);
	m_denominator = m_denominator / divisor_2 * (other.m_numerator / divisor_1);
	return *this;
}

template <class t_type>
void t_rational<t_type>::normalize()
{
	assert(m_denominator != 0);

	t_type divisor = greatest_common_divisor(m_numerator, m_denominator);

	m_numerator /= divisor;
	m_denominator /= divisor;
	if (m_denominator < 0)
	{
		m_numerator = -m_numerator;
		m_denominator = -m_denominator;
	}
}

// Evidence: in the debug build of battlefield these four stand among the instances of function
// templates, behind next_iterator and prior_iterator, and numerator() and denominator() a round
// behind them.
template <class t_type>
inline t_type round_down(t_rational<t_type> const& value)
{
	t_type result = value.numerator() / value.denominator();

	if (value.numerator() < 0 && value.numerator() % value.denominator() != 0)
		result--;
	return result;
}

template <class t_type>
inline t_type round_to_nearest(t_rational<t_type> const& value)
{
	t_type result = value.numerator() / value.denominator();
	t_type remainder = value.numerator() % value.denominator();

	if (value.numerator() >= 0)
	{
		assert(remainder >= 0);
		if (remainder * 2 >= value.denominator())
			result++;
	}
	else
	{
		assert(remainder <= 0);
		if (-remainder * 2 > value.denominator())
			result--;
	}
	return result;
}

template <class t_type>
inline t_type round_toward_zero(t_rational<t_type> const& value)
{
	return value.numerator() / value.denominator();
}

template <class t_type>
inline t_type as(t_rational<t_type> const& value)
{
	return value.numerator() / value.denominator();
}

#endif
