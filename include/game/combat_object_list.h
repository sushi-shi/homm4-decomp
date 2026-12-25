// Objects of the battlefield.
#ifndef COMBAT_OBJECT_LIST_H
#define COMBAT_OBJECT_LIST_H

#include <list>

#include "counted_ptr.h"

class t_abstract_combat_object;

class t_combat_object_list : public std::list<t_counted_ptr<t_abstract_combat_object> >
{
public:
	t_combat_object_list()
	{
	}
};

#endif
