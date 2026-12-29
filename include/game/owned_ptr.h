// A pointer that deletes its object. Unlike std::auto_ptr it cannot be copied.
#ifndef OWNED_PTR_H
#define OWNED_PTR_H

#include <assert.h>
#include <memory>

#include "uncopyable.h"

template <class t_type>
class t_owned_ptr : private t_uncopyable
{
public:
	t_owned_ptr(t_type* ptr = NULL);
	t_owned_ptr(std::auto_ptr<t_type> ptr);
	~t_owned_ptr();

	t_type*      get() const;
	t_type*      release();
	void         reset(t_type* new_ptr = NULL);
	void         swap(t_owned_ptr& other);
	t_type&      operator*() const;
	t_type*      operator->() const;
	t_owned_ptr& operator=(std::auto_ptr<t_type> new_ptr);

private:
	t_type* m_ptr;
};

template <class t_type>
t_owned_ptr<t_type>::t_owned_ptr(t_type* ptr)
	: m_ptr(ptr)
{
}

template <class t_type>
t_owned_ptr<t_type>::t_owned_ptr(std::auto_ptr<t_type> ptr)
	: m_ptr(ptr.release())
{
}

template <class t_type>
t_owned_ptr<t_type>::~t_owned_ptr()
{
	delete m_ptr;
}

template <class t_type>
t_owned_ptr<t_type>& t_owned_ptr<t_type>::operator=(std::auto_ptr<t_type> new_ptr)
{
	assert(new_ptr.get() == NULL || new_ptr.get() != m_ptr);
	delete m_ptr;
	m_ptr = new_ptr.release();
	return *this;
}

template <class t_type>
t_type* t_owned_ptr<t_type>::get() const
{
	return m_ptr;
}

template <class t_type>
t_type& t_owned_ptr<t_type>::operator*() const
{
	return *m_ptr;
}

template <class t_type>
t_type* t_owned_ptr<t_type>::operator->() const
{
	return m_ptr;
}

template <class t_type>
t_type* t_owned_ptr<t_type>::release()
{
	t_type* result = m_ptr;

	m_ptr = NULL;
	return result;
}

template <class t_type>
void t_owned_ptr<t_type>::reset(t_type* new_ptr)
{
	assert(new_ptr == NULL || new_ptr != m_ptr);
	std::swap(m_ptr, new_ptr);
	delete new_ptr;
}

template <class t_type>
void t_owned_ptr<t_type>::swap(t_owned_ptr& other)
{
	std::swap(m_ptr, other.m_ptr);
}

// A pointer that deletes its array. The array form of t_owned_ptr.
//
// Evidence: the debug map has the members among the function templates, behind those of
// t_owned_ptr, so their bodies stand outside of the class. The debug build has no path of another
// file for the assertion of reset, whose line is the 128th or a later one.
template <class t_type>
class t_owned_array : private t_uncopyable
{
public:
	t_owned_array(t_type* array = NULL);
	~t_owned_array();

	t_type* get() const;
	void    reset(t_type* new_array = NULL);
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
	assert(new_array == NULL || new_array != m_array);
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
