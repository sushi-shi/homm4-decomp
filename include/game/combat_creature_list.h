// Creatures in a combat.
#ifndef COMBAT_CREATURE_LIST_H
#define COMBAT_CREATURE_LIST_H

#include <list>

#include "counted_ptr.h"

class t_combat_creature;

class t_combat_creature_list : public std::list<t_counted_ptr<t_combat_creature> >
{
};

#endif
