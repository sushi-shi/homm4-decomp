// The generator of the random numbers: that of the runtime library's rand, with a seed that
// the game can save and set.
//
// Evidence: the debug map has the class. The assert of its operator for real numbers names
// this header. The operators with an integral count or with two limits are templates: all
// ten copies, for int, unsigned int and five enumerations, stand among the instances of templates
// there.
#ifndef RANDOM_NUMBER_GENERATOR_H
#define RANDOM_NUMBER_GENERATOR_H

#include <assert.h>

class t_random_number_generator
{
public:
	t_random_number_generator(long seed)
		: m_seed(seed)
	{
	}

	long get_seed() const
	{
		return m_seed;
	}
	void set_seed(long seed)
	{
		m_seed = seed;
	}

	// 0 to 32767
	int operator()()
	{
		m_seed = m_seed * 214013L + 2531011L;
		return (m_seed >> 16) & 0x7fff;
	}
	// 0 to count - 1
	template <class t_number>
	t_number operator()(t_number count)
	{
		return t_number((*this)() % count);
	}
	// Both endpoints can be drawn. The editor uses this to weight the places for an obstacle.
	//
	// Evidence: combat_ai in the debug map has the double operator, the name div and both
	// assertions. The combat generator does the same with a seed per purpose in Complete.
	// VC6 needs the template above it to resolve random(total_weight).
	double operator()(double maximum)
	{
		double div = (*this)() / 32767.0;

		assert(div >= 0.0);
		assert(div <= 1.0);
		return maximum * div;
	}
	// Both limits are possible results.
	template <class t_number>
	t_number operator()(int minimum, t_number maximum)
	{
		return t_number((*this)() % (maximum - minimum + 1) + minimum);
	}

private:
	long m_seed;
};

#endif
