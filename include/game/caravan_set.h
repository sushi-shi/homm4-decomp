// The caravans of a map or of a player, sorted by where they go to, whose they are, when they
// arrive and where they come from.
#ifndef CARAVAN_SET_H
#define CARAVAN_SET_H

#include <set>

#include "caravan.h"
#include "counted_ptr.h"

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
	// Chosen for the match, not proven: this constructor. Nobody calls it.
	//
	// Evidence: Complete's adventure_map and adventure_frame and the adventure_frame of the debug
	// build have, for the copy that t_player::get_caravans() gives, the copy of this class, that
	// of the multiset and then the two destructors. Without a function here that copies the
	// multiset its copy comes last (0x004e7d20, 0x004af640), and choose_next_month_creature() at
	// 0x004d8ef0 was exact only with a header that it does not need. t_artifact_set and
	// t_skill_set have a constructor from their base in the debug build. A copy constructor of
	// this class does the same in Complete, but it would stand in front of get_caravans() in the
	// debug build, which has the copy behind.
	t_caravan_set(std::multiset<t_counted_ptr<t_caravan>, t_caravan_sorting_predicate> const& right)
		: std::multiset<t_counted_ptr<t_caravan>, t_caravan_sorting_predicate>(right)
	{
	}
	iterator       get_lower_bound_of_destination(t_town* town);
	const_iterator get_lower_bound_of_destination(t_town* town) const;
}; // SIZE(t_caravan_set, 0x10)

#endif
