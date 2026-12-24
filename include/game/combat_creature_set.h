// Creatures in a combat, each of them once.
//
// Evidence: the debug map has a constructor of its own, like that of t_combat_creature_list.
#ifndef COMBAT_CREATURE_SET_H
#define COMBAT_CREATURE_SET_H

#include <set>

#include "counted_ptr.h"

class t_combat_creature;

class t_combat_creature_set : public std::set<t_counted_ptr<t_combat_creature> >
{
public:
	t_combat_creature_set()
	{
	}
};

#endif
