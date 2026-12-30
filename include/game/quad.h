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
//
// Evidence: the debug map has the constructor of four values and one that converts another quad,
// and instances of references, so the values are members and no array. The names of the members are
// ours. The copy constructor is written by hand: without it the compiler of the Chinese edition
// returns a quad through a temporary (get_tile_vertex_quad), which that program does not do.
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
