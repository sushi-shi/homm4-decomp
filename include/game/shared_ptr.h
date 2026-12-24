// A pointer that shares its object with other pointers. The object needs no counter: the pointers to it form a
// ring, and the one that is left alone in it deletes the object.
#ifndef SHARED_PTR_H
#define SHARED_PTR_H

#include "implicit_cast.h"

#include <memory>

class t_shared_ptr_base
{
public:
	mutable t_shared_ptr_base const* m_next;             // both are unset without an object
	mutable t_shared_ptr_base const* m_previous;
};

template <class t_type>
class t_shared_ptr : public t_shared_ptr_base
{
public:
	t_shared_ptr()
	{
		set(0);
	}
	t_shared_ptr(t_type* ptr)
	{
		construct(ptr);
	}
	t_shared_ptr(std::auto_ptr<t_type> ptr)
	{
		construct(ptr.release());
	}
	// This compiler takes the template only in front of the copy constructor.
	template <class t_other_type>
	t_shared_ptr(t_shared_ptr<t_other_type> const& other)
	{
		set(other.get());
		add_link(other);
	}
	t_shared_ptr(t_shared_ptr const& other)
	{
		set(other.get());
		add_link(other);
	}
	~t_shared_ptr()
	{
		if (get() != 0)
		{
			if (m_next == this)
			{
				t_type* ptr = get();

				set(0);
				delete ptr;
			}
			else
			{
				m_previous->m_next = m_next;
				m_next->m_previous = m_previous;
				set(0);
			}
		}
	}

	t_shared_ptr& operator=(t_shared_ptr const& other)
	{
		assign(other.get(), other);
		return *this;
	}
	t_shared_ptr& operator=(t_type* ptr)
	{
		if (get() == 0)
			construct(ptr);
		else
		{
			t_shared_ptr_base const* next = m_next;
			t_shared_ptr_base const* previous = m_previous;
			t_type*                  old_ptr = get();

			construct(ptr);
			if (next == this)
				delete old_ptr;
			else
			{
				previous->m_next = next;
				next->m_previous = previous;
			}
		}
		return *this;
	}

	t_type* get() const
	{
		return m_ptr;
	}
	t_type& operator*() const
	{
		return *get();
	}
	t_type* operator->() const
	{
		return get();
	}
	// The object is only given away when no other pointer shares it.
	std::auto_ptr<t_type> release()
	{
		if (get() == 0)
			return std::auto_ptr<t_type>(0);
		if (m_next == this)
		{
			std::auto_ptr<t_type> result(get());

			set(0);
			return result;
		}
		m_previous->m_next = m_next;
		m_next->m_previous = m_previous;
		set(0);
		return std::auto_ptr<t_type>(0);
	}
	bool unique() const
	{
		return m_next == this && get() != 0;
	}
	bool operator==(t_type const* ptr) const
	{
		return get() == ptr;
	}

protected:
	void add_link(t_shared_ptr_base const& other) const
	{
		if (get() != 0)
		{
			m_previous = &other;
			m_next = other.m_next;
			other.m_next->m_previous = this;
			other.m_next = this;
		}
	}
	void assign(t_type* ptr, t_shared_ptr_base const& other)
	{
		if (this != &other)
		{
			if (get() == 0)
			{
				set(ptr);
				add_link(other);
			}
			else
			{
				bool    is_last = false;
				t_type* old_ptr;

				if (m_next != this)
				{
					m_previous->m_next = m_next;
					m_next->m_previous = m_previous;
				}
				else
					is_last = true;
				old_ptr = get();
				set(ptr);
				add_link(other);
				if (is_last)
					delete old_ptr;
			}
		}
	}
	void construct(t_type* ptr)
	{
		set(ptr);
		m_next = this;
		m_previous = this;
	}
	void set(t_type* ptr)
	{
		m_ptr = ptr;
	}

private:
	t_type* m_ptr;
};

#endif
