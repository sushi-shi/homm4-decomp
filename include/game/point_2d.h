// A point or a ratio with any kind of number. The battlefield uses it with fractions.
#ifndef POINT_2D_H
#define POINT_2D_H

template <class t_type>
struct t_point_2d
{
	t_point_2d(t_type const& new_x, t_type const& new_y)
		: x(new_x), y(new_y)
	{
	}

	t_type x;
	t_type y;
};

#endif
