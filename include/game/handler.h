// Handlers: counted function objects that a window or an animation calls when something happens.
//
// t_handler_2<int, bool>, for example, is a pointer to something that can be called with an int and a bool. The functions
// below make one of a member function and its object, of an ordinary function, or of a handler with one argument more or less.
#ifndef HANDLER_H
#define HANDLER_H

#include "counted_object.h"
#include "counted_ptr.h"

template <class t_result>
class t_abstract_function_0
{
public:
	virtual ~t_abstract_function_0()
	{
	}

	virtual t_result operator()() = 0;
};

template <class t_result, class t_arg_1>
class t_abstract_function_1
{
public:
	virtual ~t_abstract_function_1()
	{
	}

	virtual t_result operator()(t_arg_1) = 0;
};

template <class t_result, class t_arg_1, class t_arg_2>
class t_abstract_function_2
{
public:
	virtual ~t_abstract_function_2()
	{
	}

	virtual t_result operator()(t_arg_1, t_arg_2) = 0;
};

template <class t_result, class t_arg_1, class t_arg_2, class t_arg_3>
class t_abstract_function_3
{
public:
	virtual ~t_abstract_function_3()
	{
	}

	virtual t_result operator()(t_arg_1, t_arg_2, t_arg_3) = 0;
};

class t_handler_base : public t_counted_object, public t_abstract_function_0<void>
{
};

template <class t_arg_1>
class t_handler_base_1 : public t_counted_object, public t_abstract_function_1<void, t_arg_1>
{
};

template <class t_arg_1, class t_arg_2>
class t_handler_base_2 : public t_counted_object, public t_abstract_function_2<void, t_arg_1, t_arg_2>
{
};

template <class t_arg_1, class t_arg_2, class t_arg_3>
class t_handler_base_3 : public t_counted_object, public t_abstract_function_3<void, t_arg_1, t_arg_2, t_arg_3>
{
};

class t_handler : public t_counted_ptr<t_handler_base>
{
public:
	t_handler()
	{
	}
	t_handler(t_handler_base* handler)
		: t_counted_ptr<t_handler_base>(handler)
	{
	}

	t_handler& operator=(t_handler const& other)
	{
		t_counted_ptr<t_handler_base>::operator=(other);
		return *this;
	}

	// Does nothing without a handler.
	void operator()() const
	{
		if (*this != 0)
			(**this)();
	}
	operator t_handler_base*() const
	{
		return t_counted_ptr<t_handler_base>::operator t_handler_base*();
	}
	t_handler_base* get() const
	{
		return t_counted_ptr<t_handler_base>::operator t_handler_base*();
	}
};

template <class t_arg_1>
class t_handler_1 : public t_counted_ptr<t_handler_base_1<t_arg_1> >
{
public:
	t_handler_1()
	{
	}
	t_handler_1(t_handler_base_1<t_arg_1>* handler)
		: t_counted_ptr<t_handler_base_1<t_arg_1> >(handler)
	{
	}

	t_handler_1& operator=(t_handler_1 const& other)
	{
		t_counted_ptr<t_handler_base_1<t_arg_1> >::operator=(other);
		return *this;
	}

	// Does nothing without a handler.
	void operator()(t_arg_1 arg_1) const
	{
		if (*this != 0)
			(**this)(arg_1);
	}
	operator t_handler_base_1<t_arg_1>*() const
	{
		return t_counted_ptr<t_handler_base_1<t_arg_1> >::operator t_handler_base_1<t_arg_1>*();
	}
	t_handler_base_1<t_arg_1>* get() const
	{
		return t_counted_ptr<t_handler_base_1<t_arg_1> >::operator t_handler_base_1<t_arg_1>*();
	}
};

template <class t_arg_1, class t_arg_2>
class t_handler_2 : public t_counted_ptr<t_handler_base_2<t_arg_1, t_arg_2> >
{
public:
	t_handler_2()
	{
	}
	t_handler_2(t_handler_base_2<t_arg_1, t_arg_2>* handler)
		: t_counted_ptr<t_handler_base_2<t_arg_1, t_arg_2> >(handler)
	{
	}

