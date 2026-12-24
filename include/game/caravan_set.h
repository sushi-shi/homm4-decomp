// The caravans of a player, sorted by where they go to, when they arrive and where they come from.
#ifndef CARAVAN_SET_H
#define CARAVAN_SET_H

#include <set>

#include "caravan.h"
#include "counted_ptr.h"
#include "town.h"

class t_caravan_sorting_predicate
{
public:
	bool operator()(t_counted_ptr<t_caravan> const& left, t_counted_ptr<t_caravan> const& right) const;
};

class t_caravan_set : public std::multiset<t_counted_ptr<t_caravan>, t_caravan_sorting_predicate>
{
public:
	iterator       get_lower_bound_of_destination(t_town* town);
	const_iterator get_lower_bound_of_destination(t_town* town) const;
};

#endif
