// A part of the color space, which the palette creator cuts in two until there
// is a part for each color.
//
// Evidence: the debug build has t_color_cube here. The linker left out every function of the
// file: see color_count.cpp. Its verify, init and both cut are not in the source: their sizes and
// calls do not settle a body.
#include "precompiled.h"

#include "color_cube.h"

// Dead in retail (never called).
//
// Evidence: the size in the debug map gives a loop that sets two arrays of int. That the values
// are 0 is a guess.
t_color_cube::t_color_cube()
{
	for (int i = 0; i < 3; i++)
	{
		m_min_color[i] = 0;
		m_max_color[i] = 0;
	}
}

// Finds the value of the axis at which a cut leaves the least variance: the colors below it are
// best_sum.
// Dead in retail (never called).
int t_color_cube::find_best_cut(int axis, t_color_sum& best_sum, __int64& best_delta) const
{
	t_color_sum                                              left;
	t_color_sum                                              right = m_sum;
	int                                                      result = 0;
	std::list<t_counted_ptr<t_color_count> >::const_iterator color;

	best_delta = 0;
	color = m_colors[axis].begin();
	while (color != m_colors[axis].end())
	{
		int value = (*color)->m_color[axis] + 1;

		while (color != m_colors[axis].end() && (*color)->m_color[axis] < value)
		{
			left += **color;
			right -= **color;
			color++;
		}
		if (right.get_count() == 0)
			break;

		__int64 delta = left.get_delta() + right.get_delta();

		if (delta > best_delta)
		{
			best_delta = delta;
			best_sum = left;
			result = value;
		}
	}
	return result;
}

// Dead in retail (never called).
void t_color_cube::set_indexes(unsigned short index)
{
	std::list<t_counted_ptr<t_color_count> >::iterator color;

	for (color = m_colors[0].begin(); color != m_colors[0].end(); color++)
		(*color)->m_index = index;
}
