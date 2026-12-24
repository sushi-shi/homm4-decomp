// A stack of creatures of one kind.
//
// Evidence: only what the units matched so far use is described.
#ifndef CREATURE_H
#define CREATURE_H

#include "creature_stack.h"

class t_creature : public t_creature_stack
{
public:
	t_creature(t_creature_type type, int number);
	virtual ~t_creature();

private:
	char m_unknown_74[0x34];
};

#endif
