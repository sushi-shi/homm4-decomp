// A fixed number of integers that are added and compared as one value.
#ifndef INT_ARRAY_H
#define INT_ARRAY_H

#include <stddef.h>

#include "fixed_ints.h"

template <size_t t_size>
class t_int_array
{
public:
	t_int_array();

	// How many of them are not zero.
	i32        get_count() const;
	i32        get_sum() const;
	i32&       operator[](i32 index);
	i32        operator[](i32 index) const;
	i32 const* get() const;

	t_int_array& operator+=(t_int_array const& other);
	t_int_array& operator-=(t_int_array const& other);
	t_int_array& operator*=(i32 factor);
	void         set(i32 value);

protected:
	i32 m_data[t_size];
};

template <size_t t_size>
t_int_array<t_size>::t_int_array()
{
	set(0);
}

template <size_t t_size>
i32 t_int_array<t_size>::get_count() const
{
	i32        result = 0;
	i32 const* ptr = m_data;
	i32        count = t_size;

	while (count--)
	{
		if (*ptr++ != 0)
			result++;
	}
	return result;
}

template <size_t t_size>
i32 t_int_array<t_size>::get_sum() const
{
	i32 const* ptr = m_data;
	i32        result = 0;
	i32        count = t_size;

	while (count--)
		result += *ptr++;
	return result;
}

template <size_t t_size>
i32 t_int_array<t_size>::operator[](i32 index) const
{
	return m_data[index];
}

template <size_t t_size>
i32& t_int_array<t_size>::operator[](i32 index)
{
	return m_data[index];
}

template <size_t t_size>
i32 const* t_int_array<t_size>::get() const
{
	return m_data;
}

template <size_t t_size>
t_int_array<t_size>& t_int_array<t_size>::operator+=(t_int_array const& other)
{
	i32*       ptr = m_data;
	i32 const* other_ptr = other.m_data;
	i32        count = t_size;

	while (count--)
		*ptr++ += *other_ptr++;
	return *this;
}

template <size_t t_size>
t_int_array<t_size>& t_int_array<t_size>::operator-=(t_int_array const& other)
{
	i32 const* other_ptr = other.m_data;
	i32*       ptr = m_data;
	i32        count = t_size;

	while (count--)
		*ptr++ -= *other_ptr++;
	return *this;
}

template <size_t t_size>
t_int_array<t_size>& t_int_array<t_size>::operator*=(i32 factor)
{
	i32* ptr = m_data;
	i32  count = t_size;

	while (count--)
		*ptr++ *= factor;
	return *this;
}

template <size_t t_size>
void t_int_array<t_size>::set(i32 value)
{
	i32* ptr = m_data;
	i32  count = t_size;

	while (count--)
		*ptr++ = value;
}

#endif
