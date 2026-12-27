// The sum of colors, from which a color cube finds the place to cut.
#ifndef COLOR_SUM_H
#define COLOR_SUM_H

#include "fixed_ints.h"

class t_color_cube;
struct t_color_count;
struct t_pixel_24;

class t_color_sum
{
	friend class t_color_cube;

public:
	t_color_sum();

	t_color_sum& operator+=(t_color_count const& right);
	t_color_sum& operator-=(t_color_count const& right);

	t_pixel_24 get_average() const;
	i32        get_count() const
	{
		return m_count;
	}
	i64 get_delta() const;
	i64 get_variance() const
	{
		return m_variance;
	}
	void set_variance()
	{
		m_variance = m_squares - get_delta();
	}

protected:
	i32     m_count;
	i32     m_sum[3]; // red, green, blue
	i64 m_squares;
	i64 m_variance;
};

#endif
