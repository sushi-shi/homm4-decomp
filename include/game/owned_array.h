// A pointer that deletes its array. The array form of t_owned_ptr.
//
// Evidence: the debug map has the members among the function templates, behind those of
// t_owned_ptr, so their bodies stand outside of the class.
#ifndef OWNED_ARRAY_H
#define OWNED_ARRAY_H

#include <assert.h>
#include <algorithm>

#include "uncopyable.h"

template <class t_type>
class t_owned_array : private t_uncopyable
{
public:
	t_owned_array(t_type* array = 0);
	~t_owned_array();

	t_type* get() const;
	void    reset(t_type* new_array = 0);
	void    swap(t_owned_array& other);
	t_type& operator[](int index) const;

private:
	t_type* m_array;
};

template <class t_type>
t_owned_array<t_type>::t_owned_array(t_type* array)
	: m_array(array)
{
}

template <class t_type>
t_owned_array<t_type>::~t_owned_array()
{
	delete[] m_array;
}

template <class t_type>
t_type* t_owned_array<t_type>::get() const
{
	return m_array;
}

template <class t_type>
void t_owned_array<t_type>::reset(t_type* new_array)
{
	assert(new_array == 0 || new_array != m_array);
	std::swap(m_array, new_array);
	delete[] new_array;
}

template <class t_type>
void t_owned_array<t_type>::swap(t_owned_array& other)
{
	std::swap(m_array, other.m_array);
}

template <class t_type>
t_type& t_owned_array<t_type>::operator[](int index) const
{
	return m_array[index];
}

#endif
