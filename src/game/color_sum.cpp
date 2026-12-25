// The sum of colors, from which a color cube finds the place to cut.
//
// Evidence: the debug build has t_color_sum here. The linker left out every function of the
// file: see color_count.cpp.
#include "precompiled.h"

#include "color_sum.h"

#include <memory.h>

#include "color_count.h"
#include "elements_of.h"
#include "pixel_24.h"

// Dead in retail (never called).
t_color_sum::t_color_sum()
{
	memset(m_sum, 0, sizeof(m_sum));
	m_count = 0;
	m_squares = 0;
	m_variance = 0;
}

// Dead in retail (never called).
__int64 t_color_sum::get_delta() const
{
	__int64 total = 0;

	for (int i = 0; i < ELEMENTS_OF(m_sum); i++)
	{
		__int64 value = m_sum[i];

		total += value * value;
	}
	return total / m_count;
}

// Dead in retail (never called).
t_pixel_24 t_color_sum::get_average() const
{
	t_pixel_24 result;

	result.red = m_sum[0] / m_count;
	result.green = m_sum[1] / m_count;
	result.blue = m_sum[2] / m_count;
	return result;
}

// Dead in retail (never called).
//
// Evidence: the debug map gives the name and the size, which this body has. The order of the
// statements, and that both operators reset the variance, are a guess.
t_color_sum& t_color_sum::operator+=(t_color_count const& right)
{
	m_count += right.m_count;
	for (int i = 0; i < ELEMENTS_OF(m_sum); i++)
		m_sum[i] += right.m_color[i] * right.m_count;
	m_variance = 0;
	return *this;
}

// Dead in retail (never called).
//
// Evidence: as with operator+=. The size asks for 13 bytes more here than there: one more int. That
// it is the color is a guess.
t_color_sum& t_color_sum::operator-=(t_color_count const& right)
{
	m_count -= right.m_count;
	for (int i = 0; i < ELEMENTS_OF(m_sum); i++)
	{
		int value = right.m_color[i];

		m_sum[i] -= value * right.m_count;
	}
	m_variance = 0;
	return *this;
}
