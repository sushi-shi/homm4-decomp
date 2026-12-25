// A fixed number of integers that are added and compared as one value.
//
// Evidence: size_t, as in static_vector.h. With int the compiler stops with C1001 where this header
// stands behind get_element_help (interface_help.h), as in seminary_window and town_prison_window.
#ifndef INT_ARRAY_H
#define INT_ARRAY_H

#include <stddef.h>

template <size_t t_size>
class t_int_array
{
public:
	t_int_array();

	// How many of them are not zero.
	int        get_count() const;
	int        get_sum() const;
	int&       operator[](int index);
	int        operator[](int index) const;
	int const* get() const;

	t_int_array& operator+=(t_int_array const& other);
	t_int_array& operator-=(t_int_array const& other);
	t_int_array& operator*=(int factor);
	void         set(int value);

protected:
	int m_data[t_size];
};

template <size_t t_size>
t_int_array<t_size>::t_int_array()
{
	set(0);
}

template <size_t t_size>
int t_int_array<t_size>::get_count() const
{
	int        result = 0;
	int const* ptr = m_data;
	int        count = t_size;

	while (count--)
	{
		if (*ptr++ != 0)
			result++;
	}
	return result;
}

template <size_t t_size>
int t_int_array<t_size>::get_sum() const
{
	int const* ptr = m_data;
	int        result = 0;
	int        count = t_size;

	while (count--)
		result += *ptr++;
	return result;
}

template <size_t t_size>
int t_int_array<t_size>::operator[](int index) const
{
	return m_data[index];
}

template <size_t t_size>
int& t_int_array<t_size>::operator[](int index)
{
	return m_data[index];
}

template <size_t t_size>
int const* t_int_array<t_size>::get() const
{
	return m_data;
}

template <size_t t_size>
t_int_array<t_size>& t_int_array<t_size>::operator+=(t_int_array const& other)
{
	int*       ptr = m_data;
	int const* other_ptr = other.m_data;
	int        count = t_size;

	while (count--)
		*ptr++ += *other_ptr++;
	return *this;
}

// Evidence: the pointer to the other array comes first here, unlike in operator+=:
// calculate_scores (0x0081ad30) takes the address of its own array only after the call that makes
// the other one, with both compilers.
template <size_t t_size>
t_int_array<t_size>& t_int_array<t_size>::operator-=(t_int_array const& other)
{
	int const* other_ptr = other.m_data;
	int*       ptr = m_data;
	int        count = t_size;

	while (count--)
		*ptr++ -= *other_ptr++;
	return *this;
}

template <size_t t_size>
t_int_array<t_size>& t_int_array<t_size>::operator*=(int factor)
{
	int* ptr = m_data;
	int  count = t_size;

	while (count--)
		*ptr++ *= factor;
	return *this;
}

template <size_t t_size>
void t_int_array<t_size>::set(int value)
{
	int* ptr = m_data;
	int  count = t_size;

	while (count--)
		*ptr++ = value;
}

#endif
