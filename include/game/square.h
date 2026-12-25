// A value times itself.
#ifndef SQUARE_H
#define SQUARE_H

template <class t_type>
inline t_type square(t_type const& value)
{
	return value * value;
}

#endif
