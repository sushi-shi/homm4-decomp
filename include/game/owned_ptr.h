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
	t_owned_ptr(t_type* ptr = 0)
		: m_ptr(ptr)
	{
	}
	t_owned_ptr(std::auto_ptr<t_type> ptr)
		: m_ptr(ptr.release())
	{
	}
	~t_owned_ptr()
	{
		delete m_ptr;
	}
	t_owned_ptr& operator=(std::auto_ptr<t_type> ptr)
	{
		assert(ptr.get() == 0 || ptr.get() != m_ptr);
		delete m_ptr;
		m_ptr = ptr.release();
		return *this;
	}

	t_type* get() const
	{
		return m_ptr;
	}
	t_type& operator*() const
	{
		return *m_ptr;
	}
	t_type* operator->() const
	{
		return m_ptr;
	}
	t_type* release()
	{
		t_type* result = m_ptr;

		m_ptr = 0;
		return result;
	}
	void reset(t_type* new_ptr = 0)
	{
		assert(new_ptr == 0 || new_ptr != m_ptr);
		std::swap(m_ptr, new_ptr);
		delete new_ptr;
	}
	void swap(t_owned_ptr& other)
	{
		std::swap(m_ptr, other.m_ptr);
	}

private:
	t_type* m_ptr;
};

#endif
