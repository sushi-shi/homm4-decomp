#ifndef COMPLEX_SCRIPTABLE_EVENT_CATEGORY_H
#define COMPLEX_SCRIPTABLE_EVENT_CATEGORY_H

#include <string>

// The kinds of events that armies, heroes, garrisons and towns have.
//
// Evidence: the table of the names, and the order of the lists in the events page of such
// objects. The names of the values, of the function and of the file are ours: the object has only
// this function and stands between clip_list and compressed_filter.
enum t_event_category
{
	k_event_category_built_in,
	k_event_category_timed,
	k_event_category_triggerable,
	k_event_category_continuous,

	k_event_category_count
};

std::string const& get_event_category_name(t_event_category category);

#endif
