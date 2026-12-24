// The random numbers of the game: those of the runtime library's rand, with a seed that the game
// can save and set.
//
// Evidence: the debug map has the class and the object `random`. It has more overloads than these:
// for real numbers, and for t_town_type, t_material and t_town_building.
#ifndef RANDOM_H
#define RANDOM_H

#include "hero_class.h"
#include "material.h"
#include "player_color.h"
#include "town_building.h"
#include "town_type.h"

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
		m_seed *= 214013;
		m_seed += 2531011;
		return (m_seed >> 16) & 0x7fff;
	}
	// 0 to count - 1
	int operator()(int count)
	{
		return (*this)() % count;
	}
	unsigned int operator()(unsigned int count)
	{
		return (*this)() % count;
	}
	// Both limits are possible results.
	int operator()(int minimum, int maximum)
	{
		return (*this)() % (maximum - minimum + 1) + minimum;
	}
	unsigned int operator()(int minimum, unsigned int maximum)
	{
		return (*this)() % (maximum - minimum + 1) + minimum;
	}

	unsigned int operator()(int minimum, unsigned int maximum)
	{
		return (*this)() % (maximum - minimum + 1) + minimum;
	}

	t_material operator()(t_material count)
	{
		return (t_material)((*this)() % count);
	}
	t_material operator()(int minimum, t_material maximum)
	{
		return (t_material)((*this)() % (maximum - minimum + 1) + minimum);
	}
	t_town_type operator()(t_town_type count)
	{
		return (t_town_type)((*this)() % count);
	}
	t_hero_class operator()(t_hero_class count)
	{
		return (t_hero_class)((*this)() % count);
	}
	t_player_color operator()(t_player_color count)
	{
		return (t_player_color)((*this)() % count);
	}
	// Both limits are possible results.
	t_town_building operator()(int minimum, t_town_building maximum)
	{
		return (t_town_building)((*this)() % (maximum - minimum + 1) + minimum);
	}

private:
	long m_seed;
};

extern t_random_number_generator random;

#endif
