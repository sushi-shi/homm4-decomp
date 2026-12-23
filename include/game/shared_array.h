// A pointer that shares its array with other pointers, as t_shared_ptr shares an object.
#ifndef SHARED_ARRAY_H
#define SHARED_ARRAY_H

#include "shared_ptr.h"

template <class t_type>
class t_shared_array : public t_shared_ptr_base
{
public:
	t_shared_array()
	{
		set(0);
	}
	t_shared_array(t_type* ptr)
	{
		construct(ptr);
	}
	t_shared_array(t_shared_array const& other)
	{
		set(other.get());
		add_link(other);
	}
	~t_shared_array()
	{
		if (get() != 0)
		{
			if (m_next == this)
			{
				t_type* ptr = get();

				set(0);
				delete[] ptr;
			}
			else
			{
				m_previous->m_next = m_next;
				m_next->m_previous = m_previous;
				set(0);
			}
		}
	}

	t_shared_array& operator=(t_shared_array const& other)
	{
		assign(other.get(), other);
		return *this;
	}
	t_shared_array& operator=(t_type* ptr)
	{
		if (get() == 0)
		{
			construct(ptr);
		}
		else
		{
			t_shared_ptr_base const* next = m_next;
			t_shared_ptr_base const* previous = m_previous;
			t_type*                  old_ptr = get();

			construct(ptr);
			if (next == this)
			{
				delete[] old_ptr;
			}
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
	t_type& operator[](int index) const
	{
		return get()[index];
	}
	bool operator!=(t_type const* ptr) const
	{
		return get() != ptr;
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
				{
					is_last = true;
				}
				old_ptr = get();
				set(ptr);
				add_link(other);
				if (is_last)
					delete[] old_ptr;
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
