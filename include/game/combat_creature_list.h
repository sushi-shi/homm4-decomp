// Creatures in a combat.
//
// Evidence: partial. The debug map has a constructor of its own (0x40 bytes, one more for copies), and 0x005B26C0 walks
// over the list like over any std::list.
#ifndef COMBAT_CREATURE_LIST_H
#define COMBAT_CREATURE_LIST_H

#include <list>

#include "combat_creature.h"
#include "counted_ptr.h"

class t_combat_creature_list : public std::list<t_counted_ptr<t_combat_creature> >
{
public:
	t_combat_creature_list()
	{
	}
};

#endif
