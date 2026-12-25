// The random numbers of the game: those of the runtime library's rand, with a seed that the game
// can save and set.
//
// Evidence: the debug map has the class and the object `random`. Its operators with a count or
// with two limits are templates: all ten copies, for int, unsigned int and five enumerations, stand
// among the instances of templates there. It also has an operator for real numbers; nothing calls
// one here.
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
		m_seed = m_seed * 214013L + 2531011L;
		return (m_seed >> 16) & 0x7fff;
	}
	// 0 to count - 1
	template <class t_number>
	t_number operator()(t_number count)
	{
		return t_number((*this)() % count);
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

extern t_random_number_generator random;

#endif
