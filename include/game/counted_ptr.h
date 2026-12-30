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
		add_reference(object);
	}
	t_counted_ptr_base(t_counted_ptr_base const& other)
		: m_object(other.m_object)
	{
		add_reference(m_object);
	}
	~t_counted_ptr_base()
	{
		remove_reference(m_object);
	}

	t_counted_ptr_base& operator=(t_counted_object const* object)
	{
		add_reference(object);
		remove_reference(m_object);
		m_object = object;
		return *this;
	}
	t_counted_ptr_base& operator=(t_counted_ptr_base const& other)
	{
		t_counted_object* object = const_cast<t_counted_object*>(other.m_object);

		add_reference(object);
		remove_reference(m_object);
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

private:
	// The pointer may be null, so the question stands here and not in the object.
	static void add_reference(t_counted_object const* object)
	{
		if (object != 0)
			object->add_reference();
	}
	static void remove_reference(t_counted_object const* object)
	{
		if (object != 0)
			object->remove_reference();
	}
};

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
	return static_cast<t_type*>(const_cast<t_counted_object*>(m_object));
}

template <class t_type>
t_counted_ptr<t_type>::operator t_type*() const
{
	return static_cast<t_type*>(const_cast<t_counted_object*>(m_object));
}

template <class t_type>
t_type* t_counted_ptr<t_type>::operator->() const
{
	return static_cast<t_type*>(const_cast<t_counted_object*>(m_object));
}

template <class t_type>
t_type& t_counted_ptr<t_type>::operator*() const
{
	return *static_cast<t_type*>(const_cast<t_counted_object*>(m_object));
}

// The same for an object that is not to be changed.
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
	return static_cast<t_type const*>(m_object);
}

template <class t_type>
t_type const& t_counted_const_ptr<t_type>::operator*() const
{
	return *static_cast<t_type const*>(m_object);
}

template <class t_type>
t_type const* t_counted_const_ptr<t_type>::operator->() const
{
	return static_cast<t_type const*>(m_object);
}

template <class t_type>
t_counted_const_ptr<t_type>::operator t_type const*() const
{
	return static_cast<t_type const*>(m_object);
}

#endif
