#ifndef COMPLEX_SCRIPTABLE_EVENT_CATEGORY_H
#define COMPLEX_SCRIPTABLE_EVENT_CATEGORY_H

#include <string>

#include "fixed_ints.h"

// The kinds of events that armies, heroes, garrisons and towns have.
enum t_event_category : i32
{
	k_event_category_built_in,
	k_event_category_timed,
	k_event_category_triggerable,
	k_event_category_continuous,

	k_event_category_count
};

std::string const& get_event_category_name(t_event_category category);

#endif
