// A handler with one argument that calls a function: t_function_handler of function_handler.h with
// the number of arguments that it lacks there. The class has its name from its type information.
// That it stands in a header of its own is chosen: in function_handler.h it would add names to
// editor_adventure_map, whose import_text then no longer gets the registers of the original.
#ifndef FUNCTION_1_HANDLER_H
#define FUNCTION_1_HANDLER_H

#include "handler.h"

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

#endif