	t_handler_2& operator=(t_handler_2 const& other)
	{
		t_counted_ptr<t_handler_base_2<t_arg_1, t_arg_2> >::operator=(other);
		return *this;
	}

	// Does nothing without a handler.
	void operator()(t_arg_1 arg_1, t_arg_2 arg_2) const
	{
		if (*this != 0)
			(**this)(arg_1, arg_2);
	}
	operator t_handler_base_2<t_arg_1, t_arg_2>*() const
	{
		return t_counted_ptr<t_handler_base_2<t_arg_1, t_arg_2> >::operator t_handler_base_2<t_arg_1, t_arg_2>*();
	}
	t_handler_base_2<t_arg_1, t_arg_2>* get() const
	{
		return t_counted_ptr<t_handler_base_2<t_arg_1, t_arg_2> >::operator t_handler_base_2<t_arg_1, t_arg_2>*();
	}
};

template <class t_arg_1, class t_arg_2, class t_arg_3>
class t_handler_3 : public t_counted_ptr<t_handler_base_3<t_arg_1, t_arg_2, t_arg_3> >
{
public:
	t_handler_3()
	{
	}
	t_handler_3(t_handler_base_3<t_arg_1, t_arg_2, t_arg_3>* handler)
		: t_counted_ptr<t_handler_base_3<t_arg_1, t_arg_2, t_arg_3> >(handler)
	{
	}

	t_handler_3& operator=(t_handler_3 const& other)
	{
		t_counted_ptr<t_handler_base_3<t_arg_1, t_arg_2, t_arg_3> >::operator=(other);
		return *this;
	}

	// Does nothing without a handler.
	void operator()(t_arg_1 arg_1, t_arg_2 arg_2, t_arg_3 arg_3) const
	{
		if (*this != 0)
			(**this)(arg_1, arg_2, arg_3);
	}
	operator t_handler_base_3<t_arg_1, t_arg_2, t_arg_3>*() const
	{
		return t_counted_ptr<t_handler_base_3<t_arg_1, t_arg_2, t_arg_3> >::operator t_handler_base_3<t_arg_1, t_arg_2, t_arg_3>*();
	}
	t_handler_base_3<t_arg_1, t_arg_2, t_arg_3>* get() const
	{
		return t_counted_ptr<t_handler_base_3<t_arg_1, t_arg_2, t_arg_3> >::operator t_handler_base_3<t_arg_1, t_arg_2, t_arg_3>*();
	}
};

// Calls a member function of an object.
template <class t_object>
class t_bound_handler : public t_handler_base
{
public:
	typedef void (t_object::*t_function)();

	t_bound_handler(t_object& object, t_function function)
		: m_object(object), m_function(function)
	{
	}

	virtual void operator()()
	{
		(m_object.*m_function)();
	}

protected:
	t_object&  m_object;
	t_function m_function;
};

template <class t_object>
inline t_handler bound_handler(t_object& object, void (t_object::*function)())
{
	return new t_bound_handler<t_object>(object, function);
}

template <class t_object, class t_arg_1>
class t_bound_handler_1 : public t_handler_base_1<t_arg_1>
{
public:
	typedef void (t_object::*t_function)(t_arg_1);

	t_bound_handler_1(t_object& object, t_function function)
		: m_object(object), m_function(function)
	{
	}

	virtual void operator()(t_arg_1 arg_1)
	{
		(m_object.*m_function)(arg_1);
	}

protected:
	t_object&  m_object;
	t_function m_function;
};

template <class t_object, class t_arg_1>
inline t_handler_1<t_arg_1> bound_handler(t_object& object, void (t_object::*function)(t_arg_1))
{
	return new t_bound_handler_1<t_object, t_arg_1>(object, function);
}

template <class t_object, class t_arg_1, class t_arg_2>
class t_bound_handler_2 : public t_handler_base_2<t_arg_1, t_arg_2>
{
public:
	typedef void (t_object::*t_function)(t_arg_1, t_arg_2);

