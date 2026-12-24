// What the record of the events of the adventure map shares between its kinds of event.
//
// Evidence: only the function that the memory cache needs is described.
#ifndef ADVENTURE_EVENT_FUNCTIONS_H
#define ADVENTURE_EVENT_FUNCTIONS_H

#include "counted_ptr.h"
#include "memory_buffer.h"

class t_adventure_object;

namespace t_adventure_event_functions
{
	// The state of the object, written as in a saved game.
	t_counted_ptr<t_memory_buffer_counted> create_state_cahce_buffer(t_adventure_object* object);
}

#endif
