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
	t_owned_ptr(t_type* ptr = 0);
	t_owned_ptr(std::auto_ptr<t_type> ptr);
	~t_owned_ptr();

	t_type*      get() const;
	t_type*      release();
	void         reset(t_type* new_ptr = 0);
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
	assert(new_ptr.get() == 0 || new_ptr.get() != m_ptr);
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

	m_ptr = 0;
	return result;
}

template <class t_type>
void t_owned_ptr<t_type>::reset(t_type* new_ptr)
{
	assert(new_ptr == 0 || new_ptr != m_ptr);
	std::swap(m_ptr, new_ptr);
	delete new_ptr;
}

template <class t_type>
void t_owned_ptr<t_type>::swap(t_owned_ptr& other)
{
	std::swap(m_ptr, other.m_ptr);
}

#endif