	t_bound_handler_2(t_object& object, t_function function)
		: m_object(object), m_function(function)
	{
	}

	virtual void operator()(t_arg_1 arg_1, t_arg_2 arg_2)
	{
		(m_object.*m_function)(arg_1, arg_2);
	}

protected:
	t_object&  m_object;
	t_function m_function;
};

template <class t_object, class t_arg_1, class t_arg_2>
inline t_handler_2<t_arg_1, t_arg_2> bound_handler(t_object& object, void (t_object::*function)(t_arg_1, t_arg_2))
{
	return new t_bound_handler_2<t_object, t_arg_1, t_arg_2>(object, function);
}

template <class t_object, class t_arg_1, class t_arg_2, class t_arg_3>
class t_bound_handler_3 : public t_handler_base_3<t_arg_1, t_arg_2, t_arg_3>
{
public:
	typedef void (t_object::*t_function)(t_arg_1, t_arg_2, t_arg_3);

	t_bound_handler_3(t_object& object, t_function function)
		: m_object(object), m_function(function)
	{
	}

	virtual void operator()(t_arg_1 arg_1, t_arg_2 arg_2, t_arg_3 arg_3)
	{
		(m_object.*m_function)(arg_1, arg_2, arg_3);
	}

protected:
	t_object&  m_object;
	t_function m_function;
};

template <class t_object, class t_arg_1, class t_arg_2, class t_arg_3>
inline t_handler_3<t_arg_1, t_arg_2, t_arg_3> bound_handler(t_object& object, void (t_object::*function)(t_arg_1, t_arg_2, t_arg_3))
{
	return new t_bound_handler_3<t_object, t_arg_1, t_arg_2, t_arg_3>(object, function);
}

// Calls an ordinary function.
template <class t_function>
class t_function_handler : public t_handler_base
{
public:
	t_function_handler(t_function function)
		: m_function(function)
	{
	}

	virtual void operator()()
	{
		m_function();
	}

protected:
	t_function m_function;
};

inline t_handler function_handler(void (*function)())
{
	return new t_function_handler<void (*)()>(function);
}

template <class t_function, class t_arg_1>
class t_function_handler_1 : public t_handler_base_1<t_arg_1>
{
public:
	t_function_handler_1(t_function function)
		: m_function(function)
	{
	}

	virtual void operator()(t_arg_1 arg_1)
	{
		m_function(arg_1);
	}

protected:
	t_function m_function;
};

template <class t_arg_1>
inline t_handler_1<t_arg_1> function_1_handler(void (*function)(t_arg_1))
{
	return new t_function_handler_1<void (*)(t_arg_1), t_arg_1>(function);
}

template <class t_function, class t_arg_1, class t_arg_2>
class t_function_handler_2 : public t_handler_base_2<t_arg_1, t_arg_2>
{
public:
	t_function_handler_2(t_function function)
		: m_function(function)
	{
	}

	virtual void operator()(t_arg_1 arg_1, t_arg_2 arg_2)
	{
		m_function(arg_1, arg_2);
	}

protected:
	t_function m_function;
};

template <class t_arg_1, class t_arg_2>
inline t_handler_2<t_arg_1, t_arg_2> function_2_handler(void (*function)(t_arg_1, t_arg_2))
{
	return new t_function_handler_2<void (*)(t_arg_1, t_arg_2), t_arg_1, t_arg_2>(function);
}

template <class t_function, class t_arg_1, class t_arg_2, class t_arg_3>
class t_function_handler_3 : public t_handler_base_3<t_arg_1, t_arg_2, t_arg_3>
{
public:
	t_function_handler_3(t_function function)
		: m_function(function)
	{
	}

	virtual void operator()(t_arg_1 arg_1, t_arg_2 arg_2, t_arg_3 arg_3)
	{
		m_function(arg_1, arg_2, arg_3);
	}

protected:
	t_function m_function;
};

