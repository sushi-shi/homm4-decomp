// A pointer that deletes its array. The array form of t_owned_ptr.
#ifndef OWNED_ARRAY_H
#define OWNED_ARRAY_H

#include <assert.h>
#include <algorithm>

#include "uncopyable.h"

template <class t_type>
class t_owned_array : private t_uncopyable
{
public:
	t_owned_array(t_type* array = 0)
		: m_array(array)
	{
	}
	~t_owned_array()
	{
		delete[] m_array;
	}

	t_type* get() const
	{
		return m_array;
	}
	t_type& operator[](int index) const
	{
		return m_array[index];
	}
	void reset(t_type* new_array = 0)
	{
		assert(new_array == 0 || new_array != m_array);
		std::swap(m_array, new_array);
		delete[] new_array;
	}
	void swap(t_owned_array& other)
	{
		std::swap(m_array, other.m_array);
	}

private:
	t_type* m_array;
};

#endif
