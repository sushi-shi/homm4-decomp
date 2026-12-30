// The generator of the random numbers: that of the runtime library's rand, with a seed that
// the game can save and set.
#ifndef RANDOM_NUMBER_GENERATOR_H
#define RANDOM_NUMBER_GENERATOR_H

#include <assert.h>

#include "fixed_ints.h"

class t_random_number_generator
{
public:
	t_random_number_generator(i32 seed)
		: m_seed(seed)
	{
	}

	i32 get_seed() const
	{
		return m_seed;
	}
	void set_seed(i32 seed)
	{
		m_seed = seed;
	}

	// 0 to 32767
	i32 operator()()
	{
		m_seed = m_seed * 214013 + 2531011;
		return (m_seed >> 16) & 0x7fff;
	}
	// 0 to count - 1
	template <class t_number>
	t_number operator()(t_number count)
	{
		return t_number((*this)() % count);
	}
	// Both endpoints can be drawn. The editor uses this to weight the places for an obstacle.
	double operator()(double maximum)
	{
		double div = (*this)() / 32767.0;

		assert(div >= 0.0);
		assert(div <= 1.0);
		return maximum * div;
	}
	// Both limits are possible results.
	template <class t_number>
	t_number operator()(i32 minimum, t_number maximum)
	{
		return t_number((*this)() % (maximum - minimum + 1) + minimum);
	}

private:
	i32 m_seed;
};

#endif