template <class t_arg_1, class t_arg_2, class t_arg_3>
inline t_handler_3<t_arg_1, t_arg_2, t_arg_3> function_3_handler(void (*function)(t_arg_1, t_arg_2, t_arg_3))
{
	return new t_function_handler_3<void (*)(t_arg_1, t_arg_2, t_arg_3), t_arg_1, t_arg_2, t_arg_3>(function);
}

// Calls a handler with one argument more, which is kept here.
template <class t_arg_1>
class t_add_handler : public t_handler_base
{
public:
	t_add_handler(t_handler_base_1<t_arg_1>* handler, t_arg_1 arg_1)
		: m_arg_1(arg_1), m_handler(handler)
	{
	}

	virtual void operator()()
	{
		m_handler(m_arg_1);
	}

protected:
	t_arg_1              m_arg_1;
	t_handler_1<t_arg_1> m_handler;
};

template <class t_arg_1>
inline t_handler add_argument(t_handler_1<t_arg_1> handler, t_arg_1 arg_1)
{
	return new t_add_handler<t_arg_1>(handler, arg_1);
}

template <class t_arg_1, class t_arg_2>
class t_add_1st_handler_1 : public t_handler_base_1<t_arg_2>
{
public:
	t_add_1st_handler_1(t_handler_base_2<t_arg_1, t_arg_2>* handler, t_arg_1 arg_1)
		: m_arg_1(arg_1), m_handler(handler)
	{
	}

	virtual void operator()(t_arg_2 arg_2)
	{
		m_handler(m_arg_1, arg_2);
	}

protected:
	t_arg_1                       m_arg_1;
	t_handler_2<t_arg_1, t_arg_2> m_handler;
};

template <class t_arg_1, class t_arg_2>
inline t_handler_1<t_arg_2> add_1st_argument(t_handler_2<t_arg_1, t_arg_2> handler, t_arg_1 arg_1)
{
	return new t_add_1st_handler_1<t_arg_1, t_arg_2>(handler, arg_1);
}

template <class t_arg_1, class t_arg_2, class t_arg_3>
class t_add_1st_handler_2 : public t_handler_base_2<t_arg_2, t_arg_3>
{
public:
	t_add_1st_handler_2(t_handler_base_3<t_arg_1, t_arg_2, t_arg_3>* handler, t_arg_1 arg_1)
		: m_arg_1(arg_1), m_handler(handler)
	{
	}

	virtual void operator()(t_arg_2 arg_2, t_arg_3 arg_3)
	{
		m_handler(m_arg_1, arg_2, arg_3);
	}

protected:
	t_arg_1                                m_arg_1;
	t_handler_3<t_arg_1, t_arg_2, t_arg_3> m_handler;
};

template <class t_arg_1, class t_arg_2, class t_arg_3>
inline t_handler_2<t_arg_2, t_arg_3> add_1st_argument(t_handler_3<t_arg_1, t_arg_2, t_arg_3> handler, t_arg_1 arg_1)
{
	return new t_add_1st_handler_2<t_arg_1, t_arg_2, t_arg_3>(handler, arg_1);
}

template <class t_arg_1, class t_arg_2>
class t_add_2nd_handler_1 : public t_handler_base_1<t_arg_1>
{
public:
	t_add_2nd_handler_1(t_handler_base_2<t_arg_1, t_arg_2>* handler, t_arg_2 arg_2)
		: m_arg_2(arg_2), m_handler(handler)
	{
	}

	virtual void operator()(t_arg_1 arg_1)
	{
		m_handler(arg_1, m_arg_2);
	}

protected:
	t_arg_2                       m_arg_2;
	t_handler_2<t_arg_1, t_arg_2> m_handler;
};

template <class t_arg_1, class t_arg_2>
inline t_handler_1<t_arg_1> add_2nd_argument(t_handler_2<t_arg_1, t_arg_2> handler, t_arg_2 arg_2)
{
	return new t_add_2nd_handler_1<t_arg_1, t_arg_2>(handler, arg_2);
}

