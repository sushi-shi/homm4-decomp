// The towns of a player.
#ifndef TOWN_LIST_H
#define TOWN_LIST_H

#include "counted_object.h"
#include "counted_ptr.h"
#include "town.h"
#include "viewed_list.h"

class t_town_list : public t_counted_object, public t_viewed_list<t_counted_ptr<t_town> >
{
};

#endif
