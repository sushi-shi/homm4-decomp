// A part of the color space, which the palette creator cuts in two until there
// is a part for each color.
//
// Evidence: the debug build has t_color_cube here. The linker left out every function of the
// file: see color_count.cpp. Its verify, its init and the cut that chooses the axis are not in the
// source: their sizes and calls do not settle a body.
#include "precompiled.h"

#include "color_cube.h"

#include "elements_of.h"

namespace
{
// Sorts the colors by one axis. Dead in retail (never used).
//
// Evidence: the debug build names the class, both functions and their parameters.
// t_color_cube::init sorts with it there.
class t_color_order
{
public:
	t_color_order(int axis)
		: m_axis(axis)
	{
	}
	bool operator()(t_color_count* left, t_color_count* right)
	{
		return left->m_color[m_axis] < right->m_color[m_axis];
	}

protected:
	int m_axis;
};
}

// Dead in retail (never called).
//
// Evidence: the size in the debug map gives a loop that sets two arrays of int. That the values
// are 0 is a guess.
t_color_cube::t_color_cube()
{
	for (int i = 0; i < ELEMENTS_OF(m_min_color); i++)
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

// Gives the other cube the colors whose part on the axis is below the value. Its sum has to be that
// of these colors already. Both keep the limits of the whole.
// Dead in retail (never called).
//
// Evidence: the size and all 14 calls are those of the debug build. The order of the statements in
// the last loop is a guess.
void t_color_cube::cut(int axis, t_color_cube& other, int value)
{
	std::list<t_counted_ptr<t_color_count> >::iterator color;
	std::list<t_counted_ptr<t_color_count> >::iterator current;
	int                                                i;

	for (i = 0; i < ELEMENTS_OF(m_colors); i++)
	{
		std::list<t_counted_ptr<t_color_count> >& source = m_colors[i];
		std::list<t_counted_ptr<t_color_count> >& target = other.m_colors[i];

		color = source.begin();
		while (color != source.end())
		{
			current = color;
			color++;
			if ((*current)->m_color[axis] < value)
			{
				target.push_back(*current);
				source.erase(current);
			}
		}
	}
	m_sum.m_count -= other.m_sum.m_count;
	for (i = 0; i < ELEMENTS_OF(m_sum.m_sum); i++)
	{
		m_sum.m_sum[i] -= other.m_sum.m_sum[i];
		other.m_min_color[i] = m_min_color[i];
		other.m_max_color[i] = m_max_color[i];
	}
	m_sum.m_squares -= other.m_sum.m_squares;
	m_sum.set_variance();
	other.m_sum.set_variance();
}

// Dead in retail (never called).
void t_color_cube::set_indexes(unsigned short index)
{
	std::list<t_counted_ptr<t_color_count> >::iterator color;

	for (color = m_colors[k_axis_red].begin(); color != m_colors[k_axis_red].end(); color++)
		(*color)->m_index = index;
}
