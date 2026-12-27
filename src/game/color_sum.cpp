#include "precompiled.h"

#include "color_sum.h"

#include <memory.h>

#include "color_count.h"
#include "elements_of.h"
#include "pixel_24.h"

// Never called.
t_color_sum::t_color_sum()
{
	memset(m_sum, 0, sizeof(m_sum));
	m_count = 0;
	m_squares = 0;
	m_variance = 0;
}

// Never called.
long long t_color_sum::get_delta() const
{
	long long total = 0;

	for (int i = 0; i < ELEMENTS_OF(m_sum); i++)
	{
		long long value = m_sum[i];

		total += value * value;
	}
	return total / m_count;
}

// Never called.
t_pixel_24 t_color_sum::get_average() const
{
	t_pixel_24 result;

	result.red = m_sum[0] / m_count;
	result.green = m_sum[1] / m_count;
	result.blue = m_sum[2] / m_count;
	return result;
}

// Never called.
t_color_sum& t_color_sum::operator+=(t_color_count const& right)
{
	m_count += right.m_count;
	for (int i = 0; i < ELEMENTS_OF(m_sum); i++)
		m_sum[i] += right.m_color[i] * right.m_count;
	m_variance = 0;
	return *this;
}

// Never called.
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
