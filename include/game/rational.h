// A fraction in its lowest terms, with a denominator above 0.
#ifndef RATIONAL_H
#define RATIONAL_H

inline int greatest_common_divisor(int left, int right)
{
	int remainder;

	if (left < 0)
		left = -left;
	if (right < 0)
		right = -right;
	while (right != 0)
	{
		remainder = left % right;
		left = right;
		right = remainder;
	}
	return left;
}

template <class t_type>
class t_rational
{
public:
	t_rational(t_type numerator, t_type denominator)
	{
		m_numerator = numerator;
		m_denominator = denominator;
		normalize();
	}
	t_rational(t_type value)
	{
		m_numerator = value;
		m_denominator = 1;
	}
	t_rational(t_rational const& other)
	{
		m_numerator = other.m_numerator;
		m_denominator = other.m_denominator;
	}

	t_type denominator() const
	{
		return m_denominator;
	}
	t_type numerator() const
	{
		return m_numerator;
	}

	t_rational& operator+=(t_rational const& other)
	{
		t_type divisor = greatest_common_divisor(m_denominator, other.m_denominator);
		t_type multiple = other.m_denominator / divisor * m_denominator;

		m_numerator = multiple / m_denominator * m_numerator + multiple / other.m_denominator * other.m_numerator;
		m_denominator = multiple;
		normalize();
		return *this;
	}
	t_rational& operator-=(t_rational const& other)
	{
		t_type divisor = greatest_common_divisor(m_denominator, other.m_denominator);
		t_type multiple = other.m_denominator / divisor * m_denominator;

		m_numerator = multiple / m_denominator * m_numerator - multiple / other.m_denominator * other.m_numerator;
		m_denominator = multiple;
		normalize();
		return *this;
	}
	t_rational& operator*=(t_rational const& other)
	{
		t_type divisor_1 = greatest_common_divisor(m_numerator, other.m_denominator);
		t_type divisor_2 = greatest_common_divisor(other.m_numerator, m_denominator);

		m_numerator = m_numerator / divisor_1 * (other.m_numerator / divisor_2);
		m_denominator = m_denominator / divisor_2 * (other.m_denominator / divisor_1);
		return *this;
	}
	t_rational& operator/=(t_rational const& other)
	{
		t_type divisor_1 = greatest_common_divisor(m_numerator, other.m_numerator);
		t_type divisor_2 = greatest_common_divisor(m_denominator, other.m_denominator);

		m_numerator = m_numerator / divisor_1 * (other.m_denominator / divisor_2);
		m_denominator = m_denominator / divisor_2 * (other.m_numerator / divisor_1);
		return *this;
	}

private:
	void normalize()
	{
		t_type divisor = greatest_common_divisor(m_numerator, m_denominator);

		m_numerator /= divisor;
		m_denominator /= divisor;
		if (m_denominator < 0)
		{
			m_numerator = -m_numerator;
			m_denominator = -m_denominator;
		}
	}

	t_type m_numerator;
	t_type m_denominator;
};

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

inline bool operator<(t_rational<int> const& left, t_rational<int> const& right)
{
	return rational_details::less_than_helper(left, right);
}

inline bool operator>=(t_rational<int> const& left, t_rational<int> const& right)
{
	return !rational_details::less_than_helper(left, right);
}

inline t_rational<int> operator+(t_rational<int> const& left, t_rational<int> const& right)
{
	t_rational<int> result(left);

	result += right;
	return result;
}

inline t_rational<int> operator-(t_rational<int> const& left, t_rational<int> const& right)
{
	t_rational<int> result(left);

	result -= right;
	return result;
}

inline t_rational<int> operator*(t_rational<int> const& left, t_rational<int> const& right)
{
	t_rational<int> result(left);

	result *= right;
	return result;
}

inline t_rational<int> operator/(t_rational<int> const& left, t_rational<int> const& right)
{
	t_rational<int> result(left);

	result /= right;
	return result;
}

inline int round_down(t_rational<int> const& value)
{
	int result = value.numerator() / value.denominator();

	if (value.numerator() < 0 && value.numerator() % value.denominator() != 0)
		result--;
	return result;
}

inline int round_to_nearest(t_rational<int> const& value)
{
	int result = value.numerator() / value.denominator();
	int remainder = value.numerator() % value.denominator();

	if (value.numerator() < 0)
	{
		if (-remainder * 2 > value.denominator())
			result--;
	}
	else
	{
		if (remainder * 2 >= value.denominator())
			result++;
	}
	return result;
}

inline int round_toward_zero(t_rational<int> const& value)
{
	return value.numerator() / value.denominator();
}

#endif
