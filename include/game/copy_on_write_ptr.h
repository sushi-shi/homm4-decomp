// A pointer to a value that several owners share until one of them wants to change it.
//
// Pointers that nobody gave a value share one object of the default value, which is made for the
// first of them and deleted when the program ends.
//
// Evidence: the debug build uses get() const, get_const, operator* and operator-> at once and the
// other members in a later round, so only the first ones stood in the class.
#ifndef COPY_ON_WRITE_PTR_H
#define COPY_ON_WRITE_PTR_H

namespace copy_on_write_ptr_details
{

template <class t_type>
class t_body
{
public:
	t_body()
		: count(1)
	{
	}
	t_body(t_type const& new_value)
		: count(1), value(new_value)
	{
	}

	unsigned count;
	t_type   value;
};

template <class t_type>
class t_default_body_ref
{
public:
	~t_default_body_ref();

	t_body<t_type>* m_body;
};

template <class t_type>
inline t_default_body_ref<t_type>::~t_default_body_ref()
{
	if (m_body != NULL && --m_body->count == 0)
	{
		delete m_body;
		m_body = NULL;
	}
}

}

template <class t_type>
class t_copy_on_write_ptr
{
public:
	t_copy_on_write_ptr();
	t_copy_on_write_ptr(t_copy_on_write_ptr const& other);
	explicit t_copy_on_write_ptr(t_type const& value);
	~t_copy_on_write_ptr();

	t_type const* get() const
	{
		return &m_body->value;
	}
	t_type const* get_const() const
	{
		return get();
	}
	// The members that are not constant give this pointer a value of its own first.
	t_type*              get();
	t_copy_on_write_ptr& operator=(t_copy_on_write_ptr const& other);
	t_type&              operator*()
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
	void reset(); // to the default value
	void reset(t_type const& value);
	void swap(t_copy_on_write_ptr& other)
	{
		std::swap(m_body, other.m_body);
	}

private:
	typedef copy_on_write_ptr_details::t_body<t_type> t_body;

	static t_body* get_default_body();
	void           split();

	static copy_on_write_ptr_details::t_default_body_ref<t_type> g_default_body_ref;

	t_body* m_body;
};

template <class t_type>
copy_on_write_ptr_details::t_default_body_ref<t_type> t_copy_on_write_ptr<t_type>::g_default_body_ref;

template <class t_type>
inline t_copy_on_write_ptr<t_type>::t_copy_on_write_ptr()
	: m_body(get_default_body())
{
	m_body->count++;
}

template <class t_type>
inline t_copy_on_write_ptr<t_type>::t_copy_on_write_ptr(t_copy_on_write_ptr const& other)
	: m_body(other.m_body)
{
	m_body->count++;
}

template <class t_type>
inline t_copy_on_write_ptr<t_type>::~t_copy_on_write_ptr()
{
	if (--m_body->count == 0)
		delete m_body;
}

template <class t_type>
inline t_copy_on_write_ptr<t_type>& t_copy_on_write_ptr<t_type>::operator=(t_copy_on_write_ptr const& other)
{
	other.m_body->count++;
	if (--m_body->count == 0)
		delete m_body;
	m_body = other.m_body;
	return *this;
}

template <class t_type>
inline t_type* t_copy_on_write_ptr<t_type>::get()
{
	if (m_body->count > 1)
		split();
	return &m_body->value;
}

template <class t_type>
inline copy_on_write_ptr_details::t_body<t_type>* t_copy_on_write_ptr<t_type>::get_default_body()
{
	if (g_default_body_ref.m_body == NULL)
		g_default_body_ref.m_body = new t_body;
	return g_default_body_ref.m_body;
}

template <class t_type>
inline void t_copy_on_write_ptr<t_type>::split()
{
	t_body* new_body = new t_body(m_body->value);

	m_body->count--;
	m_body = new_body;
}

template <class t_type>
inline void t_copy_on_write_ptr<t_type>::reset()
{
	t_body* new_body = get_default_body();

	new_body->count++;
	if (--m_body->count == 0)
		delete m_body;
	m_body = new_body;
}

template <class t_type>
inline t_copy_on_write_ptr<t_type>::t_copy_on_write_ptr(t_type const& value)
	: m_body(new t_body(value))
{
}

// The value that others share is not copied first.
template <class t_type>
inline void t_copy_on_write_ptr<t_type>::reset(t_type const& value)
{
	if (m_body->count > 1)
	{
		t_body* new_body = new t_body(value);

		m_body->count--;
		m_body = new_body;
	}
	else
		m_body->value = value;
}

#endif
