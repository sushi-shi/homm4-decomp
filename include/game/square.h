// A value times itself.
//
// Evidence: the debug map has the name, for int and for unsigned int; the header's name is ours.
#ifndef SQUARE_H
#define SQUARE_H

template <class t_type>
inline t_type square(t_type const& value)
{
	return value * value;
}

#endif
