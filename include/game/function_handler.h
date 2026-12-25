// Handlers that call an ordinary function.
//
// Evidence: in adventure_frame, the only unit that uses them, function_handler stands behind the
// conversion of t_external_string: they were read behind external_string.h and not with handler.h.
#ifndef FUNCTION_HANDLER_H
#define FUNCTION_HANDLER_H

#include "handler.h"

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

#endif
