// A pointer that shares its object with other pointers. The object needs no counter: the pointers
// to it form a ring, and the one that is left alone in it deletes the object.
#ifndef SHARED_PTR_H
#define SHARED_PTR_H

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
	t_shared_ptr();
	t_shared_ptr(t_type* ptr);
	t_shared_ptr(std::unique_ptr<t_type> ptr);
	// This compiler takes the template only in front of the copy constructor.
	template <class t_other_type>
	t_shared_ptr(t_shared_ptr<t_other_type> const& other)
	{
		set(other.get());
		add_link(other);
	}
	t_shared_ptr(t_shared_ptr const& other);
	~t_shared_ptr();

	t_type* get() const;
	// The object is only given away when no other pointer shares it.
	std::unique_ptr<t_type> release();
	bool                  unique() const;
	t_shared_ptr&         operator=(t_type* ptr);
	t_shared_ptr&         operator=(std::unique_ptr<t_type> ptr);
	template <class t_other_type>
	t_shared_ptr& operator=(t_shared_ptr<t_other_type> const& other)
	{
		assign(other.get(), other);
		return *this;
	}
	t_shared_ptr&         operator=(t_shared_ptr const& other);
	t_type*               operator->() const;
	t_type&               operator*() const;
	bool                  operator==(t_type const* ptr) const
	{
		return get() == ptr;
	}

protected:
	void assign(t_type* ptr, t_shared_ptr_base const& other);
	void set(t_type* ptr);
	void add_link(t_shared_ptr_base const& other) const;
	void construct(t_type* ptr);

private:
	t_type* m_ptr;
};

template <class t_type>
t_shared_ptr<t_type>::t_shared_ptr()
{
	set(NULL);
}

template <class t_type>
t_shared_ptr<t_type>::t_shared_ptr(t_type* ptr)
{
	construct(ptr);
}

template <class t_type>
t_shared_ptr<t_type>::t_shared_ptr(std::unique_ptr<t_type> ptr)
{
	construct(ptr.release());
}

template <class t_type>
t_shared_ptr<t_type>::t_shared_ptr(t_shared_ptr const& other)
{
	set(other.get());
	add_link(other);
}

template <class t_type>
t_shared_ptr<t_type>::~t_shared_ptr()
{
	if (get() != NULL)
	{
		if (m_next == this)
		{
			t_type* ptr = get();

			set(NULL);
			delete ptr;
		}
		else
		{
			m_previous->m_next = m_next;
			m_next->m_previous = m_previous;
			set(NULL);
		}
	}
}

template <class t_type>
t_shared_ptr<t_type>& t_shared_ptr<t_type>::operator=(t_shared_ptr const& other)
{
	assign(other.get(), other);
	return *this;
}

template <class t_type>
t_shared_ptr<t_type>& t_shared_ptr<t_type>::operator=(t_type* ptr)
{
	if (get() == NULL)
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

template <class t_type>
t_shared_ptr<t_type>& t_shared_ptr<t_type>::operator=(std::unique_ptr<t_type> ptr)
{
	return *this = ptr.release();
}

template <class t_type>
t_type* t_shared_ptr<t_type>::get() const
{
	return m_ptr;
}

template <class t_type>
t_type& t_shared_ptr<t_type>::operator*() const
{
	return *get();
}

template <class t_type>
t_type* t_shared_ptr<t_type>::operator->() const
{
	return get();
}

template <class t_type>
std::unique_ptr<t_type> t_shared_ptr<t_type>::release()
{
	if (get() == NULL)
		return std::unique_ptr<t_type>();
	if (m_next == this)
	{
		std::unique_ptr<t_type> result(get());

		set(NULL);
		return result;
	}
	m_previous->m_next = m_next;
	m_next->m_previous = m_previous;
	set(NULL);
	return std::unique_ptr<t_type>();
}

template <class t_type>
bool t_shared_ptr<t_type>::unique() const
{
	return m_next == this && get() != NULL;
}

template <class t_type>
void t_shared_ptr<t_type>::add_link(t_shared_ptr_base const& other) const
{
	if (get() != NULL)
	{
		m_previous = &other;
		m_next = other.m_next;
		other.m_next->m_previous = this;
		other.m_next = this;
	}
}

template <class t_type>
void t_shared_ptr<t_type>::assign(t_type* ptr, t_shared_ptr_base const& other)
{
	if (this == &other)
		return;
	if (get() == NULL)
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

template <class t_type>
void t_shared_ptr<t_type>::construct(t_type* ptr)
{
	set(ptr);
	m_next = this;
	m_previous = this;
}

template <class t_type>
void t_shared_ptr<t_type>::set(t_type* ptr)
{
	m_ptr = ptr;
}

#endif
