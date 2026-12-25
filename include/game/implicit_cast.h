// Converts only where the language would convert by itself. The type of the result is
// given: implicit_cast<int>(x).
#ifndef IMPLICIT_CAST_H
#define IMPLICIT_CAST_H

template <class t_type>
inline t_type implicit_cast(t_type value)
{
	return value;
}

#endif
