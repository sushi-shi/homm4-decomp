// Steps from one value of an enumeration to another, for loops over all of them.
//
// Evidence: the debug map has the names; the header's name is ours.
#ifndef ENUM_OPERATORS_H
#define ENUM_OPERATORS_H

template <class t_enum>
inline t_enum enum_incr(t_enum& value)
{
	value = static_cast<t_enum>(value + 1);
	return value;
}

template <class t_enum>
inline t_enum enum_incr(t_enum& value, int amount)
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
inline t_enum enum_decr(t_enum& value, int amount)
{
	value = static_cast<t_enum>(value - amount);
	return value;
}

template <class t_enum>
inline t_enum enum_add(t_enum value, int amount)
{
	t_enum result = value;

	enum_incr(result, amount);
	return result;
}

template <class t_enum>
inline t_enum enum_subtract(t_enum value, int amount)
{
	t_enum result = value;

	enum_decr(result, amount);
	return result;
}

#endif
