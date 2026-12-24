// Creatures on their way to a town or to an army.
//
// Evidence: only what the players use is described.
#ifndef CARAVAN_H
#define CARAVAN_H

#include "counted_object.h"
#include "creature_array.h"

class t_caravan : public t_counted_object, public t_creature_array
{
};

#endif
