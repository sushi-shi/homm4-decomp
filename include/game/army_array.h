// The armies of a player.
#ifndef ARMY_ARRAY_H
#define ARMY_ARRAY_H

#include "army.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "viewed_list.h"

class t_army_array : public t_counted_object, public t_viewed_list<t_counted_ptr<t_army> >
{
}; // SIZE(t_army_array, 0x2c)

#endif
