// A part of the color space, which the palette creator cuts in two until there is a part for each
// color.
#ifndef COLOR_CUBE_H
#define COLOR_CUBE_H

#include <list>
#include <vector>

#include "fixed_ints.h"
#include "color_count.h"
#include "color_sum.h"
#include "counted_ptr.h"

enum t_axis : i32
{
	k_axis_red,
	k_axis_green,
	k_axis_blue
};

class t_color_cube
{
public:
	t_color_cube();

	t_axis cut(t_color_cube& other);
	i32    get_min_color(t_axis axis) const
	{
		return m_min_color[axis];
	}
	void init(std::vector<t_counted_ptr<t_color_count> >& colors);
	void set_indexes(u16 index);
	void verify();

	t_color_sum                              m_sum;
	std::list<t_counted_ptr<t_color_count> > m_colors[3]; // the same ones, sorted by each axis

protected:
	void cut(i32 axis, t_color_cube& other, i32 value);
	i32  find_best_cut(i32 axis, t_color_sum& best_sum, i64& best_delta) const;

	i32 m_min_color[3];
	i32 m_max_color[3];
};

#endif
