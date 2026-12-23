// The random numbers of the game: those of the runtime library's rand, with a seed that the game
// can save and set.
//
// Evidence: the debug map has the class and the object `random`. It has more overloads than these:
// for unsigned numbers, for one argument, and for t_town_type and t_material.
#ifndef RANDOM_H
#define RANDOM_H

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
		m_seed = m_seed * 214013 + 2531011;
		return (m_seed >> 16) & 0x7fff;
	}
	// Both limits are possible results.
	int operator()(int minimum, int maximum)
	{
		return (*this)() % (maximum - minimum + 1) + minimum;
	}

private:
	long m_seed;
};

extern t_random_number_generator random;

#endif
