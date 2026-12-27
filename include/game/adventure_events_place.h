// Something appeared on the map.
#ifndef ADVENTURE_EVENTS_PLACE_H
#define ADVENTURE_EVENTS_PLACE_H

#include "fixed_ints.h"
#include "adventure_events_base.h"
#include "counted_ptr.h"
#include "memory_buffer.h"

class t_adventure_event_place : public t_adventure_event_base
{
public:
	t_adventure_event_place();
	t_adventure_event_place(t_adventure_object* object);

	virtual void execute_event(t_adventure_map* map, t_saved_game_header const& header);
	virtual bool read(std::streambuf& stream, i32 version);
	virtual bool write(std::streambuf& stream);
	virtual void undo_event(t_adventure_map* map, t_saved_game_header const& header);

private:
	t_counted_ptr<t_memory_buffer_counted> m_object;
};

#endif
