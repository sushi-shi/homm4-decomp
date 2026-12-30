// Four values, one for each corner of a tile.
//
// The four of the tile at (row, column), as the maps of vertices number them:
//
//                         top (row, column)
//                                /\
//                               /  \
//     left (row + 1, column)   <    >   right (row, column + 1)
//                               \  /
//                                \/
//                     bottom (row + 1, column + 1)
#ifndef QUAD_H
#define QUAD_H

template <class t_type>
class t_quad
{
public:
	t_quad(t_type new_left, t_type new_top, t_type new_right, t_type new_bottom);
	// VC6 takes the template only in front of the copy constructor.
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

template <class t_type>
t_quad<t_type>::t_quad(t_type new_left, t_type new_top, t_type new_right, t_type new_bottom)
	: left(new_left), top(new_top), right(new_right), bottom(new_bottom)
{
}

#endif
