// The sum of colors, from which a color cube finds the place to cut.
#ifndef COLOR_SUM_H
#define COLOR_SUM_H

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
	int        get_count() const
	{
		return m_count;
	}
	long long get_delta() const;
	long long get_variance() const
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
	long long m_squares;
	long long m_variance;
};

#endif
