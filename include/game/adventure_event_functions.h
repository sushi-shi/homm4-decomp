// What the record of the events of the adventure map shares between its kinds of event.
#ifndef ADVENTURE_EVENT_FUNCTIONS_H
#define ADVENTURE_EVENT_FUNCTIONS_H

#include "counted_ptr.h"
#include "memory_buffer.h"

class t_adventure_map;
class t_adventure_object;
struct t_saved_game_header;

namespace t_adventure_event_functions
{
	t_adventure_object* create_and_place_adv_object(t_adventure_map* map, t_counted_ptr<t_memory_buffer_counted> buffer,
	                                                t_saved_game_header const& header);

	// The object as in a saved game, with what is needed to make it anew.
	t_counted_ptr<t_memory_buffer_counted> create_event_buffer(t_adventure_object* object);

	// The state of the object, written as in a saved game.
	t_counted_ptr<t_memory_buffer_counted> create_state_cahce_buffer(t_adventure_object* object);

	void read_object_from_state_cache(t_adventure_object* object, t_counted_ptr<t_memory_buffer_counted> buffer);
}

#endif
