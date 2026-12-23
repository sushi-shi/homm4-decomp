// Steps through the values of an enumeration.
#ifndef ENUM_INCR_H
#define ENUM_INCR_H

template <class t_enum>
inline t_enum enum_incr(t_enum& value)
{
	return value = t_enum(value + 1);
}

#endif
