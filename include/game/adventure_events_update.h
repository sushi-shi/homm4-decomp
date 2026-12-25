// The state of an object changed.
#ifndef ADVENTURE_EVENTS_UPDATE_H
#define ADVENTURE_EVENTS_UPDATE_H

#include "adv_map_point.h"
#include "adventure_events_base.h"
#include "counted_ptr.h"
#include "memory_buffer.h"

class t_adventure_event_update : public t_adventure_event_base
{
public:
	t_adventure_event_update();
	t_adventure_event_update(t_adventure_object* object, t_level_map_point_2d position,
	                         t_counted_ptr<t_memory_buffer_counted> old_state, bool has_new_model);

	virtual void execute_event(t_adventure_map* map, t_saved_game_header const& header);
	virtual bool read(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream);
	virtual void undo_event(t_adventure_map* map, t_saved_game_header const& header);

	bool is_unchanged() const; // both states are the same

private:
	t_counted_ptr<t_memory_buffer_counted> m_old_state;
	t_counted_ptr<t_memory_buffer_counted> m_new_state;
	t_level_map_point_2d                   m_position; // Dead in retail (never read)
	bool                                   m_has_new_model;
}; // SIZE(t_adventure_event_update, 0x4c)

#endif
