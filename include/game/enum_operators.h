// Steps from one value of an enumeration to another, for loops over all of them.
#ifndef ENUM_OPERATORS_H
#define ENUM_OPERATORS_H

#include "fixed_ints.h"

template <class t_enum>
inline t_enum enum_incr(t_enum& value)
{
	value = static_cast<t_enum>(value + 1);
	return value;
}

template <class t_enum>
inline t_enum enum_incr(t_enum& value, i32 amount)
{
	value = static_cast<t_enum>(value + amount);
	return value;
}

template <class t_enum>
inline t_enum enum_decr(t_enum& value)
{
	value = static_cast<t_enum>(value - 1);
	return value;
}

template <class t_enum>
inline t_enum enum_decr(t_enum& value, i32 amount)
{
	value = static_cast<t_enum>(value - amount);
	return value;
}

template <class t_enum>
inline t_enum enum_add(t_enum value, i32 amount)
{
	t_enum result = value;

	enum_incr(result, amount);
	return result;
}

template <class t_enum>
inline t_enum enum_subtract(t_enum value, i32 amount)
{
	t_enum result = value;

	enum_decr(result, amount);
	return result;
}

#endif