template <class t_arg_1, class t_arg_2, class t_arg_3>
class t_add_2nd_handler_2 : public t_handler_base_2<t_arg_1, t_arg_3>
{
public:
	t_add_2nd_handler_2(t_handler_base_3<t_arg_1, t_arg_2, t_arg_3>* handler, t_arg_2 arg_2)
		: m_arg_2(arg_2), m_handler(handler)
	{
	}

	virtual void operator()(t_arg_1 arg_1, t_arg_3 arg_3)
	{
		m_handler(arg_1, m_arg_2, arg_3);
	}

protected:
	t_arg_2                                m_arg_2;
	t_handler_3<t_arg_1, t_arg_2, t_arg_3> m_handler;
};

template <class t_arg_1, class t_arg_2, class t_arg_3>
inline t_handler_2<t_arg_1, t_arg_3> add_2nd_argument(t_handler_3<t_arg_1, t_arg_2, t_arg_3> handler, t_arg_2 arg_2)
{
	return new t_add_2nd_handler_2<t_arg_1, t_arg_2, t_arg_3>(handler, arg_2);
}

template <class t_arg_1, class t_arg_2, class t_arg_3>
class t_add_3rd_handler_2 : public t_handler_base_2<t_arg_1, t_arg_2>
{
public:
	t_add_3rd_handler_2(t_handler_base_3<t_arg_1, t_arg_2, t_arg_3>* handler, t_arg_3 arg_3)
		: m_arg_3(arg_3), m_handler(handler)
	{
	}

	virtual void operator()(t_arg_1 arg_1, t_arg_2 arg_2)
	{
		m_handler(arg_1, arg_2, m_arg_3);
	}

protected:
	t_arg_3                                m_arg_3;
	t_handler_3<t_arg_1, t_arg_2, t_arg_3> m_handler;
};

template <class t_arg_1, class t_arg_2, class t_arg_3>
inline t_handler_2<t_arg_1, t_arg_2> add_3rd_argument(t_handler_3<t_arg_1, t_arg_2, t_arg_3> handler, t_arg_3 arg_3)
{
	return new t_add_3rd_handler_2<t_arg_1, t_arg_2, t_arg_3>(handler, arg_3);
}

// Calls a handler with one argument less.
template <class t_arg_1>
class t_discard_handler_1 : public t_handler_base_1<t_arg_1>
{
public:
	t_discard_handler_1(t_handler_base* handler)
		: m_handler(handler)
	{
	}

	virtual void operator()(t_arg_1 arg_1)
	{
		m_handler();
	}

protected:
	t_handler m_handler;
};

template <class t_arg_1>
inline t_handler_1<t_arg_1> discard_argument(t_handler_base* handler)
{
	return new t_discard_handler_1<t_arg_1>(handler);
}

template <class t_arg_1, class t_arg_2>
class t_discard_1st_handler_2 : public t_handler_base_2<t_arg_1, t_arg_2>
{
public:
	t_discard_1st_handler_2(t_handler_base_1<t_arg_2>* handler)
		: m_handler(handler)
	{
	}

	virtual void operator()(t_arg_1 arg_1, t_arg_2 arg_2)
	{
		m_handler(arg_2);
	}

protected:
	t_handler_1<t_arg_2> m_handler;
};

template <class t_arg_1, class t_arg_2>
inline t_handler_2<t_arg_1, t_arg_2> discard_1st_argument(t_handler_base_1<t_arg_2>* handler)
{
	return new t_discard_1st_handler_2<t_arg_1, t_arg_2>(handler);
}

template <class t_arg_1, class t_arg_2, class t_arg_3>
class t_discard_2nd_handler_3 : public t_handler_base_3<t_arg_1, t_arg_2, t_arg_3>
{
public:
	t_discard_2nd_handler_3(t_handler_base_2<t_arg_1, t_arg_3>* handler)
		: m_handler(handler)
	{
	}

	virtual void operator()(t_arg_1 arg_1, t_arg_2 arg_2, t_arg_3 arg_3)
	{
		m_handler(arg_1, arg_3);
	}

protected:
	t_handler_2<t_arg_1, t_arg_3> m_handler;
};

#endif
