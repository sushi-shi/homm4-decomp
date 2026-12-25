// The sum of colors, from which a color cube finds the place to cut.
#ifndef COLOR_SUM_H
#define COLOR_SUM_H

class t_color_cube;
struct t_color_count;
struct t_pixel_24;

class t_color_sum
{
	// Evidence: t_color_cube::cut subtracts one sum from the other without a call
	// in the debug build.
	friend class t_color_cube;

public:
	t_color_sum();

	t_color_sum& operator+=(t_color_count const& right);
	t_color_sum& operator-=(t_color_count const& right);

	t_pixel_24 get_average() const;
	int        get_count() const
	{
		return m_count;
	}
	__int64 get_delta() const;
	__int64 get_variance() const
	{
		return m_variance;
	}
	void set_variance()
	{
		m_variance = m_squares - get_delta();
	}

protected:
	int     m_count;
	int     m_sum[3]; // red, green, blue
	__int64 m_squares;
	__int64 m_variance;
};

#endif
