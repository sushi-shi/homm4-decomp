// The caravans of a map or of a player, sorted by where they go to, whose they are, when they
// arrive and where they come from.
#ifndef CARAVAN_SET_H
#define CARAVAN_SET_H

#include <set>

#include "counted_ptr.h"

class t_caravan;
class t_town;

class t_caravan_sorting_predicate
{
public:
	bool operator()(t_counted_ptr<t_caravan> const& left, t_counted_ptr<t_caravan> const& right) const;
};

class t_caravan_set : public std::multiset<t_counted_ptr<t_caravan>, t_caravan_sorting_predicate>
{
public:
	t_caravan_set(t_caravan_sorting_predicate const& predicate = t_caravan_sorting_predicate(),
               std::allocator<t_counted_ptr<t_caravan> > const& allocator = std::allocator<t_counted_ptr<t_caravan> >())
		: std::multiset<t_counted_ptr<t_caravan>, t_caravan_sorting_predicate>(predicate, allocator)
	{
	}
	// Ours, not proven: this constructor.
	t_caravan_set(std::multiset<t_counted_ptr<t_caravan>, t_caravan_sorting_predicate> const& right)
		: std::multiset<t_counted_ptr<t_caravan>, t_caravan_sorting_predicate>(right)
	{
	}
	iterator       get_lower_bound_of_destination(t_town* town);
	const_iterator get_lower_bound_of_destination(t_town* town) const;
};

#endif
