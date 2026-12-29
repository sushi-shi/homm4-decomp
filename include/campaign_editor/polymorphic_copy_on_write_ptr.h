// A pointer to an object of a class with derived classes that several owners share until one of
// them wants to change it. t_copy_on_write_ptr holds its value itself and copies it by the copy
// constructor; this one holds a pointer and asks the object for its copy.
//
// Evidence: the body has a count, a t_owned_ptr and one byte more, which is copied from an argument
// with a default when a body is made: an object without members, whose member function makes the
// copy (0x005a7e50). All names here are ours.
#ifndef POLYMORPHIC_COPY_ON_WRITE_PTR_H
#define POLYMORPHIC_COPY_ON_WRITE_PTR_H

#include <memory>

#include "owned_ptr.h"

template <class t_type>
class t_cloner
{
public:
	std::auto_ptr<t_type> operator()(t_type const* object) const
	{
		return object->clone();
	}
};

namespace polymorphic_copy_on_write_ptr_details
{

template <class t_type, class t_copier>
class t_body
{
public:
	t_body(t_copier const& new_copier);
	t_body(std::auto_ptr<t_type> new_value, t_copier const& new_copier);

	unsigned            count;
	t_owned_ptr<t_type> value;
	t_copier            copier;
};

template <class t_type, class t_copier>
inline t_body<t_type, t_copier>::t_body(t_copier const& new_copier)
	: count(1), copier(new_copier)
{
}

template <class t_type, class t_copier>
inline t_body<t_type, t_copier>::t_body(std::auto_ptr<t_type> new_value, t_copier const& new_copier)
	: count(1), value(new_value), copier(new_copier)
{
}

}

template <class t_type, class t_copier = t_cloner<t_type> >
class t_polymorphic_copy_on_write_ptr
{
public:
	t_polymorphic_copy_on_write_ptr(t_copier const& copier = t_copier());
	t_polymorphic_copy_on_write_ptr(std::auto_ptr<t_type> value, t_copier const& copier = t_copier());
	t_polymorphic_copy_on_write_ptr(t_polymorphic_copy_on_write_ptr const& other);
	~t_polymorphic_copy_on_write_ptr();

	t_type const* get() const
	{
		return m_body->value.get();
	}
	// The members that are not constant give this pointer an object of its own first.
	t_type*               get();
	std::auto_ptr<t_type> release(); // the others keep theirs
	void                  reset(std::auto_ptr<t_type> value);
	void                  swap(t_polymorphic_copy_on_write_ptr& other)
	{
		std::swap(m_body, other.m_body);
	}
	t_type& operator*()
	{
		return *get();
	}
	t_type const& operator*() const
	{
		return *get();
	}
	t_type* operator->()
	{
		return get();
	}
	t_type const* operator->() const
	{
		return get();
	}
	t_polymorphic_copy_on_write_ptr& operator=(t_polymorphic_copy_on_write_ptr const& other);

private:
	typedef polymorphic_copy_on_write_ptr_details::t_body<t_type, t_copier> t_body;

	void split();

	t_body* m_body;
};

template <class t_type, class t_copier>
inline t_polymorphic_copy_on_write_ptr<t_type, t_copier>::t_polymorphic_copy_on_write_ptr(t_copier const& copier)
	: m_body(new t_body(copier))
{
}

template <class t_type, class t_copier>
t_polymorphic_copy_on_write_ptr<t_type, t_copier>::t_polymorphic_copy_on_write_ptr(std::auto_ptr<t_type> value,
                                                                                  t_copier const&       copier)
	: m_body(new t_body(value, copier))
{
}

template <class t_type, class t_copier>
inline t_polymorphic_copy_on_write_ptr<t_type, t_copier>::t_polymorphic_copy_on_write_ptr(
    t_polymorphic_copy_on_write_ptr const& other)
	: m_body(other.m_body)
{
	m_body->count++;
}

template <class t_type, class t_copier>
inline t_polymorphic_copy_on_write_ptr<t_type, t_copier>::~t_polymorphic_copy_on_write_ptr()
{
	if (--m_body->count == 0)
		delete m_body;
}

template <class t_type, class t_copier>
inline t_type* t_polymorphic_copy_on_write_ptr<t_type, t_copier>::get()
{
	if (m_body->value.get() != NULL && m_body->count > 1)
		split();
	return m_body->value.get();
}

template <class t_type, class t_copier>
std::auto_ptr<t_type> t_polymorphic_copy_on_write_ptr<t_type, t_copier>::release()
{
	if (m_body->value.get() == NULL)
		return std::auto_ptr<t_type>();
	if (m_body->count > 1)
		split();

	std::auto_ptr<t_type> result(m_body->value.release());

	return result;
}

template <class t_type, class t_copier>
void t_polymorphic_copy_on_write_ptr<t_type, t_copier>::reset(std::auto_ptr<t_type> value)
{
	if (m_body->value.get() == NULL && value.get() == NULL)
		return;
	if (m_body->count > 1)
	{
		t_body* new_body = new t_body(value, m_body->copier);

		m_body->count--;
		m_body = new_body;
	}
	else
		m_body->value = value;
}

template <class t_type, class t_copier>
inline t_polymorphic_copy_on_write_ptr<t_type, t_copier>& t_polymorphic_copy_on_write_ptr<t_type, t_copier>::operator=(
    t_polymorphic_copy_on_write_ptr const& other)
{
	other.m_body->count++;
	if (--m_body->count == 0)
		delete m_body;
	m_body = other.m_body;
	return *this;
}

template <class t_type, class t_copier>
inline void t_polymorphic_copy_on_write_ptr<t_type, t_copier>::split()
{
	std::auto_ptr<t_type> value(m_body->copier(m_body->value.get()));
	t_body*               new_body = new t_body(value, m_body->copier);

	m_body->count--;
	m_body = new_body;
}

#endif
