// Creatures in a combat, each of them once.
#ifndef COMBAT_CREATURE_SET_H
#define COMBAT_CREATURE_SET_H

#include <set>

#include "counted_ptr.h"

class t_combat_creature;

class t_combat_creature_set : public std::set<t_counted_ptr<t_combat_creature> >
{
};

#endif
