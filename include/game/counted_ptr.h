// A pointer to a t_counted_object that shares it with others.
#ifndef COUNTED_PTR_H
#define COUNTED_PTR_H

#include "counted_object.h"
#include "implicit_cast.h"

class t_counted_ptr_base
{
public:
	t_counted_ptr_base()
		: m_object(NULL)
	{
	}
	t_counted_ptr_base(t_counted_object const* object)
		: m_object(object)
	{
		object->add_reference();
	}
	t_counted_ptr_base(t_counted_ptr_base const& other)
		: m_object(other.m_object)
	{
		m_object->add_reference();
	}
	~t_counted_ptr_base()
	{
		m_object->remove_reference();
	}

	t_counted_ptr_base& operator=(t_counted_object const* object)
	{
		object->add_reference();
		m_object->remove_reference();
		m_object = object;
		return *this;
	}
	// Evidence: the calls of 575 exact functions want a cost of exactly 58 for the inliner. The
	// debug build proves the local, the order and that nothing else is called. Only the cast
	// fits both; without it the cost is 57.
	t_counted_ptr_base& operator=(t_counted_ptr_base const& other)
	{
		t_counted_object* object = const_cast<t_counted_object*>(other.m_object);

		object->add_reference();
		m_object->remove_reference();
		m_object = object;
		return *this;
	}

	bool operator==(t_counted_object const* object) const
	{
		return m_object == object;
	}
	bool operator==(t_counted_ptr_base const& other) const
	{
		return m_object == other.m_object;
	}
	bool operator!=(t_counted_object const* object) const
	{
		return m_object != object;
	}
	bool operator!=(t_counted_ptr_base const& other) const
	{
		return m_object != other.m_object;
	}
	bool operator<(t_counted_ptr_base const& other) const
	{
		return m_object < other.m_object;
	}
	bool operator!() const
	{
		return m_object == NULL;
	}

protected:
	t_counted_object const* m_object;
};

// Evidence: only the default constructor is defined in the class. With the others in it the
// compiler would complete t_type, and write the virtual members of a handler, before the function
// templates that the executable has in front of them. The clone functions of the script actions
// know already that the default constructor throws nothing.
template <class t_type>
class t_counted_ptr : public t_counted_ptr_base
{
public:
	t_counted_ptr();
	t_counted_ptr(t_type* object);
	// This compiler takes the template only in front of the copy constructor.
	template <class t_other_type>
	t_counted_ptr(t_counted_ptr<t_other_type> const& other)
		: t_counted_ptr_base(implicit_cast<t_type*>(other.get()))
	{
	}
	t_counted_ptr(t_counted_ptr const& other);

	t_type* get() const;

	t_counted_ptr& operator=(t_type* object);
	t_counted_ptr& operator=(t_counted_ptr const& other);

	operator t_type*() const;
	t_type* operator->() const;
	t_type& operator*() const;
};

template <class t_type>
t_counted_ptr<t_type>::t_counted_ptr()
{
}

template <class t_type>
t_counted_ptr<t_type>::t_counted_ptr(t_type* object)
	: t_counted_ptr_base(object)
{
}

template <class t_type>
t_counted_ptr<t_type>::t_counted_ptr(t_counted_ptr const& other)
	: t_counted_ptr_base(other)
{
}

template <class t_type>
t_counted_ptr<t_type>& t_counted_ptr<t_type>::operator=(t_type* object)
{
	return static_cast<t_counted_ptr&>(t_counted_ptr_base::operator=(object));
}

template <class t_type>
t_counted_ptr<t_type>& t_counted_ptr<t_type>::operator=(t_counted_ptr const& other)
{
	return static_cast<t_counted_ptr&>(t_counted_ptr_base::operator=(other));
}

template <class t_type>
t_type* t_counted_ptr<t_type>::get() const
{
	return (t_type*)m_object;
}

template <class t_type>
t_counted_ptr<t_type>::operator t_type*() const
{
	return (t_type*)m_object;
}

template <class t_type>
t_type* t_counted_ptr<t_type>::operator->() const
{
	return (t_type*)m_object;
}

template <class t_type>
t_type& t_counted_ptr<t_type>::operator*() const
{
	return *(t_type*)m_object;
}

// The same for an object that is not to be changed.
//
// Evidence: the debug build has the constructors, the assignments, get, operator-> and the
// conversion of six instances.
template <class t_type>
class t_counted_const_ptr : public t_counted_ptr_base
{
public:
	t_counted_const_ptr();
	t_counted_const_ptr(t_type const* object);
	t_counted_const_ptr(t_counted_ptr<t_type> const& other);
	t_counted_const_ptr(t_counted_const_ptr const& other);

	t_type const* get() const;

	t_counted_const_ptr& operator=(t_type const* object);
	t_counted_const_ptr& operator=(t_counted_ptr<t_type> const& other);
	t_counted_const_ptr& operator=(t_counted_const_ptr const& other);

	operator t_type const*() const;
	t_type const* operator->() const;
	t_type const& operator*() const;
};

// Evidence: one unit shows it. In the debug build of combat_action_message the constructor from
// a pointer stands in front of this one, which is the order of two bodies behind the class: of
// several with one name the last declared comes first. t_counted_ptr above has the same form.
template <class t_type>
t_counted_const_ptr<t_type>::t_counted_const_ptr()
{
}

template <class t_type>
t_counted_const_ptr<t_type>::t_counted_const_ptr(t_type const* object)
	: t_counted_ptr_base(object)
{
}

template <class t_type>
t_counted_const_ptr<t_type>::t_counted_const_ptr(t_counted_ptr<t_type> const& other)
	: t_counted_ptr_base(other)
{
}

template <class t_type>
t_counted_const_ptr<t_type>::t_counted_const_ptr(t_counted_const_ptr const& other)
	: t_counted_ptr_base(other)
{
}

template <class t_type>
t_counted_const_ptr<t_type>& t_counted_const_ptr<t_type>::operator=(t_type const* object)
{
	return static_cast<t_counted_const_ptr&>(t_counted_ptr_base::operator=(object));
}

template <class t_type>
t_counted_const_ptr<t_type>& t_counted_const_ptr<t_type>::operator=(t_counted_ptr<t_type> const& other)
{
	return static_cast<t_counted_const_ptr&>(t_counted_ptr_base::operator=(other));
}

template <class t_type>
t_counted_const_ptr<t_type>& t_counted_const_ptr<t_type>::operator=(t_counted_const_ptr const& other)
{
	return static_cast<t_counted_const_ptr&>(t_counted_ptr_base::operator=(other));
}

template <class t_type>
t_type const* t_counted_const_ptr<t_type>::get() const
{
	return (t_type const*)m_object;
}

template <class t_type>
t_type const& t_counted_const_ptr<t_type>::operator*() const
{
	return *(t_type const*)m_object;
}

template <class t_type>
t_type const* t_counted_const_ptr<t_type>::operator->() const
{
	return (t_type const*)m_object;
}

template <class t_type>
t_counted_const_ptr<t_type>::operator t_type const*() const
{
	return (t_type const*)m_object;
}

#endif
