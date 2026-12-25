// A part of the color space, which the palette creator cuts in two until there is a part for each
// color.
#ifndef COLOR_CUBE_H
#define COLOR_CUBE_H

#include <list>
#include <vector>

#include "color_count.h"
#include "color_sum.h"
#include "counted_ptr.h"

// The names of the values are a guess.
enum t_axis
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
	int    get_min_color(t_axis axis) const
	{
		return m_min_color[axis];
	}
	void init(std::vector<t_counted_ptr<t_color_count> >& colors);
	void set_indexes(unsigned short index);
	void verify();

	t_color_sum                               m_sum;
	std::list<t_counted_ptr<t_color_count> > m_colors[3]; // the same ones, sorted by each axis

protected:
	void cut(int axis, t_color_cube& other, int value);
	int  find_best_cut(int axis, t_color_sum& best_sum, __int64& best_delta) const;

	int m_min_color[3];
	int m_max_color[3];
};

#endif
