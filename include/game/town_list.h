// The towns of a player.
#ifndef TOWN_LIST_H
#define TOWN_LIST_H

#include "counted_object.h"
#include "counted_ptr.h"
#include "viewed_list.h"

class t_town;

class t_town_list : public t_counted_object, public t_viewed_list<t_counted_ptr<t_town> >
{
}; // SIZE(t_town_list, 0x2c)

#endif
