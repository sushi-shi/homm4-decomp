// Four values, one for each corner of a tile.
//
// Evidence: the debug map has the constructor of four values and one that converts another quad, and instances of
// references, so the values are members and no array. The names of the members are ours.
#ifndef QUAD_H
#define QUAD_H

template <class t_type>
class t_quad
{
public:
	t_quad(t_type new_left, t_type new_top, t_type new_right, t_type new_bottom)
		: left(new_left), top(new_top), right(new_right), bottom(new_bottom)
	{
	}
	// This compiler takes the template only in front of the copy constructor.
	template <class t_other>
	t_quad(t_quad<t_other> const& other)
		: left(other.left), top(other.top), right(other.right), bottom(other.bottom)
	{
	}
	t_quad(t_quad const& other)
		: left(other.left), top(other.top), right(other.right), bottom(other.bottom)
	{
	}

	t_type left;
	t_type top;
	t_type right;
	t_type bottom;
};

#endif
