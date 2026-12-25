// Something left the map.
#ifndef ADVENTURE_EVENTS_REMOVE_H
#define ADVENTURE_EVENTS_REMOVE_H

#include "adv_map_point.h"
#include "adventure_events_base.h"
#include "counted_ptr.h"
#include "memory_buffer.h"

class t_adventure_event_remove : public t_adventure_event_base
{
public:
	t_adventure_event_remove();
	t_adventure_event_remove(t_adventure_object* object, t_level_map_point_2d position);
	t_adventure_event_remove(t_adventure_object* object, t_level_map_point_2d position,
	                         t_counted_ptr<t_memory_buffer_counted> state);

	virtual void execute_event(t_adventure_map* map, t_saved_game_header const& header);
	virtual bool read(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream);
	virtual void undo_event(t_adventure_map* map, t_saved_game_header const& header);

private:
	t_counted_ptr<t_memory_buffer_counted> m_object;
	t_counted_ptr<t_memory_buffer_counted> m_state; // before the event
	t_level_map_point_2d                   m_position; // Dead in retail (never read)
	bool                                   m_has_state;
}; // SIZE(t_adventure_event_remove, 0x4c)

#endif
