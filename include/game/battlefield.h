// The place where a combat happens, with everything that stands on it.
//
// Evidence: partial, only what other units ask for. t_creature_stack gets the flag 0x36c as the argument `at_sea`.
#ifndef BATTLEFIELD_H
#define BATTLEFIELD_H

#include "battlefield_size.h"

class t_battlefield
{
public:
	bool is_sea_battle() const
	{
		return m_is_sea_battle;
	}

private:
	unsigned char m_unknown_000[0x36c];
	bool          m_is_sea_battle;
};

#endif
